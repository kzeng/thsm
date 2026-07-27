#include "status_led.h"

void StatusLed::begin() {
  pinMode(pin_, OUTPUT);
  digitalWrite(pin_, HIGH);
}

void StatusLed::startup() {
  flash(3, 80, 80);
}

void StatusLed::success() {
  flash(1, 60, 20);
}

void StatusLed::sensorError() {
  flash(2, 250, 250);
}

void StatusLed::loraError() {
  flash(3, 250, 250);
}

void StatusLed::batteryLow() {
  flash(1, 700, 100);
}

void StatusLed::flash(uint8_t count, uint16_t onMs, uint16_t offMs) {
  for (uint8_t i = 0; i < count; ++i) {
    digitalWrite(pin_, LOW);
    delay(onMs);
    digitalWrite(pin_, HIGH);
    delay(offMs);
  }
}

