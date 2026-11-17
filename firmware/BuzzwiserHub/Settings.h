#pragma once

#include <Arduino.h>

namespace settings {
constexpr uint32_t reportIntervalMs = 5000;
constexpr uint32_t gpsBaud = 9600;

// The default receives GPS TX on J9 pin 2. J10 power and ground still supply the GPS.
// GPIO3 on J10 also connects to the DevKit's USB-UART bridge. See the wiring guide.
constexpr bool gpsUsesJ10Data = false;

// The Gerber-built Revision A uses GPIO33. Disable for the source drawing,
// whose battery-divider control is wired to the input-only VN/GPIO39.
constexpr bool revisionABatterySense = true;

constexpr bool loadCellEnabled = true;
constexpr int32_t emptyScaleCounts = 0;
constexpr double countsPerKg = 0.0;  // Set both calibration values to enable kilograms.

// J12 accepts a standard I2S digital microphone, with L/R set to the selected slot.
constexpr bool microphoneEnabled = false;
constexpr bool microphoneUsesRightSlot = false;
}

namespace pins {
constexpr uint8_t sensorPower = 13;
constexpr uint8_t gpsPower = 12;
constexpr uint8_t sda = 21;
constexpr uint8_t scl = 22;
constexpr uint8_t loadData = 35;
constexpr uint8_t loadClock = 32;
constexpr uint8_t batterySense = 36;
constexpr uint8_t batteryEnable = 33;
constexpr uint8_t solarSense = 34;
constexpr uint8_t gpsRx = settings::gpsUsesJ10Data ? 3 : 16;
constexpr uint8_t telemetryTx = 17;
constexpr uint8_t pause = 4;
constexpr uint8_t micClock = 19;
constexpr uint8_t micWordSelect = 5;
constexpr uint8_t micData = 18;
}
