# AGENTS.md - Rules for working on SkidSteerRC

Read this first in every session. It applies to AI assistants and to humans.

SkidSteerRC is a large, powerful (48 V, 2 x 1000 W) skid-steer RC car, driven from a phone web page served by an
ESP32. **Young kids (about 12) will drive it and will edit the code themselves, without AI.**

## 1. Read these documents before changing anything

| Document | Use it for |
|----------|-----------|
| [docs/software-architecture.md](docs/software-architecture.md) | **Source of truth** for software design, safety rules, messages, file layout, config, tests |
| [docs/software-guide.md](docs/software-guide.md) | The kids' "where do I change X" guide. Keep it correct |
| [docs/flashing.md](docs/flashing.md) | How to build and flash the ESP32 |
| [docs/wiring.md](docs/wiring.md) | Pins, contactors, power chain (the software must match it) |
| [docs/architecture.md](docs/architecture.md) | Whole-vehicle architecture and risks |
| [docs/mechanical.md](docs/mechanical.md) | Mechanical concept drawings: wheels, motors, battery, chain, layout |
| [docs/motor-controller.md](docs/motor-controller.md) | Motor controller truth table and limits |

If code and the documents disagree, **stop and fix one of them on purpose**. Never leave them out of step.
When you change behaviour, update the documents in the same change.

## 2. Safety rules: never weaken these

Full list in [docs/software-architecture.md](docs/software-architecture.md#4-safety-rules-never-break-these). In short:

1. Letting go of a slider stops that side (slider snaps to 0, page sends `D,0,0`).
2. No `D` (drive) message for `CONNECTION_TIMEOUT_MS` (300 ms) = **brake**. This covers a crashed browser or lost Wi-Fi.
3. WebSocket disconnect = brake and power off. Silence for `DRIVER_DROP_MS` = power off and free the driver slot.
4. The car boots stopped, with motor power off. Motors only move in the `ON` power state.
5. The max-speed limit is applied **on the ESP32**, last, never only in the web page.
6. Only `setOneMotor()` writes motor pins. It never outputs `A1 = A2 = 1` and never exceeds 98 % duty.
7. Stopping is never ramped or delayed. Only speeding up is ramped.
8. Failures (lost connection, STOP, fault, power off) **brake**. Only a released slider **coasts** (owner's choice).
9. Only one phone drives at a time. Only a WebSocket connection can become the driver: captive-portal probe requests
   (the phone asking "is there internet?") must never count as a driver or as a "still alive" message.
10. The loop never blocks: no `delay()` longer than 5 ms, no waiting loops.
11. The watchdog stays enabled.
12. After POWER ON or any brake, the sliders must be let go once before the car moves (`slidersMustReturnToZero`).

**Do not remove or weaken a safety rule or its tests without the owner's explicit approval.**
If a requested feature conflicts with one, say so and ask.

The code is not the only protection. The hardware E-stop, contactor and pull-downs in
[docs/wiring.md](docs/wiring.md) are independent of the software. Never move a safety function from hardware to
software.

## 3. Code style: written for a 12-year-old beginner

Priority: **ease of understanding over efficiency. Always.** Be boring and obvious.

**Allowed C++:** `int`, `bool`, `float` (only where unavoidable), `const`, `if` / `else`, `for`, `while`, `switch`,
plain functions with simple arguments, simple global values, and `String` for messages. Use `const` for settings
(not `#define`).

**Not allowed** (ask the owner first): classes, structs-with-methods, templates, pointers (beyond the `const char*`
that libraries need), references, `new`/`delete`, lambdas, `std::` containers, ternary chains, bit tricks,
macros, operator overloading, `auto`, function pointers (the unavoidable WebSocket event callback and the web-server page
handlers are the exceptions; each is explained in a comment).

**Rules:**

- One function does one job. Keep functions short (about 30 lines or fewer). Keep `loop()` a plain numbered list of
  function calls.
- Long, descriptive names: `leftTargetPercent`, `lastDriveMessageTime`, `checkForLostConnection()`.
  No abbreviations. Constants in `UPPER_CASE`. Functions are `verbNoun`. 
- **No magic numbers.** Every number with a meaning lives in `config.h` or `pins.h` with a comment saying what it
  does and what happens if you make it bigger or smaller.
- Speeds are **whole-number percents from -100 to +100**. No decimals, no mixed units.
- No clever one-liners. Write each step on its own line. Prefer `if` / `else` over compact expressions.
- Each `.cpp` file starts with a comment block: **what this file does** and **change this file when you want to...**
- Comment the *why*, in plain words a 12-year-old can follow. This **overrides** the usual "comment as little as
  possible" habit for this project: every function gets a one-line plain-English description above it.
- Never use `delay()` over 5 ms. Use the `millis()` "has enough time passed?" pattern, which is explained in
  `software-guide.md`.
- Print useful messages to the Serial Monitor (`Serial.println`) for events like "Phone connected" and
  "Connection lost - braking". Kids debug with these.
- Libraries: only the ESP32 core (`WiFi`, `WebServer`, `DNSServer`, `Preferences`) and `links2004/WebSockets`. Ask before
  adding any other.
- Web page (`web_page.h`): plain HTML, CSS and JavaScript in one file, in three labelled sections. No frameworks, no
  build tools, no minifying, no external files or CDNs (the car has no internet). Use `var`/`function`-style
  JavaScript that a beginner can read; no arrow-function chains or promise chains.
- Keep the UI simple. Large touch targets, few words, clear colours.
- Captive portal: the page must connect its WebSocket to `location.hostname` (never a hard-coded address), and the
  web server must redirect unknown pages to `http://<CAR_IP_ADDRESS>/` by IP, not by name. See
  [docs/software-architecture.md](docs/software-architecture.md#91-captive-portal).

## 4. Where things live

```
firmware/platformio.ini
firmware/src/main.cpp            setup() + loop()
firmware/src/config.h            numbers kids may change
firmware/src/pins.h              pin numbers (match docs/wiring.md)
firmware/src/car.h               table of contents: all functions + shared values
firmware/src/shared_values.cpp   the shared values
firmware/src/network.cpp         Wi-Fi hotspot, WebSocket, messages
firmware/src/captive_portal.cpp  web server, DNS server, auto-open of the drive page
firmware/src/safety.cpp          timeouts, emergency stop
firmware/src/power.cpp           POWER ON/OFF contactor sequence
firmware/src/motors.cpp          speed -> motor controller pins
firmware/src/battery.cpp         battery voltage
firmware/src/saved.cpp           saved max speed
firmware/src/web_page.h          the web page
```

Function names listed in the architecture document are a contract with the guide. Do not rename them casually; if
you must, update the guide too.

## 5. Working rules

- **Pin numbers** come from [docs/wiring.md](docs/wiring.md#4-esp32-pin-map). If a pin changes, change
  `pins.h` **and** the wiring document.
- **Messages** (`D`, `P`, `X`, `S`, `T`, `BUSY`) are defined in the architecture document. Change both sides
  (firmware and page) and the document together.
- A new setting goes in `config.h` with a comment, and in the settings table in the architecture document.
- A new feature gets a recipe or an entry in [docs/software-guide.md](docs/software-guide.md) and a test row in the
  architecture checklist if it touches safety.
- Verify before you say it works: build with `pio run` (from the `firmware` folder). Hardware behaviour can only be
  checked on the bench. Say clearly when something was **not** tested on hardware.
- Never commit secrets or personal Wi-Fi passwords. (The default hotspot is open, name `SkidSteerRC`.)
- `TEST_MODE` stays `true` in the committed code until the owner says otherwise. Never commit a change that
  lets the motors move by default.
- Small, focused changes. Do not reformat or "clean up" code the kids wrote.

## 6. Current status and open questions

- Phase: firmware v0.2 written; it builds with `pio run`. **Not yet tested on the bench or on a phone.** `TEST_MODE` is
  `true`. `BATTERY_VOLTAGE_SCALE` is a placeholder (POWER ON ends in ERROR until it is measured).
- Owner's choices: PlatformIO in VS Code; open Wi-Fi hotspot `SkidSteerRC`; no Settings PIN; slider release
  coasts; timeout 300 ms (to be tuned); POWER ON/OFF button; embedded web page.
- Unknown: gear ratio and wheel size (so max speed is a percent, not mph), battery BMS limits, controller
  header pin order and sense-output scaling, whether 0 % duty really coasts on this controller
  (see [docs/software-architecture.md](docs/software-architecture.md#6-from-slider-to-motor)).

## 7. Hardware safety reminder for any session that touches wiring or bring-up

48 V at hundreds of amps can injure people and start fires. Wheels off the ground for first tests. Battery
disconnected when working on wiring. Flash the ESP32 with the battery disconnected. See
[docs/wiring.md](docs/wiring.md#7-bring-up-order).
