#ifndef AQUAMITM_HMISTATEPROXY_H
#define AQUAMITM_HMISTATEPROXY_H

#include <optional>

#include "control/OverrideCallback.h"
#include "state/DHWState.h"

namespace aquamitm {

enum OverrideMode { AM_MODE_STANDARD = 0, AM_MODE_PV_HP_ONLY = 1, AM_MODE_PV_HE_ONLY = 2, AM_MODE_PV_FULL = 3 };

/**
 * HMIStateProxy accesses current HMI message from the DHW state
 * and applies overrides depending on the selected operation mode
 * and values received from native control entities
 */

class HMIStateProxy final : public control::OverrideCallback {
 public:
  static HMIStateProxy &getInstance();

  ~HMIStateProxy() override = default;

  HMIStateProxy(const HMIStateProxy &) = delete;

 private:
  HMIStateProxy();

 public:
  HMIStateProxy &operator=(const HMIStateProxy &) = delete;

  void applyHMIOverrides(uint8_t *buffer, const message::ProtocolVersion &version) const;

  size_t copyFrame(uint8_t frameId, uint8_t *buffer, message::ProtocolVersion &version,
                   message::ProtocolChecksum &type);

  void onOperationModeChanged(message::HMIOperationMode value) override;

  void onOperationTypeChanged(message::HMIOperationType type) override;

  void onInstallationModeChanged(message::HMIInstallation mode) override;

  void onWaterTempTargetChanged(float value) override;

  void onHeatingElementEnabledChanged(bool enabled) override;

  void onEmergencyModeEnabledChanged(bool enabled) override;

  void onFanExhaustModeChanged(message::HMIFanExhaust mode) override;

  void onAirductConfigChanged(message::HMIAirDuctConfig config) override;

  void onPVModeHeatpumpEnabled(bool enabled) override;

  bool isPVModeHeatPumpEnabled() const;

  void onPVModeHeatElementEnabled(bool enabled) override;

  bool isPVModeHeatElementEnabled() const;

  void onResetOverrides() override;

  void updateTime(uint8_t seconds, uint8_t minutes, uint8_t hours, uint8_t days, uint8_t month, uint16_t year);

 private:
  OverrideMode currentOverrideMode() const;

  SemaphoreHandle_t mMutex;
  bool mTimeIsSet;
  uint8_t mTimeSeconds;
  uint8_t mTimeMinutes;
  uint8_t mTimeHours;
  uint8_t mTimeDays;
  uint8_t mTimeMonth;
  uint16_t mTimeYear;

  // since we do not have optionals, use nullptr if override is not set
  std::optional<float> mTargetTemperature;
  std::optional<message::HMIOperationType> mOperationType;
  std::optional<message::HMIOperationMode> mOperationMode;
  std::optional<message::HMIInstallation> mInstallationMode;
  std::optional<message::HMIFanExhaust> mFanExhaustMode;
  std::optional<message::HMIAirDuctConfig> mAirductConfig;
  std::optional<bool> mEmergencyModeEnabled;
  std::optional<bool> mHeatingElementEnabled;
  bool mPVModeHeatPump;
  bool mPVModeHeatElement;
};

}  // namespace aquamitm

#endif  // AQUAMITM_HMISTATEPROXY_H
