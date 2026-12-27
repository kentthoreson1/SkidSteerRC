// config.h - the numbers and settings you can change.
//
// Change this file when you want to: rename the Wi-Fi, change speeds, change timeouts, or turn test mode on/off.
// Each setting is one line with a comment that says what it does and what happens if you change it.
// After changing anything: save, build (tick), upload (arrow). See docs/software-guide.md.

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ---------------------------------------------------------------------------------------------------------------
// TEST MODE
// ---------------------------------------------------------------------------------------------------------------

// true  = NOTHING MOVES. The motor commands are printed in the Serial Monitor instead. The contactors are not
//         switched either, and the power sequence is pretended (see TEST_MODE_BATTERY_VOLTS), so you can
//         try the whole page with the car unplugged.
// false = the motors really move. Only with the wheels OFF the ground, and only when the owner says OK!
const bool TEST_MODE = true;

// In test mode the car pretends the battery has this many volts, so POWER ON works without a battery.
const float TEST_MODE_BATTERY_VOLTS = 50.0;

// ---------------------------------------------------------------------------------------------------------------
// WI-FI AND WEB PAGE
// ---------------------------------------------------------------------------------------------------------------

// The name of the car's own Wi-Fi hotspot. Change it to any name you like.
const String WIFI_NAME = "SkidSteerRC";

// The Wi-Fi password. Empty "" means no password (open Wi-Fi). A password needs at least 8 characters.
const String WIFI_PASSWORD = "";

// The car's address on its own Wi-Fi. The web page is at http://<this address>/
const String CAR_IP_ADDRESS = "192.168.4.1";

// The "subnet mask" that goes with the address above. Leave this alone unless you know what it is.
const String CAR_SUBNET_MASK = "255.255.255.0";

// true  = the drive page pops up by itself when a phone joins the Wi-Fi, and any web address leads to it.
// false = no popup. Type http://192.168.4.1 yourself.
const bool CAPTIVE_PORTAL_ENABLED = true;

// The port the web page is served on. 80 is the normal one, so phones do not need ":80".
const int WEB_SERVER_PORT = 80;

// The port the sliders talk on (WebSocket). If you change it, change ":81" in web_page.h too!
const int WEBSOCKET_PORT = 81;

// The port the "every name goes to the car" helper listens on. 53 is the standard one. Phones expect 53.
const int DNS_SERVER_PORT = 53;

// ---------------------------------------------------------------------------------------------------------------
// SPEED
// ---------------------------------------------------------------------------------------------------------------

// The max speed (percent of full power) used until someone saves a different one in Settings.
// Bigger = the car starts faster. Smaller = the car starts gentler.
const int DEFAULT_MAX_SPEED_PERCENT = 30;

// The Settings screen cannot go below this max speed. Bigger = a driver cannot make the car crawl.
const int LOWEST_MAX_SPEED_PERCENT = 10;

// The highest max speed there can be. 100 means full power. Do not go above 100.
const int HIGHEST_MAX_SPEED_PERCENT = 100;

// Slider values smaller than this count as 0, so a wobbly finger does not move the car.
// Bigger = the sliders need to move further before the car moves.
const int DEAD_ZONE_PERCENT = 5;

// How fast the car speeds up: this many percent more speed every 20 ms step.
// Bigger = punchier start. Smaller = gentler start. Slowing down and stopping are NEVER slowed by this.
const int RAMP_PERCENT_PER_STEP = 4;

// When going from forward to reverse (or back), the motor rests at zero for this many milliseconds first.
// Bigger = a longer pause. Smaller = a rougher change of direction for the gears.
const int DIRECTION_CHANGE_PAUSE_MS = 100;

// How often (in milliseconds) the car works out the motor speeds. 20 ms = 50 times a second.
const int MOTOR_UPDATE_MS = 20;

// Set to true if the LEFT motor spins the wrong way. Flips forward and reverse for that side.
const bool LEFT_MOTOR_REVERSED = false;

// Set to true if the RIGHT motor spins the wrong way.
const bool RIGHT_MOTOR_REVERSED = false;

// ---------------------------------------------------------------------------------------------------------------
// SAFETY TIMEOUTS (see the safety rules in AGENTS.md before changing these!)
// ---------------------------------------------------------------------------------------------------------------

// No drive message from the phone for this many milliseconds = the car BRAKES.
// Smaller = stops sooner, but Wi-Fi hiccups will stop the car. Bigger = slower reaction. Never above 500!
const int CONNECTION_TIMEOUT_MS = 300;

// No drive message for this many milliseconds = power off, and the driver slot is freed for another phone.
const int DRIVER_DROP_MS = 3000;

// If loop() gets stuck for this many seconds, the ESP32 restarts itself (the watchdog). Never turn it off.
const int WATCHDOG_TIMEOUT_SECONDS = 2;

// ---------------------------------------------------------------------------------------------------------------
// MOTOR CONTROLLER SIGNALS
// ---------------------------------------------------------------------------------------------------------------

// How fast the PWM signal switches, in hertz. 20000 is above what people can hear. The controller allows up to 60000.
const int PWM_FREQUENCY_HZ = 20000;

// How finely the PWM duty can be set, in bits. 10 bits = 1024 steps.
const int PWM_RESOLUTION_BITS = 10;

// The biggest PWM number for the resolution above. It MUST match PWM_RESOLUTION_BITS (10 bits = 1023).
const int PWM_MAX_VALUE = 1023;

// The motor controller cannot do more than this duty (percent). Never go above 98!
const int MAX_DUTY_PERCENT = 98;

// The first PWM channels of the ESP32 that we use (one for each side).
const int LEFT_PWM_CHANNEL = 0;
const int RIGHT_PWM_CHANNEL = 1;

// ---------------------------------------------------------------------------------------------------------------
// POWER ON SEQUENCE
// ---------------------------------------------------------------------------------------------------------------

// Power on fails (ERROR) if the voltage has not reached PRECHARGE_DONE_VOLTS after this many milliseconds.
const int PRECHARGE_TIME_LIMIT_MS = 1000;

// The precharge is finished when the motor controller sees this many volts (about 90 percent of the pack).
// Smaller = the main contactor closes earlier (bigger spark). Bigger = may never finish.
const float PRECHARGE_DONE_VOLTS = 43.0;

// After the main contactor (K1) closes, the precharge relay (K2) stays closed this long (milliseconds)
// so K1 is surely closed before K2 lets go.
const int CONTACTOR_OVERLAP_MS = 100;

// ---------------------------------------------------------------------------------------------------------------
// BATTERY VOLTAGE
// ---------------------------------------------------------------------------------------------------------------

// Number that turns the voltage at the ESP32 pin into battery volts: volts = pin volts x this number.
// PLACEHOLDER! Nobody has measured it yet (see docs/wiring.md, bring-up step 4). With 1.0 the car reads a
// tiny voltage, so POWER ON ends in ERROR. That is on purpose: it is the safe way to fail.
// Measure the real battery voltage, read the Serial Monitor, and set this to: real volts / printed pin volts.
const float BATTERY_VOLTAGE_SCALE = 1.0;

// How many readings are averaged for one battery voltage. Bigger = steadier but a little slower.
const int BATTERY_SAMPLES = 8;

// ---------------------------------------------------------------------------------------------------------------
// PHONE MESSAGES AND LIGHTS
// ---------------------------------------------------------------------------------------------------------------

// How often (milliseconds) the car sends its status to the phone. 250 = 4 times a second.
const int STATUS_SEND_MS = 250;

// The longest message from the phone that the car will read. Longer messages are ignored.
const int MAX_MESSAGE_LENGTH = 40;

// The status LED blinks this slowly (milliseconds per flip) when the power is OFF.
const int LED_SLOW_BLINK_MS = 1000;

// The status LED blinks this fast (milliseconds per flip) when starting up, or after an ERROR or E-stop.
const int LED_FAST_BLINK_MS = 150;

// How fast the Serial Monitor talks. It must match monitor_speed in platformio.ini.
const int SERIAL_SPEED = 115200;

// Name of the place in the ESP32's memory where the max speed is saved.
const String SAVED_SETTINGS_NAME = "skidsteer";

#endif
