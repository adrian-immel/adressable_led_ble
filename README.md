# ESP32 Addressable LED BLE Controller

An ESP32-C3 (ESP32-C3-DevKitM-1) driving 38 WS2812B LEDs mounted on c3cat
cat ears (one continuous strip: 16 left ear + 7 headband + 15 right ear) over BLE,
controlled from a browser via Web Bluetooth. Includes 32 animation modes,
a redesigned web UI, and a modular firmware architecture.

## Features

- **32 animation modes** – classic (static, rainbow, fade, chase, strobe,
  theater, fire, wave, sparkle, comet, breathe, twinkle, police, gradient),
  party (party strobe, disco, rave, party chase, rainbow chase, gradient
  twinkle), ambient (color wipe, ocean, plasma, fireworks) and cat-ear
  effects (ears alternate, ears pulse, ears rainbow, ears gradient, ears
  wipe, ears chase, ears breathe, ears sparkle). Cat-ear effects split the
  strip simply in the middle: LEDs 0–18 are the left ear, 19–37 the right
  ear.
- **BLE control** – single GATT service/characteristic, UTF-8 text commands,
  status notifications.
- **Web UI** (`index.html`) – responsive, no dependencies, live status sync,
  color picker + presets, brightness/speed sliders, mode grid, event log.
- **Clean firmware structure** – config, animation engine and BLE manager are
  separate modules; adding an effect is a single function + one enum entry.

## Firmware architecture

```
src/
  config.h        Hardware, BLE and protocol constants; AnimationMode enum
  animations.h    AnimationParams + AnimationEngine class
  animations.cpp  All animation effects + frame timing + status string
  ble_manager.h   BleManager class (BLE setup, callbacks, command parsing)
  ble_manager.cpp
  main.cpp        Thin glue: instantiate engine + BLE manager, wire in loop()
  main.h
```

- `AnimationEngine` owns the LED buffer, runtime parameters and timing.
  Call `step()` every loop iteration; it throttles itself based on `speed`.
- `BleManager` owns the BLE server/characteristic and translates incoming
  text commands into engine calls. After every state change it notifies the
  client with the current status string.
- `config.h` holds all tunables. Mode IDs are part of the BLE protocol —
  keep them stable when adding effects (append new ones at the end).

## BLE protocol

Device name: `ESP32-LED-Controller`
Service UUID: `12345678-1234-1234-1234-123456789abc`
Characteristic UUID: `87654321-4321-4321-4321-cba987654321`

Commands (UTF-8 text written to the characteristic):

| Command              | Description                              |
| -------------------- | ---------------------------------------- |
| `ON` / `OFF`         | Enable / disable animation output        |
| `CLEAR`              | Blank the strip                          |
| `STATUS`             | Request a status notification            |
| `COLOR:r,g,b`        | Base color, each 0–255                   |
| `BRIGHTNESS:0-255`   | Master brightness                        |
| `MODE:0-31`          | Animation mode (see `config.h`)          |
| `SPEED:1-100`        | Animation speed                          |

Status notification format:

```
MODE:1,BRIGHTNESS:100,SPEED:50,STATE:ON,COLOR:255,0,0
```

Invalid or malformed commands are ignored (with a serial log message).

## Build & flash

PlatformIO is used. From VS Code with the PlatformIO extension, or CLI:

```bash
pio run                 # build
pio run -t upload       # flash via USB (ESP32-C3 USB JTAG/serial)
pio device monitor      # serial log @ 115200
```

The board in `platformio.ini` is `esp32-c3-devkitm-1`. Serial output is
115200 baud and logs BLE events, received commands and status updates.

## Web UI

Open `index.html` in Chrome/Edge/Opera (desktop or Android). Web Bluetooth
requires HTTPS or `localhost`, so serve it locally:

```bash
python3 -m http.server 8000
# then open http://localhost:8000
```

Click **Connect**, pick `ESP32-LED-Controller`, and use the controls. The UI
requests `STATUS` on connect and after every command, so mode/color/sliders
stay in sync with the firmware.

## Adding a new animation

1. Add an enum value to `AnimationMode` in `src/config.h` (before
   `MODE_COUNT`) and update the `MODE:0-31` range in the docs/UI.
2. Declare `void animYourEffect();` in `src/animations.h`.
3. Implement it in `src/animations.cpp` (draw into `leds_`).
4. Add `&AnimationEngine::animYourEffect` to `kAnimations` in
   `AnimationEngine::step()`.
5. Add the mode button to `MODE_GROUPS` in `index.html`.
