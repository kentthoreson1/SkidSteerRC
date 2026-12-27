// network.cpp - the Wi-Fi hotspot, the WebSocket, and the messages to and from the phone.
//
// The car makes its own Wi-Fi. The phone's web page connects a "WebSocket" (a live two-way line) to the car and
// sends short text messages. The messages are listed in docs/software-architecture.md, section 8:
//   Phone -> car:  D,left,right   P,1 / P,0   X   S,maxSpeed
//   Car -> phone:  T,state,volts,maxSpeed   BUSY
// Change this file when you want to: add a new message, or change how a message is understood.
//
// RULES: only ONE phone drives. Only a WebSocket connection can become the driver (never a web page request).
// Only D messages count as "still alive". The car checks every number it receives.

#include <WiFi.h>
#include <WebSocketsServer.h>
#include "car.h"

// The WebSocket server. It listens on WEBSOCKET_PORT (81).
WebSocketsServer webSocket = WebSocketsServer(WEBSOCKET_PORT);

// When the status message was last sent to the phone.
unsigned long lastStatusSendTime = 0;

// Makes the car's own Wi-Fi network, with the name from config.h (no password if WIFI_PASSWORD is empty).
void startWifiHotspot() {
  WiFi.mode(WIFI_AP);

  // Give the car its fixed address, so the page is always at the same place.
  IPAddress carAddress;
  IPAddress carSubnetMask;
  carAddress.fromString(CAR_IP_ADDRESS.c_str());
  carSubnetMask.fromString(CAR_SUBNET_MASK.c_str());
  WiFi.softAPConfig(carAddress, carAddress, carSubnetMask);

  if (WIFI_PASSWORD.length() == 0) {
    WiFi.softAP(WIFI_NAME.c_str());
  } else {
    WiFi.softAP(WIFI_NAME.c_str(), WIFI_PASSWORD.c_str());
  }

  Serial.print("Wi-Fi hotspot started. Name: ");
  Serial.print(WIFI_NAME);
  Serial.print("  Address: http://");
  Serial.println(WiFi.softAPIP());
}

// This function is called BY THE LIBRARY whenever something happens on the WebSocket (a phone joins, leaves, or
// sends a message). It is the one place in the program where we have to use a "pointer" (the * in uint8_t *)
// and a function that is handed to a library. We copy the message into a normal String straight away.
void handleWebSocketEvent(uint8_t clientNumber, WStype_t eventType, uint8_t * payload, size_t length) {
  if (eventType == WStype_CONNECTED) {
    handlePhoneConnected(clientNumber);
  } else if (eventType == WStype_DISCONNECTED) {
    handlePhoneDisconnected(clientNumber);
  } else if (eventType == WStype_TEXT) {
    if (length > MAX_MESSAGE_LENGTH) {
      return;   // too long to be one of our messages: ignore it
    }
    String message = "";
    for (size_t letterNumber = 0; letterNumber < length; letterNumber++) {
      message = message + (char)payload[letterNumber];
    }
    handleTextMessage(clientNumber, message);
  }
}

// Starts listening for the phone's sliders.
void startWebSocket() {
  webSocket.begin();
  webSocket.onEvent(handleWebSocketEvent);
  Serial.print("WebSocket listening on port ");
  Serial.println(WEBSOCKET_PORT);
}

// Listens for messages from the phone. Call every loop. (The library calls handleWebSocketEvent when one arrives.)
void readMessagesFromPhone() {
  webSocket.loop();
}

// Tells a phone "someone else is driving".
void sendBusyMessage(int clientNumber) {
  String busyMessage = "BUSY";
  webSocket.sendTXT(clientNumber, busyMessage.c_str());
}

// A phone joined. If nobody is driving it becomes the driver. Otherwise it gets BUSY.
void handlePhoneConnected(int clientNumber) {
  if (driverClientNumber == NO_DRIVER) {
    driverClientNumber = clientNumber;
    lastDriveMessageTime = millis();
    Serial.print("Phone connected (number ");
    Serial.print(clientNumber);
    Serial.println(") - it is the driver");
  } else {
    Serial.print("Another phone tried to connect (number ");
    Serial.print(clientNumber);
    Serial.println(") - sending BUSY");
    sendBusyMessage(clientNumber);
  }
}

// A phone left. If it was the driver: brake, power off, and free the slot.
void handlePhoneDisconnected(int clientNumber) {
  if (clientNumber != driverClientNumber) {
    return;   // it was not the driver, so nothing to do
  }
  Serial.println("Phone disconnected - braking and power off");
  stopEverything();
  freeDriverSlot();
}

// Sends a message from the phone to the right handler. Only the driver is listened to.
void handleTextMessage(int clientNumber, String message) {
  if (clientNumber != driverClientNumber) {
    sendBusyMessage(clientNumber);
    return;
  }

  if (message.startsWith("D,")) {
    handleDriveMessage(message);
  } else if (message.startsWith("P,")) {
    handlePowerMessage(message);
  } else if (message == "X") {
    Serial.println("STOP pressed - braking and power off");
    stopEverything();
  } else if (message.startsWith("S,")) {
    handleSettingsMessage(message);
  }
  // Anything else is ignored.
}

// true if the text is a whole number like "50" or "-30" (and nothing else).
bool isWholeNumber(String text) {
  if (text.length() == 0) {
    return false;
  }
  for (unsigned int letterNumber = 0; letterNumber < text.length(); letterNumber++) {
    char letter = text.charAt(letterNumber);
    bool isMinusAtStart = (letter == '-' && letterNumber == 0 && text.length() > 1);
    bool isDigit = (letter >= '0' && letter <= '9');
    if (!isMinusAtStart && !isDigit) {
      return false;
    }
  }
  return true;
}

// "D,left,right": moves the sliders. This is the ONLY message that counts as "the phone is still alive".
void handleDriveMessage(String message) {
  int firstComma = message.indexOf(',');
  int secondComma = message.indexOf(',', firstComma + 1);
  if (secondComma < 0) {
    return;   // a number is missing
  }

  String leftText = message.substring(firstComma + 1, secondComma);
  String rightText = message.substring(secondComma + 1);
  if (!isWholeNumber(leftText) || !isWholeNumber(rightText)) {
    return;   // a bad number: ignore the whole message
  }

  leftSliderPercent = keepInRange(leftText.toInt(), -100, 100);
  rightSliderPercent = keepInRange(rightText.toInt(), -100, 100);
  lastDriveMessageTime = millis();
}

// "P,1" = power on, "P,0" = power off.
void handlePowerMessage(String message) {
  if (message == "P,1") {
    requestPowerOn();
  } else if (message == "P,0") {
    requestPowerOff();
  }
}

// "S,maxSpeed": saves a new max speed (10 to 100).
void handleSettingsMessage(String message) {
  String speedText = message.substring(2);
  if (!isWholeNumber(speedText)) {
    return;
  }
  saveMaxSpeed(speedText.toInt());   // saveMaxSpeed keeps it between the lowest and highest allowed
}

// Tells the driver the power state, battery voltage and max speed: "T,ON,51.8,30". 4 times a second.
void sendStatusToPhone() {
  if (millis() - lastStatusSendTime < STATUS_SEND_MS) {
    return;
  }
  lastStatusSendTime = millis();

  if (driverClientNumber == NO_DRIVER) {
    return;
  }

  String statusMessage = "T," + getPowerStateName() + "," + String(readBatteryVolts(), 1) + "," + String(maxSpeedPercent);
  webSocket.sendTXT(driverClientNumber, statusMessage.c_str());
}
