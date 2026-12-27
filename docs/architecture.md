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
    Phone["Phone browser<br/>(touch joystick UI)"] <-- "Wi-Fi (AP) · HTTP + WebSocket" --> ESP["ESP32<br/>web server + control + safety"]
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

- F1. Drive forward/reverse and steer (including pivot turn) from a phone browser with no app install.
- F2. Proportional speed control with smooth acceleration/deceleration.
- F3. Show live telemetry: battery voltage, motor currents, link quality, state.
- F4. Selectable speed limit modes (e.g. Turtle / Normal / Sport).
- F5. Explicit arm/disarm; vehicle boots disarmed.

### Safety (non-negotiable)

- S1. Loss of Wi-Fi, browser closure, phone sleep or firmware crash **must stop the vehicle**.
- S2. A hardware emergency stop independent of the ESP32 must remove motor power.
- S3. No single software fault may command full power from rest.
- S4. Controller default state with no ESP32 signals is **brake / zero PWM**.

### Non-functional

- Control latency (touch → motor command) target < 100 ms.
- Works fully offline (no internet, no cloud).
- Firmware field-updatable (OTA, protected).

## 3. Mechanical architecture

Mechanical design is the least defined area; the structure below lists the decisions that must be made.
Starting equations are provided so the numbers can be filled in.

### 3.1 Layout **[Assumption]**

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

### 5.1 Stack **[Assumption]**

| Layer | Choice | Reason |
|-------|--------|--------|
| Build system | PlatformIO | Reproducible builds, library management |
| Framework | Arduino-ESP32 on ESP-IDF (or ESP-IDF directly) | Fast to develop, access to FreeRTOS and LEDC |
| Wi-Fi | SoftAP (WPA2), with optional station mode later | Works with no router; phone connects directly |
| Web server | Async HTTP server (static assets) + WebSocket (control/telemetry) | Low latency, bidirectional |
| UI storage | LittleFS (UI is static HTML/CSS/JS, no build tooling initially) | Updatable separately from firmware |
| Updates | OTA, password-protected and disabled while armed | |

### 5.2 Firmware components

```mermaid
flowchart TD
    subgraph Core0["Core 0 – network"]
      WIFI["Wi-Fi AP + mDNS"] --> HTTP["HTTP static server"]
      WIFI --> WS["WebSocket endpoint"]
    end
    subgraph Core1["Core 1 – real time"]
      CMD["Command intake<br/>(latest-value mailbox + timestamp)"] --> SM["Safety state machine"]
      SM --> MIX["Skid-steer mixer"]
      MIX --> LIM["Limiter: speed mode, slew rate, current cutback"]
      LIM --> DRV["Motor driver<br/>(LEDC PWM + direction GPIO)"]
      SENS["Sensor task<br/>(ADC current / voltage)"] --> SM
    end
    WS --> CMD
    SENS --> TEL["Telemetry"] --> WS
```

| Component | Responsibility |
|-----------|----------------|
| `net` | SoftAP, DNS/mDNS, HTTP server, WebSocket, auth token |
| `command` | Parses control messages; stores only the **latest** command with receive timestamp (no queued backlog) |
| `safety` | State machine, watchdog/timeouts, fault handling, arm/disarm |
| `mixer` | Converts throttle/steer to left/right targets |
| `limiter` | Speed mode scaling, acceleration/deceleration slew limits, reversal handling, current/voltage limits |
| `motor` | Hardware abstraction over PWM/direction pins; guarantees valid direction states and 98 % duty cap |
| `sensors` | Sampling/filtering ADC readings, scaling to amps/volts |
| `telemetry` | Periodic status messages to UI |
| `config` | Pin map, limits, Wi-Fi credentials (NVS; credentials never in git) |

### 5.3 Control path and timing

| Loop | Rate |
|------|------|
| Browser sends control message | 30–50 Hz (and on change), plus heartbeat |
| Control loop (mix + limit + write PWM) | 100 Hz fixed period |
| Sensor sampling | ≥ 500 Hz, filtered to 100 Hz |
| Telemetry to UI | 5–10 Hz |

**Mixing (arcade drive):** inputs `throttle` and `steer` in [-1, 1]:

```
left  = clamp(throttle + steer)
right = clamp(throttle - steer)
```

Normalize if either side exceeds 1 to preserve turn ratio. Apply speed-mode scale, a small deadband and an optional expo curve.

**Slew limiting:** limit change per control tick on each side (e.g. ramp 0→100 % over ≥ 0.5–1 s, TBD by testing). Deceleration may ramp faster than acceleration.

**Direction reversals:** a side going from forward to reverse must pass through zero duty and a short dead-time (brake or zero) before the opposite direction is commanded. Never emit A1 = A2 = 1.

**Motor command mapping:** `target ∈ [-1, 1]` → `duty = min(|target|, 0.98)`; `target > 0` → A1A2 = 10; `target < 0` → 01; `target = 0` → duty 0 with brake (00).

### 5.4 Safety state machine

```mermaid
stateDiagram-v2
    [*] --> BOOT
    BOOT --> DISARMED: self-test OK
    DISARMED --> ARMED: arm request, throttle at zero, fresh link
    ARMED --> DISARMED: disarm / long idle
    ARMED --> ACTIVE: command received
    ACTIVE --> ARMED: command back to zero
    ARMED --> FAILSAFE: link timeout
    ACTIVE --> FAILSAFE: link timeout
    ACTIVE --> FAULT: overcurrent / undervoltage / overtemp
    FAILSAFE --> DISARMED: stopped + operator re-arm required
    FAULT --> DISARMED: cause cleared + operator reset
```

| State | Motor output |
|-------|--------------|
| BOOT / DISARMED / FAULT | Zero PWM, brake |
| ARMED | Zero PWM, brake, ready |
| ACTIVE | Normal driving |
| FAILSAFE | Ramp to zero, then brake; requires explicit re-arm (does **not** resume automatically) |

Timeouts **[Assumption – tune on test bench]**:

- No valid message for **250 ms** → target = 0 (ramped stop).
- No message for **1 s** → FAILSAFE and disarm.
- Control task watchdog and task-watchdog on the ESP32: a stalled control loop resets the chip; pull-downs then hold the controller in brake.
- Arming requires throttle at zero; speed mode resets to the lowest (Turtle) on every boot/arm.
- Arming closes power in sequence: K2 (precharge) on → wait for V_SENSE ≈ 90 % of pack voltage (1 s timeout = FAULT) → K1 on → 100 ms → K2 off. Disarm, FAILSAFE and FAULT open K1 and K2 after the motors have stopped (immediately for FAULT). Details in [wiring.md](wiring.md#7-bring-up-order).
- If the hardware E-stop is pressed (ESTOP_SENSE low), firmware goes to DISARMED and reports it; re-arming is blocked until the E-stop is released.

### 5.5 Browser UI

- Single page, mobile-first, landscape orientation, no install.
- **Controls:** two virtual joysticks (left = throttle, right = steer) or a single joystick; large ARM/DISARM and STOP buttons; speed mode selector.
- Implemented with Pointer Events/multitouch; send current state at fixed rate while touched; release sends zero immediately.
- Telemetry panel: battery voltage, current, RSSI, state, fault messages.
- Handles page visibility changes: when the page is hidden/backgrounded, send zero and drop to disarmed state.
- Note: served over plain HTTP, so APIs requiring secure contexts (e.g. Screen Wake Lock) may be unavailable; the phone may sleep or dim the screen unless configured otherwise. A captive-portal style URL (`http://skidrc.local` / `http://192.168.4.1`) is used for access.

### 5.6 Wire protocol (WebSocket, JSON, draft)

Browser → vehicle (control, ~30–50 Hz):

```json
{ "t": "ctl", "seq": 1234, "thr": 0.42, "str": -0.10, "mode": 1 }
```

Browser → vehicle (commands): `{ "t": "arm" }`, `{ "t": "disarm" }`, `{ "t": "stop" }`.

Vehicle → browser (telemetry, 5–10 Hz):

```json
{ "t": "tel", "state": "ACTIVE", "vbat": 52.1, "iL": 14.2, "iR": 13.8, "rssi": -52, "fault": null }
```

`seq` lets the firmware discard out-of-order frames. JSON is fine at this data rate; may move to a compact binary frame if needed.

### 5.7 Network security

- WPA2 AP with a non-default password; hidden/default credentials are not committed.
- Control requires a session token; only one controlling client at a time (a second client is read-only).
- OTA endpoint is authenticated and refused unless DISARMED.

### 5.8 Repository layout (planned)

```
firmware/
  platformio.ini
  src/            net, command, safety, mixer, limiter, motor, sensors, telemetry, config
  data/           index.html, app.js, style.css   (LittleFS)
  test/           host-side unit tests (mixer, limiter, state machine)
```

Mixer, limiter and state machine are written as hardware-independent code so they can be unit tested on a PC.

## 6. Safety architecture

Defense in depth: hardware safeguards are independent of software.

| Layer | Mechanism |
|-------|-----------|
| 1. Hardware E-stop | Mushroom button breaks the 12 V coil supply of K1/K2 → motor power removed. Not routed through the ESP32 |
| 2. Main fuse / BMS | Protects against shorts and wiring faults |
| 3. Default-safe wiring | Pull-downs keep controller in brake/zero PWM when the ESP32 is off, resetting or crashed |
| 4. Firmware state machine | Boots disarmed; explicit arm; failsafe on link loss; faults latch |
| 5. Command freshness | Latest-command timestamp; stale commands ignored |
| 6. Limits | Speed modes, slew limits, current and voltage limits |
| 7. UI | Hidden/backgrounded page sends zero; large STOP button |

Operational notes:

- Brake mode shorts the motor; at speed this causes high braking current and a hard stop, which is why braking is also slew-limited by firmware except for E-stop/fault.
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
| R8 | Regenerative surge on braking/reversal | BMS trip, overvoltage | Slew limits, test, brake resistor if required |
| R9 | No mechanical holding brake | Rolling on slopes | Parking brake or self-locking drivetrain |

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
| 3 | Firmware skeleton: PlatformIO project, SoftAP, WebSocket, safety state machine, unit tests for mixer/limiter |
| 4 | Web UI: joysticks, arm/stop, telemetry |
| 5 | Bench with motors unloaded, then loaded, on jack stands; tune ramps and timeouts |
| 6 | Wiring harness, fuse, contactor, E-stop, enclosure |
| 7 | Ground tests, range/failsafe tests, tuning |
