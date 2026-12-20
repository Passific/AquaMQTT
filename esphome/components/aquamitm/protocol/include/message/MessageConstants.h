#ifndef AQUAMITM_MESSAGECONSTANTS_H
#define AQUAMITM_MESSAGECONSTANTS_H

#include <cstdint>

namespace aquamitm::message {
constexpr uint8_t MESSAGE_PERIOD_MS = 100;

enum class FrameBufferChannel { CH_LISTENER, CH_MAIN, CH_HMI };

enum ProtocolVersion { PROTOCOL_UNKNOWN = -1, PROTOCOL_LEGACY = 0, PROTOCOL_NEXT = 1, PROTOCOL_ODYSSEE = 2 };

enum ProtocolChecksum {
  CHECKSUM_TYPE_UNKNOWN = -1,
  CHECKSUM_TYPE_CRC16 = 0,
  CHECKSUM_TYPE_XOR = 1,
};

constexpr uint8_t HMI_MESSAGE_IDENTIFIER = 194;
constexpr uint8_t HMI_MESSAGE_LENGTH_NEXT = 34;
constexpr uint8_t HMI_MESSAGE_LENGTH_LEGACY = 35;
constexpr uint8_t HMI_MESSAGE_LENGTH_ODYSSEE = 29;

constexpr uint8_t MAIN_MESSAGE_IDENTIFIER = 193;
constexpr uint8_t MAIN_MESSAGE_LENGTH_NEXT = 35;
constexpr uint8_t MAIN_MESSAGE_LENGTH_LEGACY = 37;
constexpr uint8_t MAIN_MESSAGE_LENGTH_ODYSSEE = 29;

constexpr uint8_t ENERGY_MESSAGE_IDENTIFIER = 67;
constexpr uint8_t ENERGY_MESSAGE_LENGTH_NEXT = 45;
constexpr uint8_t ENERGY_MESSAGE_LENGTH_LEGACY = 31;
constexpr uint8_t ENERGY_MESSAGE_LENGTH_ODYSSEE = 25;

constexpr uint8_t ERROR_MESSAGE_IDENTIFIER = 74;
constexpr uint8_t ERROR_MESSAGE_LENGTH_NEXT = 65;
constexpr uint8_t ERROR_MESSAGE_LENGTH_LEGACY = 35;
constexpr uint8_t ERROR_MESSAGE_LENGTH_ODYSSEE = 68;

constexpr uint8_t EXTRA_MESSAGE_IDENTIFIER = 217;
constexpr uint8_t EXTRA_MESSAGE_LENGTH_ODYSSEE = 31;

constexpr uint8_t HEATPUMP_MAX_FRAME_LENGTH = ERROR_MESSAGE_LENGTH_ODYSSEE + 3;

// this will work as long as they will always differ in length
static ProtocolVersion getVersionByIdentifier(uint8_t identifier, uint8_t length) {
  if (identifier == HMI_MESSAGE_IDENTIFIER) {
    switch (length) {
      case HMI_MESSAGE_LENGTH_NEXT:
        return PROTOCOL_NEXT;
      case HMI_MESSAGE_LENGTH_ODYSSEE:
        return PROTOCOL_ODYSSEE;
      case HMI_MESSAGE_LENGTH_LEGACY:
        return PROTOCOL_LEGACY;
      default:
        break;
    }
  }
  if (identifier == MAIN_MESSAGE_IDENTIFIER) {
    switch (length) {
      case MAIN_MESSAGE_LENGTH_NEXT:
        return PROTOCOL_NEXT;
      case MAIN_MESSAGE_LENGTH_ODYSSEE:
        return PROTOCOL_ODYSSEE;
      case MAIN_MESSAGE_LENGTH_LEGACY:
        return PROTOCOL_LEGACY;
      default:
        break;
    }
  }
  if (identifier == ENERGY_MESSAGE_IDENTIFIER) {
    switch (length) {
      case ENERGY_MESSAGE_LENGTH_NEXT:
        return PROTOCOL_NEXT;
      case ENERGY_MESSAGE_LENGTH_ODYSSEE:
        return PROTOCOL_ODYSSEE;
      case ENERGY_MESSAGE_LENGTH_LEGACY:
        return PROTOCOL_LEGACY;
      default:
        break;
    }
  }
  if (identifier == ERROR_MESSAGE_IDENTIFIER) {
    switch (length) {
      case ERROR_MESSAGE_LENGTH_NEXT:
        return PROTOCOL_NEXT;
      case ERROR_MESSAGE_LENGTH_ODYSSEE:
        return PROTOCOL_ODYSSEE;
      case ERROR_MESSAGE_LENGTH_LEGACY:
        return PROTOCOL_LEGACY;
      default:
        break;
    }
  }
  if (identifier == EXTRA_MESSAGE_IDENTIFIER) {
    switch (length) {
      case EXTRA_MESSAGE_LENGTH_ODYSSEE:
        return PROTOCOL_ODYSSEE;
      default:
        break;
    }
  }
  return PROTOCOL_UNKNOWN;
}

static uint8_t lengthByFrameIdAndProtocol(const uint8_t frameId, const ProtocolVersion version) {
  if (frameId == HMI_MESSAGE_IDENTIFIER) {
    switch (version) {
      case PROTOCOL_NEXT:
        return HMI_MESSAGE_LENGTH_NEXT;
      case PROTOCOL_ODYSSEE:
        return HMI_MESSAGE_LENGTH_ODYSSEE;
      case PROTOCOL_LEGACY:
      default:
        return HMI_MESSAGE_LENGTH_LEGACY;
    }
  }
  if (frameId == MAIN_MESSAGE_IDENTIFIER) {
    switch (version) {
      case PROTOCOL_NEXT:
        return MAIN_MESSAGE_LENGTH_NEXT;
      case PROTOCOL_ODYSSEE:
        return MAIN_MESSAGE_LENGTH_ODYSSEE;
      case PROTOCOL_LEGACY:
      default:
        return MAIN_MESSAGE_LENGTH_LEGACY;
    }
  }
  if (frameId == ENERGY_MESSAGE_IDENTIFIER) {
    switch (version) {
      case PROTOCOL_NEXT:
        return ENERGY_MESSAGE_LENGTH_NEXT;
      case PROTOCOL_ODYSSEE:
        return ENERGY_MESSAGE_LENGTH_ODYSSEE;
      case PROTOCOL_LEGACY:
      default:
        return ENERGY_MESSAGE_LENGTH_LEGACY;
    }
  }
  if (frameId == ERROR_MESSAGE_IDENTIFIER) {
    switch (version) {
      case PROTOCOL_NEXT:
        return ERROR_MESSAGE_LENGTH_NEXT;
      case PROTOCOL_ODYSSEE:
        return ERROR_MESSAGE_LENGTH_ODYSSEE;
      case PROTOCOL_LEGACY:
      default:
        return ERROR_MESSAGE_LENGTH_LEGACY;
    }
  }
  if (frameId == EXTRA_MESSAGE_IDENTIFIER) {
    return EXTRA_MESSAGE_LENGTH_ODYSSEE;
  }
  return 0;
}

static uint8_t generateXorChecksum(const uint8_t *buffer, uint8_t length) {
  int desiredChecksum = 0;
  // checksum is calculated on length field and payload
  for (size_t i = 0; i < length; i++) {
    // XOR the current byte with the accumulated checksum
    desiredChecksum ^= buffer[i];
  }
  return desiredChecksum;
}

enum HMIOperationMode : int {
  OM_UNKNOWN = -1,
  OM_ABSENCE = 0,
  OM_ECO_ACTIVE = 1,
  OM_ECO_INACTIVE = 2,
  OM_BOOST = 3,
  OM_AUTO = 4
};

enum HMIOperationType : int {
  OT_UNKNOWN = -1,
  OT_OFF_PEAK_HOURS = 0,
  OT_ALWAYS_ON = 1,
  OT_TIMER = 2,

};

enum HMIAirDuctConfig : uint8_t { AD_UNKNOWN, AD_INT_INT, AD_INT_EXT, AD_EXT_EXT };

enum HMITestMode : uint8_t {
  TM_UNKNOWN,
  TM_OFF,
  TM_ENTERED,
  TM_HEAT_PUMP,
  TM_HEAT_ELEMENT,
  TM_FAN_LOW,
  TM_FAN_HIGH,
  TM_DEFROST,
  TM_HEAT_PUMP_AND_EXT
};

enum HMIFanExhaust : uint8_t { EXHAUST_UNKNOWN, EXHAUST_STOP, EXHAUST_LOW_SPEED, EXHAUST_HIGH_SPEED };

enum HMIInstallation : uint8_t {
  INST_HP_UNKNOWN,
  INST_HP_ONLY,
  INST_HP_AND_EXT_PRIO_HP,
  INST_HP_AND_EXT_OPT_HP,
  INST_HP_AND_EXT_OPT_EXT,
  INST_HP_AND_EXT_PRIO_EXT,
  INST_HP_AND_SOLAR,
};

enum HMISetup : uint8_t { COMPLETED, INCOMPLETE, RESET };

enum MAINBrands : uint8_t { BR_ATLANTIC, BR_NONAME, BR_SAUTER, BR_THERMOR, BR_UNKNOWN };

void static compareBuffers(const uint8_t *buffer1, const uint8_t *buffer2, size_t length, uint8_t *diffIndices,
                           size_t *numDiffs) {
  *numDiffs = 0;
  for (size_t i = 0; i < length; i++) {
    if (buffer1[i] != buffer2[i]) {
      diffIndices[(*numDiffs)++] = i;
    }
  }
}

}  // namespace aquamitm::message

#endif  // AQUAMITM_MESSAGECONSTANTS_H
