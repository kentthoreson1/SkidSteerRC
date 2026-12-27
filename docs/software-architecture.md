# Software Architecture

Status: **v0.2: the firmware is written and builds with PlatformIO. It is not yet tested on the car (the bench tests
in section 14 are still to do).** This document is the source of truth for how the firmware and web page work.
Related documents:

| Document | Read it for |
|----------|-------------|
| [AGENTS.md](../AGENTS.md) | Rules for AI sessions (and humans) before changing any code |
| [software-guide.md](software-guide.md) | "I want to change X, where do I go?" for the kids |
| [flashing.md](flashing.md) | Installing the tools and putting the program on the ESP32 |
| [wiring.md](wiring.md) | Pins, contactors, power chain this software controls |
| [architecture.md](architecture.md) | Whole-vehicle architecture (mechanical, electrical, safety) |

## 1. Goals

In priority order:

1. **Safe.** The car stops if the driver lets go, the browser crashes, or the phone disconnects.
2. **Easy to understand and edit by kids, without AI.** Clarity beats efficiency everywhere.
3. **Simple to use.** Two sliders, one STOP button, one POWER button.
4. Easy to flash: one download, one Upload button.

## 2. Decisions

These were set by the project owner's answers or the original brief. Items marked **[Default]** were not
explicitly answered by the owner and can be changed. Change them here first, then change the code.

| # | Decision | Reason |
|---|----------|--------|
| 1 | Drive style is **H-pattern skid steer**: one vertical slider per side (left slider = left motor, right slider = right motor). Up = forward, down = reverse, middle = stop | Owner's brief; no steering math, so it is easy to understand |
| 2 | **Release = stop.** Sliders snap back to zero when released, and that side **coasts** (owner's choice). Every *failure* stop (lost connection, STOP button, fault, power off) **brakes** | Owner's brief. Coast is gentler for normal driving; failures should stop as hard as possible. See [section 6](#6-from-slider-to-motor) |
| 3 | **No drive messages from the phone for 300 ms = stop (brake)** | Covers browser crash, phone sleep, lost Wi-Fi. Owner: "300 ms to start", tune later |
| 4 | **Max speed** is a setting in a Settings screen, in percent of full power, 10 to 100, default 30, saved across power cycles | Owner's brief. Gear ratio is unknown, so there is no mph yet |
| 5 | Settings screen is **not protected**: anyone can change max speed (owner's choice) | Owner's decision. S8 below still caps the speed on the car itself |
| 6 | Page has a **POWER ON / POWER OFF** button. The car boots with motor power off | Controls the contactor/precharge in [wiring.md](wiring.md) |
| 7 | Drive screen shows: two sliders, STOP, POWER, connection light, battery voltage, Settings button | Simple for kids |
| 8 | Speed-up is ramped gently; slowing down and stopping are immediate **[Default]** | Gentler on the drivetrain; stopping must never be delayed |
| 9 | ESP32 makes its **own Wi-Fi hotspot**: name `SkidSteerRC`, **no password** (owner's choice), page at `http://192.168.4.1` | No router needed. Anyone in range can join, see risk note below |
| 10 | **PlatformIO in VS Code** to build and flash | Owner's choice. Plain `.cpp`/`.h` files, no hidden magic |
| 11 | The web page is **embedded in a code file** (`web_page.h`) | One Upload flashes everything; no extra file-system upload step |
| 12 | **WebSocket** between phone and car, plain text messages | Instant "connection lost" detection; text is easy to read |
| 13 | **One driver at a time** | Two phones must never fight over the motors. Also limits an unwanted joiner on the open Wi-Fi |
| 14 | `TEST_MODE` setting: when on, nothing moves and motor commands are printed to the Serial Monitor. The contactors are not switched either, the E-stop is ignored and the battery voltage is pretended (`TEST_MODE_BATTERY_VOLTS`), so POWER ON works with the car unplugged | Kids can develop with the car unplugged. Bring-up steps that need the real contactors and E-stop (wiring.md section 7, steps 3 and 6) need `TEST_MODE = false` with the motors disconnected |
| 15 | Audience: kids about **12**, first-time coders | Sets the coding rules in [AGENTS.md](../AGENTS.md) |
| 16 | Phones and tablets: **iPhone, Android, and probably iPad** | Page must work in Safari and Chrome, landscape, multi-touch |
| 17 | **Captive portal:** joining the Wi-Fi pops up the drive page automatically, and typing any web address in a browser lands on it. See [section 9.1](#91-captive-portal) | Kids should never have to type `192.168.4.1` |

**Open Wi-Fi risk (owner chose no password):** anyone nearby can join the hotspot. The one-driver rule means the
first connected phone owns the car and a stranger gets `BUSY`, but a stranger could connect first if the car is
switched on while the kids' phone is not yet connected. Mitigations already in the design: motor power is off until
POWER ON is pressed, and the max speed cap lives on the car. If this ever matters, set a password in `config.h`
(one line).

## 3. Big picture

```mermaid
flowchart LR
    subgraph Phone["Phone browser (web_page.h)"]
      SL["Two sliders"] --> JS["Page code<br/>sends D,left,right<br/>10 times a second"]
      BTN["POWER / STOP / Settings"] --> JS
    end
    JS <-- "WebSocket over the car's Wi-Fi" --> NET
    subgraph ESP["ESP32 firmware"]
      NET["network<br/>(receive messages)"] --> SAFE["safety<br/>(timeouts)"]
      NET --> PWR["power<br/>(contactor sequence)"]
      NET --> SAVE["saved settings<br/>(max speed)"]
      SAFE --> MOT["motors<br/>(scale, ramp, PWM)"]
      SAVE --> MOT
      PWR --> MOT
      BAT["battery"] --> NET
    end
    MOT --> MC["Motor controller<br/>PA PB A1 A2 B1 B2"]
    PWR --> K["K1 / K2 contactors"]
```

Everything runs in **one loop** (no threads, no tasks). Each pass through `loop()` does the same steps in the
same order. A kid can read `loop()` top to bottom and understand the whole program.

## 4. Safety rules (never break these)

These are the **non-negotiable behaviours**. Any change to the code must keep all of them true. They are repeated
in [AGENTS.md](../AGENTS.md).

| # | Rule | How it is achieved |
|---|------|--------------------|
| S1 | **Let go = stop** | Slider snaps to 0 on release; page sends `D,0,0` immediately; that side coasts to a stop (owner's choice) |
| S2 | **No drive messages for 300 ms = stop (brake)** | `checkForLostConnection()` compares `millis()` to the time of the last drive message. Catches browser crash, phone sleep, Wi-Fi loss |
| S3 | **Disconnect = brake and power off** | WebSocket disconnect event brakes the motors and opens the contactors |
| S4 | **Phone silent too long** (3 seconds with no drive messages) frees the driver slot and powers off | A frozen phone can never block or hold the car |
| S5 | **Boots stopped and powered off** | Pull-downs on the wiring, motors start at 0, contactors start open |
| S6 | **Hidden or backgrounded page sends stop** | Page code listens for visibility changes, touch cancel and window blur |
| S7 | **Only valid motor states are ever output.** A1 = A2 = 1 never happens; duty never above 98 % | One function (`setOneMotor`) is the only code that touches motor pins |
| S8 | **Max speed limit is applied last, on the car, not in the page** | A bug or hack in the web page cannot exceed the limit |
| S9 | **Stopping is never ramped or delayed** | Only speeding up is ramped |
| S10 | **A frozen program resets itself** (watchdog) | If `loop()` stops running for about 2 seconds the ESP32 restarts, pull-downs brake the motors, contactors open |
| S11 | **E-stop pressed = no power** | The hardware cuts the coils. Software also sees `ESTOP_SENSE` and refuses to power on until released |
| S12 | **Sliders must be let go before the car moves** | After POWER ON, and after any brake (timeout, STOP, fault), the car ignores the sliders until both have been at 0 once. A finger that is still down can never start the car by itself |

Reminder: the **hardware E-stop and pull-downs** (see [wiring.md](wiring.md)) are the real last line of defence.
The software is the first line, not the only one.

### What happens when things go wrong

| What goes wrong | What the car does | Safety rule |
|-----------------|-------------------|-------------|
| Driver lets go of a slider | That side coasts to a stop | S1 |
| Driver lets go of both | Both sides coast to a stop | S1 |
| Browser tab crashes or is swiped away | Messages stop, brake within 300 ms; socket closes, power off | S2, S3 |
| Phone screen turns off or app is backgrounded | Page sends stop; if not, timeout brake | S6, S2 |
| Phone walks out of Wi-Fi range | Timeout brake in 300 ms; power off after 3 s | S2, S4 |
| Phone Wi-Fi switches to another network | Same as above | S2, S4 |
| Second phone tries to drive | Gets "BUSY", first phone keeps control | 13 |
| ESP32 program hangs | Watchdog reset, pull-downs brake, contactors open | S10, S5 |
| Power dropout / brownout | ESP32 resets, same as boot | S5 |
| E-stop pressed | Hardware drops motor power; page shows "E-STOP" | S11 |

## 5. How the main loop works

`loop()` repeats forever. Each pass:

```
0. Tell the watchdog we are alive  -> safety:   feedWatchdog()
1. Answer web page requests       -> captive_portal: handleWebRequests()
2. Listen for the phone            -> network:  readMessagesFromPhone()
3. Check the connection is alive   -> safety:   checkForLostConnection()
4. Run the power-on sequence       -> power:    updatePowerSequence()
5. Decide what each side should do -> motors:   calculateMotorTargets()  (see section 6)
6. Send it to the motor controller -> motors:   driveMotors()
7. Tell the phone how we are doing -> network:  sendStatusToPhone()  (4 times a second)
8. Blink the status light          -> power:    updateStatusLed()
```

Rules for the loop:

- **Never use `delay()` longer than 5 ms** anywhere. The loop must run hundreds of times a second so the car can
  react. Use the pattern "has enough time passed?" with `millis()` instead (examples in the code).
- Steps 5 and 6 run every **20 ms** (50 times a second); `isTimeToUpdateMotors()` says when.
- Step 1 (`handleWebRequests()`) answers the web server **and** the captive-portal DNS server. Both are
  non-blocking: they only do work if a request is waiting.
- Every step is a small function with a clear name.

## 6. From slider to motor

```mermaid
flowchart LR
    A["Slider<br/>-100 .. +100"] --> B["Dead zone<br/>(tiny values become 0)"]
    B --> C["Safety check<br/>(timeout, power off, E-stop<br/>force 0)"]
    C --> D["Max speed limit<br/>(scale by the setting)"]
    D --> E["Ramp<br/>(speed up gently)"]
    E --> F["setOneMotor()<br/>direction pins + PWM"]
```

All speeds are **whole numbers from -100 to +100 (percent)**. Negative means reverse. This avoids decimals and
confusing units.

Worked example with max speed set to 30 %:

| Step | Left side |
|------|-----------|
| Slider position | +80 |
| Dead zone (limit 5) | +80 |
| Safety check | OK, +80 |
| Max speed limit: 80 x 30 / 100 | +24 |
| Ramp | +24 (or less for a moment while speeding up) |
| `setOneMotor` | forward, duty 24 % |

Direction pins (per side), from [motor-controller.md](motor-controller.md):

| Wanted | A1 | A2 | PWM duty |
|--------|----|----|----------|
| Forward | 1 | 0 | speed % |
| Reverse | 0 | 1 | speed % |
| Brake (failures, STOP, power off) | 0 | 0 | 0 |
| Coast (slider released) | 1 | 0 | 0 |

**Brake vs coast.** The datasheet only documents brake (`00`), forward (`10`) and reverse (`01`). "Coast" is
therefore done as *forward with 0 % duty*. Whether that really lets the motor spin freely depends on how the
controller drives its transistors at 0 % duty. **VERIFY on the bench** (wheels off the ground, test 15 in the
checklist). If it turns out to brake instead, nothing is unsafe, the car just brakes on release. `A1 = A2 = 1` is
never used.

Because coasting lets a heavy car keep rolling (and roll downhill), failures always use **brake**, and the kids'
guide tells drivers to use the STOP button for a hard stop.

When switching direction, the side first goes to stop for about 100 ms so the motor is not slammed
from forward into reverse. Any change of the A1/A2 pins writes the pin that goes to 0 first, so `A1 = A2 = 1` does
not happen even for a microsecond.

**Sliders must be let go first (S12).** `slidersMustReturnToZero` is set at boot, whenever the car brakes, and
when POWER ON finishes. While it is set the sliders count as 0. It clears when both sliders are at 0.

## 7. Power sequence (POWER ON / OFF)

```mermaid
stateDiagram-v2
    [*] --> OFF
    OFF --> PRECHARGE: POWER ON pressed<br/>(E-stop released)
    PRECHARGE --> ON: voltage reached (K1 closes, K2 opens)
    PRECHARGE --> ERROR: voltage did not rise in 1 s
    ON --> OFF: POWER OFF, STOP, or connection lost
    ERROR --> OFF: POWER OFF pressed
    OFF --> ESTOP: E-stop pressed
    PRECHARGE --> ESTOP: E-stop pressed
    ON --> ESTOP: E-stop pressed
    ESTOP --> OFF: E-stop released
```

| State | K2 precharge | K1 main | Motors allowed? |
|-------|--------------|---------|-----------------|
| OFF | open | open | No |
| PRECHARGE | closed | open | No |
| ON | open | closed | **Yes** |
| ERROR | open | open | No |
| ESTOP | open | open | No |

The motors may only move in the **ON** state. In every other state the target speed is forced to 0.

POWER ON in detail: K2 closes; when the voltage reaches `PRECHARGE_DONE_VOLTS`, K1 closes; K2 stays closed for
`CONTACTOR_OVERLAP_MS` (so K1 is surely closed) and then opens; the state becomes ON. The state is still
PRECHARGE during that short overlap. In `TEST_MODE` no contactor pin is driven.

## 8. Phone to car messages

Plain text, parts separated by commas. A WebSocket on port 81 is used. The page connects to
`ws://<address the page was loaded from>:81` (in JavaScript: `"ws://" + location.hostname + ":81"`), which is
`ws://192.168.4.1:81` on the car's own Wi-Fi. The address is **not** hard-coded, so it also works if the car's
address is changed in `config.h`.

### Phone to car

| Message | Meaning | When sent |
|---------|---------|-----------|
| `D,<left>,<right>` | Drive. Both numbers -100 to +100. Example `D,50,-30` | Every 100 ms while the page is open, even when sliders are at 0. Sent immediately on release |
| `P,1` / `P,0` | Power on / power off | When the POWER button is pressed |
| `X` | STOP: both sides brake and power off | When the STOP button is pressed |
| `S,<maxSpeed>` | Save new max speed (10-100) | When Save is pressed in Settings |

### Car to phone

The car sends `T` only to the driving phone.

| Message | Meaning | When sent |
|---------|---------|-----------|
| `T,<state>,<volts>,<maxSpeed>` | Status. `state` is `OFF`, `STARTING`, `ON`, `ERROR` or `ESTOP`. Example `T,ON,51.8,30` | 4 times a second |
| `BUSY` | Another phone is driving | When a second phone connects |

Rules for messages:

- The car **checks every number** (a bad or missing number is ignored; out-of-range numbers are clamped).
- Unknown messages are ignored.
- Only the driving phone can send commands. Anyone else gets `BUSY`. A phone becomes the driver when its
  WebSocket connects and nobody is driving. The page closes its connection when it gets `BUSY`, and tries again
  every second, so it takes over when the slot is freed.
- Messages longer than `MAX_MESSAGE_LENGTH` (40) are ignored.
- Only `D` messages count as "still alive". Settings or other traffic must not keep the car moving.

## 9. The web page

Single page, landscape on a phone. Everything is in `web_page.h` as three labelled sections: HTML (what is on the
screen), CSS (how it looks), JavaScript (what it does).

```
+-----------------------------------------------------------------+
| [o] Connected      51.8 V        [ POWER ON ]  [STOP]  [gear]   |
|                                                                 |
|    +-----+                                          +-----+    |
|    |  ^  |                                          |  ^  |    |
|    |  O  |  <- slider handle                        |  O  |    |
|    |  v  |                                          |  v  |    |
|    +-----+                                          +-----+    |
|     LEFT                                              RIGHT     |
+-----------------------------------------------------------------+
```

- Sliders are **custom** (not the browser's built-in slider) so each one can snap back to zero when released and
  both can be held at the same time (multi-touch).
- The handle snaps back to the middle the instant a finger lifts.
- Touch cancel, window blur and page hidden are all treated as "let go".
- If the connection is lost, the page shows a red "Reconnecting" banner and tries again every second. It never
  resumes driving by itself: sliders must be touched again.
- Settings screen: a **Max speed** slider (10 to 100 %) and a Save button. No PIN.
- iPhone, Android and iPad: the page must stop the browser from zooming, scrolling or pulling-to-refresh while a
  finger is on a slider (`touch-action: none`, a fixed viewport, no text selection). Test on real devices.
- Screen sleep: plain HTTP means the "keep screen on" feature is not available. Tell drivers to turn the phone's
  auto-lock off while driving. If the screen locks, the car just stops.
- iPhones may say "No internet connection" on the car's Wi-Fi and try to jump back to cellular. The guide tells
  drivers to choose "Keep Trying Wi-Fi" / turn cellular data off. If the phone switches away, the car stops (S2).

### 9.1 Captive portal

Goal: join the `SkidSteerRC` Wi-Fi and the drive page opens by itself. Typing any address (even `google.com`) also
lands on the drive page.

How it works (two small pieces, both inside the ESP32):

```mermaid
sequenceDiagram
    participant P as Phone
    participant D as ESP32 DNS server (port 53)
    participant W as ESP32 web server (port 80)
    P->>P: Joins SkidSteerRC Wi-Fi
    P->>D: "Where is connectivitycheck.gstatic.com?"
    D-->>P: "192.168.4.1" (every name gets the car's address)
    P->>W: GET /generate_204 (is there internet?)
    W-->>P: 302 redirect to http://192.168.4.1/
    P->>P: "Sign in to network" popup opens
    P->>W: GET / (the drive page)
    W-->>P: the web page
    P->>W: WebSocket to port 81
```

1. **DNS server** (the `DNSServer` library that comes with the ESP32 board package): answers every name lookup with
   the car's own address. So any web address the phone tries goes to the car.
2. **Web server catch-all** (`onNotFound`): any page the car does not know is answered with a redirect to
   `http://192.168.4.1/`. Phones check for internet by asking for a known address
   (for example `/generate_204` on Android, `/hotspot-detect.html` on iPhone and iPad, `/connecttest.txt` on
   Windows). Getting the redirect instead of the expected answer is what tells the phone "this is a sign-in page".

Known probe addresses, all answered with the redirect (the list is in `captive_portal.cpp` and easy to extend):

| Platform | Probe address(es) |
|----------|-------------------|
| Android, Chrome | `/generate_204`, `/gen_204` |
| iPhone, iPad, Mac | `/hotspot-detect.html`, `/library/test/success.html` |
| Windows | `/connecttest.txt`, `/ncsi.txt`, `/redirect` |
| Firefox | `/canonical.html`, `/success.txt` |

Rules for the captive portal:

- **Probe requests are not drivers.** Only a WebSocket connection can become the driver, so a phone that merely
  asks "is there internet?" can never take over the car, block the real driver, or keep the car "alive". Only `D`
  messages count as alive (see section 8).
- **Safety does not depend on the popup.** The popup browser may be closed by the phone at any time (for example when
  the screen locks). That just means no more `D` messages, and the car brakes (S2). Nothing new to handle.
- **Redirects go to the IP address**, never to a name, so the page and the WebSocket always use the same address.
- Port 81 (WebSocket) is not touched by the captive portal.
- `CAPTIVE_PORTAL_ENABLED` in `config.h` can switch the whole thing off. The page still works at
  `http://192.168.4.1`.

Known limits (documented so nobody is surprised):

- **iPhone/iPad:** the sign-in popup is a small "mini browser". It works, but it can be fussy with multi-touch or may
  close when the screen dims. If the sliders misbehave, the guide tells drivers to tap **Open in Safari** (or just
  open Safari and go to `http://192.168.4.1`).
- **Android:** a "Sign in to network" notification appears. Some phones need a tap on it. Some Android versions
  disconnect from a Wi-Fi with "no internet"; the guide says to choose "Stay connected".
- The popup can appear again every time the phone rejoins the Wi-Fi. That is normal.
- Phones with "Private DNS" or a VPN on may skip the check. They can still use `http://192.168.4.1`.
- **No `https`.** A phone cannot be redirected from an `https://` address. Only `http://` addresses (and the
  automatic popup) work. This is a limit of every captive portal.

## 10. Saved settings

Only one setting is saved so far: **max speed**. It is stored in the ESP32's flash with the built-in
`Preferences` library and read at boot. If nothing is saved yet, the default (30 %) is used.
It cannot be raised above 100 or lowered below 10.

Settings that kids edit in code (Wi-Fi name, timeouts, pins) live in `config.h` and `pins.h`, not in flash.

## 11. Files

The project is a **PlatformIO** project (open the `firmware` folder in VS Code). It uses plain `.cpp` and `.h`
files. PlatformIO's handling of several `.ino` files is not reliable, so none are used.

```
firmware/
  platformio.ini        board, libraries, upload settings
  src/
    main.cpp            setup() and loop(): the whole program in order
    config.h            numbers kids can change: Wi-Fi, speed limit, timeouts
    pins.h              which ESP32 pin goes where (matches docs/wiring.md)
    car.h               the table of contents: every function and shared value, in one place
    shared_values.cpp   the shared values themselves (target speeds, power state, ...)
    network.cpp         Wi-Fi hotspot, WebSocket, messages
    captive_portal.cpp  web server, DNS server, "open the drive page automatically"
    safety.cpp          timeouts and emergency stop
    power.cpp           POWER ON / OFF sequence (contactors)
    motors.cpp          speed to motor controller pins
    battery.cpp         reading the battery voltage
    saved.cpp           loading and saving the max speed
    web_page.h          the web page (HTML, CSS, JavaScript)
```

`firmware/.gitignore` keeps the `.pio` build folder out of git.

How the files fit together (kept simple on purpose):

- **`car.h` is the one header every `.cpp` file includes.** It lists every function ("these exist") and every
  shared value, so any file can call any function.
- **Adding a new function = add one line to `car.h`.** The guide shows exactly how.
- Shared values (`leftTarget`, `rightTarget`, `maxSpeedPercent`, `powerState`, ...) are created once in
  `shared_values.cpp` and declared with `extern` in `car.h`. Kids only need to copy the pattern.
- Names are long and say what they mean (`lastDriveMessageTime`, not `ldmt`).

Function names (the "map" the guide and the code share; keep them stable):

| File | Functions |
|------|-----------|
| `main.cpp` | `setup()`, `loop()` |
| `network.cpp` | `startWifiHotspot()`, `startWebSocket()`, `readMessagesFromPhone()`, `handleDriveMessage()`, `handlePowerMessage()`, `handleSettingsMessage()`, `sendStatusToPhone()`. Helpers: `handleWebSocketEvent()`, `handlePhoneConnected()`, `handlePhoneDisconnected()`, `handleTextMessage()`, `sendBusyMessage()`, `isWholeNumber()` |
| `captive_portal.cpp` | `startWebServer()`, `startCaptivePortal()`, `handleWebRequests()`, `sendDrivePage()`, `redirectToDrivePage()`, `sendNoIcon()` |
| `safety.cpp` | `checkForLostConnection()`, `stopEverything()`, `startWatchdog()`, `feedWatchdog()`, `driveMessagesAreFresh()`, `freeDriverSlot()` |
| `power.cpp` | `setupPower()`, `requestPowerOn()`, `requestPowerOff()`, `updatePowerSequence()`, `isPowerOn()`. Helpers: `updatePrecharge()`, `isEstopPressed()`, `getPowerStateName()`, `openBothContactors()`, `updateStatusLed()` |
| `motors.cpp` | `setupMotors()`, `calculateMotorTargets()`, `driveMotors()`, `setOneMotor()`, `brakeAllMotors()`. Helpers: `applyDeadZone()`, `applyMaxSpeed()`, `calculateRampedSpeed()`, `getDirection()`, `updateLeftSide()`, `updateRightSide()`, `rememberLeftDirection()`, `rememberRightDirection()`, `isTimeToUpdateMotors()`, `describeMotorCommand()` |
| `battery.cpp` | `readBatteryVolts()` |
| `saved.cpp` | `loadSavedSettings()`, `saveMaxSpeed()` |
| `shared_values.cpp` | `keepInRange()` |

Libraries (`platformio.ini`): platform `espressif32@6.12.0` (pinned; Arduino core 2.0.17), board `esp32dev`, framework `arduino`, and **WebSockets by Markus Sattler**
(`links2004/WebSockets`) as the only extra library. The web server (`WebServer`), `DNSServer`, `WiFi` and
`Preferences` come with the ESP32 board package. Adding another library needs the owner's approval.

## 12. Settings in `config.h`

| Name | Default | Meaning |
|------|---------|---------|
| `TEST_MODE` | `true` until bench testing is done | `true` = nothing moves, motor commands print to the Serial Monitor; contactors not switched, E-stop ignored, voltage pretended |
| `TEST_MODE_BATTERY_VOLTS` | 50.0 | The pretend battery voltage in test mode |
| `WIFI_NAME` / `WIFI_PASSWORD` | `SkidSteerRC` / empty (open network) | Car's hotspot. A password needs 8+ characters; empty means no password |
| `CAR_IP_ADDRESS` | `192.168.4.1` | The car's address on its own Wi-Fi (the ESP32 default) |
| `CAR_SUBNET_MASK` | `255.255.255.0` | Goes with `CAR_IP_ADDRESS` |
| `WEB_SERVER_PORT` / `WEBSOCKET_PORT` / `DNS_SERVER_PORT` | 80 / 81 / 53 | Ports. The page uses 81 too |
| `CAPTIVE_PORTAL_ENABLED` | `true` | `true` = the drive page pops up by itself and every web address leads to it |
| `DEFAULT_MAX_SPEED_PERCENT` | 30 | Used until a max speed is saved |
| `LOWEST_MAX_SPEED_PERCENT` / `HIGHEST_MAX_SPEED_PERCENT` | 10 / 100 | Settings cannot go below / above this |
| `CONNECTION_TIMEOUT_MS` | 300 | No drive message for this long = brake |
| `DRIVER_DROP_MS` | 3000 | No drive message for this long = power off and free the driver slot |
| `DEAD_ZONE_PERCENT` | 5 | Slider values smaller than this count as 0 |
| `RAMP_PERCENT_PER_STEP` | 4 | How fast speed-up is (per 20 ms step) |
| `DIRECTION_CHANGE_PAUSE_MS` | 100 | Pause at zero when switching forward/reverse |
| `PWM_FREQUENCY_HZ` | 20000 | Motor PWM frequency |
| `MAX_DUTY_PERCENT` | 98 | Controller limit |
| `LEFT_MOTOR_REVERSED` / `RIGHT_MOTOR_REVERSED` | `false` | Flip if a motor spins the wrong way |
| `MOTOR_UPDATE_MS` | 20 | How often the motor speeds are worked out |
| `WATCHDOG_TIMEOUT_SECONDS` | 2 | `loop()` stuck this long = the ESP32 restarts |
| `PWM_RESOLUTION_BITS` / `PWM_MAX_VALUE` | 10 / 1023 | PWM steps. The two must match |
| `LEFT_PWM_CHANNEL` / `RIGHT_PWM_CHANNEL` | 0 / 1 | ESP32 PWM channels |
| `PRECHARGE_TIME_LIMIT_MS` | 1000 | Power-on fails if the voltage does not rise in this time |
| `PRECHARGE_DONE_VOLTS` | 43.0 | Precharge is finished at this voltage (about 90 % of the pack) |
| `CONTACTOR_OVERLAP_MS` | 100 | K2 stays closed this long after K1 closes |
| `BATTERY_VOLTAGE_SCALE` | **1.0 placeholder** | Pin volts x this = battery volts. **Not measured yet.** With 1.0, POWER ON ends in ERROR on purpose. Measure and set it before the first real power-on |
| `BATTERY_SAMPLES` | 8 | Readings averaged per voltage |
| `STATUS_SEND_MS` | 250 | How often `T` is sent |
| `MAX_MESSAGE_LENGTH` | 40 | Longer messages are ignored |
| `LED_SLOW_BLINK_MS` / `LED_FAST_BLINK_MS` | 1000 / 150 | Status LED: slow = OFF, fast = STARTING/ERROR/ESTOP, solid = ON |
| `SERIAL_SPEED` / `SAVED_SETTINGS_NAME` | 115200 / `skidsteer` | Serial Monitor speed; name of the saved-settings area |

## 13. Future work (not in the first version)

- Speed in mph/km/h once the gear ratio and wheel size are known (`GEAR_RATIO`, `WHEEL_DIAMETER_INCHES`
  in `config.h`). Max speed would then be a real speed instead of a percent.
- Motor current display and over-current stop (current sense input exists on the wiring).
- Left/right trim to drive straight.
- Lights, horn.
- Low-battery warning and automatic cutback.
- Wi-Fi password and Settings PIN, if wanted later.

## 14. Test checklist (do after any change)

There is no automatic test system. Use this list. Wheels off the ground, first with `TEST_MODE` on.

| # | Test | Pass if |
|---|------|---------|
| 1 | Hold a slider, then let go | That side stops driving at once and coasts down |
| 2 | Hold both sliders with two fingers, let go of one | Only that side stops |
| 3 | While driving, close the browser tab | Motors brake within half a second |
| 4 | While driving, lock the phone screen | Motors brake |
| 5 | While driving, turn the phone's Wi-Fi off | Motors brake |
| 6 | While driving, unplug/restart the ESP32 | Motors brake (pull-downs) |
| 7 | Connect a second phone | It gets `BUSY`; first phone is unaffected |
| 8 | Set max speed to 20 %, push slider to full | Output is at most 20 % |
| 9 | Reboot | Max speed is still 20 % |
| 10 | Press POWER ON with E-stop pressed | Nothing closes |
| 11 | Press E-stop while driving | Motors lose power; page says E-STOP |
| 12 | Drive forward and flip slider to reverse | Stops briefly, then reverses |
| 13 | Watch the Serial Monitor in TEST_MODE | `A1 = A2 = 1` never appears |
| 14 | Press the STOP button while driving | Both sides brake and power turns off |
| 15 | **Bench (wheels up):** release a slider at speed | Wheel spins down freely (coast). If it stops hard, the controller brakes at 0 % duty. Note it in this document |
| 16 | Test on an iPhone, an Android phone and an iPad | Both sliders work together; the page does not zoom or scroll |
| 17 | Join `SkidSteerRC` on an iPhone, an Android phone and an iPad | The sign-in popup opens the drive page by itself |
| 18 | In a normal browser, type `http://example.com` while on the car's Wi-Fi | You land on the drive page |
| 19 | Phone A is driving. Phone B joins the Wi-Fi and its popup opens | Phone A keeps control; B gets `BUSY` only if it opens the sliders; no brake or stutter on A |
| 20 | Close the popup while driving | Car brakes within 300 ms (same as test 3) |
| 21 | Set `CAPTIVE_PORTAL_ENABLED` to `false` | No popup, but `http://192.168.4.1` still works |

| 22 | Press POWER ON with a slider held, then let go and push again | The car does not move until the slider has been let go once (S12) |
| 23 | Watch the Serial Monitor at start-up | `Watchdog is on` appears |

Safety tests 1 to 6, 11 and 14 must pass before every driving day.
