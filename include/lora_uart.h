#pragma once

#include <Arduino.h>

class LoraUart {
 public:
  explicit LoraUart(HardwareSerial &serial) : serial_(serial) {}

  void begin(uint32_t baud);
  bool sendLine(const char *line);

 private:
  HardwareSerial &serial_;
};

