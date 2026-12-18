#include "state/HMIStateProxy.h"

#include "config/Configuration.h"
#include "message/Factory.h"

namespace aquamitm {

HMIStateProxy &HMIStateProxy::getInstance() {
  static HMIStateProxy instance;
  return instance;
}

HMIStateProxy::HMIStateProxy()
    : control::OverrideCallback(),
      mMutex(xSemaphoreCreateMutex()),
      mTimeIsSet(false),
      mPVModeHeatPump(false),
      mPVModeHeatElement(false) {}

void HMIStateProxy::applyHMIOverrides(uint8_t *buffer, const message::ProtocolVersion &version) const {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  message::visitHmiMessage(version, buffer, [this, version](auto &message) {
    switch (this->currentOverrideMode()) {
      case AM_MODE_PV_HP_ONLY:
        message.setAttr(message::HMI_ATTR_U8::STATE_INSTALLATION_MODE, message::HMIInstallation::INST_HP_ONLY);
        message.setAttr(message::HMI_ATTR_U8::OPERATION_TYPE, message::HMIOperationType::OT_ALWAYS_ON);
        message.setAttr(message::HMI_ATTR_U8::OPERATION_MODE, version == message::PROTOCOL_ODYSSEE
                                                                  ? message::HMIOperationMode::OM_ECO_ACTIVE
                                                                  : message::HMIOperationMode::OM_ECO_INACTIVE);
        message.setAttr(message::HMI_ATTR_FLOAT::WATER_TARGET_TEMPERATURE, config::MAX_WATER_TEMPERATURE);
        message.setAttr(message::HMI_ATTR_BOOL::EMERGENCY_MODE_ENABLED, false);
        message.setAttr(message::HMI_ATTR_BOOL::HEATING_ELEMENT_ALLOWED, false);
        break;
      case AM_MODE_PV_HE_ONLY:
        message.setAttr(message::HMI_ATTR_U8::STATE_INSTALLATION_MODE, message::HMIInstallation::INST_HP_ONLY);
        message.setAttr(message::HMI_ATTR_U8::OPERATION_TYPE, message::HMIOperationType::OT_ALWAYS_ON);
        message.setAttr(message::HMI_ATTR_U8::OPERATION_MODE, message::HMIOperationMode::OM_ECO_INACTIVE);
        message.setAttr(message::HMI_ATTR_FLOAT::WATER_TARGET_TEMPERATURE, config::MAX_WATER_TEMPERATURE);
        message.setAttr(message::HMI_ATTR_BOOL::EMERGENCY_MODE_ENABLED, true);
        message.setAttr(message::HMI_ATTR_BOOL::HEATING_ELEMENT_ALLOWED, true);
        break;
      case AM_MODE_PV_FULL:
        message.setAttr(message::HMI_ATTR_U8::STATE_INSTALLATION_MODE, message::HMIInstallation::INST_HP_ONLY);
        message.setAttr(message::HMI_ATTR_U8::OPERATION_TYPE, message::HMIOperationType::OT_ALWAYS_ON);
        message.setAttr(message::HMI_ATTR_U8::OPERATION_MODE, message::HMIOperationMode::OM_BOOST);
        message.setAttr(message::HMI_ATTR_FLOAT::WATER_TARGET_TEMPERATURE, config::MAX_WATER_TEMPERATURE);
        break;
      case AM_MODE_STANDARD: {
        if (this->mTargetTemperature.has_value() && *this->mTargetTemperature <= config::MAX_WATER_TEMPERATURE &&
            *this->mTargetTemperature >= config::ABSENCE_WATER_TEMPERATURE) {
          message.setAttr(message::HMI_ATTR_FLOAT::WATER_TARGET_TEMPERATURE, *this->mTargetTemperature);
        }
        if (this->mInstallationMode.has_value()) {
          message.setAttr(message::HMI_ATTR_U8::STATE_INSTALLATION_MODE, *this->mInstallationMode);
        }
        if (this->mFanExhaustMode.has_value()) {
          message.setAttr(message::HMI_ATTR_U8::CONFIG_FAN_EXHAUST, *this->mFanExhaustMode);
        }
        if (this->mAirductConfig.has_value()) {
          message.setAttr(message::HMI_ATTR_U8::CONFIG_AIRDUCT, *this->mAirductConfig);
        }
        if (this->mOperationMode.has_value()) {
          message.setAttr(message::HMI_ATTR_U8::OPERATION_MODE, *this->mOperationMode);
          if (*this->mOperationMode == message::HMIOperationMode::OM_BOOST) {
            message.setAttr(message::HMI_ATTR_FLOAT::WATER_TARGET_TEMPERATURE, config::MAX_WATER_TEMPERATURE);
          } else if (*this->mOperationMode == message::HMIOperationMode::OM_ABSENCE) {
            message.setAttr(message::HMI_ATTR_FLOAT::WATER_TARGET_TEMPERATURE, config::ABSENCE_WATER_TEMPERATURE);
          }
        }
        if (this->mOperationType.has_value()) {
          message.setAttr(message::HMI_ATTR_U8::OPERATION_TYPE, *this->mOperationType);
        }
        if (this->mHeatingElementEnabled.has_value()) {
          message.setAttr(message::HMI_ATTR_BOOL::HEATING_ELEMENT_ALLOWED, *this->mHeatingElementEnabled);
        }
        if (this->mEmergencyModeEnabled.has_value()) {
          message.setAttr(message::HMI_ATTR_BOOL::EMERGENCY_MODE_ENABLED, *this->mEmergencyModeEnabled);
        }
        break;
      }
    }

    if (aquamitm::config::OVERRIDE_TIME_AND_DATE_IN_MITM && this->mTimeIsSet) {
      message.setAttr(message::HMI_ATTR_U8::TIME_HOURS, this->mTimeHours);
      message.setAttr(message::HMI_ATTR_U8::TIME_MINUTES, this->mTimeMinutes);
      message.setAttr(message::HMI_ATTR_U8::TIME_SECONDS, this->mTimeSeconds);
      message.setAttr(message::HMI_ATTR_U8::DATE_DAY, this->mTimeDays);
      message.setDateMonthAndYear(this->mTimeMonth, this->mTimeYear);
    }
  });

  xSemaphoreGive(mMutex);
}

size_t HMIStateProxy::copyFrame(const uint8_t frameId, uint8_t *buffer, message::ProtocolVersion &version,
                                message::ProtocolChecksum &type) {
  if (frameId != aquamitm::message::HMI_MESSAGE_IDENTIFIER) {
    return aquamitm::DHWState::getInstance().copyFrame(frameId, buffer, version, type);
  }

  size_t hmiMessageLength = aquamitm::DHWState::getInstance().copyFrame(frameId, buffer, version, type);
  if (hmiMessageLength > 0 && aquamitm::config::OPERATION_MODE == config::EOperationMode::MITM) {
    applyHMIOverrides(buffer, version);
  }
  return hmiMessageLength;
}

void HMIStateProxy::onOperationModeChanged(const message::HMIOperationMode value) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mOperationMode = value;

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::onWaterTempTargetChanged(const float value) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mTargetTemperature = value;

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::onHeatingElementEnabledChanged(const bool enabled) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mHeatingElementEnabled = enabled;

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::onEmergencyModeEnabledChanged(const bool enabled) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mEmergencyModeEnabled = enabled;

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::onFanExhaustModeChanged(const message::HMIFanExhaust mode) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mFanExhaustMode = mode;

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::onAirductConfigChanged(const message::HMIAirDuctConfig config) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mAirductConfig = config;

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::onPVModeHeatpumpEnabled(bool enabled) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mPVModeHeatPump = enabled;

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::onPVModeHeatElementEnabled(bool enabled) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mPVModeHeatElement = enabled;

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::onResetOverrides() {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mOperationMode.reset();
  mTargetTemperature.reset();
  mOperationType.reset();
  mInstallationMode.reset();
  mFanExhaustMode.reset();
  mAirductConfig.reset();
  mEmergencyModeEnabled.reset();
  mHeatingElementEnabled.reset();

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::updateTime(const uint8_t seconds, const uint8_t minutes, const uint8_t hours, const uint8_t days,
                               const uint8_t month, const uint16_t year) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mTimeSeconds = seconds;
  mTimeMinutes = minutes;
  mTimeHours = hours;
  mTimeDays = days;
  mTimeMonth = month;
  mTimeYear = year;
  mTimeIsSet = true;

  xSemaphoreGive(mMutex);
}

OverrideMode HMIStateProxy::currentOverrideMode() const {
  if (mPVModeHeatElement && mPVModeHeatPump) {
    return AM_MODE_PV_FULL;
  }
  if (!mPVModeHeatElement && mPVModeHeatPump) {
    return AM_MODE_PV_HP_ONLY;
  }
  if (mPVModeHeatElement && !mPVModeHeatPump) {
    return AM_MODE_PV_HE_ONLY;
  }
  return AM_MODE_STANDARD;
}

void HMIStateProxy::onOperationTypeChanged(const message::HMIOperationType type) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mOperationType = type;

  xSemaphoreGive(mMutex);
}

void HMIStateProxy::onInstallationModeChanged(const message::HMIInstallation mode) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mInstallationMode = mode;

  xSemaphoreGive(mMutex);
}

bool HMIStateProxy::isPVModeHeatPumpEnabled() const {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return false;
  }

  const auto retVal = mPVModeHeatPump;

  xSemaphoreGive(mMutex);

  return retVal;
}

bool HMIStateProxy::isPVModeHeatElementEnabled() const {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return false;
  }

  const auto retVal = mPVModeHeatElement;

  xSemaphoreGive(mMutex);

  return retVal;
}

}  // namespace aquamitm