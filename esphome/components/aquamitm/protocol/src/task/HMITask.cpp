#include "task/HMITask.h"

#include <esp_task_wdt.h>
#include <message/Factory.h>

#include "config/Configuration.h"
#include "esphome/core/log.h"
#include "message/MessageConstants.h"
#include "state/MainStateProxy.h"

namespace aquamitm {
static const char *const HMI_TAG = "aquamitm.hmi";

HMITask::HMITask()
    : mBuffer(message::FrameBufferChannel::CH_HMI),
  mSerial(SerialPort::Port::HMI),
      mLastStatisticsUpdate(0),
      mLastMessageSent(0),
      mLastEmittedRequestId(UINT8_MAX),
      mTransferBuffer{},
      mMessagesSent(0),
      mState(HMITaskState::REQUEST_194),
      mVersion(message::PROTOCOL_UNKNOWN) {}

bool HMITask::spawn() {
  // Avoid using tskIDLE_PRIORITY as that is the lowest possible priority and is generally reserved for the IDLE
  // tasks. app_main() runs in the "main" task on core 0 and has a priority of 1. In most circumstances, you should
  // create tasks of priority 1 or higher.
  TaskHandle_t handle = nullptr;
  if (xTaskCreatePinnedToCore(HMITask::innerTask, "hmiTaskLoop", 2000, this, 4, &handle, 1) != pdPASS ||
      handle == nullptr) {
    ESP_LOGE(HMI_TAG, "Failed to create HMI task");
    return false;
  }
  if (esp_task_wdt_add(handle) != ESP_OK) {
    ESP_LOGW(HMI_TAG, "Failed to register HMI task with watchdog");
  }
  return true;
}

[[noreturn]] void HMITask::innerTask(void *pvParameters) {
  auto *self = (HMITask *) pvParameters;

  self->setup();
  while (true) {
    esp_task_wdt_reset();
    self->loop();
  }
}

void HMITask::setup()  // NOLINT(*-convert-member-functions-to-static)
{
  if (!SerialPort::setup_output(config::GPIO_ENABLE_TX_HMI)) {
    ESP_LOGE(HMI_TAG, "Failed to initialize HMI TX-enable GPIO");
    this->mStartupFailed.store(true, std::memory_order_relaxed);
    esp_task_wdt_delete(nullptr);
    vTaskDelete(nullptr);
  }
  if (!this->mSerial.begin(config::DEFAULT_SERIAL_BAUD, config::DEFAULT_SERIAL_STOP_BITS, config::GPIO_HMI_RX,
                           config::GPIO_HMI_TX)) {
    ESP_LOGE(HMI_TAG, "Failed to initialize HMI UART");
    this->mStartupFailed.store(true, std::memory_order_relaxed);
    esp_task_wdt_delete(nullptr);
    vTaskDelete(nullptr);
  }
}

void HMITask::loop() {
  if (mVersion == message::ProtocolVersion::PROTOCOL_UNKNOWN) {
    mVersion = DHWState::getInstance().getVersion();
  }

  const bool printSerialStats = (SerialPort::millis() - mLastStatisticsUpdate) >= 5000;
  const bool performStateChange = (SerialPort::millis() - mLastMessageSent) >= message::MESSAGE_PERIOD_MS;

  while (true) {
    const int value = this->mSerial.read();
    if (value < 0) {
      break;
    }
    mBuffer.pushByte(value);
  }

  switch (mState) {
    case HMITaskState::REQUEST_194:
      mState = HMITaskState::SLEEP_194;
      mLastMessageSent = SerialPort::millis();
      SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, true);
      this->mSerial.write_byte(message::HMI_MESSAGE_IDENTIFIER);
      this->mSerial.flush();
      SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, false);
      // in rev1.0 our read buffer may contain now hmi message identifier (loopback), drop that!
      flushReadBuffer();
      // make sure that we have the message identifier 194 in our buffer, prior receiving actual data
      mBuffer.pushByte(message::HMI_MESSAGE_IDENTIFIER);
      break;
    case HMITaskState::SLEEP_194:
      if (mVersion == message::ProtocolVersion::PROTOCOL_ODYSSEE) {
        awaitStateChangeTo(HMITaskState::SEND_74POST, performStateChange);
      } else {
        awaitStateChangeTo(HMITaskState::SEND_67, performStateChange);
      }
      break;
    case HMITaskState::SEND_67:
      mState = HMITaskState::SLEEP_67;
      mLastMessageSent = SerialPort::millis();
      sendMessage67();
      flushReadBuffer();
      break;
    case HMITaskState::SLEEP_67:
      if (mVersion == message::ProtocolVersion::PROTOCOL_ODYSSEE) {
        awaitStateChangeTo(HMITaskState::SEND_217, performStateChange);
      } else {
        awaitStateChangeTo(HMITaskState::SEND_193, performStateChange);
      }
      break;
    case HMITaskState::SEND_74POST:
      mState = HMITaskState::SLEEP_74POST;
      mLastMessageSent = SerialPort::millis();
      sendMessage74();
      flushReadBuffer();
      break;
    case HMITaskState::SLEEP_74POST:
      awaitStateChangeTo(HMITaskState::SEND_67, performStateChange);
      break;
    case HMITaskState::SEND_193:
      mState = HMITaskState::SLEEP_193;
      mLastMessageSent = SerialPort::millis();
      sendMessage193();
      flushReadBuffer();
      break;
    case HMITaskState::SLEEP_193:
      if (mVersion == message::ProtocolVersion::PROTOCOL_ODYSSEE) {
        awaitStateChangeTo(HMITaskState::REQUEST_194, performStateChange);
      } else {
        awaitStateChangeTo(HMITaskState::SEND_74PRE, performStateChange);
      }
      break;
    case HMITaskState::SEND_217:
      mState = HMITaskState::SLEEP_217;
      mLastMessageSent = SerialPort::millis();
      sendMessage217();
      flushReadBuffer();
      break;
    case HMITaskState::SLEEP_217:
      awaitStateChangeTo(HMITaskState::SEND_193, performStateChange);
      break;
    case HMITaskState::SEND_74PRE:
      mState = HMITaskState::SLEEP_74PRE;
      mLastMessageSent = SerialPort::millis();
      sendMessage74();
      flushReadBuffer();
      break;
    case HMITaskState::SLEEP_74PRE:
      awaitStateChangeTo(HMITaskState::REQUEST_194, performStateChange);
      break;
  }

  if (printSerialStats) {
    DHWState::getInstance().updateFrameBufferStatistics(
        message::FrameBufferChannel::CH_HMI,
        BufferStatistics{mBuffer.getHandledCount(), mBuffer.getUnhandledCount(), mBuffer.getCRCFailedCount(),
                         mBuffer.getDroppedCount(), mMessagesSent});

    ESP_LOGI(HMI_TAG, "handled=%llu, unhandled=%llu, sent=%llu, crc_fails=%llu, dropped_bytes=%llu",
             static_cast<unsigned long long>(mBuffer.getHandledCount()),
             static_cast<unsigned long long>(mBuffer.getUnhandledCount()),
             static_cast<unsigned long long>(mMessagesSent),
             static_cast<unsigned long long>(mBuffer.getCRCFailedCount()),
             static_cast<unsigned long long>(mBuffer.getDroppedCount()));
    ESP_LOGD(HMI_TAG, "stack high-water mark: %u words, minimum free heap: %u",
             static_cast<unsigned int>(uxTaskGetStackHighWaterMark(nullptr)),
             static_cast<unsigned int>(xPortGetMinimumEverFreeHeapSize()));

    mLastStatisticsUpdate = SerialPort::millis();
  }
}

void HMITask::awaitStateChangeTo(const HMITaskState state, const bool performStateChange) {
  if (performStateChange) {
    mState = state;
  } else {
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void HMITask::flushReadBuffer() {
  while (this->mSerial.read() >= 0) {
  }
}

void HMITask::sendMessage193() {
  message::ProtocolVersion version;
  message::ProtocolChecksum checksumType = message::CHECKSUM_TYPE_UNKNOWN;
  const size_t length =
      MainStateProxy::getInstance().copyFrame(message::MAIN_MESSAGE_IDENTIFIER, mTransferBuffer, version, checksumType);

  if (length <= 0 || version == message::PROTOCOL_UNKNOWN) {
    ESP_LOGW(HMI_TAG, "No main message available to forward");
    return;
  }

  SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, true);
  this->mSerial.write_byte(message::MAIN_MESSAGE_IDENTIFIER);
  this->mSerial.write_array(mTransferBuffer, length);

  if (checksumType == message::CHECKSUM_TYPE_CRC16) {
    const uint16_t crc = mCRC.ccitt(mTransferBuffer, length);
    this->mSerial.write_byte(static_cast<uint8_t>(crc >> 8));
    this->mSerial.write_byte(static_cast<uint8_t>(crc & 0xFF));
  } else {
    const uint8_t checksum = message::generateXorChecksum(mTransferBuffer, length);
    this->mSerial.write_byte(checksum);
  }

  this->mSerial.flush();
  SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, false);
  mMessagesSent++;
}

void HMITask::sendMessage67() {
  message::ProtocolVersion version;
  message::ProtocolChecksum checksumType = message::CHECKSUM_TYPE_UNKNOWN;

  const size_t length = MainStateProxy::getInstance().copyFrame(message::ENERGY_MESSAGE_IDENTIFIER, mTransferBuffer,
                                                                version, checksumType);

  if (length <= 0 || version == message::PROTOCOL_UNKNOWN) {
    ESP_LOGW(HMI_TAG, "No energy message available to forward");
    return;
  }

  SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, true);
  this->mSerial.write_byte(message::ENERGY_MESSAGE_IDENTIFIER);
  this->mSerial.write_array(mTransferBuffer, length);

  if (checksumType == message::CHECKSUM_TYPE_CRC16) {
    const uint16_t crc = mCRC.ccitt(mTransferBuffer, length);
    this->mSerial.write_byte(static_cast<uint8_t>(crc >> 8));
    this->mSerial.write_byte(static_cast<uint8_t>(crc & 0xFF));
  } else {
    const uint8_t checksum = message::generateXorChecksum(mTransferBuffer, length);
    this->mSerial.write_byte(checksum);
  }
  this->mSerial.flush();
  SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, false);
  mMessagesSent++;
}

void HMITask::sendMessage74() {
  // check if the HMI is requesting an error message
  uint8_t requestId = UINT8_MAX;
  {
    message::ProtocolVersion version;
    message::ProtocolChecksum checksumType = message::CHECKSUM_TYPE_UNKNOWN;

    const size_t length = MainStateProxy::getInstance().copyFrame(message::HMI_MESSAGE_IDENTIFIER, mTransferBuffer,
                                                                  version, checksumType);

    if (length > 0) {
      message::visitHmiMessage(version, mTransferBuffer, [&requestId](auto &message) {
        requestId = message.getAttr(message::HMI_ATTR_U8::HMI_ERROR_ID_REQUESTED);
      });
    }
  }

  // Check if we already emitted that error message, because we emit error messages just once
  if (mLastEmittedRequestId == requestId) {
    // already emitted, no change
    return;
  }

  // check if we have the requested error message in cache
  uint8_t availableRequestId = 0;
  message::ProtocolVersion version;
  message::ProtocolChecksum checksumType = message::CHECKSUM_TYPE_UNKNOWN;
  const size_t length = MainStateProxy::getInstance().copyFrame(message::ERROR_MESSAGE_IDENTIFIER, mTransferBuffer,
                                                                version, checksumType);
  if (length > 0) {
    message::visitErrorMessage(version, mTransferBuffer, [&availableRequestId](auto &error_message) {
      availableRequestId = error_message.getAttr(message::ERROR_ATTR_U8::ERROR_REQUEST_ID);
    });
  }

  // emit the error message
  if (requestId == availableRequestId) {
    SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, true);
    this->mSerial.write_byte(message::ERROR_MESSAGE_IDENTIFIER);
    this->mSerial.write_array(mTransferBuffer, length);

    if (checksumType == message::CHECKSUM_TYPE_CRC16) {
      const uint16_t crc = mCRC.ccitt(mTransferBuffer, length);
      this->mSerial.write_byte(static_cast<uint8_t>(crc >> 8));
      this->mSerial.write_byte(static_cast<uint8_t>(crc & 0xFF));
    } else {
      const uint8_t checksum = message::generateXorChecksum(mTransferBuffer, length);
      this->mSerial.write_byte(checksum);
    }
    this->mSerial.flush();
    SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, false);
    mMessagesSent++;
    mLastEmittedRequestId = requestId;
  }
}

void HMITask::sendMessage217() {
  message::ProtocolVersion version;
  message::ProtocolChecksum checksumType = message::CHECKSUM_TYPE_UNKNOWN;

  const size_t length = MainStateProxy::getInstance().copyFrame(message::EXTRA_MESSAGE_IDENTIFIER, mTransferBuffer,
                                                                version, checksumType);

  if (length <= 0 || version == message::PROTOCOL_UNKNOWN) {
    ESP_LOGW(HMI_TAG, "No power message available to forward");
    return;
  }

  SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, true);
  this->mSerial.write_byte(message::EXTRA_MESSAGE_IDENTIFIER);
  this->mSerial.write_array(mTransferBuffer, length);

  if (checksumType == message::CHECKSUM_TYPE_CRC16) {
    const uint16_t crc = mCRC.ccitt(mTransferBuffer, length);
    this->mSerial.write_byte(static_cast<uint8_t>(crc >> 8));
    this->mSerial.write_byte(static_cast<uint8_t>(crc & 0xFF));
  } else {
    const uint8_t checksum = message::generateXorChecksum(mTransferBuffer, length);
    this->mSerial.write_byte(checksum);
  }
  this->mSerial.flush();
  SerialPort::write_output(config::GPIO_ENABLE_TX_HMI, false);
  mMessagesSent++;
}

}  // namespace aquamitm
