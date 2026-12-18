#ifndef AQUAMITM_MAINSTATEPROXY_H
#define AQUAMITM_MAINSTATEPROXY_H

#include "control/OverrideCallback.h"
#include "state/DHWState.h"

namespace aquamitm {

/**
 * MainStateProxy accesses messages emitted by the main controller through DHW
 * state and applies overrides for customizing the HMI
 */

class MainStateProxy final : public control::OverrideCallback {
 public:
  static MainStateProxy &getInstance();

  ~MainStateProxy() override = default;

  MainStateProxy(const MainStateProxy &) = delete;

 private:
  MainStateProxy();

 public:
  MainStateProxy &operator=(const MainStateProxy &) = delete;

  void applyMainOverrides(uint8_t *buffer, const message::ProtocolVersion &version) const;

  size_t copyFrame(uint8_t frameId, uint8_t *buffer, message::ProtocolVersion &version,
                   message::ProtocolChecksum &type);

  void onOperationModeChanged(message::HMIOperationMode value) override;

  void onOperationTypeChanged(message::HMIOperationType type) override;

  void onInstallationModeChanged(message::HMIInstallation mode) override;

  void onWaterTempTargetChanged(float value) override;

  void onHeatingElementEnabledChanged(bool enabled) override;

  void onEmergencyModeEnabledChanged(bool enabled) override;

  void onPVModeHeatpumpEnabled(bool enabled) override;

  void onPVModeHeatElementEnabled(bool enabled) override;

  void onFanExhaustModeChanged(message::HMIFanExhaust mode) override;

  void onAirductConfigChanged(message::HMIAirDuctConfig config) override;

  void onResetOverrides() override;

 private:
  SemaphoreHandle_t mMutex;

  bool mPVModeHeatPump;
  bool mPVModeHeatElement;
};

}  // namespace aquamitm

#endif  // AQUAMITM_MAINSTATEPROXY_H
