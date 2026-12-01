# Kapselwerk — breadboard experience test v1

30 November 2026. Standalone experiment for Badr's ESP32-S3, clickable encoder, 0.91-inch OLED and one tactile/MX button. This tests the physical interaction before the round-display driver, servo and enclosure are involved. It does not change the final product's decided controls or Claude Code's production-firmware ownership.

## 1. Parts and power

- ESP32-S3 development board, ideally the N16R8 specified in the build brief.
- The pictured encoder module with CLK, DT, SW, + and GND pins.
- One 128×32 SSD1306 I²C OLED, with four pins.
- One normally-open tactile button, or one MX switch using its two metal contacts.
- A solderless breadboard or socketed prototyping board, jumper wires, and a USB **data** cable.

Power the controller from its own USB connector. Power the encoder module and OLED from the controller's **3V3**, with a common GND. Leave the red USB-C breakout, servo, amp and other peripherals disconnected for this first test. The encoder module may pull its signals up to its supply, so powering it from5V is inappropriate for direct ESP32 GPIO connections.

If this is a solderless breadboard, place the S3 across the centre gap so opposite header rows cannot share a connected strip. Check that jumper connections remain accessible. A perfboard with separate solder pads has no automatic row/rail connections; use female sockets and explicit wiring. Do not solder to the S3 itself. The 84×35 outline does not tell us its electrical connectivity.

## 2. Wiring — controller unpowered

Use the **printed GPIO labels**, not header position numbers. This retains the brief's proposed pin assignment. The actual S3 board has not been photographed/verified in this session; check its labels before connecting. Espressif's DevKitC-1 reference layout exposes all six chosen GPIOs, but a clone's physical arrangement can differ.

| Component pin | ESP32-S3 connection |
|---|---|
| Encoder `+` / VCC | `3V3` |
| Encoder GND | GND |
| Encoder CLK | GPIO39 |
| Encoder DT | GPIO40 |
| Encoder SW | GPIO5 |
| OLED VCC | `3V3` |
| OLED GND | GND |
| OLED SDA | GPIO1 |
| OLED SCL | GPIO2 |
| Back button, contact A | GPIO6 |
| Back button, contact B | GND |

The brief records OLED pin order GND, VCC, SCL, SDA. Follow each actual printed label rather than assuming that order for another module. Encoder pin order is also determined by the module's labels.

Firmware enables internal pull-ups on encoder signals and the Back button. For a four-leg tactile switch, choose contacts that are open at rest and connected only when pressed; some legs are permanently paired. An MX switch's plastic locating pin is not a contact. Shared breadboard rails are optional: they simply distribute3V3 and GND. Check for split rails if using them.

Hold the encoder board securely while testing, with its solder joints clear of metal. Its shaft nut can secure it to a temporary thin panel if available. Avoid judging the interaction while the module slides around on loose wires.

## 3. Open the sketch

Open `bench/kapselwerk_bench_v1/kapselwerk_bench_v1.ino` in Arduino IDE. Keep `bench_model_v1.h` beside it; it contains the input and timer logic.

Install **esp32 by Espressif Systems** using Boards Manager if absent. Its official package index is:

https://espressif.github.io/arduino-esp32/package_esp32_index.json

Install these using Library Manager, including dependencies:

- Adafruit SSD1306
- Adafruit GFX Library
- Adafruit BusIO

For the documented N16R8 board, select **ESP32S3 Dev Module**, Flash Size **16MB**, and PSRAM **OPI PSRAM**. These are board assumptions from the brief: use the actual module's configuration if its marking differs. The small bench program itself does not require PSRAM, but startup prints its detected size. Do not assume the number16 describes RAM.

For the S3's native USB interface, enable **USB CDC On Boot**; Espressif documents upload mode **UART0 / Hardware CDC**. Select the port which appears when this board is connected. If instead using a separate USB-to-UART bridge interface, USB CDC settings and the Serial Monitor route differ; use that interface's board instructions, and disable USB CDC On Boot if you want `Serial` on UART0. The board's CH334 hub alone does not identify which serial interface you selected.

Click Verify, then Upload. Upload replaces whatever program is currently on this S3, so use the board allocated to this experiment. If initial upload needs download mode: hold BOOT, tap RESET, release BOOT, then retry. Open Serial Monitor at **115200baud**; reset after opening it to see the startup diagnostics. A new board is not automatically in download mode merely because it is connected.

## 4. What the prototype does

| Where you are | Turn encoder | Click encoder | Back button |
|---|---|---|---|
| Home | Choose TIMER or INPUTS | Open selection | Stay at Home |
| Timer SET | Adjust in15-second steps,15seconds to60minutes | Start | Return Home |
| Timer RUNNING | No adjustment | Pause | Return Home; countdown continues |
| Timer PAUSED | No adjustment | Resume | Return Home; stays paused |
| Timer DONE | No adjustment | Reset to the chosen duration | Return Home |
| INPUTS | Change the reported position | No action | Return Home |
| Display asleep | Ignored | Wake; first click is consumed | Short press wakes; no extra navigation |

Hold Back for1.5seconds to turn the display off/on. Release after a hold does not also go Back. The timer continues while the OLED is off. At completion it remains asleep until deliberately woken. This version is silent, has no persistence across reboot, no cancellation menu and no servo output; the controller's reset button restarts the experiment and clears a running timer.

Initial duration is1minute. To try a quick cycle, enter TIMER, turn down to15seconds, and click. The timer shows remaining time, elapsed percentage and a small progress bar. Home shows active timer status while allowing navigation. The OLED is only the test interface; the final round-screen design is not represented by this small layout.

## 5. First checks

1. Start with the OLED and3V3/GND connections. Power up: it should show `KAPSELWERK BENCH` and `TIMER`. The sketch probes0x3C and0x3D. With no OLED detected, controls still report over Serial.
2. Power down, attach the encoder and Back button using the table, then reconnect USB.
3. Turn to INPUTS and click. Ten clockwise notches should change POS by ten; ten anticlockwise notches should return to the starting value. The diagnostic position also includes turns made in other awake views. Record the value before counting.
4. If one menu step takes two notches, change `EDGES_PER_DETENT` from4 to2 near the top of the sketch, Verify and Upload again. If each notch gives two steps with2, return to4. If clockwise goes the wrong way, change `ENCODER_DIRECTION` from1 to-1. The exact mechanical detent pattern is not known from the photos.
5. On INPUTS, SW should show1 while the encoder is pressed and0 released. BACK should show1 while the Back button is pressed. Pressing Back will leave this view on release.
6. Run a15-second timer, go Home and back, pause/resume it, and try sleep/wake while it runs. Confirm no accidental action occurs on waking or on release after a hold.
7. Turn quickly while the OLED refreshes. Repeated missed/reversed counts mean the wiring/decoder needs investigation before adding peripherals. Inputs are interrupt-driven; the small OLED redraws about20times per second.

If OLED initialization fails, Serial prints a message. Check labels/power, address and module type. This sketch expects SSD1306, not SH1106. A device can acknowledge I²C without being the expected controller. If wiring is long/noisy, change `OLED_CLOCK` from400000 to100000. I²C pull-ups must terminate at3.3V; many modules include them, but their presence is not verified here.

## 6. Add the gauge afterward

GPIO4 stays reserved for the servo. The current sketch deliberately never drives it. First test the controls without a servo attached. For the next code revision, power the servo from an appropriate separate regulated5V supply, join its ground to S3GND, and connect only its signal to GPIO4. Keep that supply's positive rail separate from the USB-powered controller's3V3/5V pins unless a combined supply design has been explicitly checked. A large capacitor near the servo can help with transients, but does not replace a suitable supply. Check the actual servo's signal requirements and calibrate its travel without the needle fitted.

The desired next result is: the needle follows elapsed percentage after Start, stops during Pause, and reaches100 at completion. Add the round screen after this interaction works. It needs the GC9B72-specific driver work recorded in the build brief.

## Verification and handoff

Portable C++ tests cover contact bounce and reversal, click/hold suppression, boot-held input, timer navigation and pause, sleep/wake, millisecond rollover and range limits. Run from the project root:

```sh
clang++ -std=c++11 -Wall -Wextra -Werror bench/tests/bench_model_test_v1.cpp -o /tmp/kapselwerk-bench-model-test-v1
/tmp/kapselwerk-bench-model-test-v1
```

Target compilation and linking passed for ESP32-S3 with16MB flash/OPI PSRAM settings using the locally available Arduino-ESP32 core2.0.17 (PlatformIO Espressif32 6.9.0) and upstream Adafruit library sources. Static RAM usage was19,996bytes and program size300,949bytes; these are linker figures, not runtime peak measurements. A target build with the production plan's core3.x was not verified: its additional toolchain could not be downloaded in this session. This bench uses APIs common to the two versions, but that is not a substitute for a3.x compile. No upload or physical test has been performed by Codex. Firmware completion is not evidence that this particular board's labels, OLED or encoder have been verified.

Official references:

- https://documentation.espressif.com/api/resource/path/docs/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide.html
- https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html
- https://docs.espressif.com/projects/arduino-esp32/en/latest/api/gpio.html
- https://docs.espressif.com/projects/arduino-esp32/en/latest/api/i2c.html
- https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/cdc_dfu_flash.html
- https://github.com/adafruit/Adafruit_SSD1306
- https://github.com/adafruit/Adafruit-GFX-Library
