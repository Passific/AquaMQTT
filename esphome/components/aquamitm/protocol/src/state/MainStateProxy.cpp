#include "state/MainStateProxy.h"

#include <message/Factory.h>

#include "config/Configuration.h"
#include "message/IMainMessage.h"
#include "message/legacy/MainStatusMessage.h"
#include "message/next/MainStatusMessage.h"

namespace aquamitm {

MainStateProxy &MainStateProxy::getInstance() {
  static MainStateProxy instance;
  return instance;
}

MainStateProxy::MainStateProxy()
    : control::OverrideCallback(),
      mMutex(xSemaphoreCreateMutex()),
      mPVModeHeatPump(false),
      mPVModeHeatElement(false) {}

void MainStateProxy::applyMainOverrides(uint8_t *buffer, const message::ProtocolVersion &version) const {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  message::visitMainMessage(version, buffer, [this](auto &message) {
    if (this->mPVModeHeatElement) {
      message.setAttr(message::MAIN_ATTR_BOOL::STATE_PV, true);
    }
    if (this->mPVModeHeatPump) {
      message.setAttr(message::MAIN_ATTR_BOOL::STATE_SOLAR, true);
    }
  });

  xSemaphoreGive(mMutex);
}

size_t MainStateProxy::copyFrame(uint8_t frameId, uint8_t *buffer, message::ProtocolVersion &version,
                                 message::ProtocolChecksum &type) {
  if (frameId != aquamitm::message::MAIN_MESSAGE_IDENTIFIER) {
    return aquamitm::DHWState::getInstance().copyFrame(frameId, buffer, version, type);
  }

  size_t mainMessageLength = aquamitm::DHWState::getInstance().copyFrame(frameId, buffer, version, type);
  if (mainMessageLength > 0 && aquamitm::config::OPERATION_MODE == config::EOperationMode::MITM) {
    applyMainOverrides(buffer, version);
  }
  return mainMessageLength;
}

void MainStateProxy::onOperationModeChanged(message::HMIOperationMode value) {
  // noop
}

void MainStateProxy::onWaterTempTargetChanged(float value) {
  // noop
}

void MainStateProxy::onHeatingElementEnabledChanged(bool enabled) {
  // noop
}

void MainStateProxy::onEmergencyModeEnabledChanged(bool enabled) {
  // noop
}

void MainStateProxy::onPVModeHeatpumpEnabled(const bool enabled) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mPVModeHeatPump = enabled;

  xSemaphoreGive(mMutex);
}

void MainStateProxy::onPVModeHeatElementEnabled(const bool enabled) {
  if (!xSemaphoreTake(mMutex, portMAX_DELAY)) {
    return;
  }

  mPVModeHeatElement = enabled;

  xSemaphoreGive(mMutex);
}

void MainStateProxy::onFanExhaustModeChanged(message::HMIFanExhaust mode) {
  // noop
}

void MainStateProxy::onAirductConfigChanged(message::HMIAirDuctConfig config) {
  // noop
}

void MainStateProxy::onOperationTypeChanged(message::HMIOperationType type) {
  // noop
}

void MainStateProxy::onInstallationModeChanged(message::HMIInstallation mode) {
  // noop
}

void MainStateProxy::onResetOverrides() {
  // noop
}

}  // namespace aquamitm