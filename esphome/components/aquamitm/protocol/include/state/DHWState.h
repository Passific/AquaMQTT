#ifndef AQUAMITM_DHWSTATE_H
#define AQUAMITM_DHWSTATE_H

#include <RingBuf.h>
#include <cstring>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#if defined(AQUAMITM_DEBUG_FRAME_TIMING)
#include <map>
#endif

#include "message/MessageConstants.h"

namespace aquamitm {

struct BufferStatistics {
  uint64_t msgHandled;
  uint64_t msgUnhandled;
  uint64_t msgCRCFail;
  uint64_t droppedBytes;
  uint64_t msgSent;
};

enum FrameUpdate : uint8_t {
  FRAME_UPDATE_HMI = 1U << 0,
  FRAME_UPDATE_MAIN = 1U << 1,
  FRAME_UPDATE_ENERGY = 1U << 2,
  FRAME_UPDATE_PROTOCOL = 1U << 3,
};

/**
 * Stores the latest protocol frames shared by the serial workers and ESPHome component loop.
 * Changed frame channels are coalesced into update flags for the component to consume.
 */
class DHWState {
 public:
  static DHWState &getInstance();

  virtual ~DHWState() = default;

  DHWState(const DHWState &) = delete;

 private:
  DHWState();

 public:
  DHWState &operator=(const DHWState &) = delete;

  message::ProtocolVersion getVersion() const;

  // Atomically returns pending frame flags and their protocol version, then clears the flags.
  uint8_t takePendingFrameUpdates(message::ProtocolVersion &version);

  void setVersion(message::ProtocolVersion version);

  void setChecksumType(message::ProtocolChecksum checksum);

  void storeFrame(uint8_t frameId, uint8_t payloadLength, uint8_t *payload);

  void updateFrameBufferStatistics(message::FrameBufferChannel source, BufferStatistics statistics);

  BufferStatistics getFrameBufferStatistics(message::FrameBufferChannel source);

  size_t copyFrame(uint8_t frameId, uint8_t *buffer, message::ProtocolVersion &version,
                   message::ProtocolChecksum &type);

#if defined(AQUAMITM_DEBUG_FRAME_TIMING)
  void debugSaveFrameTiming(uint8_t fromFrameId, uint8_t toFrameId, unsigned long millis);
  std::map<uint8_t, std::map<uint8_t, unsigned long>> debugGetFrameTiming() const;
#endif

#if defined(AQUAMITM_DEBUG_DROPPED_MESSAGES)
  void debugAddToDropBuffer(message::FrameBufferChannel source, int val);
  size_t debugTakeDropBuffer(message::FrameBufferChannel source, uint8_t *buffer);
#endif

 private:
  SemaphoreHandle_t mMutex;

  message::ProtocolVersion mProtocolVersion;
  message::ProtocolChecksum mChecksumType;
  uint8_t mPendingFrameUpdates;

  bool mHasHmiMessage;
  bool mHasMainMessage;
  bool mHasEnergyMessage;
  bool mHasErrorMessage;
  bool mHasExtraMessage;

  uint8_t mMessageHmi[message::HEATPUMP_MAX_FRAME_LENGTH];
  uint8_t mMessageMain[message::HEATPUMP_MAX_FRAME_LENGTH];
  uint8_t mMessageEnergy[message::HEATPUMP_MAX_FRAME_LENGTH];
  uint8_t mMessageError[message::HEATPUMP_MAX_FRAME_LENGTH];
  uint8_t mMessageExtra[message::HEATPUMP_MAX_FRAME_LENGTH];

  BufferStatistics mHmiStats;
  BufferStatistics mMainStats;
  BufferStatistics mListenerStats;

#if defined(AQUAMITM_DEBUG_FRAME_TIMING)
  std::map<uint8_t, std::map<uint8_t, unsigned long>> mFrameTiming;
#endif
#if defined(AQUAMITM_DEBUG_DROPPED_MESSAGES)
  RingBuf<uint8_t, message::HEATPUMP_MAX_FRAME_LENGTH> mDroppedBufferListener;
  RingBuf<uint8_t, message::HEATPUMP_MAX_FRAME_LENGTH> mDroppedBufferHmi;
  RingBuf<uint8_t, message::HEATPUMP_MAX_FRAME_LENGTH> mDroppedBufferController;
#endif
};

}  // namespace aquamitm

#endif  // AQUAMITM_DHWSTATE_H
