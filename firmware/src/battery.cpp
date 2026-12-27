// battery.cpp - reads the battery voltage.
//
// The motor controller has a "voltage detect" output. It goes through a resistor divider to ESP32 pin 35.
// Change this file when you want to: change how the voltage is measured. To fix a wrong reading, change
// BATTERY_VOLTAGE_SCALE in config.h instead.

#include "car.h"

// Returns the battery voltage in volts.
// In test mode it returns a pretend voltage so the car can be tried without a battery.
float readBatteryVolts() {
  if (TEST_MODE) {
    return TEST_MODE_BATTERY_VOLTS;
  }

  // Add up several readings, then divide, so the number does not jump around.
  int totalMillivolts = 0;
  for (int sampleNumber = 0; sampleNumber < BATTERY_SAMPLES; sampleNumber++) {
    totalMillivolts = totalMillivolts + analogReadMilliVolts(VOLTAGE_SENSE_PIN);
  }
  int averageMillivolts = totalMillivolts / BATTERY_SAMPLES;

  float pinVolts = averageMillivolts / 1000.0;
  float batteryVolts = pinVolts * BATTERY_VOLTAGE_SCALE;
  return batteryVolts;
}
