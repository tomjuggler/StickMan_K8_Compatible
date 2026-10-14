# StickMan K8 Compatible

A PlatformIO firmware for the **Wemos D1 Mini (ESP8266)** that receives IR
commands from the **K8 juggling-equipment remote** and renders the
corresponding colour / pattern on a **WS2812 LED strip** via FastLED.

**IR in, LED out - nothing else.** No WiFi, no OTA, no web server.

The colour mapping and pattern behaviour are adapted from the original
Attiny85 K8 firmware (`ReceiveIRLRemoteForAttiny`, branch `master`) so the
D1 Mini behaves as closely as possible to the equipment that is already in use.

---

## Hardware / wiring

| Signal | D1 Mini pin | GPIO | Notes |
|--------|-------------|------|-------|
| IR receiver `OUT`  | `D5` | GPIO14 | 38 kHz demodulator (VS1838B / TSOP4838). `VCC` -> 3V3, `GND` -> GND |
| WS2812 strip `DIN` | `D2` | GPIO4  | Data in. `5V` -> 5V, `GND` -> GND |

Both pins are configurable - see `build_flags` in `platformio.ini`:

```ini
-D IR_RECEIVE_PIN=14   ; D5
-D LED_DATA_PIN=4      ; D2
-D NUM_LEDS=20
-D LED_BRIGHTNESS=128
```

> Power: 20 x WS2812 at full white draws ~1.2 A. `LED_BRIGHTNESS` defaults to
> 128 (50%) to stay within what a D1 Mini / USB supply can deliver. Raise it
> only with a suitable 5V supply.

---

## Build & upload

```bash
pio run -e d1_mini          # build
pio run -e d1_mini -t upload # flash
pio device monitor          # 115200 baud diagnostics
```

Serial diagnostics are enabled by default (`-D SERIAL_DEBUG=1`). Set it to `0`
for a quieter, slightly smaller build.

---

## Dependencies

| Library | Version | Why |
|---------|---------|-----|
| `fastled/FastLED` | 3.10.1 | WS2812 strip driver (as requested) |
| `z3t0/IRremote`   | 4.7.1  | NEC receive; matches the reference projects |

**Why `IRremote` and not `IRremoteESP8266`?**
Both reference projects (the ESP32 SmartPoi firmware and the migrated Attiny
code) already use `IRremote` 4.x, and its ESP8266 port supports receive through
a Timer1 sample interrupt (`IRTimer.hpp`, `#elif defined(ESP8266)`). The K8
remote only ever needs the NEC command byte, which `IRremote` exposes as
`IrReceiver.decodedIRData.command`. `IRremoteESP8266` is a perfectly good
alternative on ESP8266 if you prefer it - only `K8Remote.cpp` would change.

> Note: `IRremote` 4.x cannot *send* via hardware PWM on ESP8266; this firmware
> never sends, so that limitation does not apply.

**FastLED + IR coexistence.** FastLED re-latches the strip with interrupts
temporarily delayed; `IRremote` samples the receiver from a Timer1 interrupt.
`FASTLED_INTERRUPT_RETRY_COUNT=1` is set in `platformio.ini` to keep both happy,
and the renderer only calls `FastLED.show()` when the displayed colour changes.

---

## K8 remote signal -> pattern map

The K8 remote uses **NEC** encoding. The firmware matches on the NEC **command
byte** only (the Attiny firmware ignores the address), so these are exactly the
values in `ReceiveIRLRemoteForAttiny.ino` (branch `master`).

| Button | Command | Pattern |
|--------|---------|---------|
| Red | `0x08` | solid red |
| Green | `0x09` | solid green |
| Blue | `0x0A` | solid blue |
| Yellow | `0x0B` | solid yellow |
| Magenta | `0x0C` | solid magenta |
| Cyan | `0x0D` | solid cyan |
| White | `0x0E` | solid white |
| Fade | `0x0F` | hue fade |
| RGBStrobe | `0x14` | red -> green -> blue strobe |
| Strobeplus | `0x15` | three-way strobe; pair cycles each press (R-B, B-G, G-R, C-M, M-Y, Y-C) |
| Rainbow | `0x16` | red, green, blue, cyan, yellow, magenta cycle |
| Halfstrobe | `0x17` | blue - red strobe |
| GRStrobe | `0x18` | green - red strobe |
| BGStrobe | `0x19` | blue - green strobe |
| Demo | `0x1A` | slow colour cycle |
| Next | `0x04` | strobe speed ++ (interval -20 ms, min 5 ms) |
| Previous | `0x05` | strobe speed -- (interval +20 ms, max 500 ms) |
| On | `0x06` | start recording a sequence |
| Off | `0x07` | stop recording / start playback, then LEDs off |
| Extra1 | `0x1B` | toggle 'flashy' strobe of the current solid colour |
| Extra2 | `0x11` | cyan - magenta strobe |
| Extra3 | `0x10` | magenta - yellow strobe |
| Extra4 | `0x12` | yellow - cyan strobe |
| Extra5 | `0x13` | off |

Startup colour is **blue**, matching `Blue()` in the Attiny `setup()`.

---

## Recording / playback

Pressing **On** starts recording; each subsequent colour/effect button is stored
with its timestamp, signal and strobe state (up to 50 events). Pressing
**Off** stops recording, saves to EEPROM and immediately plays the sequence
back in real time (the LEDs go dark first, as on the Attiny). Any new button
press during playback stops it.

Recording is optional: set `-D ENABLE_RECORDING=0` to remove it (and the
EEPROM writes) entirely.

---

## Source layout

```
platformio.ini        build configuration (env:d1_mini)
include/Globals.h     pins, NUM_LEDS, brightness, debug macros
include/K8Remote.h    K8 signal constants + IR receiver API
src/K8Remote.cpp      IRremote NEC receive, command -> signal mapping
include/K8Colours.h   K8 colour/pattern table + renderer API
src/K8Colours.cpp     colour table + FastLED rendering
src/main.cpp          setup/loop and the controller state machine
```

---

## Differences from the Attiny original

* WS2812 strip (FastLED) instead of three LEDs switched through transistors.
* `Demo` steps every ~1 s (Attiny used a fixed 10 s); `Fade` is a hue fade.
* Startup does **not** cycle to a new pattern each boot (the Attiny wrote
  `lastPattern` to EEPROM on every power-up); it starts on blue every time.
* Recordings are written to EEPROM once when recording stops, not on every
  button press, to limit flash wear.

---

## References

* Original Attiny K8 firmware: `ReceiveIRLRemoteForAttiny` (`tomjuggler/K8_Alternative_Firmware`, branch `master`).
* ESP32 K8 reference: `SmartPoi_ESP32_Single_Colour_Remote` (`include/K8Colours.h`, `src/K8Colours.cpp`).
* IRremote 4.x: https://github.com/Arduino-IRremote/Arduino-IRremote
* FastLED: https://fastled.io