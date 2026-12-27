// pins.h - which ESP32 pin goes to which wire.
//
// Change this file when you want to: move a wire to a different pin.
// These numbers MUST match docs/wiring.md (section 4, "ESP32 pin map"). If you change one, change the document too.
// Pins 0, 2, 5, 12 and 15 (boot pins), 6 to 11 (flash) and ADC2 pins (do not work with Wi-Fi) must not be used.

#ifndef PINS_H
#define PINS_H

// ---- Left motor (motor controller channel A) ----
const int LEFT_PWM_PIN = 25;    // PA: speed signal (PWM)
const int LEFT_A1_PIN = 16;     // A1: A1=1 and A2=0 means forward
const int LEFT_A2_PIN = 17;     // A2: A1=0 and A2=1 means reverse. Both 0 = brake. Both 1 is NEVER used.

// ---- Right motor (motor controller channel B) ----
const int RIGHT_PWM_PIN = 26;   // PB: speed signal (PWM)
const int RIGHT_B1_PIN = 18;    // B1: B1=1 and B2=0 means forward
const int RIGHT_B2_PIN = 19;    // B2: B1=0 and B2=1 means reverse. Both 0 = brake. Both 1 is NEVER used.

// ---- Contactors (power switches) ----
const int MAIN_CONTACTOR_PIN = 27;       // K1_DRV: HIGH = main contactor closed
const int PRECHARGE_RELAY_PIN = 13;      // K2_DRV: HIGH = precharge relay closed

// ---- Sensors ----
const int CURRENT_SENSE_PIN = 34;        // I_SENSE: motor current (input only pin). Not used yet.
const int VOLTAGE_SENSE_PIN = 35;        // V_SENSE: battery voltage from the motor controller (input only pin)
const int ESTOP_SENSE_PIN = 33;          // ESTOP_SENSE: HIGH = E-stop released, LOW = E-stop pressed

// ---- Light ----
const int STATUS_LED_PIN = 23;           // Status LED

#endif
