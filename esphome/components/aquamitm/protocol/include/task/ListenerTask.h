#ifndef AQUAMITM_LISTENERTASK_H
#define AQUAMITM_LISTENERTASK_H

#include <atomic>

#include "buffer/FrameBuffer.h"
#include "task/SerialPort.h"

namespace aquamitm {

class ListenerTask final {
 public:
  ListenerTask();

  ~ListenerTask() = default;

  bool spawn();

  bool startupFailed() const { return this->mStartupFailed.load(std::memory_order_relaxed); }

 private:
  [[noreturn]] static void innerTask(void *pvParameters);

  void setup();

  void loop();

  FrameBuffer mBuffer;

  SerialPort  mSerial;
  unsigned long mLastStatisticsUpdate;
  std::atomic<bool> mStartupFailed{false};
};
}  // namespace aquamitm

#endif  // AQUAMITM_LISTENERTASK_H
