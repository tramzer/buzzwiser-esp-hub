#pragma once

struct SensorReadings {
  float temperatureC;
  float humidityPct;
  float solarV;
  float batteryV;
  double loadCounts;
  double massKg;
  double micRmsFs;
};

void beginSensors();
void pollSensors();
SensorReadings readSensors();
void resetSampleWindow();
