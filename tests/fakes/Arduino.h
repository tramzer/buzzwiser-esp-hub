#pragma once
// Host-only adapters. The ESP32 build uses the real Arduino headers and drivers.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <iomanip>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

using byte = uint8_t;
using std::isfinite;
constexpr int LOW = 0, HIGH = 1, INPUT = 1, OUTPUT = 2, INPUT_PULLUP = 3;
constexpr int SERIAL_8N1 = 0, ADC_11db = 3;
constexpr double TWO_PI = 6.28318530717958647692;
inline double radians(double x) { return x * TWO_PI / 360; }
inline double degrees(double x) { return x * 360 / TWO_PI; }
inline double sq(double x) { return x * x; }
using portMUX_TYPE = int;
#define portMUX_INITIALIZER_UNLOCKED 0
inline void portENTER_CRITICAL(portMUX_TYPE*) {}
inline void portEXIT_CRITICAL(portMUX_TYPE*) {}

namespace fake {
inline uint64_t nowUs = 1000000;
inline std::array<int, 40> levels = [] { std::array<int, 40> v{}; v.fill(HIGH); return v; }();
inline std::array<uint32_t, 40> adcMv{};
struct Write { uint8_t pin; int value; uint64_t us; };
inline std::vector<Write> writes;
inline std::vector<uint8_t> adcReads;
inline std::deque<int> hxBits;
inline bool shtPresent = true, shtReadOk = true, micBeginOk = true;
inline int shtBegins = 0;
inline float temperature = 24.5f, humidity = 61.25f;
inline std::deque<std::vector<char>> audio;
inline void setMs(uint32_t ms) { nowUs = static_cast<uint64_t>(ms) * 1000; }
}

inline uint32_t millis() { return static_cast<uint32_t>(fake::nowUs / 1000); }
inline void delay(uint32_t ms) { fake::nowUs += static_cast<uint64_t>(ms) * 1000; }
inline void delayMicroseconds(uint32_t us) { fake::nowUs += us; }
inline void pinMode(uint8_t, int) {}
inline void digitalWrite(uint8_t pin, int value) {
  fake::levels[pin] = value;
  fake::writes.push_back({pin, value, fake::nowUs});
}
inline int digitalRead(uint8_t pin) {
  if (pin == 35 && !fake::hxBits.empty()) {
    const int bit = fake::hxBits.front();
    fake::hxBits.pop_front();
    return bit;
  }
  return fake::levels[pin];
}
inline void analogReadResolution(int) {}
inline void analogSetAttenuation(int) {}
inline uint32_t analogReadMilliVolts(uint8_t pin) {
  fake::adcReads.push_back(pin);
  return fake::adcMv[pin];
}

class String {
  std::string text_;
public:
  String() = default;
  String(const char* s) : text_(s) {}
  String(double value, unsigned int digits) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(digits) << value;
    text_ = os.str();
  }
  void reserve(size_t n) { text_.reserve(n); }
  String& operator+=(const String& s) { text_ += s.text_; return *this; }
  String& operator+=(const char* s) { text_ += s; return *this; }
  String& operator+=(char c) { text_ += c; return *this; }
  template<class T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
  String& operator+=(T value) { text_ += std::to_string(value); return *this; }
  const std::string& str() const { return text_; }
};

class HardwareSerial {
public:
  std::deque<char> incoming;
  std::vector<std::string> lines;
  bool started = false;
  uint32_t baud = 0;
  int rx = -1, tx = -1;
  size_t rxBuffer = 0, txBuffer = 0;
  size_t setRxBufferSize(size_t n) { return rxBuffer = n; }
  size_t setTxBufferSize(size_t n) { return txBuffer = n; }
  void begin(uint32_t b, int = 0, int r = -1, int t = -1) {
    started = true; baud = b; rx = r; tx = t;
  }
  int available() const { return static_cast<int>(incoming.size()); }
  int read() { const char c = incoming.front(); incoming.pop_front(); return c; }
  void println(const String& s) { lines.push_back(s.str()); }
};
inline HardwareSerial Serial, Serial2;
