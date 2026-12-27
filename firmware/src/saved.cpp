// saved.cpp - remembers the max speed after the car is switched off.
//
// The ESP32 has a little memory that keeps its contents without power. The "Preferences" library from the ESP32
// board package reads and writes it.
// Change this file when you want to: save another setting, or change how the saved max speed is checked.

#include <Preferences.h>
#include "car.h"

// The name we use for the max speed inside the saved memory.
const char* SAVED_MAX_SPEED_KEY = "maxSpeed";

// Reads the saved max speed at start-up. If nothing was saved yet, the default from config.h is used.
void loadSavedSettings() {
  Preferences savedMemory;
  savedMemory.begin(SAVED_SETTINGS_NAME.c_str(), true);   // true = only reading
  int loadedMaxSpeed = savedMemory.getInt(SAVED_MAX_SPEED_KEY, DEFAULT_MAX_SPEED_PERCENT);
  savedMemory.end();

  // Never trust what is in memory: keep it between the lowest and highest allowed.
  maxSpeedPercent = keepInRange(loadedMaxSpeed, LOWEST_MAX_SPEED_PERCENT, HIGHEST_MAX_SPEED_PERCENT);

  Serial.print("Max speed loaded: ");
  Serial.print(maxSpeedPercent);
  Serial.println(" percent");
}

// Saves a new max speed (kept between the lowest and highest allowed) and starts using it right away.
void saveMaxSpeed(int newMaxSpeedPercent) {
  maxSpeedPercent = keepInRange(newMaxSpeedPercent, LOWEST_MAX_SPEED_PERCENT, HIGHEST_MAX_SPEED_PERCENT);

  Preferences savedMemory;
  savedMemory.begin(SAVED_SETTINGS_NAME.c_str(), false);   // false = reading and writing
  savedMemory.putInt(SAVED_MAX_SPEED_KEY, maxSpeedPercent);
  savedMemory.end();

  Serial.print("Max speed saved: ");
  Serial.print(maxSpeedPercent);
  Serial.println(" percent");
}
