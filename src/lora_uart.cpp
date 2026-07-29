#include "lora_uart.h"
#include "app_config.h"

void LoraUart::begin(uint32_t baud, uint8_t auxPin, bool auxEnabled) {
  auxPin_ = auxPin;
  auxEnabled_ = auxEnabled;
  if (auxEnabled_) {
    pinMode(auxPin_, INPUT);
  }
  serial_.begin(baud);
}

bool LoraUart::sendLine(const char *line) {
  if (line == nullptr) {
    return false;
  }
  if (!waitReady(AppConfig::LoraReadyTimeoutMs)) {
    return false;
  }

  serial_.print(line);
  serial_.print("\r\n");
  serial_.flush();
  return waitReady(AppConfig::LoraReadyTimeoutMs);
}

bool LoraUart::waitReady(uint32_t timeoutMs) const {
  if (!auxEnabled_) {
    return true;
  }

  const uint32_t start = millis();
  while (digitalRead(auxPin_) == HIGH) {
    if (millis() - start >= timeoutMs) {
      return false;
    }
    delay(1);
  }
  return true;
}
