# Software Guide: Where Do I Change Things?

This guide is for you, the driver and builder. You do **not** need AI to change the car's program. Pick what you
want to do from the lists below, open the file, change one thing, and upload.

> **Status:** the program has not been written yet. This guide describes the planned files from
> [software-architecture.md](software-architecture.md). When the code exists, the file names and settings
> below are what you will find. If something here does not match the code, tell the project owner so we can fix
> the guide.

Before you start:

1. Wheels **off the ground**. Battery **unplugged** when flashing. See [flashing.md](flashing.md).
2. Keep `TEST_MODE` set to `true` while you try changes. In test mode nothing moves, and what the motors *would*
   do is printed in the Serial Monitor.
3. Change **one thing at a time**, then upload and test. If it breaks, undo that one change.
4. Never change the safety rules (section 6) without asking the owner.

## 1. A map of the program

```
firmware/src/
  main.cpp          The boss. setup() runs once, loop() runs forever. Start reading here.
  config.h          Settings you can change (names, speeds, timeouts)  <-- you will use this one the most
  pins.h            Which wire goes to which ESP32 pin
  car.h             The table of contents: a list of every function
  shared_values.cpp The values the files share (like how fast the left side should go)
  network.cpp       Wi-Fi hotspot, and messages to and from the phone
  captive_portal.cpp  The web server, and the trick that opens the drive page by itself when a phone joins the Wi-Fi
  safety.cpp        "Did the phone go quiet?" - the stopping rules
  power.cpp         POWER ON / POWER OFF and the contactors
  motors.cpp        Turns speed numbers into signals for the motor controller
  battery.cpp       Reads the battery voltage
  saved.cpp         Remembers the max speed after power off
  web_page.h        The web page: buttons, sliders, colours
```

### How the program thinks (the loop)

`loop()` in `main.cpp` does these steps, over and over, hundreds of times a second:

1. Answer web page requests (this is also what opens the drive page automatically).
2. Listen to the phone.
3. Check the phone is still talking to us. If not: **stop**.
4. Run the power-on sequence if needed.
5. Work out how fast each side should go.
6. Tell the motor controller.
7. Tell the phone how we are doing.

### Speeds are percents

Every speed is a whole number from **-100 to +100**.

- `0` = stopped
- `50` = half speed forward
- `-100` = full speed backward

The **max speed** setting shrinks all of them. With max speed 30, a slider all the way up (100) really gives 30.

## 2. Changing settings (config.h)

Open `firmware/src/config.h`. Each setting is one line with a comment. Change the number or text, save, upload.

| I want to... | Find this setting | Change it to... |
|--------------|-------------------|-----------------|
| Rename the car's Wi-Fi | `WIFI_NAME` | Any name in quotes, like `"BlueTruck"` |
| Add a Wi-Fi password | `WIFI_PASSWORD` | At least 8 characters in quotes. Empty `""` means no password |
| Turn off the automatic popup | `CAPTIVE_PORTAL_ENABLED` | `false`. You then type `http://192.168.4.1` yourself |
| Make the car start slower or faster | `DEFAULT_MAX_SPEED_PERCENT` | A number from 10 to 100. This is only used the first time (or if nothing was saved) |
| Make the lowest max speed bigger | `LOWEST_MAX_SPEED_PERCENT` | A number, like `20` |
| Make it speed up slower (gentler) | `RAMP_PERCENT_PER_STEP` | A smaller number, like `2` |
| Make it speed up faster | `RAMP_PERCENT_PER_STEP` | A bigger number, like `8` |
| Make a tiny slider wiggle not move the car | `DEAD_ZONE_PERCENT` | A bigger number, like `10` |
| Make the car stop sooner when the phone goes quiet | `CONNECTION_TIMEOUT_MS` | A smaller number. **Too small and Wi-Fi hiccups will stop the car.** Never above 500 without asking |
| One motor spins the wrong way | `LEFT_MOTOR_REVERSED` or `RIGHT_MOTOR_REVERSED` | Swap `false` / `true` |
| Left and right are swapped | `pins.h`: swap the `LEFT_...` and `RIGHT_...` pin numbers (or swap the two sliders in `web_page.h`) | |
| Let the motors really move | `TEST_MODE` | `false`. **Only with the wheels off the ground, and only with the owner's OK** |

## 3. Common changes

### Change how the max-speed setting works

- **Starting value:** `DEFAULT_MAX_SPEED_PERCENT` in `config.h`.
- **Lowest allowed value:** `LOWEST_MAX_SPEED_PERCENT` in `config.h`.
- **Where it is applied:** `calculateMotorTargets()` in `motors.cpp`. Find the line that multiplies the slider speed
  by `maxSpeedPercent` and divides by 100.
- **Where it is saved:** `saveMaxSpeed()` in `saved.cpp`.
- **The Settings screen:** the "Settings" section of `web_page.h` (look for `maxSpeedSlider`).

### Change what the screen looks like (web_page.h)

`web_page.h` has three labelled parts. Search for these comments:

| Search for | What it holds | You can change |
|------------|---------------|----------------|
| `<!-- SCREEN -->` | The HTML: what is on the screen | Button words, adding a new button, the order of things |
| `/* LOOK */` | The CSS: how it looks | Colours, sizes, fonts. For example the slider colour, button colour |
| `// BRAINS` | The JavaScript: what the page does | What happens when you press things |

Easy first changes:

- **Slider colour:** in `/* LOOK */`, find `.slider-handle` and change `background`.
- **Button words:** in `<!-- SCREEN -->`, change the words between `<button>` and `</button>`.
- **Background colour:** in `/* LOOK */`, find `body` and change `background`.
- **Low-battery colour:** in `// BRAINS`, find `showBattery` and change the number where the colour switches.

Colours can be names (`red`, `orange`) or codes (`#ff8800`).

### Change how often the phone sends its position

In `web_page.h`, section `// BRAINS`, find `SEND_EVERY_MS`. It is **100** (10 times a second). Do not make it bigger
than 150 or the car will think the phone has gone quiet.

### Change how the car speeds up and slows down

In `motors.cpp`, function `calculateMotorTargets()` has a step called "ramp". Speeding up moves a little at a
time, by `RAMP_PERCENT_PER_STEP`. Slowing down and stopping are instant. **Do not change slowing down to be gradual**
(safety rule 4 below).

### Add a new setting to `config.h`

1. Open `config.h` and copy a line like `const int DEAD_ZONE_PERCENT = 5;`.
2. Change the name and number. Add a comment saying what it does.
3. Use the new name in the code instead of typing the number.

### Add a new function (a new "job" for the car)

1. Write your function in the right `.cpp` file. Put a plain-English comment above it.
2. Open `car.h` and add one line for it in the list, copying the lines around it. For example:
   `void flashTheLights();`
3. Now any file can call `flashTheLights();`.

### Add a new button (example: a horn)

1. **Screen:** in `web_page.h` under `<!-- SCREEN -->`, copy the STOP button line and change the words and the
   `id`, e.g. `id="hornButton"`.
2. **Page brains:** in `// BRAINS`, copy the way the STOP button sends `X`, but send `H`.
3. **Car:** in `network.cpp`, in `readMessagesFromPhone()`, copy the line that handles `X` and handle `H` by calling
   a new function `soundTheHorn()`.
4. Write `soundTheHorn()` in a `.cpp` file and add it to `car.h` (see above).
5. Add the horn wire to `pins.h` **and** to [wiring.md](wiring.md).

### Use "has enough time passed?" instead of waiting

The program must never stop and wait: the car has to keep listening to the phone. So **do not use**
`delay(1000);`. Use this pattern:

```
if (millis() - lastTimeIFlashed > 500) {   // has half a second passed?
    lastTimeIFlashed = millis();           // remember when we did it
    // ...do the thing...
}
```

`millis()` is the number of milliseconds since the ESP32 turned on.

## 4. Finding problems (the Serial Monitor)

Plug in the USB cable and open the Serial Monitor (see [flashing.md](flashing.md#6-watching-what-the-car-says)). The car
prints messages like:

- `Phone connected` and `Phone disconnected`
- `Connection lost - braking`
- `Power: OFF -> STARTING -> ON`
- In test mode: `Left motor: forward 24 percent` (what it *would* do)

Want to know what a value is? Add a line like:

```
Serial.println(leftTargetPercent);
```

and look for the number in the Serial Monitor.

| Problem | Where to look |
|---------|---------------|
| Page will not load | Are you on the car's Wi-Fi? Go to `http://192.168.4.1` (the popup should do this for you) |
| No popup when joining the Wi-Fi | Open any browser and type `http://example.com` (use `http`, not `https`). Or go to `http://192.168.4.1` |
| Popup sliders act strangely (iPhone/iPad) | In the popup tap **Open in Safari**, or open Safari yourself and go to `http://192.168.4.1` |
| Phone says "no internet" and wants to leave | Choose "Stay connected" / "Use without internet", and turn cellular data off |
| The popup does not know about a new page I added | Phones only check a few addresses. See `captive_portal.cpp`, the list of probe addresses |
| Sliders do nothing | Serial Monitor: do you see `Phone connected`? Is POWER ON pressed? Is `TEST_MODE` true? |
| Car does not move but the screen works | `TEST_MODE`, the power state (`ON`?), the E-stop |
| One side moves the wrong way | `LEFT_MOTOR_REVERSED` / `RIGHT_MOTOR_REVERSED` in `config.h` |
| Car stops by itself a lot | Weak Wi-Fi? Phone going to sleep? `CONNECTION_TIMEOUT_MS` too small? |
| Compile error | Read the **first** red message. It names the file and line number |

Common beginner mistakes: a missing `;` at the end of a line, a missing `}`, a name spelled differently in two
places, or a new function not added to `car.h`.

## 5. Keeping it safe

Every time you change something, test these before driving (wheels off the ground first):

- Let go of a slider: that side stops.
- Close the browser while driving: the car brakes.
- Press STOP: the car brakes and turns off.

The full checklist is in [software-architecture.md](software-architecture.md#14-test-checklist-do-after-any-change).

## 6. Things you must not change without asking the owner

1. Letting go of a slider must stop that side.
2. No messages from the phone must brake the car (the timeout in `safety.cpp`).
3. The max-speed limit must be applied **on the car** (`motors.cpp`), not just in the page.
4. Stopping must never be slow or ramped. Only speeding up may be ramped.
5. Never make both direction pins `1` at the same time (the motor controller can be damaged).
6. Never use `delay()` longer than 5 ms.
7. Never turn the watchdog off.
8. Never set `TEST_MODE` to `false` with the car on the ground, unless the owner says so.

If a change you want breaks one of these rules, ask first. They are there so nobody gets hurt.
