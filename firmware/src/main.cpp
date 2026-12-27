// main.cpp - the boss. setup() runs once when the car starts. loop() runs over and over, hundreds of times a second.
//
// Read loop() from top to bottom: it is the whole program in order.
// Change this file when you want to: add a new step to the loop, or start something new in setup().
//
// RULES: never use delay() longer than 5 ms in this program. The loop must keep running so the car can react.
// Use the "has enough time passed?" pattern with millis() instead (see docs/software-guide.md).

#include "car.h"

// Runs once at start-up. The order matters: the safe things (motors braked, power off) come first.
void setup() {
  Serial.begin(SERIAL_SPEED);
  Serial.println();
  Serial.println("SkidSteerRC starting...");

  setupMotors();            // motors braked
  setupPower();             // contactors open, power OFF
  loadSavedSettings();      // the saved max speed
  startWifiHotspot();       // the car's own Wi-Fi
  startWebServer();         // the drive page
  startCaptivePortal();     // the page pops up by itself
  startWebSocket();         // the sliders' live line
  startWatchdog();          // restart if the loop ever gets stuck

  Serial.println("Ready. Join the Wi-Fi and open the drive page.");
}

// Runs forever. Every pass does the same steps in the same order.
void loop() {
  feedWatchdog();                     // 0. tell the watchdog we are still running
  handleWebRequests();                // 1. answer web page requests
  readMessagesFromPhone();            // 2. listen to the phone
  checkForLostConnection();           // 3. is the phone still talking? If not: stop
  updatePowerSequence();              // 4. run the power on steps and watch the E-stop

  if (isTimeToUpdateMotors()) {       // (steps 5 and 6 happen every 20 ms)
    calculateMotorTargets();          // 5. decide what each side should do
    driveMotors();                    // 6. tell the motor controller
  }

  sendStatusToPhone();                // 7. tell the phone how we are doing
  updateStatusLed();                  // 8. blink the status light
}
