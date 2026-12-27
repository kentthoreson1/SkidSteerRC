# SkidSteerRC – System Architecture

| | |
|---|---|
| **Status** | Draft v0.1 – initial architecture, nothing built yet |
| **Scope** | Mechanical, electrical, software, safety |
| **Conventions** | **[Assumption]** = chosen to make progress, confirm. **TBD** = needs a value/decision. **VERIFY** = check against hardware/datasheet. |

## Contents

1. [System overview](#1-system-overview)
2. [Requirements](#2-requirements)
3. [Mechanical architecture](#3-mechanical-architecture)
4. [Electrical architecture](#4-electrical-architecture)
5. [Software architecture](#5-software-architecture)
6. [Safety architecture](#6-safety-architecture)
7. [Risks](#7-risks)
8. [Open questions](#8-open-questions)
9. [Roadmap](#9-roadmap)

---

## 1. System overview

A skid-steer vehicle: two independently driven sides (left / right). Steering is achieved by
differential speed between the sides; there is no steering mechanism. The driver uses a phone
connected directly to a Wi-Fi access point hosted by the ESP32, and drives from a web page served by the ESP32.

```mermaid
flowchart LR
    Phone["Phone browser<br/>(two sliders)"] <-- "Wi-Fi (AP) · HTTP + WebSocket" --> ESP["ESP32<br/>web server + control + safety"]
    ESP -- "PWM + direction<br/>(opto-isolated)" --> MC["Lunox dual<br/>motor controller"]
    MC -- "current / voltage<br/>sense" --> ESP
    BAT["48 V e-bike battery + BMS"] --> FUSE["F1 fuse → K1 contactor<br/>(E-stop controlled)"] --> MC
    BAT --> DCDC["Isolated DC-DC<br/>48 V → 12 V"] --> BUCK["12 V → 5 V buck"] --> ESP
    MC --> ML["Left motor 1000 W"]
    MC --> MR["Right motor 1000 W"]
```

Key characteristics:

| Item | Value |
|------|-------|
| Drive | Skid steer, 2 motors (one per side) |
| Motors | 2 × 1000 W, 48 V **[Assumption: brushed DC – the controller is a brushed-DC H-bridge]** |
| Battery | 48 V nominal (chemistry/capacity TBD) |
| Motor controller | Lunox dual-channel, 12–48 V, 100 A rated / 260 A peak per channel – see [motor-controller.md](motor-controller.md) |
| Compute / comms | ELEGOO ESP-WROOM-32 (classic ESP32, USB-C), Wi-Fi AP, browser UI |
| Total motor power | 2 kW nominal → ≈ 42 A at 48 V continuous at full rating; much higher at stall |

## 2. Requirements

### Functional

- F1. Drive forward/reverse and turn (including pivot turn) from a phone browser with no app install, using one slider per side (H-pattern skid steer).
- F2. Proportional speed control with gentle acceleration; stopping is immediate.
- F3. Show battery voltage and connection state (motor current and link quality are possible later).
- F4. A Settings screen with a max-speed limit (10-100 %, saved across power cycles).
- F5. POWER ON / POWER OFF button; the vehicle boots with motor power off.

### Safety (non-negotiable)

- S1. Letting go of the controls, loss of Wi-Fi, browser closure, phone sleep or firmware crash **must stop the vehicle**.
- S2. A hardware emergency stop independent of the ESP32 must remove motor power.
- S3. No single software fault may command full power from rest.
- S4. Controller default state with no ESP32 signals is **brake / zero PWM**.

### Non-functional

- Control latency (touch → motor command) target < 100 ms.
- Works fully offline (no internet, no cloud).
- Firmware updated by USB cable (PlatformIO). Over-the-air updates are not planned.

## 3. Mechanical architecture

Mechanical design is the least defined area; the structure below lists the decisions that must be made.
Starting equations are provided so the numbers can be filled in.

### 3.1 Layout **[Assumption]**

Scaled drawings with real wheel, motor and battery sizes are in [mechanical.md](mechanical.md). The sketch below is
the original idea; the drawings supersede it (battery above the motors, motors back to back, one chain loop per side).

```
        FRONT
   ┌───────────────┐
 L │ ◯           ◯ │ R        Left side driven by Motor A, right by Motor B
   │   [Battery]   │          Electronics in a sealed, ventilated enclosure
   │ [Electronics] │          centered, protected from wheels/debris
 L │ ◯           ◯ │ R
   └───────────────┘
        REAR
```

- **Drive configuration** (TBD): 2-wheel-drive + casters/skids, or 4-wheel/tracked with each side's
  wheels (or sprockets) mechanically linked by chain/belt so one motor drives both.
- **Skid-steer implication:** turning scrubs the tires; scrub friction raises motor current in pivot
  turns. Size the drivetrain and current limits for pivot turns on the worst surface, not just straight-line driving.

### 3.2 Drivetrain

| Item | Status | Notes |
|------|--------|-------|
| Motor type / mounting | TBD | 1000 W 48 V, assumed brushed; confirm no-load rpm, rated torque, stall current |
| Reduction | TBD | Chain or belt reduction; required – motor speed is far too high for direct wheel drive |
| Wheel / track diameter | TBD | |
| Top speed target | TBD | `v = rpm_motor × π × D_wheel / (60 × reduction)` |
| Vehicle mass target | TBD | Drives torque and braking requirements |
| Mechanical brake | TBD | Controller brake (A1A2 = 00) is electrical only – no holding torque when unpowered. Consider a parking brake or self-locking gearing if used on slopes |

Sizing guide:

- Wheel torque required: `T = m · g · (Crr + sin θ) · r_wheel` plus skid-steer scrub allowance.
- Per-motor shaft torque = wheel torque ÷ (reduction × efficiency). Ensure stall/peak current at that torque is within controller and cable ratings.

### 3.3 Chassis and enclosure

- Rigid frame sized for battery mass (a 48 V pack is heavy); keep center of mass low and centered to limit rollover in pivot turns.
- Controller needs heatsink airflow: mount fins vertically/with a fan; do not seal it in a closed box without a heat path.
- Keep the ESP32 and its antenna **away from the motor/controller power wiring** and out of a fully metal enclosure (metal blocks Wi-Fi). Use an external antenna or a plastic window if needed.
- Strain relief for all high-current cables; physically accessible, labeled E-stop and main disconnect.
- Weather protection (IP rating) TBD.

## 4. Electrical architecture

### 4.1 Power distribution

The detailed schematic, netlist, ESP32 pin map and bring-up order are in [wiring.md](wiring.md).

```mermaid
flowchart TD
    BAT["48 V e-bike battery<br/>+ BMS (2-pin connector)"] --> MAIN["F1 main fuse"]
    MAIN --> N1(("B+ node"))
    N1 --> F2["F2 5 A"] --> DCDC["Isolated DC-DC<br/>48 V → 12 V"]
    N1 --> CONT["K1 DC contactor<br/>+ K2 precharge"]
    CONT --> MC["Motor controller<br/>12-48 V in"]
    DCDC --> V12["+12 V bus"]
    V12 --> BUCK["Buck 12 V → 5 V"]
    V12 --> ES["E-stop (NC)"] --> COILS["K1 / K2 coils"]
    V12 --> FAN["Heatsink fan"]
    BUCK --> ESP32["ESP32 VIN (3.3 V via onboard LDO)"]
    BUCK --> OPTO["Controller opto-side 5 V"]
    MC --> MA["Motor A (left)"]
    MC --> MB["Motor B (right)"]
```

| Element | Initial recommendation | Notes |
|---------|-----------------------|-------|
| Battery | 48 V e-bike pack with built-in BMS, 2-pin connector | See risk R1: the controller is rated to 48 V but a "48 V" pack is about 54.6 V full |
| BMS | Rated ≥ peak discharge current, with over-current cutoff | Cutoff behavior under motor surge must be tested |
| Main fuse (F1) | DC-rated, near the battery positive, 40-60 A to start | Match to the BMS limit and cable ampacity **[Assumption – confirm]** |
| Precharge | K2 relay + 47 Ω 25 W resistor, bypassed by K1 | Controller input capacitors cause large inrush on connection |
| Contactor (K1) | DC-rated, 12 V coil, coil supply broken by the E-stop | See §6 |
| Cabling | ≈ 8 AWG trunk, ≈ 10 AWG per motor, short and twisted/paired where possible | Validate against measured peak current |
| Logic supply | Isolated 48 V → 12 V DC-DC (≥ 5 A), then 12 V → 5 V buck (≥ 2 A) | DC-DC input is before K1 so the ESP32 stays up after an E-stop |

### 4.2 Control wiring (ESP32 ⇄ motor controller)

The controller isolates the control side with optocouplers. The control side requires **5 V and a common
ground** from the ESP32 side. The pin map below is for the ELEGOO ESP-WROOM-32 (classic ESP32) and avoids
strapping pins; verify it against the silkscreen. See [wiring.md](wiring.md#4-esp32-pin-map) for the full map.

| Function | Direction | ESP32 pin | Notes |
|----------|-----------|-----------|-------|
| Left PWM (`PA`) | out | GPIO25 (LEDC) | ~20 kHz, duty ≤ 98 % |
| Left dir (`A1`, `A2`) | out | GPIO16, GPIO17 | Pull-downs to GND → brake |
| Right PWM (`PB`) | out | GPIO26 (LEDC) | |
| Right dir (`B1`, `B2`) | out | GPIO18, GPIO19 | Pull-downs to GND → brake |
| Current sense | in | GPIO34 (ADC1) | Use ADC1 pins only – ADC2 is unusable while Wi-Fi is active. Divider **VERIFY** |
| Voltage sense | in | GPIO35 (ADC1) | From the controller's output, via divider **VERIFY** |
| Main contactor K1 | out | GPIO27 | Via MOSFET; pull-down → open |
| Precharge relay K2 | out | GPIO13 | Via MOSFET; pull-down → open |
| Hardware E-stop state | in | GPIO33 | Divider from +12V_ES; high = released |
| Status LED | out | GPIO23 | State indication |

Design rules:

- Pull-down resistors on every PA/PB/A1/A2/B1/B2 line so a reset/boot/crash state resolves to **brake with zero PWM**.
- Do not use strapping pins or pins that glitch at boot for these outputs.
- Add RC filtering / clamp on the analog sense lines; scale them into the ADC's 0–3.3 V range **VERIFY**.
- Short, shielded or twisted signal runs; route away from motor and battery cables.
- The opto isolation only helps if the control-side 5 V is isolated from the battery. The isolated 48 V → 12 V DC-DC provides this isolation, so the 12 V → 5 V buck can be non-isolated. B- and GND_L must never be connected.

### 4.3 Sensing and telemetry

| Signal | Source | Use |
|--------|--------|-----|
| Drive current | Controller output | Over-current limiting, stall detection, display |
| Supply voltage | Controller output / divider | Low-voltage cutback, display |
| Wi-Fi RSSI | ESP32 | Link-quality display |
| Temperature (optional) | NTC/digital sensor on heatsink and each motor | Thermal derating |
| Motor speed (optional, future) | Hall/encoder | Closed-loop speed, straight-line tracking |

Whether the single "current detection" output measures total or per-channel current is unknown **VERIFY**.
If it is total only, per-motor current can be inferred only approximately; add per-motor shunts/hall sensors if needed.

### 4.4 Preliminary bill of materials

| Item | Qty | Status |
|------|-----|--------|
| ESP32 dev board (ELEGOO ESP-WROOM-32, USB-C) | 1 | Have |
| Lunox dual motor controller | 1 | Have |
| 1000 W 48 V motors | 2 | Have |
| 48 V e-bike battery (2-pin) + charger | 1 | Have battery; charger TBD |
| Isolated DC-DC 30-120 V → 12 V (≥ 5 A) | 1 | Selected |
| Detailed wiring BOM (fuses, K1/K2, E-stop, buck, MOSFETs, …) | – | See [wiring.md](wiring.md#8-bill-of-materials-wiring-level-additions-to-architecturemd) |
| Heavy-gauge cable, lugs, connectors | – | TBD |
| Enclosure | 1 | TBD |

## 5. Software architecture

### 5.1 Summary

The full software design is in **[software-architecture.md](software-architecture.md)**, which is the source of truth.
Rules for AI sessions and coding style are in [../AGENTS.md](../AGENTS.md). Highlights:

| Topic | Choice |
|-------|--------|
| Build / flash | PlatformIO in VS Code, Arduino framework, [flashing.md](flashing.md) |
| Style | One simple loop, plain `.cpp` files, long clear names, no clever C++. Written so 12-year-olds can edit it without AI |
| Wi-Fi | ESP32 hotspot `SkidSteerRC`, open. A captive portal (DNS + redirect) opens the drive page at `http://192.168.4.1` automatically |
| Link | WebSocket, plain-text messages, one driver at a time |
| Controls | Two vertical sliders (H-pattern skid steer: one per side), POWER ON/OFF, STOP, Settings (max speed 10-100 %) |
| Stopping | Release a slider = that side coasts. Lost connection (300 ms), STOP, fault, power off = brake |
| Web page | Embedded in `web_page.h`, no internet or frameworks needed |

### 5.2 Safety behaviour

The numbered safety rules S1-S11, the failure table, the power-on sequence (K2 precharge, then K1) and the test
checklist are in [software-architecture.md](software-architecture.md#4-safety-rules-never-break-these).
This hardware document only keeps the requirement: **software must fail safe, and hardware (E-stop, pull-downs,
contactor) must work without it.**

### 5.3 Where the code will live

```
firmware/
  platformio.ini
  src/            main.cpp, config.h, pins.h, car.h, shared_values.cpp, network.cpp, captive_portal.cpp, safety.cpp,
                  power.cpp, motors.cpp, battery.cpp, saved.cpp, web_page.h
```

Details of each file are in [software-guide.md](software-guide.md#1-a-map-of-the-program).

## 6. Safety architecture

Defense in depth: hardware safeguards are independent of software.

| Layer | Mechanism |
|-------|-----------|
| 1. Hardware E-stop | Mushroom button breaks the 12 V coil supply of K1/K2 → motor power removed. Not routed through the ESP32 |
| 2. Main fuse / BMS | Protects against shorts and wiring faults |
| 3. Default-safe wiring | Pull-downs keep controller in brake/zero PWM when the ESP32 is off, resetting or crashed |
| 4. Firmware | Boots with power off; POWER ON sequence; brake on link loss (300 ms); watchdog; one driver at a time |
| 5. Command freshness | Only fresh drive messages count; stale or missing ones mean brake |
| 6. Limits | Max-speed setting (applied on the car), ramped speed-up, dead zone |
| 7. UI | Slider release, hidden/backgrounded page and STOP all send zero |

Operational notes:

- Brake mode shorts the motor; at speed this causes high braking current and a hard stop. Failure stops (lost connection, STOP, power off) brake immediately and are never ramped, so the max-speed limit is what keeps braking forces reasonable. A released slider coasts instead (owner's choice), so the vehicle can keep rolling, especially downhill: drivers use STOP for a hard stop.
- Rapid reversal or sudden braking of a heavy vehicle can push energy back toward the bus. Many BMSs cannot accept regen charge current → test for overvoltage trips and consider a braking resistor/clamp if observed.
- First tests are done with the vehicle on jack stands (wheels off the ground), at reduced voltage, with the E-stop in hand.
- Contactor (hardware) E-stop is **not** a replacement for the firmware failsafe: loss of Wi-Fi is handled by the firmware, E-stop is handled by a human or a hardware fault.
- Consider a secondary physical remote kill (RF) if the vehicle will be operated beyond line of sight.

## 7. Risks

| # | Risk | Impact | Mitigation |
|---|------|--------|------------|
| R1 | Controller rated 12–48 V; a "48 V" battery is up to 54.6 V (13S Li-ion) or ~56–58 V (lead-acid/LiFePO4) when charged | Controller destruction | **VERIFY** absolute max input voltage and capacitor/MOSFET ratings; pick a pack whose full-charge voltage is within the verified limit (even 12S Li-ion is 50.4 V full) or confirm headroom; limit charge voltage |
| R2 | Wi-Fi link loss while moving | Runaway vehicle | Timeouts, failsafe, pull-downs, E-stop; test range and dropouts |
| R3 | Inrush current on pack connection | Welded contacts, damaged controller | K2 precharge relay + resistor before K1 closes |
| R4 | Controller current rating is optimistic | Overheating, MOSFET failure | Current limiting in firmware, airflow, temp sensing |
| R5 | EMI from motors/PWM disrupts ESP32 or Wi-Fi | Resets, noisy ADC | Layout separation, filtering, ferrites, grounding, brownout handling |
| R6 | Phone browser sleeps or backgrounds the page | Control loss | Page-visibility handling, failsafe, user guidance |
| R7 | ADC non-linearity and noise | Inaccurate telemetry/limits | Averaging, calibration, don't rely on ADC alone for protection |
| R8 | Regenerative surge on braking/reversal | BMS trip, overvoltage | Max-speed limit, ramped speed-up, test; brake resistor if required |
| R9 | No mechanical holding brake | Rolling on slopes | Parking brake or self-locking drivetrain |
| R10 | Open Wi-Fi hotspot (no password, owner's choice) | A stranger could connect and drive | One driver at a time, motor power off until POWER ON, max-speed cap on the car, set a password in `config.h` if needed |
| R11 | Slider release coasts (owner's choice) | Vehicle keeps rolling, especially downhill | Use STOP for a hard stop; failures brake; verify coast behaviour on the bench |
| R12 | Settings screen unprotected (owner's choice) | A child raises max speed | Limit still capped at 100 %; owner can raise `LOWEST_MAX_SPEED_PERCENT`, or add a PIN later |

## 8. Open questions

1. Battery: chemistry, cell count, capacity, BMS and charger? (affects R1 heavily)
2. Exact motor type and specs (brushed vs brushless; no-load rpm; stall current)?
3. Vehicle: expected mass, top speed target, drive type (wheels vs tracks, 2WD vs 4WD)?
4. ~~Which ESP32 board?~~ Resolved: ELEGOO ESP-WROOM-32 (classic ESP32).
5. Controller: exact model/seller, true max input voltage, behavior for A1 = A2 = 1, Motor A peak rating, per-channel or total current output, output scaling?
6. Indoor/outdoor use and weather exposure?
7. Operating range requirement? (Wi-Fi AP range is typically tens of meters.)
8. Should there be a secondary (RF or gamepad) control path later?
9. Is closed-loop speed control (encoders) desired, or open-loop PWM only?

## 9. Roadmap

| Phase | Goal |
|-------|------|
| 0 | Repo and architecture documentation *(current)* |
| 1 | Resolve open questions; finalize power system and part selection (R1 first) |
| 2 | Bench: ESP32 + controller at low voltage, no motors – verify truth table, PWM, sense outputs |
| 3 | Firmware skeleton: PlatformIO project, hotspot, WebSocket, power sequence, safety timeouts (`TEST_MODE` on) |
| 4 | Web page: two sliders, POWER, STOP, Settings (max speed); test on iPhone, Android and iPad |
| 5 | Bench with motors unloaded, then loaded, on jack stands; tune ramps and timeouts |
| 6 | Wiring harness, fuse, contactor, E-stop, enclosure |
| 7 | Ground tests, range/failsafe tests, tuning |
