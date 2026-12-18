#pragma once

#include <cstddef>
#include <cstdint>

class FastCRC16 {
 public:
  uint16_t ccitt(const uint8_t *data, size_t length) const {
    uint16_t crc = 0xFFFF;
    for (size_t index = 0; index < length; ++index) {
      crc ^= static_cast<uint16_t>(data[index]) << 8;
      for (uint8_t bit = 0; bit < 8; ++bit) {
        crc = (crc & 0x8000) != 0 ? static_cast<uint16_t>((crc << 1) ^ 0x1021) : static_cast<uint16_t>(crc << 1);
      }
    }
    return crc;
  }
};