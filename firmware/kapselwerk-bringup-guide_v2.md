# Kapselwerk bring-up firmware, guide v2

1 Dec 2026. Replaces v1 (`archive/kapselwerk-bringup-guide_v1.md`): sound is now the MAX98357A
amp and speaker (DEC-02, `hardware/wiring/kapselwerk-wiring_v2.md`), the encoder decoder is new,
and there is a unit-by-unit rebuild plan after the 1 Dec short.

## Flash and connect

Plug the S3's own USB-C into the Mac (never the back-cap USB-C at the same time). From `firmware/`:

```bash
~/.platformio/penv/bin/pio run -e bringup -t upload
```

```bash
~/.platformio/penv/bin/pio device monitor -b 115200
```

The board shows up as two ports. Serial is on the CH343 one (`/dev/cu.usbmodem5B21…`). **Opening
that port resets the S3**, so keep one monitor open rather than reconnecting for each command.

## Rebuild, one unit at a time (after the 1 Dec short)

The MAX98357A shorted the power board's GND and 3V3, so every module ran on reversed power for a
while. Add one unit at a time, with the S3 unplugged each time you wire, and run its check.

| # | Add | First, with power off | Then type | Pass |
|---|---|---|---|---|
| 0 | power board only (J2: 5V, GND, 3V3, SDA, SCL) | S3 GND ↔ GND rail beeps; 3V3 ↔ GND and 5V ↔ GND don't | `r`, then meter | reset reason **power on**; GND rail 0 V and 3V3 rail 3.3 V against the S3's GND |
| 1 | OLED on J5 | its pin labels match J5 (GND, VCC, SCL, SDA) | `i`, `o` | 0x3C found, frame and text show, **stays cool** |
| 2 | GY-302 on J6 | VCC on 3V3, ADDR on GND | `i`, `x` | 0x23 found, lux rises with a light (`q` stops) |
| 3 | round screen on J4 + six signals | VCC/GND match the tab's labels | `s`, `+`/`-` | pattern upright at rotation 90, backlight dims |
| 4 | encoder + RADAR on J7, CLK 39, DT 40, SW 5, RADAR **47** (was 6, brief §10 PINS-01) | encoder + on **3V3** | `k` | 10 clicks each way = exactly 10; one event per press |
| 5 | amp last: VIN **5V**, GND, BCLK 16, LRC 17, DIN 18 | amp alone: **VIN ↔ GND must not beep** (check for a solder bridge between those two adjacent pins) | `z`, `b` | 8 soft rising notes, silent at boot and after |

After each step, `p` (pin check) is a quick health check. Pins whose module is unwired read "free".
Expected once wired: I²C and encoder pins read "held HIGH" (the modules' pull-ups); the amp pins
may read "held LOW" (its pull-downs). **The amp's pins or RADAR reading "held HIGH" means a module's
GND is not at 0 V, so unplug.** `p` restarts the board afterwards.

## All commands

| Key | Check |
|---|---|
| `r` | boot report: flash, PSRAM, reset reason (catches brownouts), chip temperature |
| `m` | full PSRAM test |
| `l` / `L` | on-board RGB LED on GPIO 38 / 48 |
| `p` | pull-up/pull-down check of every used and spare pin, then restart |
| `a` | report, PSRAM test, I²C scan and OLED in one go |
| `i`, `I`, `o`, `O`, `x` | I²C scan, scan with SDA/SCL swapped, OLED test, OLED all pixels on, live lux |
| `s`, `t`, `c`, `n`, `+`, `-`, `f` | screen pattern, rotate, red/blue, invert, backlight, 40/80 MHz speed |
| `k`, `K`, `e` | live knobs, raw edge capture of one click, 4 ↔ 2 edges per detent |
| `v`, `0` `5` `1`, `[` `]`, `w` | servo sweep, hold 0/50/100, nudge the held end, release |
| `z`, `b` | speaker scale and beep (I²S, 15 % volume) |

## Found on the bench so far

- S3: 16 MB flash, 8 MB PSRAM, 0 PSRAM errors, all 23 checked GPIOs good, RGB LED on 38.
- Round screen (30 Nov, before the short): Pultwerk01's init works; upright at **rotation 90**
  (MADCTL 0x60), RGB, no inversion, centred; clean at 80 MHz (27 fps blocking).
- OLED: works at 0x3C (1 Dec, before the short).
- Encoder: rests at CLK 1 / DT 1, one full cycle per click, clockwise 11 → 01 → 00 → 10 → 11.
  Interrupt decoding miscounted (contact bounce), so it is now sampled every 0.5 ms and counted
  once per return to rest. The 10-click check of this decoder is still to do.
- Push switch: one event per press, 10 ms debounce.
