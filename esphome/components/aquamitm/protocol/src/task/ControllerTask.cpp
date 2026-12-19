#include "task/ControllerTask.h"

#include <esp_task_wdt.h>

#include "config/Configuration.h"
#include "esphome/core/log.h"
#include "message/MessageConstants.h"
#include "state/HMIStateProxy.h"

namespace aquamitm {
static const char *const CONTROLLER_TAG = "aquamitm.controller";

ControllerTask::ControllerTask()
    : mBuffer(message::FrameBufferChannel::CH_MAIN),
      mSerial(SerialPort::Port::MAIN),
      mLastStatisticsUpdate(0),
      mTransferBuffer{},
      mMessagesSent(0) {}

bool ControllerTask::spawn() {
  // Avoid using tskIDLE_PRIORITY as that is the lowest possible priority and is generally reserved for the IDLE
  // tasks. app_main() runs in the "main" task on core 0 and has a priority of 1. In most circumstances, you should
  // create tasks of priority 1 or higher.
  TaskHandle_t handle = nullptr;
  if (xTaskCreatePinnedToCore(ControllerTask::innerTask, "controllerTaskLoop", 2000, this, 4, &handle, 1) != pdPASS ||
      handle == nullptr) {
    ESP_LOGE(CONTROLLER_TAG, "Failed to create controller task");
    return false;
  }
  if (esp_task_wdt_add(handle) != ESP_OK) {
    ESP_LOGW(CONTROLLER_TAG, "Failed to register controller task with watchdog");
  }
  return true;
}

[[noreturn]] void ControllerTask::innerTask(void *pvParameters) {
  auto *self = (ControllerTask *) pvParameters;

  self->setup();

  while (true) {
    esp_task_wdt_reset();
    self->loop();
  }
}

void ControllerTask::setup()  // NOLINT(*-convert-member-functions-to-static)
{
  if (!SerialPort::setup_output(config::GPIO_ENABLE_TX_MAIN)) {
    ESP_LOGE(CONTROLLER_TAG, "Failed to initialize main TX-enable GPIO");
    this->mStartupFailed.store(true, std::memory_order_relaxed);
    esp_task_wdt_delete(nullptr);
    vTaskDelete(nullptr);
  }
  if (!this->mSerial.begin(config::DEFAULT_SERIAL_BAUD, config::DEFAULT_SERIAL_STOP_BITS, config::GPIO_MAIN_RX,
                           config::GPIO_MAIN_TX)) {
    ESP_LOGE(CONTROLLER_TAG, "Failed to initialize main UART");
    this->mStartupFailed.store(true, std::memory_order_relaxed);
    esp_task_wdt_delete(nullptr);
    vTaskDelete(nullptr);
  }
}

void ControllerTask::loop() {
  const bool printSerialStats = (SerialPort::millis() - mLastStatisticsUpdate) >= 5000;

  vTaskDelay(pdMS_TO_TICKS(5));
  while (true) {
    const int valRead = this->mSerial.read();
    if (valRead < 0) {
      break;
    }

    if (valRead == 194) {
      // legacy/next sequence  67 -> 193 -> (74) -> 194
      // operator[] is safe to call even it is not properly filled, yet
      if ((mSequence[0] == 67 && mSequence[1] == 193) || (mSequence[0] == 193 && mSequence[1] == 74)) {
        sendMessage194();
        flushReadBuffer();
        mSequence.clear();
        continue;
      }

      // odyssee sequence 67 -> 217 -> 193 -> 194 -> 74
      if (mSequence[0] == 217 && mSequence[1] == 193) {
        sendMessage194();
        flushReadBuffer();
        mSequence.clear();
        continue;
      }
    }

    if (const int result = mBuffer.pushByte(valRead); result > 0) {
      mSequence.pushOverwrite(result);
    }
  }

  if (printSerialStats) {
    DHWState::getInstance().updateFrameBufferStatistics(
        message::FrameBufferChannel::CH_MAIN,
        BufferStatistics{mBuffer.getHandledCount(), mBuffer.getUnhandledCount(), mBuffer.getCRCFailedCount(),
                         mBuffer.getDroppedCount(), mMessagesSent});

    ESP_LOGI(CONTROLLER_TAG, "handled=%llu, unhandled=%llu, sent=%llu, crc_fails=%llu, dropped_bytes=%llu",
             static_cast<unsigned long long>(mBuffer.getHandledCount()),
             static_cast<unsigned long long>(mBuffer.getUnhandledCount()),
             static_cast<unsigned long long>(mMessagesSent),
             static_cast<unsigned long long>(mBuffer.getCRCFailedCount()),
             static_cast<unsigned long long>(mBuffer.getDroppedCount()));
    ESP_LOGD(CONTROLLER_TAG, "stack high-water mark: %u words",
             static_cast<unsigned int>(uxTaskGetStackHighWaterMark(nullptr)));

    mLastStatisticsUpdate = SerialPort::millis();
  }
}

void ControllerTask::flushReadBuffer() {
  while (this->mSerial.read() >= 0) {
  }
}

void ControllerTask::sendMessage194() {
  message::ProtocolVersion version = message::PROTOCOL_UNKNOWN;
  message::ProtocolChecksum checksumType = message::CHECKSUM_TYPE_UNKNOWN;
  size_t length =
      HMIStateProxy::getInstance().copyFrame(message::HMI_MESSAGE_IDENTIFIER, mTransferBuffer, version, checksumType);

  if (length <= 0 || version == message::PROTOCOL_UNKNOWN) {
    ESP_LOGW(CONTROLLER_TAG, "No HMI message available to forward");
    return;
  }

  SerialPort::write_output(config::GPIO_ENABLE_TX_MAIN, true);
  this->mSerial.write_array(mTransferBuffer, length);
  if (checksumType == message::CHECKSUM_TYPE_CRC16) {
    uint16_t crc = mCRC.ccitt(mTransferBuffer, length);
    this->mSerial.write_byte(static_cast<uint8_t>(crc >> 8));
    this->mSerial.write_byte(static_cast<uint8_t>(crc & 0xFF));
  } else if (checksumType == message::CHECKSUM_TYPE_XOR) {
    uint8_t checksum = message::generateXorChecksum(mTransferBuffer, length);
    this->mSerial.write_byte(checksum);
  }
  this->mSerial.flush();
  SerialPort::write_output(config::GPIO_ENABLE_TX_MAIN, false);
  mMessagesSent++;
}
}  // namespace aquamitm
