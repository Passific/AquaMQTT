#include "task/ListenerTask.h"

#include <esp_task_wdt.h>

#include "config/Configuration.h"
#include "esphome/core/log.h"
#include "state/DHWState.h"

namespace aquamitm {
static const char *const LISTENER_TAG = "aquamitm.listener";

ListenerTask::ListenerTask()
    : mBuffer(message::FrameBufferChannel::CH_LISTENER),
      mSerial(SerialPort::Port::MAIN),
      mLastStatisticsUpdate(0) {}

bool ListenerTask::spawn() {
  TaskHandle_t handle = nullptr;
  const BaseType_t listener_core = portNUM_PROCESSORS > 1 ? 1 : 0;
  if (xTaskCreatePinnedToCore(ListenerTask::innerTask, "listenerTaskLoop", 2000, this, 4, &handle,
                              listener_core) != pdPASS ||
      handle == nullptr) {
    ESP_LOGE(LISTENER_TAG, "Failed to create listener task");
    return false;
  }
  if (esp_task_wdt_add(handle) != ESP_OK) {
    ESP_LOGW(LISTENER_TAG, "Failed to register listener task with watchdog");
  }
  return true;
}

[[noreturn]] void ListenerTask::innerTask(void *pvParameters) {
  auto *self = (ListenerTask *) pvParameters;

  self->setup();

  while (true) {
    esp_task_wdt_reset();
    self->loop();
  }
}

void ListenerTask::setup()  // NOLINT(*-convert-member-functions-to-static)
{
  if (!this->mSerial.begin(config::DEFAULT_SERIAL_BAUD, config::DEFAULT_SERIAL_STOP_BITS, config::GPIO_MAIN_RX,
                           config::GPIO_MAIN_TX)) {
    ESP_LOGE(LISTENER_TAG, "Failed to initialize listener UART");
    this->mStartupFailed.store(true, std::memory_order_relaxed);
    esp_task_wdt_delete(nullptr);
    vTaskDelete(nullptr);
  }
}

void ListenerTask::loop() {
  bool printSerialStats = (SerialPort::millis() - mLastStatisticsUpdate) >= 5000;

  vTaskDelay(pdMS_TO_TICKS(50));
  while (true) {
    const int value = this->mSerial.read();
    if (value < 0) {
      break;
    }
    mBuffer.pushByte(value);
  }

  if (printSerialStats) {
    DHWState::getInstance().updateFrameBufferStatistics(
        message::FrameBufferChannel::CH_LISTENER,
        BufferStatistics{mBuffer.getHandledCount(), mBuffer.getUnhandledCount(), mBuffer.getCRCFailedCount(),
                         mBuffer.getDroppedCount(), 0});

    ESP_LOGI(LISTENER_TAG, "handled=%llu, unhandled=%llu, crc_fails=%llu, dropped_bytes=%llu",
             static_cast<unsigned long long>(mBuffer.getHandledCount()),
             static_cast<unsigned long long>(mBuffer.getUnhandledCount()),
             static_cast<unsigned long long>(mBuffer.getCRCFailedCount()),
             static_cast<unsigned long long>(mBuffer.getDroppedCount()));

    mLastStatisticsUpdate = SerialPort::millis();
  }
}

}  // namespace aquamitm
