#pragma once

#include <cstdint>

#include "esphome/core/defines.h"
#include "esphome/core/hal.h"

#if defined(USE_ESP_IDF)
#include <driver/gpio.h>
#include <driver/uart.h>
#include <esp_err.h>
#include "esphome/core/log.h"
#else
#include <Arduino.h>
#endif

namespace aquamitm {

class SerialPort {
 public:
  enum class Port : uint8_t { MAIN, HMI };

  explicit SerialPort(Port port)
#if defined(USE_ESP_IDF)
      : port_(resolve_port_(port))
#else
      : serial_(resolve_serial_(port))
#endif
  {}

  static uint32_t millis() {
#if defined(USE_ESP_IDF)
    return esphome::millis();
#else
    return ::millis();
#endif
  }

  bool begin(uint32_t baud_rate, uint8_t stop_bits, int8_t rx_pin, int8_t tx_pin) {
#if defined(USE_ESP_IDF)
    uart_config_t config{};
    config.baud_rate = static_cast<int>(baud_rate);
    config.data_bits = UART_DATA_8_BITS;
    config.parity = UART_PARITY_DISABLE;
    config.stop_bits = stop_bits == 1 ? UART_STOP_BITS_1 : UART_STOP_BITS_2;
    config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    config.source_clk = UART_SCLK_DEFAULT;

    esp_err_t error = uart_driver_install(this->port_, 512, 0, 0, nullptr, 0);
    if (error != ESP_OK) {
      ESP_LOGE("aquamitm.serial", "UART driver install failed: %s", esp_err_to_name(error));
      return false;
    }
    error = uart_param_config(this->port_, &config);
    if (error != ESP_OK) {
      ESP_LOGE("aquamitm.serial", "UART config failed: %s", esp_err_to_name(error));
      uart_driver_delete(this->port_);
      return false;
    }
    error = uart_set_pin(this->port_, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (error != ESP_OK) {
      ESP_LOGE("aquamitm.serial", "UART pin setup failed: %s", esp_err_to_name(error));
      uart_driver_delete(this->port_);
      return false;
    }
    this->initialized_ = true;
    return true;
#else
    this->serial_->begin(baud_rate, stop_bits == 1 ? SERIAL_8N1 : SERIAL_8N2, rx_pin, tx_pin);
    return true;
#endif
  }

  int available() {
#if defined(USE_ESP_IDF)
    size_t length = 0;
    if (!this->initialized_ || uart_get_buffered_data_len(this->port_, &length) != ESP_OK) {
      return 0;
    }
    return static_cast<int>(length);
#else
    return this->serial_->available();
#endif
  }

  int read() {
#if defined(USE_ESP_IDF)
    uint8_t value = 0;
    if (!this->initialized_ || uart_read_bytes(this->port_, &value, 1, 0) != 1) {
      return -1;
    }
    return value;
#else
    return this->serial_->read();
#endif
  }

  void write_byte(uint8_t value) {
#if defined(USE_ESP_IDF)
    this->write_array(&value, 1);
#else
    this->serial_->write(value);
#endif
  }

  void write_array(const uint8_t *data, size_t length) {
#if defined(USE_ESP_IDF)
    if (!this->initialized_) {
      return;
    }
    const int written = uart_write_bytes(this->port_, data, length);
    if (written != static_cast<int>(length)) {
      ESP_LOGE("aquamitm.serial", "UART write failed: %d of %u bytes", written,
               static_cast<unsigned int>(length));
    }
#else
    this->serial_->write(data, length);
#endif
  }

  void flush() {
#if defined(USE_ESP_IDF)
    if (this->initialized_) {
      const esp_err_t error = uart_wait_tx_done(this->port_, portMAX_DELAY);
      if (error != ESP_OK) {
        ESP_LOGE("aquamitm.serial", "UART TX wait failed: %s", esp_err_to_name(error));
      }
    }
#else
    this->serial_->flush();
#endif
  }

  static bool setup_output(int8_t pin) {
    if (pin < 0) {
      return true;
    }
#if defined(USE_ESP_IDF)
    gpio_config_t config{};
    config.pin_bit_mask = 1ULL << pin;
    config.mode = GPIO_MODE_OUTPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;
    return gpio_config(&config) == ESP_OK;
#else
    pinMode(pin, OUTPUT);
    return true;
#endif
  }

  static void write_output(int8_t pin, bool high) {
    if (pin < 0) {
      return;
    }
#if defined(USE_ESP_IDF)
    gpio_set_level(static_cast<gpio_num_t>(pin), high ? 1 : 0);
#else
    digitalWrite(pin, high ? HIGH : LOW);
#endif
  }

 private:
#if defined(USE_ESP_IDF)
  static uart_port_t resolve_port_(Port port) {
#if defined(AQUAMITM_ESPHOME_LISTENER_MODE)
    return UART_NUM_1;
#else
    return port == Port::HMI ? UART_NUM_1 : UART_NUM_2;
#endif
  }

  uart_port_t port_;
  bool initialized_{false};
#else
  static HardwareSerial *resolve_serial_(Port port) {
#if defined(AQUAMITM_ESPHOME_LISTENER_MODE)
    return &Serial1;
#else
    return port == Port::HMI ? &Serial1 : &Serial2;
#endif
  }

  HardwareSerial *serial_;
#endif
};

}  // namespace aquamitm