// safety.cpp - the stopping rules: timeouts, emergency stop, and the watchdog.
//
// This is the "did the phone go quiet?" file. If the phone stops sending drive messages, the car brakes.
// Change this file when you want to: change what happens when the connection is lost.
// Do NOT weaken these rules without the owner's OK (see AGENTS.md section 2).
//
// Rules in this file:
//  - No D message for CONNECTION_TIMEOUT_MS = brake.
//  - No D message for DRIVER_DROP_MS = power off, and the driver slot is freed.
//  - The watchdog restarts the ESP32 if loop() gets stuck.

#include <esp_task_wdt.h>
#include <WebSocketsServer.h>
#include "car.h"

// The WebSocket server lives in network.cpp. We need it here to hang up on a silent phone.
extern WebSocketsServer webSocket;

// true after we have already printed "Connection lost", so we only print it once per loss.
bool connectionLostWasReported = false;

// Turns on the watchdog: if loop() is stuck for WATCHDOG_TIMEOUT_SECONDS, the ESP32 restarts.
// After a restart the pull-down resistors on the wires brake the motors and the contactors are open.
void startWatchdog() {
  esp_task_wdt_init(WATCHDOG_TIMEOUT_SECONDS, true);   // true = restart when the time runs out
  esp_err_t addResult = esp_task_wdt_add(NULL);        // NULL means "watch this program (loop)"
  if (addResult == ESP_OK) {
    Serial.println("Watchdog is on");
  } else {
    Serial.println("WARNING: the watchdog did not start!");
  }
}

// Tells the watchdog "I am still running". loop() calls this every time round.
void feedWatchdog() {
  esp_task_wdt_reset();
}

// true if a D message arrived recently enough (within CONNECTION_TIMEOUT_MS) and someone is driving.
bool driveMessagesAreFresh() {
  if (driverClientNumber == NO_DRIVER) {
    return false;
  }
  return millis() - lastDriveMessageTime <= CONNECTION_TIMEOUT_MS;
}

// Brakes both motors and turns the power off. Used by the STOP button and by every failure.
void stopEverything() {
  brakeAllMotors();
  requestPowerOff();
}

// Nobody is driving any more, so the next phone that connects can drive.
void freeDriverSlot() {
  driverClientNumber = NO_DRIVER;
  connectionLostWasReported = false;
}

// Checks the phone is still talking. Call every loop.
//  - Quiet for CONNECTION_TIMEOUT_MS: brake (once).
//  - Quiet for DRIVER_DROP_MS: power off, hang up, and free the driver slot.
void checkForLostConnection() {
  if (driverClientNumber == NO_DRIVER) {
    return;
  }

  unsigned long quietTime = millis() - lastDriveMessageTime;

  if (quietTime <= CONNECTION_TIMEOUT_MS) {
    connectionLostWasReported = false;   // messages are arriving again
  }

  if (quietTime > CONNECTION_TIMEOUT_MS && !connectionLostWasReported) {
    connectionLostWasReported = true;
    Serial.println("Connection lost - braking");
    brakeAllMotors();
  }

  if (quietTime > DRIVER_DROP_MS) {
    Serial.println("Phone silent for too long - power off, driver slot freed");
    int silentClientNumber = driverClientNumber;
    stopEverything();
    freeDriverSlot();
    webSocket.disconnect(silentClientNumber);
  }
}
