#ifndef AQUAMITM_CONTROLLERTASK_H
#define AQUAMITM_CONTROLLERTASK_H

#include <atomic>

#include "buffer/FrameBuffer.h"
#include "message/MessageConstants.h"
#include "task/SerialPort.h"

namespace aquamitm {

class ControllerTask final {
 public:
  ControllerTask();

  ~ControllerTask() = default;

  bool spawn();

  bool startupFailed() const { return this->mStartupFailed.load(std::memory_order_relaxed); }

 private:
  [[noreturn]] static void innerTask(void *pvParameters);

  void setup();

  void loop();

  void sendMessage194();

  void flushReadBuffer();

  FrameBuffer mBuffer;
  SerialPort mSerial;
  unsigned long mLastStatisticsUpdate;
  uint8_t mTransferBuffer[message::HEATPUMP_MAX_FRAME_LENGTH];
  FastCRC16 mCRC;
  uint64_t mMessagesSent;

  RingBuf<int, 2> mSequence;
  std::atomic<bool> mStartupFailed{false};
};
}  // namespace aquamitm

#endif  // AQUAMITM_CONTROLLERTASK_H
