#pragma once

#include <stdint.h>

enum class ErrorCode : uint8_t {
  Ok = 0,
  DhtNoResponse = 1,
  DhtChecksum = 2,
  DhtTimeout = 3,
  LoraTxFailed = 4,
  BatteryLow = 5,
};

inline uint8_t errorCodeValue(ErrorCode code) {
  return static_cast<uint8_t>(code);
}

