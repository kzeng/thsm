#include "dht11.h"
#include "app_config.h"

void Dht11::begin() {
  pinMode(pin_, INPUT_PULLUP);
}

ErrorCode Dht11::read(SensorSample &sample, DhtRawData *raw) {
  DhtRawData localRaw;
  const ErrorCode status = readRaw(localRaw);
  if (raw != nullptr) {
    *raw = localRaw;
  }

  if (status != ErrorCode::Ok) {
    return status;
  }

  parseSample(localRaw, sample);
  return ErrorCode::Ok;
}

ErrorCode Dht11::readRaw(DhtRawData &raw) {
  uint16_t highPulses[40] = {0};
  uint16_t lowPulses[40] = {0};
  uint8_t capturedBits = 0;

  pinMode(pin_, OUTPUT);
  digitalWrite(pin_, LOW);
  delay(20);
  pinMode(pin_, INPUT_PULLUP);
  delayMicroseconds(55);

  noInterrupts();

  if (expectPulse(LOW) == UINT32_MAX) {
    interrupts();
    raw.failStep = 1;
    return ErrorCode::DhtNoResponse;
  }
  if (expectPulse(HIGH) == UINT32_MAX) {
    interrupts();
    raw.failStep = 2;
    return ErrorCode::DhtTimeout;
  }

  for (uint8_t bit = 0; bit < 40; ++bit) {
    const uint32_t lowCount = expectPulse(LOW);
    if (lowCount == UINT32_MAX) {
      interrupts();
      raw.failBit = bit;
      raw.failStep = 3;
      assemblePulses(highPulses, capturedBits, raw);
      return ErrorCode::DhtTimeout;
    }

    const uint32_t highCount = expectPulse(HIGH);
    if (highCount == UINT32_MAX) {
      interrupts();
      raw.failBit = bit;
      raw.failStep = 4;
      assemblePulses(highPulses, capturedBits, raw);
      return ErrorCode::DhtTimeout;
    }
    lowPulses[bit] = static_cast<uint16_t>(lowCount);
    highPulses[bit] = static_cast<uint16_t>(highCount);
    capturedBits = bit + 1;
  }

  interrupts();

  for (uint8_t bit = 0; bit < capturedBits; ++bit) {
    highPulses[bit] = highPulses[bit] > lowPulses[bit] ? 100 : 25;
  }
  assemblePulses(highPulses, capturedBits, raw);

  const uint8_t checksum = raw.bytes[0] + raw.bytes[1] + raw.bytes[2] + raw.bytes[3];
  if (checksum != raw.bytes[4]) {
    raw.failStep = 6;
    return ErrorCode::DhtChecksum;
  }

  return ErrorCode::Ok;
}

uint32_t Dht11::expectPulse(uint8_t level) {
  uint32_t count = 0;
  while (digitalRead(pin_) == level) {
    if (++count >= 10000) {
      return UINT32_MAX;
    }
  }
  return count;
}

void Dht11::assemblePulses(const uint16_t *highPulses, uint8_t bitCount, DhtRawData &raw) {
  for (uint8_t i = 0; i < 5; ++i) {
    raw.bytes[i] = 0;
  }

  for (uint8_t bit = 0; bit < bitCount && bit < 40; ++bit) {
    raw.bytes[bit / 8] <<= 1;
    raw.lastPulseUs = highPulses[bit];
    if (highPulses[bit] > AppConfig::DhtBitOneThresholdUs) {
      raw.bytes[bit / 8] |= 1;
    }
  }

  const uint8_t remainder = bitCount % 8;
  if (remainder != 0 && bitCount < 40) {
    raw.bytes[bitCount / 8] <<= (8 - remainder);
  }
}

void Dht11::parseSample(const DhtRawData &raw, SensorSample &sample) {
  const uint16_t humidityRaw =
      (static_cast<uint16_t>(raw.bytes[0]) << 8) | raw.bytes[1];
  const uint16_t temperatureRaw =
      (static_cast<uint16_t>(raw.bytes[2] & 0x7F) << 8) | raw.bytes[3];

  const bool looksLikeDht22 = humidityRaw <= 1000 && temperatureRaw <= 800;
  if (!looksLikeDht22) {
    sample.humidityX10 =
        static_cast<int16_t>(raw.bytes[0]) * 10 + raw.bytes[1];
    sample.temperatureX10 =
        static_cast<int16_t>(raw.bytes[2]) * 10 + raw.bytes[3];
    return;
  }

  sample.humidityX10 = static_cast<int16_t>(humidityRaw);
  sample.temperatureX10 = static_cast<int16_t>(temperatureRaw);
  if ((raw.bytes[2] & 0x80) != 0) {
    sample.temperatureX10 = -sample.temperatureX10;
  }
}

bool Dht11::waitForLevel(uint8_t level, uint32_t timeoutUs) {
  const uint32_t start = micros();
  while (digitalRead(pin_) != level) {
    if (micros() - start > timeoutUs) {
      return false;
    }
  }
  return true;
}
