#pragma once

#include <Arduino.h>
#include "error_code.h"
#include "sensor_sample.h"

struct DhtRawData {
  uint8_t bytes[5] = {0, 0, 0, 0, 0};
  uint8_t failBit = 255;
  uint8_t failStep = 0;
  uint16_t lastPulseUs = 0;
};

class Dht11 {
 public:
  explicit Dht11(uint8_t pin) : pin_(pin) {}

  void begin();
  ErrorCode read(SensorSample &sample, DhtRawData *raw = nullptr);

 private:
  ErrorCode readRaw(DhtRawData &raw);
  uint32_t expectPulse(uint8_t level);
  void assemblePulses(const uint16_t *highPulses, uint8_t bitCount, DhtRawData &raw);
  void parseSample(const DhtRawData &raw, SensorSample &sample);
  bool waitForLevel(uint8_t level, uint32_t timeoutUs);

  uint8_t pin_;
};
