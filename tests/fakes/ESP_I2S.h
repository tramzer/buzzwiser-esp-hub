#pragma once
#include "Arduino.h"
constexpr int I2S_MODE_STD = 1, I2S_DATA_BIT_WIDTH_32BIT = 32, I2S_SLOT_MODE_STEREO = 2;
class I2SClass {
public:
  void setPins(int, int, int, int) {}
  void setTimeout(int) {}
  bool begin(int, int, int, int) { return fake::micBeginOk; }
  size_t readBytes(char* destination, size_t capacity) {
    if (fake::audio.empty()) return 0;
    const auto data = fake::audio.front();
    fake::audio.pop_front();
    if (data.size() > capacity) std::abort();
    std::memcpy(destination, data.data(), data.size());
    return data.size();
  }
};
