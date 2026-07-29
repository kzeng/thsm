#include <Arduino.h>
#include "app_config.h"
#include "battery_adc.h"
#include "dht11.h"
#include "error_code.h"
#include "lora_uart.h"
#include "sensor_sample.h"
#include "status_led.h"

Dht11 dht(AppConfig::DhtPin);
LoraUart lora(Serial1);
BatteryAdc battery(AppConfig::BatteryAdcPin);
StatusLed led(AppConfig::StatusLedPin);

uint32_t sequenceNumber = 0;

ErrorCode readSensorWithRetry(SensorSample &sample, DhtRawData &raw) {
  ErrorCode lastError = ErrorCode::DhtTimeout;

  for (uint8_t attempt = 0; attempt < AppConfig::DhtMaxRetries; ++attempt) {
    lastError = dht.read(sample, &raw);
    if (lastError == ErrorCode::Ok) {
      return ErrorCode::Ok;
    }
    delay(AppConfig::DhtRetryDelayMs);
  }

  return lastError;
}

void buildFrame(char *buffer,
                size_t bufferSize,
                uint32_t sequence,
                const SensorSample &sample,
                uint16_t batteryMv,
                ErrorCode error) {
  snprintf(buffer,
           bufferSize,
           "THSM,1,%s,%lu,%d.%d,%d.%d,%u,%u",
           AppConfig::DeviceId,
           static_cast<unsigned long>(sequence),
           sample.temperatureX10 / 10,
           abs(sample.temperatureX10 % 10),
           sample.humidityX10 / 10,
           abs(sample.humidityX10 % 10),
           batteryMv,
           errorCodeValue(error));
}

void printRawDhtData(const DhtRawData &raw, ErrorCode error) {
  if constexpr (!AppConfig::DhtRawDebugEnabled) {
    return;
  }

  Serial.print("RAW,");
  for (uint8_t i = 0; i < 5; ++i) {
    if (raw.bytes[i] < 16) {
      Serial.print('0');
    }
    Serial.print(raw.bytes[i], HEX);
    if (i < 4) {
      Serial.print(',');
    }
  }
  Serial.print(",ERR=");
  Serial.print(errorCodeValue(error));
  Serial.print(",BIT=");
  if (raw.failBit == 255) {
    Serial.print("OK");
  } else {
    Serial.print(raw.failBit);
  }
  Serial.print(",STEP=");
  Serial.print(raw.failStep);
  Serial.print(",PULSE=");
  Serial.println(raw.lastPulseUs);
}

void pollLoraRx() {
  if constexpr (!AppConfig::LoraEnabled || !AppConfig::LoraDebugRxEnabled) {
    return;
  }

  static char rxBuffer[96];
  static uint8_t rxLength = 0;

  while (Serial1.available() > 0) {
    const char ch = static_cast<char>(Serial1.read());
    if (ch == '\r') {
      continue;
    }

    if (ch == '\n') {
      if (rxLength > 0) {
        rxBuffer[rxLength] = '\0';
        Serial.print("LORA,RX,");
        Serial.println(rxBuffer);
        rxLength = 0;
      }
      continue;
    }

    if (rxLength < sizeof(rxBuffer) - 1) {
      rxBuffer[rxLength++] = ch;
    } else {
      rxBuffer[rxLength] = '\0';
      Serial.print("LORA,RX,");
      Serial.println(rxBuffer);
      rxLength = 0;
    }
  }
}

void waitWithLoraRx(uint32_t waitMs) {
  const uint32_t start = millis();
  while (millis() - start < waitMs) {
    pollLoraRx();
    delay(10);
  }
}

void setup() {
  Serial.begin(AppConfig::DebugBaud);
  if constexpr (AppConfig::LoraEnabled) {
    lora.begin(AppConfig::LoraBaud, AppConfig::LoraAuxPin, AppConfig::LoraAuxEnabled);
  }
  dht.begin();
  battery.begin();
  led.begin();
  led.startup();

  Serial.println("THSM boot");
  delay(AppConfig::DhtPowerOnDelayMs);
}

void loop() {
  SensorSample sample;
  DhtRawData raw;
  const ErrorCode sensorError = readSensorWithRetry(sample, raw);
  const uint16_t batteryMv = battery.readMillivolts();
  const ErrorCode frameError = sensorError;

  char frame[96];
  buildFrame(frame, sizeof(frame), sequenceNumber++, sample, batteryMv, frameError);

  bool sent = true;
  if constexpr (AppConfig::LoraEnabled) {
    if constexpr (AppConfig::LoraPingEnabled) {
      char ping[32];
      snprintf(ping, sizeof(ping), "PING,%lu", static_cast<unsigned long>(sequenceNumber));
      const bool pingSent = lora.sendLine(ping);
      Serial.print("LORA,PING,");
      Serial.println(pingSent ? "OK" : "FAIL");
    }

    sent = lora.sendLine(frame);
    Serial.print("LORA,TX,");
    Serial.println(sent ? "OK" : "FAIL");
  }
  Serial.println(frame);
  printRawDhtData(raw, sensorError);

  if (!sent) {
    led.loraError();
  } else {
    led.success();
  }

  waitWithLoraRx(AppConfig::SampleIntervalMs);
}
