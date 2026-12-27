# Flashing the ESP32 (PlatformIO in VS Code)

"Flashing" means copying the car's program onto the ESP32 over a USB cable. You do this the first time, and
again after every change to the code.

> **Status:** the firmware does not exist yet. These steps are the plan and will be checked against the real
> project when the code is written. Steps 1 to 3 (tools and driver) can be done now.

## Safety first

- **Battery unplugged** (the 48 V connector J1 apart) every time you flash. See [wiring.md](wiring.md).
- **Do not have the car's own 5 V supply switched on while the USB cable is plugged in.** The wiring includes a
  diode (D3) to stop back-feeding, but use only one power source anyway: USB while flashing.
- Wheels **off the ground** the first time the motors can move.
- First flash with `TEST_MODE` set to `true` in `config.h` (it is the default).

## What you need

| Thing | Notes |
|-------|-------|
| A computer (Windows, Mac or Linux) | Windows steps are shown |
| Internet (for installing tools only) | The car itself never needs internet |
| USB-C **data** cable | Some cables only charge. If the computer does not see the board, try another cable |
| The ELEGOO ESP-WROOM-32 board | |
| This repository | Download with Git or "Download ZIP" from GitHub |

## 1. Install the tools (one time)

1. Install **Visual Studio Code** (<https://code.visualstudio.com>).
2. In VS Code, open **Extensions** (the four-squares icon on the left). Search for **PlatformIO IDE** and click
   **Install**. Wait until it finishes (a few minutes). Restart VS Code if it asks.
3. (Recommended) Install **Git** (<https://git-scm.com>) so you can download the project and save your changes.

## 2. Open the project

1. Get the project onto your computer: `git clone https://github.com/<owner>/SkidSteerRC.git`, or download the ZIP and
   unzip it.
2. In VS Code choose **File > Open Folder** and pick the **`firmware`** folder (the one containing
   `platformio.ini`), not the main project folder.
3. The first time, PlatformIO downloads the ESP32 tools and the WebSockets library by itself. This can take
   several minutes. Wait until the bottom bar stops showing a spinner.

The project settings are in `platformio.ini`. It will look like this:

```
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps = links2004/WebSockets
```

## 3. Plug in the ESP32 (and the USB driver)

1. Plug the USB-C cable into the ESP32 board and into the computer.
2. On Windows, open **Device Manager > Ports (COM & LPT)**. You should see a new port such as
   `Silicon Labs CP210x ... (COM5)` or `USB-SERIAL CH340 (COM5)`.
3. If you see **no port** or a yellow warning mark, install the USB driver for the chip on your board
   (**CP210x** from Silicon Labs, or **CH340** from WCH), then unplug and replug. Which chip is on the ELEGOO board
   is marked on the board or the box. Try both if you are unsure.

## 4. Build and upload

1. Look at the blue bar at the bottom of VS Code. The icons are:
   - a **tick** = **Build** (checks the code compiles)
   - a **right arrow** = **Upload** (build and flash)
   - a **plug** = **Serial Monitor**
2. Click the **tick** first. It should end with `SUCCESS`. If there are red errors, read the **first** one.
3. Click the **right arrow** to upload. You will see `Connecting.....` and then a percentage going up.
4. When it says `SUCCESS`, the ESP32 restarts and runs the new program.

Same thing from the terminal (PlatformIO terminal, from the `firmware` folder):

```
pio run                  build only
pio run -t upload        build and upload
pio device monitor       open the serial monitor
```

### If it says `Connecting......` and fails

Many ESP32 boards need a hand:

1. Click Upload.
2. When you see `Connecting......`, **press and hold the BOOT button** on the board.
3. Let go when the percentages start.

Other things to try: a different USB cable or port, closing any other program that uses the same COM port (like an
open Serial Monitor), or adding `upload_speed = 115200` to `platformio.ini`.

## 5. Try it

1. On your phone, open Wi-Fi settings and join the network **`SkidSteerRC`** (no password unless you set one in
   `config.h`).
2. A **sign-in page opens by itself** with the drive page (the "captive portal"). On Android you may need to tap the
   "Sign in to network" notification. If the phone says "No internet connection", **stay connected** (on an iPhone tap
   "Use Without Internet" or "Keep Trying Wi-Fi"; on Android tap "Keep Wi-Fi connection"). Turning **cellular data
   off** helps.
3. No popup? Open a browser and go to **`http://192.168.4.1`** (or any `http://` address, like `http://example.com`).
   Type `http://`, not `https://`.
4. On an iPhone or iPad, if the sliders act strangely in the popup, tap **Open in Safari** (or open Safari and go to
   `http://192.168.4.1`).
5. You should see the two sliders. The connection light turns green.

Tip: turn off **auto-lock** (screen sleep) on the phone while driving. If the screen locks, the car stops.

## 6. Watching what the car says

The Serial Monitor shows messages from the ESP32 (what is connected, what the motors would do).

- Click the **plug** icon in the bottom bar, or run `pio device monitor`.
- The speed is **115200** (already set in `platformio.ini`).
- Press the small **EN** (reset) button on the board to see the start-up messages again.
- Close the Serial Monitor before uploading.

## 7. Changing things and uploading again

1. Change a setting or a line of code. See [software-guide.md](software-guide.md) for where.
2. Click the **tick** (Build), fix any errors, then the **right arrow** (Upload).
3. Test the safety checks in [software-architecture.md](software-architecture.md#14-test-checklist-do-after-any-change).

## Troubleshooting

| Problem | Try |
|---------|-----|
| No COM port appears | Different USB cable (data cable), install the CP210x or CH340 driver |
| `Failed to connect to ESP32` | Hold the BOOT button while it says `Connecting......` |
| `Access is denied` / port busy | Close the Serial Monitor and anything else using the port |
| Build error about `WebSocketsServer.h` | PlatformIO has not downloaded libraries yet. Check the internet and build again |
| Phone cannot see the `SkidSteerRC` Wi-Fi | Wait 10 seconds after power-up. Restart the ESP32 (EN button) |
| Page will not load | Make sure you are on the car's Wi-Fi, and the address is `http://192.168.4.1` |
| No sign-in popup | Normal on some phones. Go to `http://192.168.4.1` yourself |
| Phone keeps leaving the Wi-Fi | Turn cellular data off. Choose "keep Wi-Fi" when asked |
| ESP32 keeps restarting | Read the Serial Monitor. A restart message can point to the error. Undo your last change |
| Motors do nothing | `TEST_MODE` is probably still `true`. That is normal until the owner says it is OK to change it |
