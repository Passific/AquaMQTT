#pragma once

#include <array>
#include <cstdint>

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/button/button.h"
#include "esphome/components/number/number.h"
#include "esphome/components/select/select.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/time/real_time_clock.h"
#include "esphome/core/component.h"
#include "message/MessageConstants.h"
#include "task/ControllerTask.h"
#include "task/HMITask.h"
#include "task/ListenerTask.h"

namespace protocol_lib = ::aquamitm;

namespace esphome::aqua_mitm {

class AquaMITMComponent : public Component {
 public:
  enum SensorId : uint8_t {
    SENSOR_WATER_TEMPERATURE,
    SENSOR_SUPPLY_AIR_TEMPERATURE,
    SENSOR_EVAPORATOR_UPPER_TEMPERATURE,
    SENSOR_EVAPORATOR_LOWER_TEMPERATURE,
    SENSOR_COMPRESSOR_OUTLET_TEMPERATURE,
    SENSOR_WATER_UPPER_TEMPERATURE,
    SENSOR_WATER_LOWER_TEMPERATURE,
    SENSOR_TARGET_TEMPERATURE,
    SENSOR_TOTAL_HEATPUMP_HOURS,
    SENSOR_TOTAL_HEATING_ELEMENT_HOURS,
    SENSOR_TOTAL_HOURS,
    SENSOR_TOTAL_ENERGY,
    SENSOR_POWER_HEATPUMP,
    SENSOR_POWER_HEATING_ELEMENT,
    SENSOR_POWER_TOTAL,
    SENSOR_TOTAL_WATER_PRODUCTION,
    SENSOR_COUNT,
  };

  enum BinarySensorId : uint8_t {
    BINARY_HEATING_ELEMENT_ACTIVE,
    BINARY_HEATPUMP_ACTIVE,
    BINARY_EXTERNAL_BOILER_ACTIVE,
    BINARY_FAN_ACTIVE,
    BINARY_DEFROST_ACTIVE,
    BINARY_EMERGENCY_MODE,
    BINARY_HEATING_ELEMENT_ALLOWED,
    BINARY_SENSOR_COUNT,
  };

  enum TextSensorId : uint8_t { TEXT_OPERATION_MODE, TEXT_OPERATION_TYPE, TEXT_PROTOCOL_VERSION, TEXT_SENSOR_COUNT };

  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::LATE; }

  void set_time_source(esphome::time::RealTimeClock *source) { this->time_source_ = source; }
  void set_sensor(uint8_t id, esphome::sensor::Sensor *entity);
  void set_binary_sensor(uint8_t id, esphome::binary_sensor::BinarySensor *entity);
  void set_text_sensor(uint8_t id, esphome::text_sensor::TextSensor *entity);
  void set_operation_mode_select(esphome::select::Select *entity) { this->operation_mode_select_ = entity; }
  void set_operation_type_select(esphome::select::Select *entity) { this->operation_type_select_ = entity; }
  void set_target_temperature_number(esphome::number::Number *entity) { this->target_temperature_number_ = entity; }
  void set_reset_overrides_button(esphome::button::Button *entity) { this->reset_overrides_button_ = entity; }
  void set_pv_heatpump_switch(esphome::switch_::Switch *entity) { this->pv_heatpump_switch_ = entity; }
  void set_pv_heating_element_switch(esphome::switch_::Switch *entity) { this->pv_heating_element_switch_ = entity; }
  void set_heating_element_control_switch(esphome::switch_::Switch *entity) {
    this->heating_element_control_switch_ = entity;
  }
  void set_emergency_mode_control_switch(esphome::switch_::Switch *entity) {
    this->emergency_mode_control_switch_ = entity;
  }

  void control_select(uint8_t control, size_t index);
  void set_control_switch(uint8_t control, bool enabled);
  void set_target_temperature(float value);
  void reset_overrides();

 protected:
  bool update_cache(const uint8_t *data, size_t length, uint8_t *cache, size_t *cached_length, bool *has_cache);
  void process_hmi(const uint8_t *data, protocol_lib::message::ProtocolVersion version);
  void process_main(const uint8_t *data, protocol_lib::message::ProtocolVersion version);
  void process_energy(const uint8_t *data, protocol_lib::message::ProtocolVersion version);
  void publish_sensor_value(SensorId id, float value);
  void publish_binary_value(BinarySensorId id, bool value);
  void publish_text_value(TextSensorId id, const char *value);

  protocol_lib::HMITask hmi_task_;
  protocol_lib::ControllerTask controller_task_;
  protocol_lib::ListenerTask listener_task_;

  std::array<esphome::sensor::Sensor *, SENSOR_COUNT> sensors_{};
  std::array<esphome::binary_sensor::BinarySensor *, BINARY_SENSOR_COUNT> binary_sensors_{};
  std::array<esphome::text_sensor::TextSensor *, TEXT_SENSOR_COUNT> text_sensors_{};
  esphome::select::Select *operation_mode_select_{nullptr};
  esphome::select::Select *operation_type_select_{nullptr};
  esphome::number::Number *target_temperature_number_{nullptr};
  esphome::button::Button *reset_overrides_button_{nullptr};
  esphome::switch_::Switch *pv_heatpump_switch_{nullptr};
  esphome::switch_::Switch *pv_heating_element_switch_{nullptr};
  esphome::switch_::Switch *heating_element_control_switch_{nullptr};
  esphome::switch_::Switch *emergency_mode_control_switch_{nullptr};
  esphome::time::RealTimeClock *time_source_{nullptr};

  std::array<uint8_t, protocol_lib::message::HEATPUMP_MAX_FRAME_LENGTH> hmi_cache_{};
  std::array<uint8_t, protocol_lib::message::HEATPUMP_MAX_FRAME_LENGTH> main_cache_{};
  std::array<uint8_t, protocol_lib::message::HEATPUMP_MAX_FRAME_LENGTH> energy_cache_{};
  size_t hmi_cache_length_{0};
  size_t main_cache_length_{0};
  size_t energy_cache_length_{0};
  bool has_hmi_cache_{false};
  bool has_main_cache_{false};
  bool has_energy_cache_{false};
  bool pv_switches_initialized_{false};
  bool last_pv_heatpump_state_{false};
  bool last_pv_heating_element_state_{false};
  bool worker_failure_reported_{false};
  protocol_lib::message::ProtocolVersion published_protocol_{protocol_lib::message::PROTOCOL_UNKNOWN};
  uint32_t last_poll_{0};
  uint32_t last_time_update_{0};
  uint32_t last_debug_update_{0};
};

class AquaMITMSelect : public esphome::select::Select {
 public:
  AquaMITMSelect(AquaMITMComponent *parent, uint8_t control) : parent_(parent), control_(control) {}

 protected:
  void control(size_t index) override { this->parent_->control_select(this->control_, index); }

 private:
  AquaMITMComponent *parent_;
  uint8_t control_;
};

class AquaMITMTargetNumber : public esphome::number::Number {
 public:
  explicit AquaMITMTargetNumber(AquaMITMComponent *parent) : parent_(parent) {}

 protected:
  void control(float value) override { this->parent_->set_target_temperature(value); }

 private:
  AquaMITMComponent *parent_;
};

class AquaMITMResetButton : public esphome::button::Button {
 public:
  explicit AquaMITMResetButton(AquaMITMComponent *parent) : parent_(parent) {}

 protected:
  void press_action() override { this->parent_->reset_overrides(); }

 private:
  AquaMITMComponent *parent_;
};

class AquaMITMControlSwitch : public esphome::switch_::Switch {
 public:
  AquaMITMControlSwitch(AquaMITMComponent *parent, uint8_t control) : parent_(parent), control_(control) {}

 protected:
  void write_state(bool state) override {
    this->parent_->set_control_switch(this->control_, state);
    this->publish_state(state);
  }

 private:
  AquaMITMComponent *parent_;
  uint8_t control_;
};

}  // namespace esphome::aqua_mitm
