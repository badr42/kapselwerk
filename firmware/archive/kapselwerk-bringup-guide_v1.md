# Kapselwerk bring-up firmware, guide v1

30 Nov 2026. The bench firmware the wiring chart's §6 asks for
(`hardware/wiring/kapselwerk-wiring_v1.md`). A serial menu with one check per wiring step.
It is not the product firmware; it proves the S3 and then each part as you wire it.

## Flash it (step 1: the S3 alone, nothing wired)

1. Seat the S3 on the prototyping board with **nothing else connected**. Plug a USB **data**
   cable into the S3's USB-C.
2. From the `firmware/` folder:

   ```bash
   ~/.platformio/penv/bin/pio run -e bringup -t upload
   ```

   ```bash
   ~/.platformio/penv/bin/pio device monitor -b 115200
   ```

   If the upload can't connect: hold **BOOT**, tap **RST**, let go of BOOT, and upload again.
   After the upload, tap RST once so the boot report prints while the monitor is open.
3. Same platform and settings as Crankpad (same S3 listing): PlatformIO espressif32 6.9.0,
   Arduino-ESP32 2.0.17, 16 MB flash, OPI PSRAM. Serial comes out of the board's own USB-C
   through its CH334P hub, like Crankpad.

## Step 1 checks

| Key | Check | Pass |
|---|---|---|
| (boot) | boot report prints by itself | `Flash ... 16 MB ... PASS`, `PSRAM ... 8 MB ... PASS`, `Result PASS` |
| `m` | writes and reads back the whole PSRAM | `0 bad words  PASS` |
| `l` | on-board RGB LED cycles red, green, blue on GPIO 38 (`L` tries 48) | you see the colours; it then stays dim green = alive |
| `p` | pull-up/pull-down on all 14 GPIOs the capsule uses and the 9 spares | `0 pin(s) not free` with nothing wired. The board restarts after. |
| `a` | runs the report, the PSRAM test and an I²C scan in one go | `chip PASS` |

The reset reason in the report also catches brown-outs later, once the servo is on the 5 V rail.

## Later steps (same firmware, as you wire)

| Chart §6 step | Keys | What to look for |
|---|---|---|
| 3 power | `r` | the S3 still boots on the rails; measure 3.3 V and 4.6–5.1 V with a meter |
| 4 I²C | `i`, `o`, `x` | scan finds 0x3C and 0x23; the OLED shows a frame round its edge and KAPSELWERK; lux rises with a light on the sensor (`q` stops) |
| 5 screen | `s`, `t`, `c`, `n`, `+`/`-`, `f` | red block top, green right, blue bottom, `TOP` upright with the tab to the right (press `t` until it is, and note the rotation printed); grey ring even all round; `f` reports frames/s at 40 and 80 MHz |
| 6 knobs | `k`, `e` | one step per detent each way, clockwise = +; one press/release per click. If one click gives two steps or half a step, press `e` (4 ↔ 2 edges per detent) and tell Claude Code which works |
| 7 servo | `v`, `0` `5` `1`, `[` `]`, `w` | needle **off**. Sweeps about 120° and parks at 0. Hold 0 or 100 and nudge with `[` `]` to find the dial's ends; note the two µs values it prints |
| 7 buzzer | `z`, `b` | 15 rising notes, silent at boot and after |

Report back: the boot report, which screen rotation stood upright, whether `c` or `n` was
needed, frames/s and whether 80 MHz looked clean, edges per detent, which way is clockwise,
and the servo's two µs values. Those go into the production firmware's defaults.

## Pins

All pins are in `include/pins.h` (brief §5). For the wiring chart's **Plan B**, build with
`-DKAPSEL_PLAN_B=1` (add it to `build_flags` in `platformio.ini`) or change the default in
`pins.h`. The boot report prints which plan is built.

## Notes

- GC9B72 init is Pultwerk01's (Python `gc9b72` 0.1.0, from xboot), RGB565, no inversion, RGB
  order. The screen is drawn with plain SPI writes; the product firmware will use DMA and a
  PSRAM frame buffer.
- No libraries are downloaded: the OLED driver and 5 × 7 font are built in.
- The firmware drives GPIO 16 (buzzer) low first thing at boot, and never drives the servo
  until you ask.
- Built here, 30 Nov 2026: RAM 21.5 KB static, flash 331 KB, no warnings. Not yet flashed:
  no S3 was connected to this Mac when it was built.
