# Wiring Schematic and Connection Guide

Revision 0.1 (draft). This is the electrical wiring for the vehicle described in
[architecture.md](architecture.md). Items marked **VERIFY** must be confirmed on the physical hardware before
wiring. **Never connect the battery until the checks in [section 7](#7-bring-up-order) pass.**

![Wiring schematic](images/wiring-schematic.svg)

[Open the schematic full size](images/wiring-schematic.svg)

## 1. Decisions and assumptions

| # | Decision / assumption | Why |
|---|-----------------------|-----|
| 1 | Battery is a 48 V e-bike pack with a built-in BMS and a 2-pin connector. Connector type is TBD (XT90 / Anderson / e-bike specific) | Only B+ and B- are available; the BMS provides cell protection and likely limits current to roughly 30-50 A |
| 2 | Isolated DC-DC is the **12 V** version (not 13.8 V), at least 5 A. Input range 30-120 V covers a 54.6 V full pack **VERIFY datasheet** | Powers coils, fan and the 5 V buck. ESP32 load is under 1 A |
| 3 | The DC-DC input is tapped **before** the contactor, behind its own 5 A fuse (F2) | ESP32 and Wi-Fi stay alive after E-stop, so telemetry still reports the cause |
| 4 | 5 V comes from a small **non-isolated 12 V to 5 V buck** after the isolated DC-DC | The isolation is already provided by the DC-DC, so the buck can be a cheap module |
| 5 | Motor power goes through a DC contactor **K1**, with a precharge relay **K2** and resistor | Hardware E-stop, and no spark/inrush into the controller's input capacitors |
| 6 | The E-stop breaks the **12 V coil supply** (+12V_ES), not the 48 V circuit | A small NC mushroom switch is enough; it works even if the ESP32 has crashed |
| 7 | The ESP32 commands K1/K2 through logic-level MOSFETs with 10k gate pull-downs | Reset, crash or boot means contactor open |
| 8 | A 12 V fan blows across the controller heatsink, always on | Simplest; thermal control can come later |
| 9 | Analog sense inputs go through a divider + capacitor | Controller output levels are unknown (could be 5 V) **VERIFY** |

## 2. Power chain

```mermaid
flowchart LR
    BAT["48 V e-bike battery<br/>+ BMS (J1, 2-pin)"] -->|B+| F1["F1 main fuse<br/>40-60 A"]
    F1 --> N1(("B+ node"))
    N1 --> F2["F2 5 A"] --> DCDC["Isolated DC-DC<br/>48 V to 12 V"]
    N1 --> K1["K1 contactor"] --> MC["Motor controller<br/>V+ / V-"]
    N1 --> K2["K2 precharge relay<br/>+ 47 ohm 25 W"] --> MC
    DCDC -->|+12V| F3["F3 5 A"] --> R12(("+12V"))
    R12 --> BUCK["12 V to 5 V buck"] -->|+5V| ESP["ESP32 VIN<br/>via D3"]
    BUCK -->|+5V| OPTO["Controller 5V in<br/>(opto supply)"]
    R12 --> FAN["Fan"]
    R12 --> ES["E-STOP (NC)"] --> COILS["K1 / K2 coils<br/>+12V_ES"]
    MC --> MA["Motor A (left)"]
    MC --> MB["Motor B (right)"]
```

Voltage domains:

- **High-voltage domain** (reference B-): battery, F1, F2, K1/K2 contacts, DC-DC input, controller power side, motors.
- **Logic domain** (reference GND_L): DC-DC output, 12 V, 5 V, ESP32, controller control side, K1/K2 coils, fan.
- The two domains meet only at the DC-DC (isolated) and the controller opto-couplers (isolated).
  **Do not connect B- to GND_L anywhere.** Check for continuity between them before first power (it should read open).

## 3. Power connections (netlist)

| Net | From | To | Wire / part |
|-----|------|----|-------------|
| B+ | Battery + (J1) | F1 | 8 AWG, red |
| B+ | F1 | B+ node (splice/bus bar) | 8 AWG |
| B+ | B+ node | F2 -> DC-DC IN+ | 18 AWG |
| B+ | B+ node | K1 contact 1 and K2 contact 1 (parallel) | 8 AWG to K1, 16 AWG to K2 |
| B+_SW | K1 contact 2 + K2/Rpre output | Controller V+ | 8 AWG |
| B- | Battery - (J1) | DC-DC IN-, controller V- | 8 AWG to controller, 18 AWG to DC-DC |
| Motor A | Controller MA+ / MA- | Left motor | 10 AWG (8 AWG preferred) |
| Motor B | Controller MB+ / MB- | Right motor | 10 AWG (8 AWG preferred) |
| +12V | DC-DC OUT+ | F3 (5 A) -> 12 V bus | 18 AWG |
| GND_L | DC-DC OUT- | Logic ground bus | 18 AWG |
| +12V | 12 V bus | Buck IN+, fan +, E-stop contact A | 20 AWG |
| +12V_ES | E-stop contact B | K1 coil +, K2 coil +, D1/D2 cathodes, ESTOP_SENSE divider | 20 AWG |
| +5V | Buck OUT+ | D3 anode -> ESP32 VIN; controller `5V in` | 22 AWG |
| GND_L | Buck GND, fan -, FET sources, ESP32 GND, controller `GND`, pull-downs | Logic ground bus (star) | 20-22 AWG |

Part notes:

- **F1:** size at or below the battery's continuous rating and within the wire ampacity. Use a DC-rated ANL/MIDI or Class T fuse near the battery. A starting point of 40-60 A applies until the actual BMS limit is known.
- **K1:** 12 V coil, contacts rated at least 60 VDC and 100 A (a DC contactor with a 12 V coil). Contacts are not polarity-agnostic on many models; follow the marked polarity.
- **K2:** 12 V coil relay with contacts rated at least 60 VDC / 5 A (check the DC rating; automotive 14 V relays are often not enough). A small second contactor also works.
- **Rpre:** 47 ohm, 25 W wire-wound (about 1 A peak, charges the controller caps in well under a second).
- **E-stop:** NC mushroom switch with a latching twist release. Wired in series with the coil supply.
- **D1/D2:** 1N4007 flyback diodes across each coil (cathode to +12V_ES).
- **Q1/Q2:** logic-level N-MOSFETs such as IRLZ44N, drain to coil, source to GND_L, 10k gate pull-down. Add 100 ohm in series with each gate.
- **Buck:** 12 V to 5 V, at least 2 A, input rating at least 24 V (for example Pololu D24V22F5).
- **D3:** 1N5819 Schottky in series with the 5 V feed to VIN so a USB cable cannot back-feed the 5 V bus.
- **C1:** 470 uF / 16 V electrolytic plus 100 nF ceramic across 5 V and GND_L, at the ESP32.

## 4. ESP32 pin map

Board: ELEGOO ESP-WROOM-32 (ESP32 DevKit style, USB-C). Pins avoid the boot-strapping pins (0, 2, 5, 12, 15),
flash pins (6-11) and ADC2 (unusable while Wi-Fi is on). **VERIFY** the GPIO labels printed on the board.

| GPIO | Name | Dir | Connects to | Notes |
|------|------|-----|-------------|-------|
| VIN | +5V | power | 5 V buck via D3 | 5 V in. 3.3 V is generated on board |
| GND | GND_L | power | Logic ground | |
| 25 | PA | out | Controller `PA` (left PWM) | LEDC, ~20 kHz, duty at most 98 %. 10k pull-down |
| 16 | A1 | out | Controller `A1` | 10k pull-down |
| 17 | A2 | out | Controller `A2` | 10k pull-down |
| 26 | PB | out | Controller `PB` (right PWM) | LEDC, ~20 kHz. 10k pull-down |
| 18 | B1 | out | Controller `B1` | 10k pull-down |
| 19 | B2 | out | Controller `B2` | 10k pull-down |
| 34 | I_SENSE | in (ADC1_CH6) | Controller current detect, via divider | Input-only pin. Scaling **VERIFY** |
| 35 | V_SENSE | in (ADC1_CH7) | Controller voltage detect, via divider | Input-only pin. Scaling **VERIFY** |
| 27 | K1_DRV | out | Q1 gate (main contactor) | High = closed. 10k pull-down |
| 13 | K2_DRV | out | Q2 gate (precharge relay) | High = closed. 10k pull-down |
| 33 | ESTOP_SENSE | in | +12V_ES via 56k / 15k divider | High = E-stop released |
| 23 | LED | out | 330 ohm to LED to GND_L | Status |

Controller signal truth table (per channel): `A1A2 = 00` brake, `10` forward, `01` reverse, `11` never used.
See [motor-controller.md](motor-controller.md).

Controller sense divider: the 5 V detect outputs may be as high as 5 V. Start with 10k (top) / 18k (bottom) plus
100 nF to ground. This gives 3.2 V at 5 V in, and the final values depend on the measured output range.

## 5. Controller header wiring

| Controller pin | Connects to |
|----------------|-------------|
| `5V in` (opto supply) | +5V bus |
| `GND` (control common) | GND_L |
| `PA` / `A1` / `A2` | GPIO25 / GPIO16 / GPIO17 |
| `PB` / `B1` / `B2` | GPIO26 / GPIO18 / GPIO19 |
| current detect | divider -> GPIO34 |
| voltage detect | divider -> GPIO35 |

The header pin order drawn in the schematic is a placeholder. **VERIFY** it against the silkscreen.
The controller only needs 5 V and common ground on its control side. Its power-side logic supply is internal
(12-48 V converter chip).

## 6. Wiring rules

1. Pull-downs (R1-R6) physically at the controller header so a disconnected or reset ESP32 means **brake, zero PWM**.
2. Keep the ESP32, its antenna and signal wires away from B+/B-/motor cables. Cross them at 90 degrees if they must cross.
3. Twist each motor pair and the B+/B- pair. Keep the motor leads short and secure them with strain relief.
4. Do not enclose the ESP32 antenna end in metal. A plastic enclosure or external antenna is required.
5. One star point for GND_L (at the buck output). No B- to GND_L connection.
6. Put the controller heatsink fins in the fan airflow path.
7. Fuse F1 within about 30 cm of the battery.
8. Label every conductor and connector (B+, B-, MA+, ..., 5V, GND_L).

## 7. Bring-up order

Do these in order, with the battery **disconnected** unless the step says otherwise.

1. **Continuity:** B- to GND_L is open. B+ to B- is open (both with K1/K2 de-energized).
2. **Logic bench:** power the 12 V bus from a bench supply (not the battery). Confirm +5V at the ESP32 VIN and the controller `5V in`. Flash the ESP32 over USB-C with the 5 V bus **off**.
3. **Coils:** with the E-stop released, drive K2 then K1 from the ESP32. Pressing the E-stop must drop both even with the GPIO high.
4. **Signals:** with the controller powered from a low-voltage bench supply (12-24 V) and no motors, verify the truth table, PWM and sense outputs. Record the sense output scaling.
5. **Motors, unloaded, wheels off the ground:** at 24 V first, then full pack voltage. Confirm each side's direction; swap that motor's wires (or invert the direction in firmware) if backwards.
6. **Precharge sequence (battery connected):** POWER ON = K2 closes, wait until V_SENSE reaches about 90 % of pack voltage (or 1 s timeout = fault), K1 closes, wait 100 ms, K2 opens.
7. **Failsafe tests:** E-stop, Wi-Fi off, browser closed and ESP32 reset must each stop the motors.

## 8. Bill of materials (wiring-level, additions to architecture.md)

| Ref | Item | Qty |
|-----|------|-----|
| J1 | Battery connector (match pack) and mating plug | 1 |
| F1 | DC fuse + holder (40-60 A, 60 VDC or higher) | 1 |
| F2, F3 | 5 A fuses (inline or blade) | 2 |
| K1 | DC contactor, 12 V coil, 60 VDC+, 100 A | 1 |
| K2 | Precharge relay, 12 V coil, 60 VDC+ contacts | 1 |
| Rpre | 47 ohm 25 W wire-wound resistor | 1 |
| SW1 | E-stop, NC mushroom | 1 |
| U1 | Isolated DC-DC 30-120 V to 12 V, at least 5 A | 1 |
| U2 | 12 V to 5 V buck, at least 2 A | 1 |
| U3 | ELEGOO ESP-WROOM-32 | 1 |
| Q1, Q2 | IRLZ44N logic-level N-MOSFET | 2 |
| D1, D2 | 1N4007 | 2 |
| D3 | 1N5819 | 1 |
| R1-R6 | 10k pull-down | 6 |
| R7, R8 | 10k gate pull-down | 2 |
| R9-R12 | 10k / 18k divider network + 100 nF (sense) | 2 sets |
| R13, R14 | 56k / 15k divider (E-stop sense) | 1 set |
| R15 | 330 ohm | 1 |
| C1 | 470 uF 16 V + 100 nF | 1 |
| FAN | 12 V fan | 1 |
| - | 8 AWG, 10 AWG, 18-22 AWG wire; lugs; bus bar; heat-shrink; plastic enclosure | - |

## 9. Open items

1. Battery pack: connector type, BMS continuous / peak limit, and charge-voltage ceiling (see risk R1 in
   [architecture.md](architecture.md#7-risks)). This sets the F1 value.
2. Exact converter model and its output voltage / current (this document assumes 12 V, at least 5 A).
3. Controller header pin order and sense-output scaling.
4. Contactor and precharge relay selection (24 V vs 12 V coils: 12 V assumed).
5. Whether to add a physical key / arming switch, a horn, or lights (not drawn).
6. Whether regenerative energy on braking trips the BMS (see risk R8).
