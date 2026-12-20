#include "aquamitm.h"

#include <cstdio>
#include <cstring>
#include <memory>

#include "config/Configuration.h"
#include "esphome/core/log.h"
#include "message/Factory.h"
#include "state/DHWState.h"
#include "state/HMIStateProxy.h"
#include "state/MainStateProxy.h"

namespace esphome::aqua_mitm {

static const char *const TAG = "aquamitm";

void AquaMITMComponent::setup() {
  if (protocol_lib::config::OPERATION_MODE == protocol_lib::config::EOperationMode::LISTENER) {
    ESP_LOGI(TAG, "Starting listener mode");
    if (!this->listener_task_.spawn()) {
      this->worker_failure_reported_ = true;
      this->mark_failed();
    }
  } else {
    ESP_LOGI(TAG, "Starting man-in-the-middle mode");
    const bool hmi_started = this->hmi_task_.spawn();
    const bool controller_started = this->controller_task_.spawn();
    if (!hmi_started || !controller_started) {
      this->worker_failure_reported_ = true;
      this->mark_failed();
    }
  }
}

void AquaMITMComponent::loop() {
  if (this->worker_failure_reported_) {
    return;
  }
  const bool listener_mode =
      protocol_lib::config::OPERATION_MODE == protocol_lib::config::EOperationMode::LISTENER;
  const bool worker_failed = listener_mode
                                 ? this->listener_task_.startupFailed()
                                 : this->hmi_task_.startupFailed() || this->controller_task_.startupFailed();
  if (worker_failed) {
    ESP_LOGE(TAG, "AquaMITM worker failed during startup");
    this->worker_failure_reported_ = true;
    this->mark_failed();
    return;
  }

  const uint32_t now = millis();
  if (this->time_source_ != nullptr && now - this->last_time_update_ >= 1000) {
    this->last_time_update_ = now;
    const auto local_time = this->time_source_->now();
    if (local_time.is_valid()) {
      protocol_lib::HMIStateProxy::getInstance().updateTime(local_time.second, local_time.minute,
                                                                       local_time.hour, local_time.day_of_month,
                                                                       local_time.month, local_time.year);
    }
  }

  if (now - this->last_poll_ < 10) {
    return;
  }
  this->last_poll_ = now;

#if defined(AQUAMITM_DEBUG_FRAME_TIMING) || defined(AQUAMITM_DEBUG_DROPPED_MESSAGES)
  if (now - this->last_debug_update_ >= 5000) {
    this->last_debug_update_ = now;

#if defined(AQUAMITM_DEBUG_FRAME_TIMING)
    const auto timings = protocol_lib::DHWState::getInstance().debugGetFrameTiming();
    for (const auto &entry : timings) {
      for (const auto &inner_entry : entry.second) {
        ESP_LOGI(TAG, "Frame timing %u -> %u: %lu ms", static_cast<unsigned int>(entry.first),
                 static_cast<unsigned int>(inner_entry.first),
                 static_cast<unsigned long>(inner_entry.second));
      }
    }
#endif

#if defined(AQUAMITM_DEBUG_DROPPED_MESSAGES)
    uint8_t dropped[protocol_lib::message::HEATPUMP_MAX_FRAME_LENGTH];
    char hex[protocol_lib::message::HEATPUMP_MAX_FRAME_LENGTH * 3];
    const auto log_dropped = [&dropped, &hex](protocol_lib::message::FrameBufferChannel channel,
                                              const char *name) {
      const size_t length =
          protocol_lib::DHWState::getInstance().debugTakeDropBuffer(channel, dropped);
      if (length == 0) {
        return;
      }
      size_t cursor = 0;
      for (size_t i = 0; i < length && cursor < sizeof(hex) - 2; i++) {
        cursor += snprintf(&hex[cursor], sizeof(hex) - cursor, "%02X ",
                           static_cast<unsigned int>(dropped[i]));
      }
      if (cursor > 0) {
        hex[cursor - 1] = '\0';
      }
      ESP_LOGI(TAG, "Dropped %s bytes: %s", name, hex);
    };
    log_dropped(protocol_lib::message::FrameBufferChannel::CH_LISTENER, "listener");
    log_dropped(protocol_lib::message::FrameBufferChannel::CH_HMI, "HMI");
    log_dropped(protocol_lib::message::FrameBufferChannel::CH_MAIN, "main");
#endif
  }
#endif

  uint8_t buffer[protocol_lib::message::HEATPUMP_MAX_FRAME_LENGTH];
  auto &state = protocol_lib::DHWState::getInstance();
  protocol_lib::message::ProtocolVersion protocol = protocol_lib::message::PROTOCOL_UNKNOWN;
  uint8_t updates = state.takePendingFrameUpdates(protocol);
  if ((updates & protocol_lib::FRAME_UPDATE_PROTOCOL) != 0) {
    updates |= protocol_lib::FRAME_UPDATE_HMI | protocol_lib::FRAME_UPDATE_MAIN |
               protocol_lib::FRAME_UPDATE_ENERGY;
  }

  protocol_lib::message::ProtocolChecksum checksum = protocol_lib::message::CHECKSUM_TYPE_UNKNOWN;
  size_t length = 0;
  if ((updates & protocol_lib::FRAME_UPDATE_HMI) != 0) {
    auto frame_version = protocol_lib::message::PROTOCOL_UNKNOWN;
    length = protocol_lib::HMIStateProxy::getInstance().copyFrame(
        protocol_lib::message::HMI_MESSAGE_IDENTIFIER, buffer, frame_version, checksum);
    if (length > 0 &&
        this->update_cache(buffer, length, this->hmi_cache_.data(), &this->hmi_cache_length_, &this->has_hmi_cache_)) {
      this->process_hmi(buffer, frame_version);
    }
  }

  if ((updates & protocol_lib::FRAME_UPDATE_MAIN) != 0) {
    auto frame_version = protocol_lib::message::PROTOCOL_UNKNOWN;
    length = protocol_lib::MainStateProxy::getInstance().copyFrame(
        protocol_lib::message::MAIN_MESSAGE_IDENTIFIER, buffer, frame_version, checksum);
    if (length > 0 && this->update_cache(buffer, length, this->main_cache_.data(), &this->main_cache_length_,
                                         &this->has_main_cache_)) {
      this->process_main(buffer, frame_version);
    }
  }

  if ((updates & protocol_lib::FRAME_UPDATE_ENERGY) != 0) {
    auto frame_version = protocol_lib::message::PROTOCOL_UNKNOWN;
    length = protocol_lib::MainStateProxy::getInstance().copyFrame(
        protocol_lib::message::ENERGY_MESSAGE_IDENTIFIER, buffer, frame_version, checksum);
    if (length > 0 && this->update_cache(buffer, length, this->energy_cache_.data(), &this->energy_cache_length_,
                                         &this->has_energy_cache_)) {
      this->process_energy(buffer, frame_version);
    }
  }

  const char *protocol_name = "Unknown";
  switch (protocol) {
    case protocol_lib::message::PROTOCOL_LEGACY:
      protocol_name = "Legacy";
      break;
    case protocol_lib::message::PROTOCOL_NEXT:
      protocol_name = "Next";
      break;
    case protocol_lib::message::PROTOCOL_ODYSSEE:
      protocol_name = "Odyssee";
      break;
    default:
      break;
  }
  if (protocol != this->published_protocol_) {
    this->publish_text_value(TEXT_PROTOCOL_VERSION, protocol_name);
    this->published_protocol_ = protocol;
  }

  if (this->pv_heatpump_switch_ != nullptr) {
    const bool enabled = protocol_lib::HMIStateProxy::getInstance().isPVModeHeatPumpEnabled();
    if (!this->pv_switches_initialized_ || enabled != this->last_pv_heatpump_state_) {
      this->pv_heatpump_switch_->publish_state(enabled);
    }
    this->last_pv_heatpump_state_ = enabled;
  }
  if (this->pv_heating_element_switch_ != nullptr) {
    const bool enabled = protocol_lib::HMIStateProxy::getInstance().isPVModeHeatElementEnabled();
    if (!this->pv_switches_initialized_ || enabled != this->last_pv_heating_element_state_) {
      this->pv_heating_element_switch_->publish_state(enabled);
    }
    this->last_pv_heating_element_state_ = enabled;
  }
  this->pv_switches_initialized_ = true;
}

void AquaMITMComponent::set_sensor(uint8_t id, esphome::sensor::Sensor *entity) {
  if (id < this->sensors_.size()) {
    this->sensors_[id] = entity;
  }
}

void AquaMITMComponent::set_binary_sensor(uint8_t id, esphome::binary_sensor::BinarySensor *entity) {
  if (id < this->binary_sensors_.size()) {
    this->binary_sensors_[id] = entity;
  }
}

void AquaMITMComponent::set_text_sensor(uint8_t id, esphome::text_sensor::TextSensor *entity) {
  if (id < this->text_sensors_.size()) {
    this->text_sensors_[id] = entity;
  }
}

bool AquaMITMComponent::update_cache(const uint8_t *data, size_t length, uint8_t *cache, size_t *cached_length,
                                     bool *has_cache) {
  if (*has_cache && *cached_length == length && std::memcmp(cache, data, length) == 0) {
    return false;
  }
  std::memcpy(cache, data, length);
  *cached_length = length;
  *has_cache = true;
  return true;
}

void AquaMITMComponent::process_hmi(const uint8_t *data, protocol_lib::message::ProtocolVersion version) {
  protocol_lib::message::visitHmiMessage(version, const_cast<uint8_t *>(data), [this](auto &message) {
    if (message.hasAttr(protocol_lib::message::HMI_ATTR_FLOAT::WATER_TARGET_TEMPERATURE)) {
      const float target = message.getAttr(protocol_lib::message::HMI_ATTR_FLOAT::WATER_TARGET_TEMPERATURE);
      this->publish_sensor_value(SENSOR_TARGET_TEMPERATURE, target);
      if (this->target_temperature_number_ != nullptr) {
        this->target_temperature_number_->publish_state(target);
      }
    }

    if (message.hasAttr(protocol_lib::message::HMI_ATTR_U8::OPERATION_MODE)) {
      const auto mode = static_cast<protocol_lib::message::HMIOperationMode>(
          message.getAttr(protocol_lib::message::HMI_ATTR_U8::OPERATION_MODE));
      const char *name = "Unknown";
      size_t index = 0;
      switch (mode) {
        case protocol_lib::message::OM_AUTO:
          name = "Auto";
          index = 0;
          break;
        case protocol_lib::message::OM_BOOST:
          name = "Boost";
          index = 1;
          break;
        case protocol_lib::message::OM_ECO_ACTIVE:
          name = "Eco active";
          index = 2;
          break;
        case protocol_lib::message::OM_ECO_INACTIVE:
          name = "Eco inactive";
          index = 3;
          break;
        case protocol_lib::message::OM_ABSENCE:
          name = "Absence";
          index = 4;
          break;
        default:
          break;
      }
      this->publish_text_value(TEXT_OPERATION_MODE, name);
      if (this->operation_mode_select_ != nullptr && mode != protocol_lib::message::OM_UNKNOWN) {
        this->operation_mode_select_->publish_state(index);
      }
    }

    if (message.hasAttr(protocol_lib::message::HMI_ATTR_U8::OPERATION_TYPE)) {
      const auto type = static_cast<protocol_lib::message::HMIOperationType>(
          message.getAttr(protocol_lib::message::HMI_ATTR_U8::OPERATION_TYPE));
      const char *name = "Unknown";
      size_t index = 0;
      switch (type) {
        case protocol_lib::message::OT_ALWAYS_ON:
          name = "Always on";
          index = 0;
          break;
        case protocol_lib::message::OT_TIMER:
          name = "Time window";
          index = 1;
          break;
        case protocol_lib::message::OT_OFF_PEAK_HOURS:
          name = "Off-peak hours";
          index = 2;
          break;
        default:
          break;
      }
      this->publish_text_value(TEXT_OPERATION_TYPE, name);
      if (this->operation_type_select_ != nullptr && type != protocol_lib::message::OT_UNKNOWN &&
          index < this->operation_type_select_->size()) {
        this->operation_type_select_->publish_state(index);
      }
    }

    if (message.hasAttr(protocol_lib::message::HMI_ATTR_BOOL::EMERGENCY_MODE_ENABLED)) {
      this->publish_binary_value(BINARY_EMERGENCY_MODE,
                                 message.getAttr(protocol_lib::message::HMI_ATTR_BOOL::EMERGENCY_MODE_ENABLED));
    }
    if (message.hasAttr(protocol_lib::message::HMI_ATTR_BOOL::HEATING_ELEMENT_ALLOWED)) {
      this->publish_binary_value(BINARY_HEATING_ELEMENT_ALLOWED,
                                 message.getAttr(protocol_lib::message::HMI_ATTR_BOOL::HEATING_ELEMENT_ALLOWED));
    }
  });
}

void AquaMITMComponent::process_main(const uint8_t *data, protocol_lib::message::ProtocolVersion version) {
  protocol_lib::message::visitMainMessage(version, const_cast<uint8_t *>(data), [this](auto &message) {
    const auto publish_float = [this, &message](protocol_lib::message::MAIN_ATTR_FLOAT attr, SensorId id) {
      if (message.hasAttr(attr)) {
        this->publish_sensor_value(id, message.getAttr(attr));
      }
    };
    const auto publish_bool = [this, &message](protocol_lib::message::MAIN_ATTR_BOOL attr, BinarySensorId id) {
      if (message.hasAttr(attr)) {
        this->publish_binary_value(id, message.getAttr(attr));
      }
    };
    publish_float(protocol_lib::message::MAIN_ATTR_FLOAT::WATER_TEMPERATURE, SENSOR_WATER_TEMPERATURE);
    publish_float(protocol_lib::message::MAIN_ATTR_FLOAT::AIR_TEMPERATURE, SENSOR_SUPPLY_AIR_TEMPERATURE);
    publish_float(protocol_lib::message::MAIN_ATTR_FLOAT::EVAPORATOR_UPPER_TEMPERATURE,
                  SENSOR_EVAPORATOR_UPPER_TEMPERATURE);
    publish_float(protocol_lib::message::MAIN_ATTR_FLOAT::EVAPORATOR_LOWER_TEMPERATURE,
                  SENSOR_EVAPORATOR_LOWER_TEMPERATURE);
    publish_float(protocol_lib::message::MAIN_ATTR_FLOAT::COMPRESSOR_OUTLET_TEMPERATURE,
                  SENSOR_COMPRESSOR_OUTLET_TEMPERATURE);
    publish_float(protocol_lib::message::MAIN_ATTR_FLOAT::WATER_UPPER_TEMPERATURE, SENSOR_WATER_UPPER_TEMPERATURE);
    publish_float(protocol_lib::message::MAIN_ATTR_FLOAT::WATER_LOWER_TEMPERATURE, SENSOR_WATER_LOWER_TEMPERATURE);
    publish_bool(protocol_lib::message::MAIN_ATTR_BOOL::STATE_HEATING_ELEMENT, BINARY_HEATING_ELEMENT_ACTIVE);
    publish_bool(protocol_lib::message::MAIN_ATTR_BOOL::STATE_HEATPUMP, BINARY_HEATPUMP_ACTIVE);
    publish_bool(protocol_lib::message::MAIN_ATTR_BOOL::STATE_BOILER_BACKUP, BINARY_EXTERNAL_BOILER_ACTIVE);
    publish_bool(protocol_lib::message::MAIN_ATTR_BOOL::STATE_FAN, BINARY_FAN_ACTIVE);
    publish_bool(protocol_lib::message::MAIN_ATTR_BOOL::STATE_DEFROST, BINARY_DEFROST_ACTIVE);
  });
}

void AquaMITMComponent::process_energy(const uint8_t *data, protocol_lib::message::ProtocolVersion version) {
  protocol_lib::message::visitEnergyMessage(version, const_cast<uint8_t *>(data), [this](auto &message) {
    if (message.hasAttr(protocol_lib::message::ENERGY_ATTR_U32::TOTAL_HEATPUMP_HOURS)) {
      this->publish_sensor_value(SENSOR_TOTAL_HEATPUMP_HOURS,
                                 message.getAttr(protocol_lib::message::ENERGY_ATTR_U32::TOTAL_HEATPUMP_HOURS));
    }
    if (message.hasAttr(protocol_lib::message::ENERGY_ATTR_U32::TOTAL_HEATING_ELEMENT_HOURS)) {
      this->publish_sensor_value(
          SENSOR_TOTAL_HEATING_ELEMENT_HOURS,
          message.getAttr(protocol_lib::message::ENERGY_ATTR_U32::TOTAL_HEATING_ELEMENT_HOURS));
    }
    if (message.hasAttr(protocol_lib::message::ENERGY_ATTR_U32::TOTAL_HOURS)) {
      this->publish_sensor_value(SENSOR_TOTAL_HOURS,
                                 message.getAttr(protocol_lib::message::ENERGY_ATTR_U32::TOTAL_HOURS));
    }
    if (message.hasAttr(protocol_lib::message::ENERGY_ATTR_U64::TOTAL_ENERGY)) {
      this->publish_sensor_value(SENSOR_TOTAL_ENERGY,
                                 message.getAttr(protocol_lib::message::ENERGY_ATTR_U64::TOTAL_ENERGY));
    }
    if (message.hasAttr(protocol_lib::message::ENERGY_ATTR_U16::POWER_HEATPUMP)) {
      this->publish_sensor_value(SENSOR_POWER_HEATPUMP,
                                 message.getAttr(protocol_lib::message::ENERGY_ATTR_U16::POWER_HEATPUMP));
    }
    if (message.hasAttr(protocol_lib::message::ENERGY_ATTR_U16::POWER_HEATELEMENT)) {
      this->publish_sensor_value(SENSOR_POWER_HEATING_ELEMENT,
                                 message.getAttr(protocol_lib::message::ENERGY_ATTR_U16::POWER_HEATELEMENT));
    }
    if (message.hasAttr(protocol_lib::message::ENERGY_ATTR_U16::POWER_TOTAL)) {
      this->publish_sensor_value(SENSOR_POWER_TOTAL,
                                 message.getAttr(protocol_lib::message::ENERGY_ATTR_U16::POWER_TOTAL));
    }
    if (message.hasAttr(protocol_lib::message::ENERGY_ATTR_U16::WATER_TOTAL)) {
      this->publish_sensor_value(SENSOR_TOTAL_WATER_PRODUCTION,
                                 message.getAttr(protocol_lib::message::ENERGY_ATTR_U16::WATER_TOTAL));
    }
  });
}

void AquaMITMComponent::publish_sensor_value(SensorId id, float value) {
  auto *entity = this->sensors_[id];
  if (entity != nullptr) {
    entity->publish_state(value);
  }
}

void AquaMITMComponent::publish_binary_value(BinarySensorId id, bool value) {
  auto *entity = this->binary_sensors_[id];
  if (entity != nullptr) {
    entity->publish_state(value);
  }
}

void AquaMITMComponent::publish_text_value(TextSensorId id, const char *value) {
  auto *entity = this->text_sensors_[id];
  if (entity != nullptr) {
    entity->publish_state(value);
  }
}

void AquaMITMComponent::control_select(uint8_t control, size_t index) {
  if (control == 0) {
    static constexpr protocol_lib::message::HMIOperationMode modes[] = {
        protocol_lib::message::OM_AUTO, protocol_lib::message::OM_BOOST,
        protocol_lib::message::OM_ECO_ACTIVE, protocol_lib::message::OM_ECO_INACTIVE,
        protocol_lib::message::OM_ABSENCE};
    if (index < sizeof(modes) / sizeof(modes[0])) {
      protocol_lib::HMIStateProxy::getInstance().onOperationModeChanged(modes[index]);
    }
  } else if (control == 1) {
    static constexpr protocol_lib::message::HMIOperationType types[] = {
        protocol_lib::message::OT_ALWAYS_ON, protocol_lib::message::OT_TIMER,
        protocol_lib::message::OT_OFF_PEAK_HOURS};
    const auto protocol = protocol_lib::DHWState::getInstance().getVersion();
    if (index < 2 || (index == 2 && protocol == protocol_lib::message::PROTOCOL_ODYSSEE)) {
      protocol_lib::HMIStateProxy::getInstance().onOperationTypeChanged(types[index]);
    } else if (index == 2) {
      ESP_LOGW(TAG, "Off-peak hours is only supported by the Odyssee protocol");
    }
  }
}

void AquaMITMComponent::set_control_switch(uint8_t control, bool enabled) {
  if (control == 0) {
    protocol_lib::HMIStateProxy::getInstance().onPVModeHeatpumpEnabled(enabled);
    protocol_lib::MainStateProxy::getInstance().onPVModeHeatpumpEnabled(enabled);
  } else if (control == 1) {
    protocol_lib::HMIStateProxy::getInstance().onPVModeHeatElementEnabled(enabled);
    protocol_lib::MainStateProxy::getInstance().onPVModeHeatElementEnabled(enabled);
  } else if (control == 2) {
    protocol_lib::HMIStateProxy::getInstance().onHeatingElementEnabledChanged(enabled);
  } else if (control == 3) {
    protocol_lib::HMIStateProxy::getInstance().onEmergencyModeEnabledChanged(enabled);
  }
}

void AquaMITMComponent::set_target_temperature(float value) {
  protocol_lib::HMIStateProxy::getInstance().onWaterTempTargetChanged(value);
}

void AquaMITMComponent::reset_overrides() {
  auto &hmi_state = protocol_lib::HMIStateProxy::getInstance();
  hmi_state.onResetOverrides();
  hmi_state.onPVModeHeatpumpEnabled(false);
  hmi_state.onPVModeHeatElementEnabled(false);
  protocol_lib::MainStateProxy::getInstance().onPVModeHeatpumpEnabled(false);
  protocol_lib::MainStateProxy::getInstance().onPVModeHeatElementEnabled(false);
  if (this->pv_heatpump_switch_ != nullptr) {
    this->pv_heatpump_switch_->publish_state(false);
  }
  if (this->pv_heating_element_switch_ != nullptr) {
    this->pv_heating_element_switch_->publish_state(false);
  }
  if (this->heating_element_control_switch_ != nullptr) {
    this->heating_element_control_switch_->publish_state(false);
  }
  if (this->emergency_mode_control_switch_ != nullptr) {
    this->emergency_mode_control_switch_->publish_state(false);
  }
}

}  // namespace esphome::aqua_mitm
