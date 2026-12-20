#ifndef AQUAMITM_CONFIGURATION_H
#define AQUAMITM_CONFIGURATION_H

#include "Modes.h"

namespace aquamitm::config {
#ifdef AQUAMITM_ESPHOME_LISTENER_MODE
constexpr EOperationMode OPERATION_MODE = EOperationMode::LISTENER;
#else
constexpr EOperationMode OPERATION_MODE = EOperationMode::MITM;
#endif

#ifdef AQUAMITM_OVERRIDE_TIME_AND_DATE
constexpr bool OVERRIDE_TIME_AND_DATE_IN_MITM =
    AQUAMITM_OVERRIDE_TIME_AND_DATE != 0;
#else
constexpr bool OVERRIDE_TIME_AND_DATE_IN_MITM = true;
#endif
#ifdef AQUAMITM_MAX_WATER_TEMPERATURE
constexpr float MAX_WATER_TEMPERATURE = AQUAMITM_MAX_WATER_TEMPERATURE;
#else
constexpr float MAX_WATER_TEMPERATURE = 62.0f;
#endif
#ifdef AQUAMITM_ABSENCE_WATER_TEMPERATURE
constexpr float ABSENCE_WATER_TEMPERATURE = AQUAMITM_ABSENCE_WATER_TEMPERATURE;
#else
constexpr float ABSENCE_WATER_TEMPERATURE = 20.0f;
#endif

#ifdef AQUAMITM_STOP_BITS_1
constexpr uint8_t DEFAULT_SERIAL_STOP_BITS = 1;
#else
constexpr uint8_t DEFAULT_SERIAL_STOP_BITS = 2;
#endif
#ifdef AQUAMITM_SERIAL_BAUD
constexpr unsigned long DEFAULT_SERIAL_BAUD = AQUAMITM_SERIAL_BAUD;
#else
constexpr unsigned long DEFAULT_SERIAL_BAUD = 9550;
#endif

#ifdef AQUAMITM_CUSTOM_PIN_MAP
constexpr int8_t GPIO_MAIN_RX = AQUAMITM_CUSTOM_GPIO_MAIN_RX;
constexpr int8_t GPIO_MAIN_TX = AQUAMITM_CUSTOM_GPIO_MAIN_TX;
constexpr int8_t GPIO_HMI_RX = AQUAMITM_CUSTOM_GPIO_HMI_RX;
constexpr int8_t GPIO_HMI_TX = AQUAMITM_CUSTOM_GPIO_HMI_TX;
constexpr int8_t GPIO_ENABLE_TX_HMI = AQUAMITM_CUSTOM_GPIO_ENABLE_TX_HMI;
constexpr int8_t GPIO_ENABLE_TX_MAIN = AQUAMITM_CUSTOM_GPIO_ENABLE_TX_MAIN;
#elif defined(ENV_DEVKIT_ESP32)
constexpr int8_t GPIO_MAIN_RX = 5;
constexpr int8_t GPIO_MAIN_TX = 6;
constexpr int8_t GPIO_HMI_RX = 7;
constexpr int8_t GPIO_HMI_TX = 8;
constexpr int8_t GPIO_ENABLE_TX_HMI = 10;
constexpr int8_t GPIO_ENABLE_TX_MAIN = 9;
#else
constexpr int8_t GPIO_MAIN_RX = 2;
constexpr int8_t GPIO_MAIN_TX = 3;
constexpr int8_t GPIO_HMI_RX = 4;
constexpr int8_t GPIO_HMI_TX = 5;
constexpr int8_t GPIO_ENABLE_TX_HMI = 7;
constexpr int8_t GPIO_ENABLE_TX_MAIN = 6;
#endif

}  // namespace aquamitm::config

#endif  // AQUAMITM_CONFIGURATION_H
