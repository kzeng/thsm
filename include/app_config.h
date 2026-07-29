#pragma once

#include <Arduino.h>

namespace AppConfig {

constexpr const char *DeviceId = "THSM-0001";
constexpr uint32_t SampleIntervalMs = 5000;
constexpr bool LoraEnabled = true;
constexpr bool DhtRawDebugEnabled = true;

constexpr uint8_t DhtPin = PB12;
constexpr uint8_t StatusLedPin = PC13;
constexpr uint8_t BatteryAdcPin = PA0;
constexpr uint8_t LoraAuxPin = PB15;

constexpr uint32_t DebugBaud = 115200;
constexpr uint32_t LoraBaud = 9600;
constexpr bool LoraAuxEnabled = false;
constexpr bool LoraPingEnabled = false;
constexpr bool LoraDebugRxEnabled = true;
constexpr uint16_t LoraReadyTimeoutMs = 2000;

constexpr uint8_t DhtMaxRetries = 1;
constexpr uint16_t DhtRetryDelayMs = 2000;
constexpr uint16_t DhtPowerOnDelayMs = 2000;
constexpr uint16_t DhtResponseTimeoutUs = 1000;
constexpr uint16_t DhtBitTimeoutUs = 1000;
constexpr uint16_t DhtBitOneThresholdUs = 50;

constexpr bool BatteryAdcEnabled = false;
constexpr uint32_t AdcReferenceMv = 3300;
constexpr uint16_t AdcMax = 4095;
constexpr uint32_t BatteryDividerUpperOhm = 100000;
constexpr uint32_t BatteryDividerLowerOhm = 100000;

}
