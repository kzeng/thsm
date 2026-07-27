#include "lora_uart.h"

void LoraUart::begin(uint32_t baud) {
  serial_.begin(baud);
}

bool LoraUart::sendLine(const char *line) {
  if (line == nullptr) {
    return false;
  }

  serial_.print(line);
  serial_.print("\r\n");
  serial_.flush();
  return true;
}

