// shared_values.cpp - the values that several files share, and one small helper.
//
// This file creates each shared value once. car.h tells the other files that they exist.
// Change this file when you want to: add a new shared value (copy a line here, then copy its "extern" line in car.h).
//
// Everything starts in the SAFE state: stopped, braking, power off, nobody driving.

#include "car.h"

int leftSliderPercent = 0;
int rightSliderPercent = 0;
int leftTargetPercent = 0;
int rightTargetPercent = 0;
int leftOutputPercent = 0;
int rightOutputPercent = 0;
bool brakeRequested = true;
bool slidersMustReturnToZero = true;
int maxSpeedPercent = DEFAULT_MAX_SPEED_PERCENT;
int powerState = POWER_STATE_OFF;
int driverClientNumber = NO_DRIVER;
unsigned long lastDriveMessageTime = 0;

// Squeezes a number so it is never smaller than lowest or bigger than highest.
int keepInRange(int value, int lowest, int highest) {
  if (value < lowest) {
    return lowest;
  }
  if (value > highest) {
    return highest;
  }
  return value;
}
