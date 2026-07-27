#pragma once

#include <Arduino.h>

class StatusLed {
 public:
  explicit StatusLed(uint8_t pin) : pin_(pin) {}

  void begin();
  void startup();
  void success();
  void sensorError();
  void loraError();
  void batteryLow();

 private:
  void flash(uint8_t count, uint16_t onMs, uint16_t offMs);

  uint8_t pin_;
};

