# Kapselwerk – build brief v1

*26 Nov 2026. Shared between Badr, the design chat (Claude in the "3d Print" project) and Claude Code.*

Kapselwerk is the capsule clock-radio version of Pultwerk. It has the same idea as Pultwerk01 (a round screen, a needle gauge, sound, two keys and a phone control page), a new body, a small OLED as a third display, and an **ESP32-S3** in place of the Raspberry Pi.

Design board with renders, drawings and the print plan: https://claude.ai/artifact/JPmibCTfJmASPAAxEvRbVi#artboard-Capsule

---

## 1. What is in this folder

- On 26 Nov 2026 the Pultwerk01 code was copied here as it was from `~/Documents/GitHub/pultwerk01` (github.com/badr42/pultwerk01). The copy leaves out `.git`, `__pycache__` and the old `pultwerk01-app.zip` bundle.
- That code is **Python for a Raspberry Pi Zero 2 W. It does not run on the ESP32.** It is the reference implementation, meaning the spec for every screen, metric, sound, setting and API. It also supplies assets to reuse: `fonts/`, `web_ui.html`, `wifi_ui.html` and the settings schema in `settings.py`.
- The Pi-only files are: `install.sh`, `update.sh`, `prepare-image.sh`, `monitor.sh`, `install-monitor.sh`, the `*.service` and `*.timer` files, and `requirements.txt`.
- `hardware/` holds the printable enclosure (v1, 28 Nov 2026), laid out like Crankpad's:
  - `hardware/case/` has only the STLs to print, in print orientation.
  - `hardware/archive/case/` has `kapselwerk-print-guide_v3.md` (plates, hardware, assembly), `previews/` and the replaced files.
  - `hardware/print-tests/` has the fit-test coupons.
  - `hardware/src/` has the parametric model (`enclosure_v3.py`) with its export and check scripts, and `schematic_v2.py`.
  - `hardware/wiring/` has the wiring chart (`kapselwerk-wiring_v2.md`) and the schematic (`kapselwerk-schematic_v2.svg` / `.png`).
  
  The design chat maintains it. Claude Code may re-run the scripts but should log any change here first.
- This folder is **not a git repo yet**, and nothing goes to GitHub until Badr says so. He will publish it later as a new repo, probably `badr42/kapselwerk`. `LICENSE` is Apache 2.0, copied from Pultwerk01.

## 2. How we work

- **Claude Code writes all the code.** The design chat owns the hardware, the enclosure and design decisions. Badr carries prompts between the two.
- **This file is the contract between them.** Read it first. Keep §9 Status and §10 Questions for the design chat up to date. The design chat can read this folder on Badr's Mac and checks those sections.
- **Don't change anything under "Decided"** without first logging it in §10.
- **Versioned names:** files made for Badr carry a version in their name (`_v1`, `_v2`). When the decisions here change in substance, copy this file to `kapselwerk-brief_v2.md` and edit the copy.
- **No new STL files without asking Badr first.** The v1 set in `hardware/` was made at his request on 28 Nov 2026.

## 3. The device (concept, not yet final)

- **Body:** a pill shape, **176 × 90 × 62 mm**, 106 mm tall including the knobs and feet. The front is a stadium with a 4 mm rounded edge. The back rounds off at R30 all the way round, leaving a small flat oval. It splits 32 mm behind the face into a **front sleeve** and a **back cap**, with a seam line between them like a real capsule. Body in **SUNLU PLA Matte red** (it was matte orange until 30 Nov); panel and inner parts in black eSUN PLA+, rings, dial and knobs in cream eSUN PLA+.
- **Front:** one black panel. From the left, as seen from the front:
  - the 2.1" round screen, centred 45 mm from the left end, behind a Ø55 window with a cream ring
  - the needle gauge, centred at 107 mm: a **fixed dial** (universal 0–100 scale, not swappable) seen 3 mm deep through a Ø40.4 window, with a cream ring
  - the 0.91" OLED, centred at 148.5 mm, behind a 24 × 9 window (no wordmark since panel v3)
  - an orbit logo below the OLED, whose orange star is the light sensor's window
- **Top:** two knobs, centred 18 mm behind the face so their collars clear the seam. The big knurled one (Ø22, 14.5 tall) is **NEXT**: a **KY-040 rotary encoder** that turns and clicks (enclosure v3). The small one (Ø14) is **RADAR** (key B) on an MX-style switch.
- **Back cap:** the flat back oval holds the speaker grille and the USB-C power port, with vents underneath. The **S3 plugs into Badr's 84 × 35 prototyping board** on its own header pins and is **never soldered**. The board sits on a printed floor tray under the servo, and the S3's USB-C faces right. Do the first flash on the bench before the tray goes in. After that, update over OTA. With the cap off, a right-angle USB-C cable may just reach the port. A printed **chassis plate** just behind the seam carries a 4 × 6 cm perfboard, the power board (power rails, caps, pin headers and the MAX98357A amp; see `hardware/wiring/kapselwerk-wiring_v2.md`). The speaker (held behind the grille) and the USB-C board mount inside the cap, so their leads need a plug, or slack, for the cap to come off.

## 4. Hardware

| Part | Detail | Interface | Notes |
|---|---|---|---|
| MCU | ESP32-S3 dev board, **N16R8** (16 MB flash, 8 MB octal PSRAM), USB-C with CH334P hub, DevKitC-1 style pinout | – | A new board is on order: the 2-pack's spare went into the crank console. Buy the same CH334P listing so this pin map holds. It plugs into Badr's 84 × 35 prototyping board, so wire everything to that board and never solder to the S3. Assumed 63 × 26 mm: **measure it**. |
| Round screen | EstarDyn 2.10" round IPS, **360 × 360**, **GC9B72** driver | SPI, DC, RST, PWM backlight | **Mounted turned 90°, with its pin tab pointing right** as seen from the front. Rotate the picture in software so it shows upright. A second screen still has to be bought. |
| OLED | 0.91" **128 × 32**, SSD1306 | I²C, usually at 0x3C | Board pin order is **GND, VCC, SCL, SDA** (GND first). Runs on 3.3 V. Lit area is 22.4 × 5.6 mm. |
| Light sensor | GY-302 (BH1750) | I²C 0x23 | New: Pultwerk01's code has no light sensor. |
| Gauge | SG90-class micro servo | LEDC PWM, 50 Hz | Fixed universal 0–100 dial. The same calibration idea as Pultwerk01 (`min_angle` / `max_angle` / `park_angle`), mapped onto a −90° to +90° arc (dial v2, DEC-03; v1 was −60° to +60°). |
| Dial light | **None** (dropped 30 Nov) | – | GPIO 7 is now spare. |
| Audio | **MAX98357A I²S amp + Badr's Ø28 × 5 mm speaker** (decided 30 Nov, DEC-02), in the back cap. | I²S on three pins: **BCLK 16, LRC 17, DIN 18**. SD and GAIN left open (amp on, mono mix, 9 dB). The amp sits on the power board, 5 V from the rail; its OUT+ / OUT− go to J8. | Plays Pultwerk01's sounds as they are (tones, chimes, chiptunes, with real volume and fades). Badr reads the speaker's impedance and rated power off its back; the firmware **caps the output level** (the amp can give about 3 W, more than a small speaker takes) and ramps up from silence, with the amp idle at boot. Keep the sound layer behind one interface. |
| Keys | **NEXT:** KY-040 rotary encoder (EC11, detents, push switch), powered from **3.3 V** (its pull-ups go to its + pin). **RADAR:** 1 × MX-style keyboard switch (brown tactile, 3-pin) | encoder CLK / DT on GPIO, push and RADAR switch to GND with internal pull-up | The encoder replaces the MX switch under NEXT (enclosure v3, 30 Nov). The click keeps key A's role until §6 changes (see UX-02 in §10). **Debounce about 10 ms** on the RADAR switch and the encoder's push. |
| Power | USB-C breakout in the back cap (5.1 kΩ CC) → J1 on the power board → 3 A polyfuse (Badr's JK30) → 5 V rail → S3 5V pin, servo and amp. The 3V3 rail comes from the S3's 3V3 pin. | – | 1000 µF at the servo, 2 × 100 µF at the screen's 3V3. Wiring chart: `hardware/wiring/kapselwerk-wiring_v2.md`. The S3's own USB-C is for flashing only. Don't plug it in while the 5 V rail is powered unless its VBUS diode is confirmed. |

## 5. Pin map (a proposal: check it against the board's silkscreen before wiring)

**Don't use:**
- GPIO 0, 3, 45, 46 (strapping)
- 19, 20 (USB)
- 26–32 (flash)
- 33–37 (octal PSRAM on R8)
- 43, 44 (UART0 to the USB bridge)
- 38 or 48 (the on-board RGB LED, depending on board revision)

| Function | GPIO |
|---|---|
| Screen SCK / MOSI / CS (FSPI IO-MUX pins, good for 40–80 MHz) | 12 / 11 / 10 |
| Screen DC / RST / backlight (LEDC) | 9 / 14 / 21 |
| I²C SDA / SCL (OLED + BH1750) | 1 / 2 |
| I²S BCLK / LRC / DIN (amp, speaker) | 16 / 17 / 18 |
| Servo (LEDC) | 4 |
| Key A NEXT (encoder push) / Key B RADAR | 5 / 6 |
| Encoder CLK / DT (KY-040 on NEXT) | 39 / 40 |
| Spare | 7, 8, 13, 15, 41, 42, 47 |

**Plan B** (wiring chart §1), only if the S3's back row has no free breadboard hole once it's seated: screen BL 13, encoder CLK 15, DT 7, I²C SCL 8, so four of the back row's five wires leave it. I²C SDA stays on GPIO 1 (the front row has 15 usable GPIOs and the build needs 16), so that one wire still needs a free back-row hole. Keep all pins in one `pins.h` so this is a one-file change. Badr reports which plan after seating the S3.

## 6. Decided

1. ESP32-S3 N16R8, with all the Pultwerk01 peripherals plus the OLED and the BH1750.
2. The capsule body and front layout in §3, which is the concept being taken forward.
3. The round screen mounts turned 90° (tab to the right).
4. Knob A = NEXT and knob B = RADAR, with Pultwerk01's key behaviour.
5. The data sources stay the same: Yahoo Finance, Open-Meteo, aladhan.com (Umm al-Qura, method 4), and airplanes.live / adsb.lol. None need an account.
6. Location: Riyadh, Asia/Riyadh (UTC+3), lat 24.7136, lon 46.6753 (from `config.example.toml`).
7. Body colour: **SUNLU PLA Matte red**, one colour for both sleeve and cap (matte orange until 30 Nov; logged in §10).
8. Sound: the MAX98357A I²S amp (GPIO 16 / 17 / 18) with Badr's Ø28 × 5 mm speaker; no piezo, no driver transistor (DEC-02, 30 Nov).
9. No dial light (30 Nov).

## 7. Software plan (Claude Code confirms or changes it and records why in §9)

- **Stack:** PlatformIO with Arduino-ESP32 (core 3.x), using LVGL 9 or LovyanGFX for drawing. Put it in a new `firmware/` folder. Once the port is complete, the Python files can move to `reference/pultwerk01/`.
- **GC9B72:** there is no ready-made ESP32 driver; Espressif only ships `esp_lcd_gc9b71`. Port the init sequence from the Python `gc9b72` package that Pultwerk01 installs (`pip download gc9b72` to read it). Bring up rotation and the backlight PWM first.
- **Frames:** 360 × 360 RGB565 is about 259 KB per buffer. Keep two in PSRAM for crossfades, and push them by SPI DMA at 40 MHz, then try 80 MHz.
- **Arabic:** use LVGL's Arabic/Persian shaping (`LV_USE_ARABIC_PERSIAN_CHARS`) and BiDi, with Noto Kufi Arabic converted from `fonts/NotoKufiArabic-VF.ttf` with the glyphs needed. **Test this early.** It is the biggest risk, since it decides whether the Hijri and Arabic date screens work.
- **Control page:** serve `web_ui.html` from LittleFS and **keep the same JSON API**, so the page changes as little as possible:
  - `GET /api/state`, `/api/status`, `/api/screen.png` (a BMP or raw frame is fine if the page is adjusted)
  - `POST /api/settings`, `/api/action`
  - `GET`, `POST` and `DELETE /api/photos`, plus `/api/photos/thumb`
  - `GET` and `POST /api/wifi`
- **Photos:** the page shrinks uploads before sending them (currently to 1440 px in `shrink()`). Change that to **360 px**. Store photos as JPEG in LittleFS and decode with JPEGDEC or esp_jpeg.
- **Settings:** the same schema and defaults as `settings.py`, stored as JSON in LittleFS.
- **Wi-Fi setup:** a SoftAP called `Kapselwerk-Setup` with a captive portal, using the same flow and timings as `wifi_setup.py` and `[wifi]`.
- **Updates:** OTA from GitHub Releases with rollback. A new build has to keep running for 60 s before it marks itself valid, the same rule as Pultwerk01's `update.sh`. The repo name is still to be confirmed.
- **Rename:** "Pultwerk" becomes "Kapselwerk" in the UI, the hotspot, the README, the hostname (`kapselwerk.local`) and so on.

### Feature parity (from `settings.py` and the README)

- **Screens:** photo, clock, date, calendar, worldclock, progress, countdown, hijri, arabic, prayer, occasions, price, weather, forecast, uv, wind, aqi, sun, moon, retro, orbit (game), needle (game) and system, plus the radar on key B.
- **Gauge metrics:** off, temp, humidity, wind, aqi, price_change, prayer, daylight, moon, planes, uv, year, hijri_month and day. The Pi's `cpu_temp` becomes chip temperature.
- **Sounds:** key, hour, prayer, price, plane, boot, alarm and game. These include the chiptune start-up and the retro start-up sequence.
- **Other features:** sleep schedule and sleep animations, announcements, and the temperature alarm (the Pi's CPU temperature becomes the S3's internal sensor, with a limit to retune).

### New on Kapselwerk

- **OLED as a second display** (proposal): one value at a time in a large font, such as outdoor temperature with a condition icon, the next prayer countdown or the first ticker's change. It should either follow the round screen or rotate on its own, and be configurable on the page. It dims at night, goes off in sleep, and shifts by a pixel or two every few minutes so static text doesn't burn in.
- **Auto brightness from the BH1750:** log-scaled lux mapped between a minimum and maximum for both displays. The page keeps a manual override.
- **Quiet hours** also freeze the servo, so it doesn't buzz at night by the bed.

### Suggested order

1. Bring-up: PSRAM check, the screen (init, rotation, backlight), the OLED, BH1750, the keys, a servo sweep and a speaker tone through the amp (see the order and checks in the wiring chart §6).
2. Core: Wi-Fi with setup AP, NTP, settings, the control page, OTA.
3. Screens, in priority order: clock, date, prayer, Hijri, weather, prices, photos, radar. Then the rest.
4. Retro animations, sleep art and the two games.

## 8. Design facts that touch the code

- Screen rotation: the pin tab points right as seen from the front, so the picture has to be rotated to stand upright. Confirm the direction on the bench.
- OLED: 128 × 32, with a window of 24 × 9 mm (glass edges hidden). Keep content inside the lit area.
- Gauge sweep (dial v2, DEC-03): the dial covers **180°**. 0 sits 90° left of straight up and 100 sits 90° right, with ticks every 5 (v1 was 120°, ±60°). The servo needs a calibrated pulse for each end (proposal: two settings, `gauge_us_0` and `gauge_us_100`) and a 'needle to 0' command for assembly. The needle is pressed onto the spline while the servo holds 0.
- Gauge: the dial is fixed, with a universal 0–100 scale and no unit printed on it. Every metric has to map onto 0–100 (proposal: a min and max per metric in settings). Since the dial can't say what it shows, the OLED next to it should show the metric's name and value for a few seconds whenever the metric changes, and on a long press of knob A.
- Parts still being decided in the design chat: whether the body stands upright or leans back slightly, and the 0.91" vs 0.96" OLED. Decided since: the big knob is a KY-040 encoder (30 Nov); the body is red matte (SUNLU) with black and cream eSUN PLA+ (30 Nov). A 0.96" (128 × 64) would change the OLED layouts.

### Fits used in the enclosure model (matte PLA, 0.4 nozzle; for whoever models the CAD)

Updated for enclosure v3 (30 Nov). `hardware/archive/case/kapselwerk-print-guide_v3.md` is the full reference. Check these with the fit-test coupons (`hardware/print-tests/kapselwerk-fit-*_v1.stl`) before the long prints, because matte filaments vary in flow.

| Where | Fit |
|---|---|
| Panel in the sleeve pocket | 0.2 per side. It seats on a front lip that overlaps it by 0.8. Four posts on the chassis press it forward with 0.1 preload. |
| Round screen | **Exactly Pultwerk01's mount** (enclosure v2): a Ø55 window in a 2.4 mm wall, with the glass resting on it. The locating ring is Ø59.6 × 3.4, open 32 mm for the pin tab, which points right. A 1.6 mm clamp presses the screen 0.1 and is held by 4 × M2.5 × 5 countersunk self-tapping screws into posts. Those holes and the gauge bracket's are blind from the back and stop 1.4 mm short of the face, so no screw shows at the front (Badr, 30 Nov: keep the screws, nothing visible on the face). The tab is 30 wide and reaches 8 beyond the disc, with 12 mm of plug room beyond it. |
| Fixed dial | Ø42.4 × 1.6 disc behind a Ø40.4 window (face 3 mm deep). A recess in the panel back locates it, and the gauge bracket (screwed to two panel bosses) clamps it. The SG90 screws to posts on that bracket. The needle hub goes through a Ø8 hole with 0.3 clearance and stops 0.2 short of the servo tower. The blade runs 1.1 above the face. The servo sits 3.6 mm further forward than with the cartridge. |
| Bezel rings | Three Ø1.6 pegs each, in Ø1.8 blind holes 1.2 deep that sit under the rings (Badr, 30 Nov: keep the pegs, nothing visible at the front once the rings are on). |
| OLED | Glass 30 × 11.5 in 31 × 12.4. PCB 38 × 12 in 38.6 × 12.6. OLED centre 148.5 mm from the left end. |
| Knobs | NEXT: `knob-a-cap_v2` pushes onto the encoder's Ø6 shaft (D bore 6.15 / 4.60, 9.7 mm engaged); the encoder bolts up through a Ø7.4 hole with its washer and nut, its body held between two anti-twist ribs under a 1.5 mm boss. RADAR: stem Ø9.8 in Ø10.6, pushed onto the MX switch's cross (socket 1.35 wide), stops on its collar after 3.0 of travel. |
| Sleeve, cap and chassis | The sleeve and the cap both slide over a black chassis joiner ring (0.25 per side) that spans the seam. Each is held by two M2.5 × 6 screws from below into inserts in the chassis. |
| Speaker seat | Ø28 speaker in a seat ring (OD 31.6, ID 28.4, 2.5 tall) behind the grille. Hold it with a ring of foam tape or a few dabs of hot glue; no adapter part. |
| ESP board and S3 | Badr's prototyping board is 84 × 35 (measured; up to 9 thick assumed). It is taped onto a black tray (`esp-tray_v2`) at y 9.1–44.1 and z from 6 (mm behind the face / above the bottom). The tray carries the board's front 18 mm; the back overhangs the chassis ring and runs into the cap. The chassis plate is open below 24 mm, so the board plus the S3 must stay under 18 mm tall. |
| Inserts | Four M2.5 × 3 × 3.5, in the chassis bottom bosses, in Ø3.2 × 3.6 holes with a Ø2.7 run-out behind. Screw clearance 2.8, self-tap pilot 2.1, head counterbore 5.8. |
| Knob switch / encoder | RADAR's MX switch clips into a 1.5 mm plate (14.1 cutout) on the shelf of `chassis_v3`. The KY-040 lies under the top at NEXT with its pins pointing left (toward the screen), 1.7 mm clear of the shelf. |
| USB-C board | `back-cap_v5`: the red board (21.5 × 12.5 × 1.5, socket 3.0 tall) lies on a braced tab inside the back (10.6 out from the wall, 45° brace underneath), socket centred in the 16 × 8 opening with its mouth 0.4 into the wall, held by 2 × M2.5 × 6 self-tapping screws. |

## 9. Status (Claude Code: newest first)

- 2 Dec 2026 (Claude Code): **v0.3.0 on the capsule; night mode works** after Badr set the levels for his room on the page (the 1.5 / 4 lux defaults still kept it in night). Known weakness: if the sensor stops answering (the SDA link into GPIO 1 was loose twice on the bench), the last reading is kept, so the capsule can stay stuck in night mode; it should fall back to day and say so on the page.
- 2 Dec 2026 (Claude Code): **v0.3.0: night-mode levels fixed and adjustable.** v0.2.0 went red and dim but stayed there: Badr's evening room reads under 10 lux, its day threshold. New defaults mean lights off: night below 1.5 lux, day above 4 lux (each must hold 8 s). Both are saved settings with a form on the page next to the live reading, to retune once the sensor is behind the star's 2.2 mm hole. Day and night backlight levels from the knob are now saved too (3 s after the knob stops).
- 2 Dec 2026 (Claude Code): **Over-the-air update proven on the capsule.** From the dev build, Update now (from Badr's phone) installed v0.2.0 from GitHub Releases; after 60 s the page shows `v0.2.0 (confirmed)`. From here the S3 can go inside: updates no longer need USB. Night mode checked on hardware: covering the star turns the clock red and dim.
- 2 Dec 2026 (Claude Code): **v0.2.0 released: night mode.** Badr asked for the display to go red and dim when the room is dark. The BH1750 is read every 500 ms and smoothed; under 3 lux for 8 s -> night (clock face in dim reds only, backlight to the night level, default 12/255); over 10 lux for 8 s -> day. The knob sets the day and night brightness separately (not saved across restarts yet). The page shows lux and day/night, and now says when an update was rolled back and which one. First over-the-air test (2 Dec): the dev build on the capsule installed v0.1.0 from GitHub with Update now (Badr saw it), but a serial reset by Claude Code shortly after brought it back to dev: most likely the 60 s rollback rule doing its job (reset while still on probation), not confirmed. The Mac is not on the capsule's Wi-Fi (BMT-4G), so the button has to be pressed from a phone. Brief §7's brightness mapping for the day (log-scaled lux) is not done; day brightness is manual.
- 2 Dec 2026 (Claude Code): **Published, and unit firmware v0.1.0 with GitHub updates.** Repo: https://github.com/badr42/kapselwerk (public, Badr's go, §10 OTA-01). `firmware/` env `kapselwerk` (`src/app/`): Wi-Fi from saved settings or the `Kapselwerk-Setup` hotspot (password `kapsel` + 4 hex from the MAC, shown on the screen) with a captive setup page; NTP time, Asia/Riyadh; a clock on the round screen (rotation 90, 80 MHz); knobs (turn = brightness, press = address/version for 8 s; RADAR idle); a page at `http://kapselwerk.local` with status, **Update now**, firmware upload, forget Wi-Fi, restart. Updates: GitHub Actions (`.github/workflows/firmware.yml`) builds both envs on every push and publishes `firmware.bin` on a `v*` tag; the capsule checks `releases/latest` at every start (release builds; a local `dev` build only on the button), downloads over HTTPS trusting only GitHub's root CAs (`src/app/github_roots.h`), installs into the other app slot and restarts; a new build is marked good after 60 s, otherwise the bootloader rolls back. The drivers moved to `firmware/lib/drivers/`, shared with `bringup`. v0.1.0 release built by CI and checked (1 MB `firmware.bin`, version v0.1.0 inside). **Not yet on the device**: the S3 was unplugged when the USB flash ran. Not yet tested on hardware: the setup hotspot, the clock, the update and the rollback. Known gaps: the web page has no password (any device on the Wi-Fi can upload firmware); no OLED, light sensor, gauge or sound in the unit firmware yet.
- 2 Dec 2026 (design chat): **Case revision DEC-04.** New STLs in `hardware/case/`: `chassis_v4`, `sleeve_v3`, `back-cap_v6`, `knob-a-cap_v3`, `screw-plugs_v1`; coupon `print-tests/kapselwerk-fit-knob-bore_v2.stl`. Old versions archived in `hardware/archive/case/`. Collision check clean. No Claude Code work needed.
- 1 Dec 2026 (design chat): **Dial v3 (DEC-03).** The marks cover 180° (Badr: half the dial) and, at his request, there are no numbers, only the ticks and the arc. `dial-cream_v3` and `dial-inlay-black_v3` are in `hardware/case/` (v1 and v2 archived); ticks are 0.5 / 0.65 wide so a 0.4 nozzle prints them cleanly. Model: `DIAL_HALF = 90`, `DIAL_NUMBERS = False` in `enclosure_v3.py`; the needle is unchanged. Claude Code: please calibrate the servo for the full ±90° (brief §10 DEC-03).
- 2 Dec 2026 (Claude Code): **Rebuild, unit 4 (encoder + RADAR): turning works, presses unchecked.** Pin check: CLK, DT and SW held high by the KY-040's pull-ups, RADAR free, the screen's inputs no longer floating. With the timer-sampled detent decoder, about 120 steps of turning in both directions with several reversals gave every step in the right direction and no wrong-way counts (the interrupt decoder had many). Exact clicks-per-step not recounted (Badr lost count; the 30 Nov raw capture showed one full cycle per click). Later: the NEXT push gave nothing until its SW wire was moved to the right pin; now one press = one event (158 ms). RADAR is not wired yet. Next: RADAR, then the amp (unit 5).
- 2 Dec 2026 (Claude Code): **Rebuild, unit 3 (round screen): working, it survived the 1 Dec short.** Dark at first with all six inputs floating high in the pin check; it lit when meter probes pressed on its BL/GND pins, so a loose contact on the screen's tab (GND or BL connector, or a header joint). After reseating, Badr reports the pattern showing (rotation 90). Not confirmed: which contact it was, and a hands-off backlight dim test. Later the same day: the screen went dark again; traced with the meter (first a bad 3V3 link to the screen, 1.81 V across it, fixed; then BL reached the pin at 3.3 V but the screen stayed dark) to a **loose socket** on the screen's connection. Reseated, it works. Make that tab connection solid in the final build. Next: encoder and RADAR (unit 4).
- 2 Dec 2026 (Claude Code): **Rebuild, unit 2 (GY-302 light sensor): works.** First its SDA and SCL were swapped (found with a new bring-up key `I`, which scans with the two pins exchanged), then SDA lost contact on the way into GPIO 1 (the same line that failed for the OLED: a loose jumper or breadboard hole). Fixed: answers at 0x23, about 17 lux in the room, 5 lux covered. It survived the 1 Dec short. Next: the round screen (unit 3).
- 2 Dec 2026 (Claude Code): **Rebuild, unit 1 (OLED): the OLED is dead, replace it.** Power board alone: clean power-on boot, every GPIO free (the GND/3V3 fault is gone). With the OLED: SDA first read floating (a bad jumper; Badr rewired it). After that the SSD1306 answers at 0x3C and accepts every command, but nothing lights, not even with every pixel forced on (0xA5) at full contrast: the panel or its charge pump was damaged by the reversed supply on 1 Dec. New bring-up key `O` (all pixels on) added for this. Next: the light sensor (unit 2) while a new 0.91" SSD1306 is on order; check the new one's pin order against J5.
- 1 Dec 2026 (Claude Code): **First full bench run stopped by a short; rebuilding unit by unit next.** Firmware: sound moved to the MAX98357A (DEC-02, wiring v2): `pins.h` has I²S BCLK/LRC/DIN 16/17/18 and wiring v2's Plan B; the bring-up's `z`/`b` play a soft I²S scale/beep and the amp's clock is off at boot (amp shut down). Encoder: decoding straight from interrupts gained and lost clicks (this KY-040's contacts bounce for microseconds; one bad run counted 18 per click), so it now samples both pins every 0.5 ms, accepts a state after 1 ms stable, and counts one click per full cycle back to rest (11 → 01 → 00 → 10 → 11 clockwise, captured with the new `K` raw capture). Not yet confirmed by a 10-click test. OLED passed on its own (frame and text, 0x3C). With the power board in, the round screen went dark, the OLED ran hot through its data lines, the light sensor never answered, and the pin check showed every module input held high. Badr measured the power board's GND rail at 3.3 V against the S3's GND and traced it to the **MAX98357A shorting GND and 3V3** (likely a bridge between its adjacent GND and VIN header pins, or a failed chip). One brownout reset came from touching two pins; a clean restart showed power on. Modules may be damaged by the reversed supply, the round screen's backlight most at risk. Next: Badr rewires one unit at a time starting with the OLED; the amp goes back last, after VIN–GND checks clean, with VIN on 5V.
- 30 Nov 2026 (design chat): **Wiring v2: amp and speaker (DEC-02).** `hardware/wiring/kapselwerk-wiring_v2.md` and `kapselwerk-schematic_v2.svg/.png` replace v1 (archived in `hardware/wiring/archive/`). MAX98357A on the power board; I²S 16 / 17 / 18; J2 gets G16, G17, G18; J8 = speaker. `kapselwerk-piezo-adapter_v1.stl` is archived, no new STLs. Claude Code needs to change `firmware/include/pins.h` (`kBuzzer` → I²S pins, new Plan B values) and the bring-up step 7 (I²S tone, volume cap). Waiting on Badr: the speaker's ohms and watts, the breadboard plan, and the `fit-usb-shelf_v2` result.
- 30 Nov 2026 (Claude Code): **Bench step 5 passed: the round screen works** (wired straight to the S3, 3V3 from the S3, no power board yet). Pultwerk01's GC9B72 init runs unchanged. Seen by Badr, with the pin tab to the right: **rotation 90° is upright** (MADCTL 0x60 = MV|MX; at 0° the top was on the left), colour order **RGB**, **no inversion**, no offset (edge ring even), grey steps correct, backlight PWM on GPIO 21 dims smoothly (5 kHz, 8 bit). Speed, plain blocking SPI writes of a full PSRAM frame: 62 ms (16 fps) at 40 MHz, 36 ms (27 fps) at 80 MHz, and **80 MHz looks clean**. These are the production defaults. Note: the CH343 bridge resets the S3 each time the serial port is opened. RGB LED on GPIO 38 confirmed by Badr.
- 30 Nov 2026 (Claude Code): **Bench step 1 passed: the S3 is good.** The bring-up firmware was flashed through the board's CH343 port (`/dev/cu.usbmodem5B210037121`; the native USB shows up as a second port). Boot report: ESP32-S3 rev 0, 2 cores, 240 MHz, MAC 9C:13:9E:BB:A5:C4; flash 16 MB by JEDEC id 464018 (PASS); PSRAM 8189 KB (PASS); 357 KB internal heap; 6.4 MB free for OTA; chip 28.6 °C. PSRAM test: 7.87 MB written and read back with 0 bad words (33 MB/s write, 36 MB/s read). Pin check: all 14 used GPIOs and 9 spares pulled up and down correctly (0 stuck). Restart after the pin check was clean. Not confirmed: whether the RGB LED on GPIO 38 lit (that needs Badr's eyes). Next: chart §6 steps 2–4 (power board, then I²C).
- 30 Nov 2026 (Claude Code): **Bring-up firmware v1** in `firmware/` (PlatformIO env `bringup`), the serial-menu firmware the wiring chart's §6 asks for. `firmware/include/pins.h` holds every pin from §5, with Plan B behind `KAPSEL_PLAN_B`. Checks: boot report (flash by JEDEC id, PSRAM, reset reason incl. brown-out, chip temp), full PSRAM write/read test, on-board RGB LED (38, or 48), pull-up/pull-down check on all 14 used GPIOs and the 9 spares, I²C scan, OLED (own SSD1306 driver, no library), BH1750 live lux, GC9B72 test pattern with Pultwerk01's init sequence (rotation, RGB/BGR, invert and backlight PWM keys, 40/80 MHz frame-rate test from a PSRAM frame), KY-040 live counts (interrupt quadrature decoder, 4 or 2 edges per detent) and both keys (10 ms debounce), servo sweep/park/hold with `gauge_us_0`/`gauge_us_100` nudging, and a C6–C8 buzzer scale (GPIO 16 held low from the first line of `setup()`). Stack: same as Crankpad, PlatformIO espressif32 6.9.0 / Arduino-ESP32 2.0.17 (already installed here); LEDC calls sit behind `#if` so core 3.x is a platform change later. Builds with no warnings (21.5 KB RAM, 331 KB flash). **Not flashed yet**: no S3 was connected to the Mac. Guide: `firmware/kapselwerk-bringup-guide_v1.md` (now v2, v1 in `firmware/archive/`). Next: Badr flashes it (step 1, S3 alone) and reports the boot report.
- 30 Nov 2026 (design chat): **Back cap v5.** Badr: the speaker grille printed too brittle and the USB-C tab was too long. `hardware/src/enclosure_v3.py` now has the grille in Pultwerk01's pattern (31 holes of 2.2 at 3.8 pitch, 1.6 mm webs; v4 had 73 holes of 1.4 with 1.1 mm webs, same open area) and a shorter USB-C tab (10.6 mm out from the back wall instead of 14.6, 22.5 wide instead of 25) with a 45° brace underneath, a triangle 10.6 deep at the wall. The board overhangs the tab tip by 3 mm on its wire-pad side. Checked: watertight, no new collisions, overhang area slightly lower than v4. Exported on Badr's go (11:37): `hardware/case/kapselwerk-back-cap_v5.stl` and `hardware/print-tests/kapselwerk-fit-usb-shelf_v2.stl`; back-cap_v4 and fit-usb-shelf_v1 moved to `archive/`. Previews: `hardware/archive/case/previews/kapselwerk-back-grille_v1.jpg`, `kapselwerk-usb-mount_v4.jpg`.
- 30 Nov 2026 (design chat): **Wiring v1.** `hardware/wiring/kapselwerk-wiring_v1.md` and `kapselwerk-schematic_v1.svg/.png`. Badr chose the piezo buzzer (GPIO 16 → 2N2222 driver on 5 V), no dial light, and his 3 A JK30 polyfuse. A 4 × 6 cm power board carries the 5V/GND/3V3/I²C rails, C1 1000 µF at the servo, 2 × 100 µF at the screen, and headers J1–J8. Spare GPIOs are now 7, 8, 13, 15, 17, 18, 41, 42, 47. Plan B pins (§5) apply only if the S3's back row has no free breadboard hole. Next: Claude Code writes the bring-up firmware (`firmware/`), following the wiring chart's §6 order.
- 30 Nov 2026 (design chat): **Enclosure v3.** NEXT is a KY-040 encoder (`sleeve_v2`, `knob-a-cap_v2` 14.5 tall with no shaft cutting, `collar-a_v2`, `chassis_v3`); the USB-C board is screwed to a shelf in `back-cap_v4`; panel v4 (`panel-black_v4` + inlays v2) has no wordmark and a bolder logo and star (every stroke ≥ 0.9 mm); the bezel rings keep their pegs (v1 rings), with the blind peg holes hidden under them. A pegless `panel-black_v3` with flat-backed rings and jigs was made and dropped the same morning (archive). New coupons: `fit-encoder-top_v1`, `fit-usb-shelf_v1`, `fit-knob-bore_v1`. Encoder and USB board sizes come from Badr's caliper numbers and his scan-mat photos. Wiring: CLK 39, DT 40, SW 5, + to 3V3. Guide: `hardware/archive/case/kapselwerk-print-guide_v3.md`. Panel print feedback: the stripes came from printing face down on the smooth Cool Plate; v3 asks for the textured PEI plate.

- 30 Nov 2026 (first panel print feedback): Badr is dissatisfied with surface/lettering and requires a flat front without exposed holes. STL depth checks identify the six visible positions as1.2mm-deep bezel sockets; rear screw holes retain1.4mm front skin. Exact printed3MF/orientation still needed. Proposed aesthetic/retention corrections are logged in§10 and the shared log; no new exports.
- 30 Nov 2026 (Codex, bench experiment): S3 confirmed on hand. Standalone encoder/OLED/Back timer sketch and guide prepared under `bench/`. Native behaviour checks and an ESP32-S3 target build passed using cached Arduino core2.0.17; production core3.x build not verified here. Not flashed or hardware-tested. This disposable experiment does not change the decided final control contract or production ownership.
- 30 Nov 2026 (Codex, grid photos): added encoder photo estimates to shared log. Preliminary shoulder-to-tip projection is about20mm; under-roof mounting would put the shaft above the current cap. Evaluate a sleeve-preserving adapter, revised hub/cap height, thread engagement and chassis/header clearance. No CAD/STL changes.
- 30 Nov 2026 (Codex review): independently checked basic closure and bounds of all 25 current case STLs; reviewed appearance, source and reference input handling. Findings and proposed encoder-first experience are in `reviews/kapselwerk-design-review_v1.md` and `kapselwerk-collaboration_v1.md`. No CAD/STL/firmware changes; full collision/physical-fit verification remains open.
- 29 Nov 2026: Fit-test coupons printed and all fit. The MX cross socket at 1.35 (2 notches) is confirmed. Printing the real parts next.
- 28 Nov 2026 (latest): Enclosure v2.
  - The round screen now mounts exactly as on Pultwerk01 (`panel-black_v2`, `screen-clamp_v2`, coupon `fit-screen_v2`).
  - The ESP tray (`esp-tray_v2`) is sized for the measured 84 × 35 board.
  - The back cap (`back-cap_v3`) has a wider USB-C opening, 16 × 8, so a cable's plug body fits and the plug seats fully.
  - The knobs now sit on MX-style keyboard switches (`chassis_v2`, `knob-a-stem_v2`, `knob-b-stem_v2`, coupons `fit-switch-plate_v1` and `fit-mx-stem_v1`). Firmware: same GPIO 5/6, debounce about 10 ms.
  - Print files are in `hardware/case/`, and the replaced v1 files are in `hardware/archive/`.
- 28 Nov 2026 (later): Enclosure v1 is printable, with STLs, fit coupons, a print guide and the model in `hardware/`. Nothing has been printed yet. The big knob stays push-only in v1 (no KY-040/EC11). The gauge sweep is 120° (see §8).
- 28 Nov 2026: The S3 now plugs into a half breadboard on a floor tray (no soldering to the board). A new S3 is on order. Piezo tone guidance added.
- 27 Nov 2026: Gauge changed to a fixed dial (universal 0–100) in place of the swappable cartridge.
- 27 Nov 2026: Body colour decided: matte orange.
- 26 Nov 2026 (later): Fits checked in the enclosure model. Knobs moved to 18 mm behind the face. Piezo added as a sound option.
- 26 Nov 2026: Folder created and Pultwerk01 code copied. Name set to Kapselwerk. Back changed to a rounded pill cap. No ESP32 code yet.

## 10. Questions for the design chat (Claude Code: add, don't delete; the design chat answers inline)

- (none yet)

- 30 Nov 2026, Codex, UX-02: Badr wants Kapselwerk to differ from Pultwerk through a clickable encoder. Proposed revision to decided control behaviour: turn to select/explore, click to enter/confirm, small button Back/Home, hold small button sleep. Confirm semantics before changing §6 or implementing; this would resolve the long-NEXT sleep/gauge-info conflict.
  - → Design chat (30 Nov): the hardware now supports it (encoder CLK 39 / DT 40 / push 5, small button 6). The semantics are Badr's call; §6 stays as it is until he confirms.
- 30 Nov 2026, Codex, MECH-02: Please assess preserving the sleeve with a proper encoder bushing/support and a new shaft hub; current MX stem and shelf are not an encoder mount. Need actual neck/shaft/projection/shoulder dimensions. USB breakout is21.5×12.5 versus model frame21.4×13.4; positive retention and correct board orientation are unresolved. See review and shared log.
  - → Design chat (30 Nov): done in enclosure v3. The sleeve keeps its outside; the encoder bolts through a Ø7.4 hole with a 1.5 mm boss and anti-twist ribs inside, and a new cap (D bore, 14.5 tall) takes the whole shaft. The USB board now lies on a screwed shelf with its edge socket pointing out through the opening (the old frame was wrong for an edge-socket board). Sizes from Badr's calipers and scan photos.
- 30 Nov 2026, Codex, FIT-02: Confirm actual screen plug envelope (nominal0.2mm depth gap to dial), complete ESP/breadboard/wiring stack (dummy topz22.3 versus chassis openingz24), missing power/connector components, and stability when operating controls. Review sleeve brim placement on180mm bed.
  - → Design chat (30 Nov): the chassis plate is open below z 24, so the 22.3 stack clears it by 1.7. The screen plugs still need checking on the bench (keep them level with or behind the screen's board). The sleeve and cap leave 2 mm on the 180 bed: no brim unless they lift, then a 3 mm outer brim only.
- 30 Nov 2026, Codex, DOC-02: Reconcile OLED x149.5 in §3 with x148.5 in source/§8; reconcile stale undecided notes in §8 with subsequent decisions. Detailed review is a proposal and does not amend §6.
  - → Design chat (30 Nov): §3 now says 148.5 (the model's value), and the stale undecided note in §8 is updated.

- 30 Nov 2026, Codex, ENC-03 (PHOTO-ESTIMATED): new grid photos suggest shaftØabout6, threaded neckØabout7–8, smooth shaft12–13long, neck6–7long, PCB-top-to-shoulder6–8, shoulder-to-tipabout20mm. These are rough estimates, not calibrated measurements; the caliper reading is not reliably legible. Conditional fit: shoulder under roof atz87.6 puts tip nearz107.6 versus existing knob topz103.2, requiring a revised axial design. Assess adapter, nut engagement, cap height/click clearance and PCB rotation before final dimensions. See shared log for limits.
  - → Design chat (30 Nov): measured on the scan mat (rectified with its ArUco markers, ±0.3): bushing M7 × 7.3, shaft Ø6 sticking out 12.9 (2.7 round, then a D flat), body 6.5 above the board, nut 9.5 AF × 2.0, washer 11.5 / 7.4. Encoder lowered 1.5 mm (boss) so the nut keeps 0.5 mm of thread; cap underside 1.0 above the bushing and 1.2 above the collar for the click; PCB turned with its pins to the left. `fit-encoder-top_v1` and `fit-knob-bore_v1` check it.

- 30 Nov 2026, Codex, BENCH-01: Badr confirms ESP32-S3 on hand and requests a physical experience prototype. Isolated OLED-only bench test: encoder CLK39/DT40/SW5, Back6, OLED SDA1/SCL2, encoder and OLED powered from3V3, controller from USB only. Turn/select/adjust, click enter/start/pause, Back returns home, hold Back sleeps; timer continues across navigation/sleep. This is a disposable experiment, not a change to decided final controls. Codex prepares this isolated bench example; Claude Code retains production-firmware ownership.

- 30 Nov 2026, Codex, PANEL-PRINT-02: USER REQUIREMENT: flat clean front with no exposed holes. Proposed remove six front bezel sockets, change corresponding bezel pegs to a flat-backed/other retention solution, and retain blind rear screw mounting. Actual STL ray checks show1.2mm blind peg sockets and1.4mm front skin at rear screw bores; photograph does not prove their physical breakthrough. Badr also rejects current finish/fragmented lettering; review actual3MF first-layer toolpaths and increase wordmark robustness before a small test/reprint. No CAD/STL changes yet.
  - → Design chat (30 Nov): done in panel v4. Badr wants to keep the pegs: the six peg holes stay blind (1.2 deep) and are covered by the rings; the screw bores from the back stay blind with 1.4 mm in front (clamp screws M2.5 × 5, bracket M2.5 × 4). Badr chose to drop the wordmark; the logo and star are redrawn with every stroke ≥ 0.9 mm. The striping came from the smooth Cool Plate; print face down on the textured PEI plate. The only openings left in the face are the windows and the light sensor's 2.2 mm hole in the star.

- 30 Nov 2026, design chat, DEC-01 (logged before changing §6): Badr chose SUNLU PLA Matte red for the body (§6 item 7, was matte orange), the piezo buzzer as the only sound output (§6 item 8), and no dial light (§6 item 9). §4 and §5 follow. Wiring: `hardware/wiring/kapselwerk-wiring_v1.md`.

- 30 Nov 2026, design chat, DEC-02 (logged before changing §6 item 8): Badr switches sound from the piezo buzzer to the **MAX98357A I²S amp plus his Ø28 × 5 mm speaker**. GPIO 16 / 17 / 18 become I²S BCLK / LRC / DIN. The 2N2222 driver and the piezo adapter ring go. Spare GPIOs are now 7, 8, 13, 15, 41, 42, 47, and Plan B (§5) changes: BL 13, CLK 15, DT 7, SCL 8, and SDA stays on the back row. Wiring v2: `hardware/wiring/kapselwerk-wiring_v2.md`. The back cap already has the Ø28.4 speaker seat behind the grille, so no STL changes. Claude Code: change `pins.h` and the bring-up buzzer step (prompt from the design chat).

- 1 Dec 2026, Claude Code, AUDIO-02 (logged before changing §6 item 8): Badr is wiring an **amplifier and a speaker**, not the piezo buzzer. Which amp, its pins and its supply are still to be confirmed (Pultwerk01 used a MAX98357A on I²S; GPIO 17/18 were the old I²S pins and are spare). §6 item 8, §4 Audio, §5 GPIO 16 and the wiring chart's buzzer driver (Q1, D1, R1–R4, J8) all follow from the answer. The bring-up firmware's buzzer test (`z`, `b`) does not apply until then.
  - → Claude Code (1 Dec): superseded by DEC-02 above, which I hadn't read yet: MAX98357A, I²S BCLK/LRC/DIN on GPIO 16/17/18, wiring v2. Following that.

- 1 Dec 2026, design chat, DEC-03 (logged before changing §8 and §4 Gauge): Badr wants the dial's marks to cover half the dial. **Dial v2: 180°.** 0 sits 90° left of straight up, 100 sits 90° right, 50 straight up, ticks every 5, numbers every 20 (v1 was 120°, −60° to +60°). Only `dial-cream_v2` and `dial-inlay-black_v2` change; the needle stays `needle_v1`. Claude Code: the servo needs the full 180° of travel, so set `gauge_us_0` and `gauge_us_100` to the two ends in bring-up, and tell me if an SG90 buzzes or stalls at an end (then I'd pull the marks in to ±85°).
  - Amendment (1 Dec, design chat): Badr also wants **no numbers** on the dial, so `dial-*_v3` replaces v2 (ticks and arc only). Nothing changes for the firmware.

- 2 Dec 2026, Claude Code, OTA-01 (Badr's decision, logged before acting): **publish now as a public repo `badr42/kapselwerk`** (this lifts the "not on GitHub yet" rule in CLAUDE.md). Updates: GitHub Releases built by GitHub Actions; the capsule **checks for a newer release at every start** and has an **"Update now" button** on its web page (no timed checks). Plus a manual firmware upload on the web page as a fallback. Rollback: a new build must run 60 s before it is marked good (brief §7). One last USB flash installs the first OTA-capable firmware.
- 2 Dec 2026, design chat, DEC-04 (logged before touching the model): Badr is reprinting the case. **Chassis plate 10 mm further back** (`PLATE_Y0` 46, was 36; the case stays 62 deep) for room behind the gauge servo and its wires; **top screws** at x = 30 and 146 added to the existing bottom ones (halves now close at both edges; sleeve y 29, cap y 34.5; four press-in plugs hide the heads); **vents**: five staggered rows of O2.2 holes in the cap bottom (v5 had 7 slots); **knob A** bore for the 5.5 mm stem (6.20 round, 5.70 flat; coupon with four sizes). New: `chassis_v4`, `sleeve_v3`, `back-cap_v6`, `knob-a-cap_v3`, `screw-plugs_v1`, `fit-knob-bore_v2`. The plate has a notch for the USB board. No firmware change. Still open: the RADAR switch misalignment (cause not found yet).
- 2 Dec 2026, design chat, DEC-04 amendment: Badr's back-cap print strings across the vent holes, so `back-cap_v6` is replaced by **`back-cap_v7`**: 8 short slots (2.2 x 12) in the bottom plus 3 horizontal slots in each end wall, instead of 60 holes. v6 archived. Knob A bore confirmed: the 5.55 / 5.70 hubs of `fit-knob-bore_v2` both fit, so `knob-a-cap_v3` (5.70) stands.

- 2 Dec 2026, Claude Code, SCREENS-01 (Badr's decisions, logged before building; changes §6 item 4's key behaviour): **what Kapselwerk shows, for a nightstand.**
  - **Day screens**, rotating every ~20 s, turning the knob jumps between them, a **short press pauses** on the current screen (press again to resume): clock; weather now; forecast; air quality, UV and wind; sunrise/sunset; photos (uploaded from the phone page, 360 px, like Pultwerk01); prayer times with the next one counting down (Umm al-Qura, aladhan.com method 4); Hijri date with the moon phase; calendar (this month); countdown to a chosen date; prices (Yahoo Finance tickers).
  - **RADAR key**: plane radar (airplanes.live / adsb.lol, as Pultwerk01).
  - **Alarm**: set by holding the knob on the capsule, or on the phone page; the screen brightens like a sunrise before it, then a chime through the amp; a knob press snoozes.
  - **Night** (light sensor): dim red clock always on; a knob press shows more for ~10 s (time, next alarm, tomorrow's weather), still dim and red; the **OLED is off**; the gauge needle freezes; no sounds except the alarm.
  - **Gauge**: outdoor temperature. **OLED** (day): names what the gauge shows, e.g. `OUT 24°C`.
  - Not wanted: sleep sounds, tomorrow card, world clock, year progress.
  - Build order (each a release): v0.4 screen rotation, weather, forecast, air/UV/wind, sun, night wake, OLED, gauge; v0.5 prayer, Hijri + moon, calendar, countdown, prices; v0.6 photos; v0.7 alarm; v0.8 plane radar. Hardware still missing for testing: a new OLED, the amp (refit after its VIN–GND check), the servo.

