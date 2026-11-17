#include "Settings.h"
#include "Sensors.h"
#include <Adafruit_SHT31.h>
#include <ESP_I2S.h>
#include <Wire.h>
#include <cmath>

namespace {
Adafruit_SHT31 sht;
bool shtReady = false;
portMUX_TYPE scaleClockLock = portMUX_INITIALIZER_UNLOCKED;
int64_t loadSum = 0;
uint32_t loadSamples = 0;

I2SClass mic;
bool micStarted = false;
double audioSum = 0;
double audioSquares = 0;
uint32_t audioSamples = 0;

void pollLoadCell() {
  if (digitalRead(pins::loadData) != LOW) return;

  uint32_t bits = 0;
  // HX711 powers down if PD_SCK stays high for 60 us. Keep preemption out of the burst.
  portENTER_CRITICAL(&scaleClockLock);
  for (int i = 0; i < 24; ++i) {
    digitalWrite(pins::loadClock, HIGH);
    delayMicroseconds(1);
    bits = (bits << 1) | digitalRead(pins::loadData);
    digitalWrite(pins::loadClock, LOW);
    delayMicroseconds(1);
  }
  digitalWrite(pins::loadClock, HIGH);  // Pulse 25 selects channel A, gain 128.
  delayMicroseconds(1);
  digitalWrite(pins::loadClock, LOW);
  delayMicroseconds(1);
  const bool conversionComplete = digitalRead(pins::loadData) == HIGH;
  portEXIT_CRITICAL(&scaleClockLock);

  // DOUT should return high after pulse 25. The two end codes indicate saturation.
  if (!conversionComplete || bits == 0x800000 || bits == 0x7fffff) return;
  int32_t counts = static_cast<int32_t>(bits);
  if (bits & 0x800000) counts -= 0x1000000;
  loadSum += counts;
  ++loadSamples;
}

void pollMicrophone() {
  // The ESP32 clocks both 32-bit slots. Select the slot matching the mic's L/R strap.
  int32_t frames[64][2];
  const size_t bytes = mic.readBytes(reinterpret_cast<char*>(frames), sizeof(frames));
  const size_t count = bytes / sizeof(frames[0]);
  const int channel = settings::microphoneUsesRightSlot ? 1 : 0;
  for (size_t i = 0; i < count; ++i) {
    // A 24-bit I2S sample is left-aligned. Ignore the undriven low eight bits.
    const double value = (frames[i][channel] >> 8) / 8388608.0;
    audioSum += value;
    audioSquares += value * value;
  }
  audioSamples += count;
}

float readDividedVolts(uint8_t pin, float dividerRatio) {
  analogReadMilliVolts(pin);  // Discard the first conversion after changing ADC channels.
  uint32_t totalMv = 0;
  for (int i = 0; i < 8; ++i) totalMv += analogReadMilliVolts(pin);
  return totalMv * dividerRatio / 8000.0f;
}
}

void beginSensors() {
  pinMode(pins::sensorPower, OUTPUT);
  digitalWrite(pins::sensorPower, LOW);
  pinMode(pins::gpsPower, OUTPUT);
  digitalWrite(pins::gpsPower, LOW);
  delay(20);
  Wire.begin(pins::sda, pins::scl, 100000);
  Wire.setTimeOut(50);

  if (settings::loadCellEnabled) {
    pinMode(pins::loadData, INPUT);  // GPIO35 has no internal pull-up.
    pinMode(pins::loadClock, OUTPUT);
    // EN can reset the ESP32 while the HX711 stays powered, even mid-transfer.
    // A >60 us high pulse resets its serial state and restores channel A/gain 128.
    digitalWrite(pins::loadClock, HIGH);
    delayMicroseconds(80);
    digitalWrite(pins::loadClock, LOW);
  }
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  if (settings::revisionABatterySense) {
    pinMode(pins::batteryEnable, OUTPUT);
    digitalWrite(pins::batteryEnable, LOW);
  }
  if (settings::microphoneEnabled) {
    mic.setPins(pins::micClock, pins::micWordSelect, -1, pins::micData);
    mic.setTimeout(25);
    micStarted = mic.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO);
  }
}

void pollSensors() {
  if (settings::loadCellEnabled) pollLoadCell();
  if (micStarted) pollMicrophone();
}

SensorReadings readSensors() {
  SensorReadings r = {NAN, NAN, NAN, NAN, NAN, NAN, NAN};
  if (!shtReady) shtReady = sht.begin(0x44);
  if (shtReady) shtReady = sht.readBoth(&r.temperatureC, &r.humidityPct);

  r.solarV = readDividedVolts(pins::solarSense, 3.0f);
  if (settings::revisionABatterySense) {
    digitalWrite(pins::batteryEnable, HIGH);
    delay(10);  // Allow the divider's 100 nF capacitor to settle.
    r.batteryV = readDividedVolts(pins::batterySense, 1.5f);
    digitalWrite(pins::batteryEnable, LOW);
  }
  if (loadSamples) {
    r.loadCounts = static_cast<double>(loadSum) / loadSamples;
    if (settings::countsPerKg != 0.0) {
      r.massKg = (r.loadCounts - settings::emptyScaleCounts) / settings::countsPerKg;
    }
  }
  if (audioSamples) {
    const double mean = audioSum / audioSamples;
    const double variance = audioSquares / audioSamples - mean * mean;
    r.micRmsFs = sqrt(fmax(0.0, variance));
  }
  return r;
}

void resetSampleWindow() {
  loadSum = 0;
  loadSamples = 0;
  audioSum = 0;
  audioSquares = 0;
  audioSamples = 0;
}
