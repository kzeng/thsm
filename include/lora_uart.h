#pragma once

#include <Arduino.h>

class LoraUart {
 public:
  explicit LoraUart(HardwareSerial &serial) : serial_(serial) {}

  void begin(uint32_t baud, uint8_t auxPin, bool auxEnabled);
  bool sendLine(const char *line);
  bool waitReady(uint32_t timeoutMs) const;

 private:
  HardwareSerial &serial_;
  uint8_t auxPin_ = 0;
  bool auxEnabled_ = false;
};
