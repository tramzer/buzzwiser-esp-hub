#pragma once
struct TwoWire {
  bool begin(int, int, int) { return true; }
  void setTimeOut(int) {}
};
inline TwoWire Wire;
