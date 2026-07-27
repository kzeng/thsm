#pragma once

#include <Arduino.h>

class BatteryAdc {
 public:
  explicit BatteryAdc(uint8_t pin) : pin_(pin) {}

  void begin();
  uint16_t readMillivolts() const;

 private:
  uint8_t pin_;
};

