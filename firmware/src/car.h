// car.h - the table of contents of the whole program.
//
// Every .cpp file includes this one file. It lists every function ("these exist") and every value the files share.
// Change this file when you want to: add a new function (add one line below) or add a new shared value.
// Function names here are also used in docs/software-guide.md, so do not rename them without fixing the guide.

#ifndef CAR_H
#define CAR_H

#include <Arduino.h>
#include "config.h"
#include "pins.h"

// ---------------------------------------------------------------------------------------------------------------
// Power states (what the contactors are doing)
// ---------------------------------------------------------------------------------------------------------------
const int POWER_STATE_OFF = 0;          // Motor power is off. The car boots in this state.
const int POWER_STATE_PRECHARGE = 1;    // Starting up: charging the motor controller slowly. Shown as "STARTING".
const int POWER_STATE_ON = 2;           // Motor power is on. This is the ONLY state where the motors may move.
const int POWER_STATE_ERROR = 3;        // The voltage did not rise. Press POWER OFF to reset.
const int POWER_STATE_ESTOP = 4;        // The hardware E-stop is pressed.

// Means "nobody is driving" in driverClientNumber.
const int NO_DRIVER = -1;

// ---------------------------------------------------------------------------------------------------------------
// Values shared between files (they live in shared_values.cpp)
// ---------------------------------------------------------------------------------------------------------------
extern int leftSliderPercent;              // What the phone's left slider says, -100 to +100
extern int rightSliderPercent;             // What the phone's right slider says, -100 to +100
extern int leftTargetPercent;              // Left speed wanted after the safety checks and the max speed limit
extern int rightTargetPercent;             // Right speed wanted after the safety checks and the max speed limit
extern int leftOutputPercent;              // Left speed really sent to the motor (after the gentle speed-up)
extern int rightOutputPercent;             // Right speed really sent to the motor (after the gentle speed-up)
extern bool brakeRequested;                // true = brake both motors. false = free to drive (or coast at 0)
extern bool slidersMustReturnToZero;       // true = ignore the sliders until both have been let go
extern int maxSpeedPercent;                // The saved max speed, 10 to 100
extern int powerState;                     // One of the POWER_STATE_ numbers above
extern int driverClientNumber;             // Which WebSocket connection is driving, or NO_DRIVER
extern unsigned long lastDriveMessageTime; // millis() when the last D message arrived

// ---------------------------------------------------------------------------------------------------------------
// shared_values.cpp
// ---------------------------------------------------------------------------------------------------------------
int keepInRange(int value, int lowest, int highest);   // Squeezes a number so it is between lowest and highest

// ---------------------------------------------------------------------------------------------------------------
// network.cpp - Wi-Fi hotspot, WebSocket, messages to and from the phone
// ---------------------------------------------------------------------------------------------------------------
void startWifiHotspot();                   // Makes the car's own Wi-Fi network
void startWebSocket();                     // Starts listening for the phone's sliders
void readMessagesFromPhone();              // Listens for messages (call every loop)
void handleDriveMessage(String message);   // "D,left,right": moves the sliders
void handlePowerMessage(String message);   // "P,1" or "P,0": power on / off
void handleSettingsMessage(String message);// "S,maxSpeed": saves the max speed
void sendStatusToPhone();                  // Tells the driver about power, battery and max speed (4 times a second)
void handleTextMessage(int clientNumber, String message);   // Sends a message to the right handler
void handlePhoneConnected(int clientNumber);                // A phone joined: driver or BUSY
void handlePhoneDisconnected(int clientNumber);             // A phone left: if it was the driver, stop
void sendBusyMessage(int clientNumber);    // Tells a phone "someone else is driving"
bool isWholeNumber(String text);           // Is this text a whole number like 50 or -30?

// ---------------------------------------------------------------------------------------------------------------
// captive_portal.cpp - web server, and the trick that opens the drive page by itself
// ---------------------------------------------------------------------------------------------------------------
void startWebServer();                     // Starts the web server that gives out the drive page
void startCaptivePortal();                 // Makes every web address lead to the drive page
void handleWebRequests();                  // Answers waiting web page and DNS requests (call every loop)
void sendDrivePage();                      // Sends the drive page to the phone
void redirectToDrivePage();                // Sends the phone to http://<car address>/
void sendNoIcon();                         // Answers the browser's request for a tab icon with "no icon"

// ---------------------------------------------------------------------------------------------------------------
// safety.cpp - timeouts and emergency stop
// ---------------------------------------------------------------------------------------------------------------
void startWatchdog();                      // Turns on the "restart if stuck" watchdog
void feedWatchdog();                       // Tells the watchdog "I am still running" (call every loop)
void checkForLostConnection();             // Brakes if the phone went quiet. Frees the driver slot if it stays quiet
bool driveMessagesAreFresh();              // true if a D message arrived within CONNECTION_TIMEOUT_MS
void stopEverything();                     // Brake both motors and turn the power off
void freeDriverSlot();                     // Nobody is driving any more

// ---------------------------------------------------------------------------------------------------------------
// power.cpp - POWER ON / POWER OFF and the contactors
// ---------------------------------------------------------------------------------------------------------------
void setupPower();                         // Sets the contactor pins. Everything starts OFF
void requestPowerOn();                     // The driver pressed POWER ON
void requestPowerOff();                    // The driver pressed POWER OFF (or something made us stop)
void updatePowerSequence();                // Runs the power on steps and watches the E-stop (call every loop)
void updatePrecharge();                    // While STARTING: waits for the voltage, then closes K1 and opens K2
bool isPowerOn();                          // true only in the ON state
bool isEstopPressed();                     // true if the hardware E-stop is pressed
String getPowerStateName();                // "OFF", "STARTING", "ON", "ERROR" or "ESTOP"
void openBothContactors();                 // K1 and K2 open = no power to the motors
void updateStatusLed();                    // Blinks the status LED to show the power state

// ---------------------------------------------------------------------------------------------------------------
// motors.cpp - speed numbers to motor controller pins
// ---------------------------------------------------------------------------------------------------------------
void setupMotors();                        // Sets the motor pins and PWM. Both motors start braked
void calculateMotorTargets();              // Slider -> dead zone -> safety -> max speed -> gentle speed-up
void driveMotors();                        // Sends the speeds to the motor controller
void setOneMotor(bool isLeftMotor, int speedPercent, bool useBrake);   // The ONLY function that writes motor pins
void brakeAllMotors();                     // Brakes both motors right now
bool isTimeToUpdateMotors();               // true once every 20 ms: time to work out the motor speeds
String describeMotorCommand(int speedPercent, bool useBrake);   // Words for the Serial Monitor, like "brake"
int applyDeadZone(int sliderPercent);      // Tiny slider values become 0
int applyMaxSpeed(int sliderPercent);      // Shrinks the speed by the max speed setting
int calculateRampedSpeed(int targetPercent, int currentPercent, int lastDirection, unsigned long lastMovingTime);
int getDirection(int speedPercent);        // +1 forward, -1 reverse, 0 stopped
void updateLeftSide();                     // Works out the left output speed
void updateRightSide();                    // Works out the right output speed
void rememberLeftDirection();              // Remembers which way the left side last moved
void rememberRightDirection();             // Remembers which way the right side last moved

// ---------------------------------------------------------------------------------------------------------------
// battery.cpp
// ---------------------------------------------------------------------------------------------------------------
float readBatteryVolts();                  // Battery voltage in volts

// ---------------------------------------------------------------------------------------------------------------
// saved.cpp - remembered after power off
// ---------------------------------------------------------------------------------------------------------------
void loadSavedSettings();                  // Reads the saved max speed (or uses the default)
void saveMaxSpeed(int newMaxSpeedPercent); // Saves a new max speed

#endif
