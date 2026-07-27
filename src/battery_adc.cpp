#include "battery_adc.h"
#include "app_config.h"

void BatteryAdc::begin() {
  if constexpr (AppConfig::BatteryAdcEnabled) {
    pinMode(pin_, INPUT_ANALOG);
  }
}

uint16_t BatteryAdc::readMillivolts() const {
  if constexpr (!AppConfig::BatteryAdcEnabled) {
    return 0;
  }

  const uint32_t raw = analogRead(pin_);
  const uint32_t pinMv = raw * AppConfig::AdcReferenceMv / AppConfig::AdcMax;
  const uint32_t batteryMv = pinMv *
      (AppConfig::BatteryDividerUpperOhm + AppConfig::BatteryDividerLowerOhm) /
      AppConfig::BatteryDividerLowerOhm;
  return static_cast<uint16_t>(batteryMv);
}

