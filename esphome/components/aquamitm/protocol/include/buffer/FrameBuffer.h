#ifndef AQUAMITM_FRAMEBUFFER_H
#define AQUAMITM_FRAMEBUFFER_H

#include <FastCRC.h>
#include <RingBuf.h>

#include "message/MessageConstants.h"

class FrameBuffer {
 public:
  explicit FrameBuffer(aquamitm::message::FrameBufferChannel channel);

  ~FrameBuffer() = default;

  int pushByte(int val);

  uint64_t getDroppedCount() const;

  uint64_t getCRCFailedCount() const;

  uint64_t getUnhandledCount() const;

  uint64_t getHandledCount() const;

 private:
  aquamitm::message::ProtocolVersion mLockedProtocol;
  aquamitm::message::ProtocolChecksum mLockedChecksum;

  int handleFrame();

  bool isSync();

  RingBuf<uint8_t, aquamitm::message::HEATPUMP_MAX_FRAME_LENGTH> mBuffer;
  uint8_t mTransferBuffer[aquamitm::message::HEATPUMP_MAX_FRAME_LENGTH];

  FastCRC16 mCRC;

  aquamitm::message::FrameBufferChannel mChannel;
  bool mHandle194;
  bool mHandle193;
  bool mHandle67;
  bool mHandle74;
  bool mHandle217;

  uint64_t mDroppedCount;
  uint64_t mCRCFailCount;
  uint64_t mUnhandledCount;
  uint64_t mHandledCount;

#if defined(AQUAMITM_DEBUG_FRAME_TIMING)
  uint8_t mPreviousFrameId;
  unsigned long mLastValidFrameTimestamp;
#endif
};

#endif  // AQUAMITM_FRAMEBUFFER_H
