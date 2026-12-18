#ifndef AQUAMITM_OVERRIDE_CALLBACK_H
#define AQUAMITM_OVERRIDE_CALLBACK_H

#include "message/MessageConstants.h"

namespace aquamitm::control {

class OverrideCallback {
 public:
  virtual ~OverrideCallback() = default;

  virtual void onOperationModeChanged(message::HMIOperationMode value) = 0;
  virtual void onWaterTempTargetChanged(float value) = 0;
  virtual void onHeatingElementEnabledChanged(bool enabled) = 0;
  virtual void onEmergencyModeEnabledChanged(bool enabled) = 0;
  virtual void onOperationTypeChanged(message::HMIOperationType type) = 0;
  virtual void onInstallationModeChanged(message::HMIInstallation mode) = 0;
  virtual void onFanExhaustModeChanged(message::HMIFanExhaust mode) = 0;
  virtual void onAirductConfigChanged(message::HMIAirDuctConfig config) = 0;
  virtual void onPVModeHeatpumpEnabled(bool enabled) = 0;
  virtual void onPVModeHeatElementEnabled(bool enabled) = 0;
  virtual void onResetOverrides() = 0;
};

}  // namespace aquamitm::control

#endif  // AQUAMITM_OVERRIDE_CALLBACK_H