#pragma once

#include <stdint.h>

struct SensorSample {
  int16_t temperatureX10 = 0;
  int16_t humidityX10 = 0;
};

