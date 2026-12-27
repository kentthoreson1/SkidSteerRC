// motors.cpp - turns speed numbers into signals for the motor controller.
//
// The path from slider to motor:  slider -> dead zone -> safety check -> max speed limit -> gentle speed-up -> pins.
// All speeds are whole-number percents from -100 (full reverse) to +100 (full forward).
// Change this file when you want to: change how speed-up feels, the dead zone, or how speeds become pin signals.
//
// RULES (see AGENTS.md section 2):
//  - Only setOneMotor() writes the motor pins. It never makes A1 and A2 both 1, and never goes above 98 % duty.
//  - Stopping is never ramped or delayed. Only speeding up is ramped.
//  - The max speed limit is applied here, on the car, and not only in the web page.

#include "car.h"

// For each side: which way it last moved (+1, -1, or 0) and when. Used for the direction-change pause.
int leftLastDirection = 0;
int rightLastDirection = 0;
unsigned long leftLastMovingTime = 0;
unsigned long rightLastMovingTime = 0;

// The last test-mode message for each side, so the Serial Monitor only prints when something changes.
String lastLeftTestMessage = "";
String lastRightTestMessage = "";

// When the motor speeds were last worked out.
unsigned long lastMotorUpdateTime = 0;

// Sets the motor pins and the PWM. Both motors start BRAKED.
void setupMotors() {
  pinMode(LEFT_A1_PIN, OUTPUT);
  pinMode(LEFT_A2_PIN, OUTPUT);
  pinMode(RIGHT_B1_PIN, OUTPUT);
  pinMode(RIGHT_B2_PIN, OUTPUT);
  digitalWrite(LEFT_A1_PIN, LOW);
  digitalWrite(LEFT_A2_PIN, LOW);
  digitalWrite(RIGHT_B1_PIN, LOW);
  digitalWrite(RIGHT_B2_PIN, LOW);

  // Each side gets its own PWM channel. ledcSetup picks the speed of the signal, ledcAttachPin picks the pin.
  ledcSetup(LEFT_PWM_CHANNEL, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);
  ledcAttachPin(LEFT_PWM_PIN, LEFT_PWM_CHANNEL);
  ledcWrite(LEFT_PWM_CHANNEL, 0);
  ledcSetup(RIGHT_PWM_CHANNEL, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);
  ledcAttachPin(RIGHT_PWM_PIN, RIGHT_PWM_CHANNEL);
  ledcWrite(RIGHT_PWM_CHANNEL, 0);

  brakeAllMotors();
  if (TEST_MODE) {
    Serial.println("TEST MODE is ON: the motors will NOT move. Commands are printed here instead.");
  } else {
    Serial.println("TEST MODE is OFF: the motors can really move!");
  }
}

// +1 for forward, -1 for reverse, 0 for stopped.
int getDirection(int speedPercent) {
  if (speedPercent > 0) {
    return 1;
  }
  if (speedPercent < 0) {
    return -1;
  }
  return 0;
}

// Slider values closer to 0 than DEAD_ZONE_PERCENT count as 0.
int applyDeadZone(int sliderPercent) {
  if (abs(sliderPercent) < DEAD_ZONE_PERCENT) {
    return 0;
  }
  return sliderPercent;
}

// Shrinks the speed by the saved max speed. With max speed 30, a slider at 80 gives 80 x 30 / 100 = 24.
// This is the max speed limit (safety rule). It must stay here, on the car.
int applyMaxSpeed(int sliderPercent) {
  int limitedPercent = sliderPercent * maxSpeedPercent / 100;
  return limitedPercent;
}

// Works out the next output speed for one side.
// - Stopping and slowing down happen at once.
// - Speeding up goes up a little bit at a time (RAMP_PERCENT_PER_STEP).
// - Switching between forward and reverse rests at zero for DIRECTION_CHANGE_PAUSE_MS first.
int calculateRampedSpeed(int targetPercent, int currentPercent, int lastDirection, unsigned long lastMovingTime) {
  // Stopping is never delayed.
  if (targetPercent == 0) {
    return 0;
  }

  int wantedDirection = getDirection(targetPercent);

  // Changing direction: rest at zero until the pause is over.
  if (lastDirection != 0 && wantedDirection != lastDirection) {
    if (millis() - lastMovingTime < DIRECTION_CHANGE_PAUSE_MS) {
      return 0;
    }
  }

  // Slowing down (or staying the same) is immediate.
  if (getDirection(currentPercent) == wantedDirection && abs(targetPercent) <= abs(currentPercent)) {
    return targetPercent;
  }

  // Speeding up: start from the current speed, or from 0 if we were stopped or going the other way.
  int startPercent = currentPercent;
  if (getDirection(currentPercent) != wantedDirection) {
    startPercent = 0;
  }

  int newPercent;
  if (wantedDirection > 0) {
    newPercent = startPercent + RAMP_PERCENT_PER_STEP;
    if (newPercent > targetPercent) {
      newPercent = targetPercent;
    }
  } else {
    newPercent = startPercent - RAMP_PERCENT_PER_STEP;
    if (newPercent < targetPercent) {
      newPercent = targetPercent;
    }
  }
  return newPercent;
}

// Remembers which way the left side is moving, and when.
void rememberLeftDirection() {
  if (leftOutputPercent != 0) {
    leftLastDirection = getDirection(leftOutputPercent);
    leftLastMovingTime = millis();
  }
}

// Remembers which way the right side is moving, and when.
void rememberRightDirection() {
  if (rightOutputPercent != 0) {
    rightLastDirection = getDirection(rightOutputPercent);
    rightLastMovingTime = millis();
  }
}

// Works out the left output speed from the left target.
void updateLeftSide() {
  leftOutputPercent = calculateRampedSpeed(leftTargetPercent, leftOutputPercent, leftLastDirection, leftLastMovingTime);
  rememberLeftDirection();
}

// Works out the right output speed from the right target.
void updateRightSide() {
  rightOutputPercent = calculateRampedSpeed(rightTargetPercent, rightOutputPercent, rightLastDirection, rightLastMovingTime);
  rememberRightDirection();
}

// true once every MOTOR_UPDATE_MS (20 ms). The loop uses this to run the motor steps 50 times a second.
bool isTimeToUpdateMotors() {
  if (millis() - lastMotorUpdateTime >= MOTOR_UPDATE_MS) {
    lastMotorUpdateTime = millis();
    return true;
  }
  return false;
}

// Decides what each side should do. Order: safety check -> dead zone -> max speed limit -> gentle speed-up.
void calculateMotorTargets() {
  // Safety check: motors may only move when power is ON and the phone is still sending drive messages.
  bool carMayDrive = isPowerOn() && driveMessagesAreFresh();
  if (!carMayDrive) {
    brakeRequested = true;
    slidersMustReturnToZero = true;
    leftTargetPercent = 0;
    rightTargetPercent = 0;
    leftOutputPercent = 0;
    rightOutputPercent = 0;
    return;
  }
  brakeRequested = false;

  // Dead zone: tiny slider movements count as 0.
  int leftWantedPercent = applyDeadZone(leftSliderPercent);
  int rightWantedPercent = applyDeadZone(rightSliderPercent);

  // After power on or a brake, the driver must let go of both sliders once before the car moves.
  if (slidersMustReturnToZero) {
    if (leftWantedPercent == 0 && rightWantedPercent == 0) {
      slidersMustReturnToZero = false;
    } else {
      leftWantedPercent = 0;
      rightWantedPercent = 0;
    }
  }

  // Max speed limit, applied on the car.
  leftTargetPercent = applyMaxSpeed(leftWantedPercent);
  rightTargetPercent = applyMaxSpeed(rightWantedPercent);

  // Ramp: speed up gently, stop at once.
  updateLeftSide();
  updateRightSide();
}

// Sends the speeds to the motor controller. Brake wins over everything. Speed 0 while not braking = coast.
void driveMotors() {
  if (brakeRequested) {
    setOneMotor(true, 0, true);
    setOneMotor(false, 0, true);
  } else {
    setOneMotor(true, leftOutputPercent, false);
    setOneMotor(false, rightOutputPercent, false);
  }
}

// Brakes both motors right now, forgets all speeds, and makes the driver let go of the sliders again.
void brakeAllMotors() {
  leftSliderPercent = 0;
  rightSliderPercent = 0;
  leftTargetPercent = 0;
  rightTargetPercent = 0;
  leftOutputPercent = 0;
  rightOutputPercent = 0;
  brakeRequested = true;
  slidersMustReturnToZero = true;

  setOneMotor(true, 0, true);
  setOneMotor(false, 0, true);
}

// Makes the words for the Serial Monitor, like "forward 24 percent", "reverse 10 percent", "brake" or "coast".
String describeMotorCommand(int speedPercent, bool useBrake) {
  if (useBrake) {
    return "brake";
  }
  if (speedPercent > 0) {
    return "forward " + String(speedPercent) + " percent";
  }
  if (speedPercent < 0) {
    return "reverse " + String(-speedPercent) + " percent";
  }
  return "coast";
}

// THE ONLY FUNCTION THAT WRITES THE MOTOR PINS.
// useBrake = true: A1 = 0, A2 = 0, duty 0.  Speed 0 without brake = coast: A1 = 1, A2 = 0, duty 0.
// Positive speed = forward (A1 = 1, A2 = 0). Negative = reverse (A1 = 0, A2 = 1).
// A1 and A2 are NEVER both 1, not even for a moment: the pin that goes to 0 is always written first.
// The duty is never above MAX_DUTY_PERCENT. In test mode the pins stay braked and the command is printed.
void setOneMotor(bool isLeftMotor, int speedPercent, bool useBrake) {
  int pwmChannel = RIGHT_PWM_CHANNEL;
  int pinOne = RIGHT_B1_PIN;
  int pinTwo = RIGHT_B2_PIN;
  bool isReversed = RIGHT_MOTOR_REVERSED;
  if (isLeftMotor) {
    pwmChannel = LEFT_PWM_CHANNEL;
    pinOne = LEFT_A1_PIN;
    pinTwo = LEFT_A2_PIN;
    isReversed = LEFT_MOTOR_REVERSED;
  }

  // Flip the direction for a motor that is wired the other way round.
  int directedPercent = speedPercent;
  if (isReversed) {
    directedPercent = -speedPercent;
  }

  // Work out what the pins should be.
  bool pinOneHigh = false;
  bool pinTwoHigh = false;
  int dutyPercent = 0;
  if (useBrake) {
    pinOneHigh = false;
    pinTwoHigh = false;
  } else if (directedPercent > 0) {
    pinOneHigh = true;
    dutyPercent = directedPercent;
  } else if (directedPercent < 0) {
    pinTwoHigh = true;
    dutyPercent = -directedPercent;
  } else {
    pinOneHigh = true;   // coast: forward with 0 percent duty
  }
  dutyPercent = keepInRange(dutyPercent, 0, MAX_DUTY_PERCENT);

  // Test mode: nothing moves. Print what we WOULD do, then hold the pins in brake.
  if (TEST_MODE) {
    String message = describeMotorCommand(speedPercent, useBrake);
    if (isLeftMotor && message != lastLeftTestMessage) {
      lastLeftTestMessage = message;
      Serial.println("Left motor: " + message);
    }
    if (!isLeftMotor && message != lastRightTestMessage) {
      lastRightTestMessage = message;
      Serial.println("Right motor: " + message);
    }
    pinOneHigh = false;
    pinTwoHigh = false;
    dutyPercent = 0;
  }

  int dutyValue = dutyPercent * PWM_MAX_VALUE / 100;

  // Slowing to zero: cut the power first, then set the direction pins.
  if (dutyValue == 0) {
    ledcWrite(pwmChannel, 0);
  }

  // Write the pin that goes LOW first, so A1 and A2 are never both HIGH.
  if (pinOneHigh) {
    digitalWrite(pinTwo, LOW);
    digitalWrite(pinOne, HIGH);
  } else if (pinTwoHigh) {
    digitalWrite(pinOne, LOW);
    digitalWrite(pinTwo, HIGH);
  } else {
    digitalWrite(pinOne, LOW);
    digitalWrite(pinTwo, LOW);
  }

  // Speeding up: the direction pins are set, now give it power.
  if (dutyValue > 0) {
    ledcWrite(pwmChannel, dutyValue);
  }
}
