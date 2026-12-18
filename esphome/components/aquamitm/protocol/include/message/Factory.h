#ifndef MESSAGE_FACTORY_H
#define MESSAGE_FACTORY_H

#include <utility>

#include "IEnergyMessage.h"
#include "IHMIMessage.h"
#include "IMainMessage.h"
#include "MessageConstants.h"
// Fixed modes avoid compiling runtime dispatch for codecs that are not included in the build.
#if defined(AQUAMITM_PROTOCOL_AUTO) || defined(AQUAMITM_PROTOCOL_LEGACY)
#include "legacy/ErrorMessage.h"
#include "legacy/HMIMessage.h"
#include "legacy/MainEnergyMessage.h"
#include "legacy/MainStatusMessage.h"
#endif
#if defined(AQUAMITM_PROTOCOL_AUTO) || defined(AQUAMITM_PROTOCOL_NEXT)
#include "next/ErrorMessage.h"
#include "next/HMIMessage.h"
#include "next/MainEnergyMessage.h"
#include "next/MainStatusMessage.h"
#endif
#if defined(AQUAMITM_PROTOCOL_AUTO) || defined(AQUAMITM_PROTOCOL_ODYSSEE)
#include "odyssee/ErrorMessage.h"
#include "odyssee/ExtraMessage.h"
#include "odyssee/HMIMessage.h"
#include "odyssee/MainEnergyMessage.h"
#include "odyssee/MainStatusMessage.h"
#endif

namespace aquamitm::message {
class IExtraMessage;
class IErrorMessage;

template<typename F> static void visitHmiMessage(const ProtocolVersion version, uint8_t *buffer, F &&visitor) {
#if defined(AQUAMITM_PROTOCOL_LEGACY)
  static_cast<void>(version);
  legacy::HMIMessage message(buffer);
  std::forward<F>(visitor)(message);
#elif defined(AQUAMITM_PROTOCOL_NEXT)
  static_cast<void>(version);
  next::HMIMessage message(buffer);
  std::forward<F>(visitor)(message);
#elif defined(AQUAMITM_PROTOCOL_ODYSSEE)
  static_cast<void>(version);
  odyssee::HMIMessage message(buffer, nullptr);
  std::forward<F>(visitor)(message);
#else
  if (version == PROTOCOL_LEGACY) {
    legacy::HMIMessage message(buffer);
    std::forward<F>(visitor)(message);
  } else if (version == PROTOCOL_ODYSSEE) {
    odyssee::HMIMessage message(buffer, nullptr);
    std::forward<F>(visitor)(message);
  } else {
    next::HMIMessage message(buffer);
    std::forward<F>(visitor)(message);
  }
#endif
}

template<typename F> static void visitMainMessage(const ProtocolVersion version, uint8_t *buffer, F &&visitor) {
#if defined(AQUAMITM_PROTOCOL_LEGACY)
  static_cast<void>(version);
  legacy::MainStatusMessage message(buffer);
  std::forward<F>(visitor)(message);
#elif defined(AQUAMITM_PROTOCOL_NEXT)
  static_cast<void>(version);
  next::MainStatusMessage message(buffer);
  std::forward<F>(visitor)(message);
#elif defined(AQUAMITM_PROTOCOL_ODYSSEE)
  static_cast<void>(version);
  odyssee::MainStatusMessage message(buffer);
  std::forward<F>(visitor)(message);
#else
  if (version == PROTOCOL_NEXT) {
    next::MainStatusMessage message(buffer);
    std::forward<F>(visitor)(message);
  } else if (version == PROTOCOL_ODYSSEE) {
    odyssee::MainStatusMessage message(buffer);
    std::forward<F>(visitor)(message);
  } else {
    legacy::MainStatusMessage message(buffer);
    std::forward<F>(visitor)(message);
  }
#endif
}

template<typename F> static void visitEnergyMessage(const ProtocolVersion version, uint8_t *buffer, F &&visitor) {
#if defined(AQUAMITM_PROTOCOL_LEGACY)
  static_cast<void>(version);
  legacy::MainEnergyMessage message(buffer, nullptr);
  std::forward<F>(visitor)(message);
#elif defined(AQUAMITM_PROTOCOL_NEXT)
  static_cast<void>(version);
  next::MainEnergyMessage message(buffer, nullptr);
  std::forward<F>(visitor)(message);
#elif defined(AQUAMITM_PROTOCOL_ODYSSEE)
  static_cast<void>(version);
  odyssee::MainEnergyMessage message(buffer, nullptr);
  std::forward<F>(visitor)(message);
#else
  if (version == PROTOCOL_NEXT) {
    next::MainEnergyMessage message(buffer, nullptr);
    std::forward<F>(visitor)(message);
  } else if (version == PROTOCOL_ODYSSEE) {
    odyssee::MainEnergyMessage message(buffer, nullptr);
    std::forward<F>(visitor)(message);
  } else {
    legacy::MainEnergyMessage message(buffer, nullptr);
    std::forward<F>(visitor)(message);
  }
#endif
}

template<typename F> static void visitErrorMessage(const ProtocolVersion version, uint8_t *buffer, F &&visitor) {
#if defined(AQUAMITM_PROTOCOL_LEGACY)
  static_cast<void>(version);
  legacy::ErrorMessage message(buffer);
  std::forward<F>(visitor)(message);
#elif defined(AQUAMITM_PROTOCOL_NEXT)
  static_cast<void>(version);
  next::ErrorMessage message(buffer);
  std::forward<F>(visitor)(message);
#elif defined(AQUAMITM_PROTOCOL_ODYSSEE)
  static_cast<void>(version);
  odyssee::ErrorMessage message(buffer);
  std::forward<F>(visitor)(message);
#else
  if (version == PROTOCOL_NEXT) {
    next::ErrorMessage message(buffer);
    std::forward<F>(visitor)(message);
  } else if (version == PROTOCOL_ODYSSEE) {
    odyssee::ErrorMessage message(buffer);
    std::forward<F>(visitor)(message);
  } else {
    legacy::ErrorMessage message(buffer);
    std::forward<F>(visitor)(message);
  }
#endif
}

#if defined(AQUAMITM_PROTOCOL_AUTO) || defined(AQUAMITM_PROTOCOL_ODYSSEE)
template<typename F> static void visitExtraMessage(uint8_t *buffer, F &&visitor) {
  odyssee::ExtraMessage message(buffer, nullptr);
  std::forward<F>(visitor)(message);
}
#endif

}  // namespace aquamitm::message

#endif  // MESSAGE_FACTORY_H
