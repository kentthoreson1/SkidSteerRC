// power.cpp - POWER ON / POWER OFF: the contactors, the precharge, and the E-stop.
//
// Motor power goes through two switches: K2 (precharge, slow and gentle) and K1 (main, strong).
// Power ON steps:  K2 closes -> wait for the voltage to rise -> K1 closes -> wait a moment -> K2 opens -> ON.
// Change this file when you want to: change the power on steps or the status LED blinking.
//
// The motors may only move in the ON state. In test mode no contactor is switched, the E-stop is ignored and the
// battery voltage is pretended, so nothing can move.

#include "car.h"

// millis() when POWER ON started (used for the "voltage did not rise in time" check).
unsigned long prechargeStartTime = 0;

// true once K1 has closed and we are waiting a moment before K2 opens.
bool mainContactorClosed = false;

// millis() when K1 closed.
unsigned long mainContactorClosedTime = 0;

// Last time the status LED flipped, and what it is doing now.
unsigned long lastLedFlipTime = 0;
bool statusLedIsOn = false;

// Sets the contactor pins as outputs, both OPEN. Everything starts OFF.
void setupPower() {
  pinMode(MAIN_CONTACTOR_PIN, OUTPUT);
  digitalWrite(MAIN_CONTACTOR_PIN, LOW);
  pinMode(PRECHARGE_RELAY_PIN, OUTPUT);
  digitalWrite(PRECHARGE_RELAY_PIN, LOW);

  // The E-stop wire has its own resistors on the car, so no pull-up or pull-down is needed here.
  pinMode(ESTOP_SENSE_PIN, INPUT);

  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);

  powerState = POWER_STATE_OFF;
  Serial.println("Power: OFF");
}

// Opens both contactors (K1 and K2). No power can reach the motors.
void openBothContactors() {
  digitalWrite(MAIN_CONTACTOR_PIN, LOW);
  digitalWrite(PRECHARGE_RELAY_PIN, LOW);
  mainContactorClosed = false;
}

// true if the hardware E-stop is pressed (the sense pin reads LOW). Ignored in test mode.
bool isEstopPressed() {
  if (TEST_MODE) {
    return false;
  }
  return digitalRead(ESTOP_SENSE_PIN) == LOW;
}

// true only when the power is fully ON. This is the only state where the motors may move.
bool isPowerOn() {
  return powerState == POWER_STATE_ON;
}

// The state as a word, for the phone: "OFF", "STARTING", "ON", "ERROR" or "ESTOP".
String getPowerStateName() {
  switch (powerState) {
    case POWER_STATE_PRECHARGE:
      return "STARTING";
    case POWER_STATE_ON:
      return "ON";
    case POWER_STATE_ERROR:
      return "ERROR";
    case POWER_STATE_ESTOP:
      return "ESTOP";
    default:
      return "OFF";
  }
}

// The driver pressed POWER ON. It only starts from OFF, and never while the E-stop is pressed.
void requestPowerOn() {
  if (isEstopPressed()) {
    Serial.println("Power ON refused: E-stop is pressed");
    return;
  }
  if (powerState != POWER_STATE_OFF) {
    Serial.println("Power ON ignored: the car is not in the OFF state");
    return;
  }

  Serial.println("Power: OFF -> STARTING");
  powerState = POWER_STATE_PRECHARGE;
  prechargeStartTime = millis();
  mainContactorClosed = false;

  if (!TEST_MODE) {
    digitalWrite(PRECHARGE_RELAY_PIN, HIGH);   // K2 closes: the motor controller charges slowly
  }
}

// Power off. Brakes the motors FIRST, then opens the contactors. Also resets an ERROR.
void requestPowerOff() {
  brakeAllMotors();
  openBothContactors();

  if (isEstopPressed()) {
    powerState = POWER_STATE_ESTOP;
  } else {
    powerState = POWER_STATE_OFF;
  }
  Serial.println("Power: OFF");
}

// While STARTING: waits for the voltage, then closes K1, then opens K2 and goes ON.
void updatePrecharge() {
  if (mainContactorClosed) {
    // K1 is closed. After a short overlap K2 can let go and we are ON.
    if (millis() - mainContactorClosedTime >= CONTACTOR_OVERLAP_MS) {
      digitalWrite(PRECHARGE_RELAY_PIN, LOW);
      powerState = POWER_STATE_ON;
      slidersMustReturnToZero = true;
      Serial.println("Power: STARTING -> ON");
    }
    return;
  }

  if (readBatteryVolts() >= PRECHARGE_DONE_VOLTS) {
    if (!TEST_MODE) {
      digitalWrite(MAIN_CONTACTOR_PIN, HIGH);   // K1 closes
    }
    mainContactorClosed = true;
    mainContactorClosedTime = millis();
    return;
  }

  if (millis() - prechargeStartTime > PRECHARGE_TIME_LIMIT_MS) {
    openBothContactors();
    powerState = POWER_STATE_ERROR;
    Serial.println("Power: STARTING -> ERROR (the voltage did not rise in time)");
  }
}

// Watches the E-stop, then runs the power on steps. Call every loop.
void updatePowerSequence() {
  if (isEstopPressed()) {
    if (powerState != POWER_STATE_ESTOP) {
      brakeAllMotors();
      openBothContactors();
      powerState = POWER_STATE_ESTOP;
      Serial.println("E-STOP pressed - braking, power off");
    }
    return;
  }

  if (powerState == POWER_STATE_ESTOP) {
    powerState = POWER_STATE_OFF;
    Serial.println("E-stop released. Power: OFF");
  }

  if (powerState == POWER_STATE_PRECHARGE) {
    updatePrecharge();
  }
}

// Blinks the status LED: solid = ON, slow blink = OFF, fast blink = STARTING, ERROR or ESTOP.
void updateStatusLed() {
  if (powerState == POWER_STATE_ON) {
    digitalWrite(STATUS_LED_PIN, HIGH);
    return;
  }

  int blinkTimeMs = LED_FAST_BLINK_MS;
  if (powerState == POWER_STATE_OFF) {
    blinkTimeMs = LED_SLOW_BLINK_MS;
  }

  if (millis() - lastLedFlipTime >= blinkTimeMs) {
    lastLedFlipTime = millis();
    statusLedIsOn = !statusLedIsOn;
    digitalWrite(STATUS_LED_PIN, statusLedIsOn);
  }
}
