#pragma once
#include "Arduino.h"
class Adafruit_SHT31 {
public:
  bool begin(uint8_t) { ++fake::shtBegins; return fake::shtPresent; }
  bool readBoth(float* temperature, float* humidity) {
    if (!fake::shtPresent || !fake::shtReadOk) return false;
    *temperature = fake::temperature;
    *humidity = fake::humidity;
    return true;
  }
};
