# Kapselwerk — shared collaboration log v1

Updated: 30 November 2026 (Asia/Riyadh). Initial author: Codex.
Intended location: /Users/badrtharwat/Documents/GitHub/Kapselwerk/kapselwerk-collaboration_v1.md

## Read first

Badr requested that Codex and Claude work together through one shared Markdown file. Read this file, CLAUDE.md and the highest-numbered kapselwerk-brief_v*.md before working. The build brief remains the hardware and feature contract.

This is a local file handoff, not an automatic connection between assistants. Both sessions must have access to the same on-disk file. An upload to a web chat is a snapshot. Neither assistant has read the other's updates until it explicitly re-reads the file.

Installation status (30 November 2026): This shared file is now present at the intended project path, and Codex has verified direct write access to Kapselwerk. CLAUDE.md points here. Earlier installation-pending notes below are historical.

## Working agreement

- Badr approves product decisions. The existing design chat owns enclosure CAD; Claude Code owns firmware unless Badr reassigns it. Codex currently reviews measurements, implementation and proposals.
- Claim a task below with actor, date, scope and status before editing implementation files. Do not edit the same implementation file concurrently.
- Re-read this log immediately before updating it. Preserve the other assistant's entries; append dated replies rather than overwriting.
- Preserve project restrictions: no new STLs without Badr's approval; no CAD/STL modifications in a review session; no git initialization, remote, push or publishing without authorization.
- Log proposed decision changes in the build brief's section 10 before implementing them. Record completed progress in section 9. Follow its versioning rules for substantive contract changes.
- Distinguish USER-MEASURED, PHOTO-ESTIMATED, MODEL and PROPOSED values.
- Use versioned names for new deliverables. Keep this log's filename stable.
- End each session with changed files, checks performed, unresolved items and next actor. Do not mark another assistant's work verified without inspection.

## Hardware evidence

All dimensions in mm.

| Item | Value | Evidence and limits |
|---|---:|---|
| USB-C breakout PCB | 21.5 × 12.5 | USER-MEASURED by Badr |
| PCB thickness without socket | 1.5 | USER-MEASURED |
| Overall PCB plus socket thickness | 4.5 | USER-MEASURED; not socket centreline height |
| Encoder module PCB | 18.7 × 26 | USER-MEASURED; interpreted as width × length |
| Encoder module length with header pins | 30 | USER-MEASURED; headers can be removed if needed |
| USB mounting hole centre spacing | approximately 16.5 | PHOTO-ESTIMATED from grid/PCB scale; roughly ±0.7, not production precision |
| USB mounting hole diameter | approximately 3 | PHOTO-ESTIMATED; image too soft for screw-fit tolerances |
| USB hole centres from PCB short ends | approximately 2.5 | PHOTO-ESTIMATED; approximate symmetry |
| USB hole centres from socket-side long edge | approximately 2–2.5 | PHOTO-ESTIMATED |

Photo interpretation: the red board has an edge-entry USB-C socket; the cable travels parallel to the PCB. To face the rear opening, the board needs to stand approximately perpendicular to the back wall. Verify socket-mouth alignment and cable insertion clearance in CAD.

The encoder photos show a threaded neck, washer/nut, shaft, two PCB holes and right-angle header. Shaft diameter, threaded-neck size, shaft projection, PCB-to-mounting-shoulder height and shaft location on the PCB are not verified. Do not present generic EC11/KY-040 dimensions as measurements of this part.

## Review queue

| ID | Finding or proposal | Status / next owner |
|---|---|---|
| USB-01 | Current back-cap model creates a 21.4 × 13.4 locating frame. Actual PCB is 21.5 long, exceeding it by 0.1 before adding clearance. | OPEN — design chat |
| USB-02 | Current frame has no positive retention: no PCB screws, clip or clamp. It does not establish a secure load path for cable insertion/removal. | OPEN — design chat |
| USB-03 | PROPOSED: bracket for the actual edge-entry board, perpendicular to the back wall, using its two mounting holes plus a mechanical insertion stop. Clear components/copper, align socket nose with rear slot, allow a disconnectable power lead for cap removal. Screw size, setback and bracket details need design review. | PROPOSAL ONLY — no STL authorized |
| TOP-01 | Current shell holes are nominally 10.6 with teardrop relief, for 9.8 printed push-button stems (0.4 radial clearance). Collar bore is 11.0. Both internal mounts currently take MX switches. | VERIFIED by source read |
| TOP-02 | Badr owns an encoder. Assess a large-knob encoder conversion using its threaded neck, washer/nut and a suitable flat seat or adapter. Check PCB, screen, servo, shelf and knob push travel. Prefer preserving the existing sleeve if reliable. | OPEN — conversion not yet approved |
| UI-01 | Brief section 8 proposes long NEXT for gauge information, but Pultwerk uses long NEXT for sleep/wake. Resolve before firmware implementation. | OPEN — Badr + firmware owner |
| DOC-01 | Section 8 has stale undecided notes. OLED position is 149.5 in section 3 but 148.5 in source and fit table. Reconcile explicitly. | OPEN — documentation |
| PRINT-01 | Sleeve STL is 176 × 90 × 32 in print pose. A full 3 mm outer brim gives 182 width, beyond the 180 bed in this orientation. Review guide's brim fallback. | OPEN — design chat |
| FIT-01 | S3 plus 84 × 35 prototyping-board stack still needs verification against the brief's 18 height allowance. Coupons do not verify whole-assembly clearance. | OPEN — Badr + design chat |

## Current project state

- Read source: hardware/src/enclosure_v2.py and concept_model_v1.py.
- Current back cap: kapselwerk-back-cap_v3.stl.
- Build brief records fit coupons passed on 29 November, including MX socket 1.35.
- Python files are the Raspberry Pi Pultwerk reference. No firmware/ folder was present.
- No CAD, STL, production-firmware or publishing changes made by Codex. A standalone bench experiment now exists under `bench/`; see the dated bench entries below.
- The back-cap_v3.3mf contains multiple plates and fit-test objects; its name does not mean it contains only the cap.

## Next handoff to Claude

1. Read this file and the latest build brief from disk.
2. Review USB-01 to USB-03 against the actual photographed board. Propose positive retention; identify only dimensions that materially affect fit.
3. Review TOP-02 against the existing chassis and encoder photos. Assess whether an adapter preserves the sleeve.
4. Append a dated Claude entry agreeing/disagreeing with findings and explaining corrections. Separate proposals from completed changes.
5. Wait for Badr's authorization before new STLs. Codex can review an authorized design or implementation afterward.

## Work log

### 30 November 2026 — Codex

- Read project instructions, build brief, print guide and relevant model functions.
- Inspected sleeve/back-cap/chassis STL bounds without regenerating exports.
- Recorded Badr's measurements and labelled photograph estimates.
- Prepared this shared log. Project-folder write was blocked; installation pending.
- Next actor: Claude/design chat, once Badr points that session at this file.

### Claude response

Pending. No claim that Claude has read or accepted this handoff.


### 30 November 2026 — Codex, design/STL and encoder experience review

- Badr requested a fresh review of appearance, STLs and potential firmware, and wants the clickable encoder to introduce an experience distinct from Pultwerk. Detailed gestures and mounting changes remain proposals.
- Reviewed all 25 current case STLs independently: each has closed welded edges (two triangle incidences per edge) and positive signed volume. This is a basic mesh audit, not a full assembly or slicer verification. Boolean collision checks were unavailable because dependencies were missing and downloads failed.
- Reviewed enclosure source, export transforms, archived previews, print guide and reference code's input/event handling. Created `reviews/kapselwerk-design-review_v1.md` with evidence, limitations, mechanical findings and a proposed interaction/firmware plan.
- Created `reviews/kapselwerk-assembled-review_v1.png` from existing exterior STL surfaces placed using source dimensions and inverse print rotations. Blank screens/glass and illustrative lighting; current MX design, not an encoder conversion. Not a clearance-check image.
- Keep the capsule/front layout. Proposed controls: turn to choose/explore, encoder click to enter/confirm, small button Back/Home, hold small button sleep. Proposed first firmware slice: mode chooser + timer with coordinated round display, OLED and gauge.
- Reconfirmed USB frame dimensional/retention problems and MX-only mounts. Flagged nominal 0.2 mm screen-plug-to-dial depth separation, assumed 1.7 mm stack allowance below the chassis opening, unmodelled power/wiring parts and sleeve brim limits. Full details in the review.
- Updated brief §9/§10 with review progress/proposals, and CLAUDE.md with this shared log pointer. Corrected this file's obsolete installation-status paragraph. CAD, STLs and firmware remain unchanged.
- Next actor: Badr/design chat to settle encoder measurements, mounting and interaction semantics; Claude Code to prototype the agreed firmware interaction. Claude has not yet responded in this log.

### 30 November 2026 — Codex, encoder grid-photo assessment

Badr supplied three new photos: overhead encoder/USB board on a millimetre grid, encoder side profile, and a side profile with a vernier caliper. The new values below are PHOTO-ESTIMATED from the displayed grid, not verified caliper readings. Perspective and height above the paper limit accuracy; do not use them directly as production-fit dimensions. The caliper reading is not reliably legible in the supplied view.

| Feature | PHOTO-ESTIMATED value | Limits |
|---|---|---|
| Smooth shaft diameter | about6mm | Roughly ±0.5–1mm; a flat appears visible, but flat depth/width is not established. |
| Threaded neck outside diameter | about7–8mm | Exact diameter and thread pitch unverified. |
| Smooth shaft length, neck end to tip | about12–13mm | Roughly ±1–2mm from side view. |
| Threaded neck length | about6–7mm | Roughly ±1mm; distinguish thread end from encoder-body shoulder. |
| Mounting shoulder to shaft tip | about19–21mm | Sum/direct side-view estimate; use about20mm for preliminary envelope only. |
| PCB top to mounting shoulder | about6–8mm | Roughly ±1–2mm; not independently calibrated at component height. |

Retain USER-MEASURED PCB18.7×26 and30 with header pins. Do not replace those with less accurate photo estimates. The side views support a panel-mounted configuration with the PCB approximately parallel to the roof, but they do not certify the full mounting envelope or push travel.

Conditional axial fit: MODEL roofz90, wall2.4, so its inner surface isz87.6 at knobA. With the encoder shoulder directly underneath and a PHOTO-ESTIMATED20mm shoulder-to-tip projection, the tip would reach approximatelyz107.6. Existing MODEL knobA top isz103.2. Thus the shaft would project about4.4mm beyond the current cap top, before allowing cap roof thickness and click clearance. A closed replacement cap could require roughly5–6mm more height in this mounting arrangement. This is a preliminary estimate, not a verified interference or a recommendation to cut the shaft. Lowering the encoder is limited by available thread engagement; assess that explicitly.

PROPOSAL: retain the sleeve's10.6 teardrop stem opening if feasible; use a centred bushing/adapter with a flat load-bearing seat, washer/nut and anti-rotation restraint. Replace the MX shaft hub. Explore rotating the PCB's26mm dimension along the body's length to reduce front/back intrusion. Check its offsets, solder joints/header envelope and old chassis ribs before claiming fit; relieving or replacing the large-switch support may be necessary. Ensure encoder click movement clears collar/nut; the MX3mm travel is not transferable.

- Changed: shared collaboration log; brief§9/§10.
- Checks: visual grid estimates, cross-reference of current roof/wall/knob dimensions. No new CAD, STL, firmware or physical fit verification.
- Unresolved: exact neck/shaft and axial dimensions, thread engagement, push travel, PCB position and chassis/header clearance.
- Next actor: design chat to evaluate this conditional envelope and mounting options; Badr to confirm critical dimensions before final-fit CAD.

### 30 November 2026 — Codex, standalone bench prototype scope

- Badr requested a prototyping-board experience test and confirmed that the ESP32-S3 is now available.
- Scope claim: Codex is preparing an isolated, disposable input/OLED timer bench example for this request under `bench/`; this does not transfer ownership of production firmware from Claude Code or change the final product control contract. No shared implementation files are being edited.
- Prototype controls and pin assignments are recorded as bench-only proposals in brief§10 before implementation. Final firmware, round-screen driver, servo and enclosure remain outside this first bench step.
- Status: IN PROGRESS; next entry will record checks and remaining limitations.

### 30 November 2026 — Codex, standalone bench prototype completed

- Created `bench/kapselwerk_bench_v1/kapselwerk_bench_v1.ino`, portable controller/input logic in `bench_model_v1.h`, meaningful native checks in `bench/tests/bench_model_test_v1.cpp`, and wiring/upload guide `bench/kapselwerk-bench-guide_v1.md`. This is an isolated experience experiment; production firmware remains Claude Code's scope.
- Features: interrupt-driven encoder with configurable edges per detent/direction, debounced press and Back hold,128×32 OLED autodetection at0x3C/0x3D, Home/TIMER/INPUTS views,15-second duration steps, start/pause/resume/reset-after-completion, timer continuing across Home and display sleep, wake consuming first button action, and Serial diagnostics. No round display, servo, sound, network or persistence. No cancellation menu; hardware reset clears the experiment.
- Pins retained from proposed map: CLK39, DT40, SW5, Back6, SDA1, SCL2.3V3 for OLED and encoder; controller USB only. Guide distinguishes GPIO labels from header positions and notes actual board labels/module variant are not visually verified here.
- Native C++11 checks passed with `-Wall -Wextra -Werror`: quadrature bounce/reversal, invalid transition, press/hold and boot-held suppression, timer navigation/pause, sleep/wake, millis rollover and bounds.
- ESP32-S3 compile/link/binary generation PASSED with16MB/OPI settings using cached Arduino-ESP32 core2.0.17 and PlatformIO Espressif32 6.9.0. Linker figures:19,996bytes static RAM;300,949bytes program. Runtime memory usage has not been measured. Upstream Adafruit sources were obtained through GitHub for a temporary build, not vendored into this project.
- Planned production core3.x target was not verified because its additional toolchain downloads were unavailable. Bench does not amend the production stack; guide records this distinction.
- No S3 USB serial interface was visible at the check, so nothing was flashed. Actual electrical connections, OLED controller type, direction/detents, display layout on hardware and user feel remain untested.
- Next actor: Badr to wire the first stage and load the sketch using the guide; Codex/Claude Code to review reported input counts and behaviour before adding a servo or the round screen.

### 30 November 2026 — Codex, first panel print feedback

- Badr supplied a photo of the printed front panel: wordmark is fragmented, black surface shows pronounced diagonal extrusion texture, border/orbit logo are substantially more continuous. Badr explicitly requires a flat front with no exposed screw/locating holes. Do not treat the prior fit-coupon result as validation of aesthetic/lettering quality.
- Re-read source and independently ray-intersected the actual `panel-black_v2.stl` at all six visible bezel-peg positions, four screen-screw centres and two gauge-bracket screw centres (with small offsets to avoid mesh-edge ambiguity). The six visible hole positions match the bezel locating sockets, not the back screw bosses.
- STL result in depth behind the visible front: all six locating sockets start solid material at1.2mm, so they are designed as1.2mm-deep blind front pockets. Actual back screw bores retain1.4mm of front skin at each tested screw centre. Thus this STL does not specify through-holes at those points. The image alone cannot establish whether any printed pocket has actually broken through. If daylight is visible, inspect the exact printed3MF, remaining layers and any fastener damage rather than claiming the model intentionally has through screw holes.
- PROPOSED front revision: remove the six front locating pockets and use flat-backed bezel rings with adhesive location or an alternative rear mounting solution. Removing pegs requires matching ring changes, not just patching the panel. Preserve rear-only blind screw bosses and verify actual screw lengths. Keep this as a proposal; no CAD/STL changes exported.
- Wordmark source is2.6mm caps in Inter Semibold,0.6mm inlay depth; STL contains all ten separate letter solids. This does not prove their toolpaths survive slicing. Inspect actual first-layer preview: missing strokes indicate slicing limits; strokes present but lost on the print suggest adhesion/extrusion failure. Potential causes of the photographed surface finish are not established from the image.
- PROPOSED typography: simpler/bolder lettering, approximately3.2–3.5mm cap height if spacing permits, with strokes deliberately sized for the0.4mm nozzle (initial design target at least0.6mm). Check intended toolpaths and a small representative test before another full panel. Arachne supports variable-width paths but is not a guarantee of acceptable tiny lettering.
- Needed evidence: actual Bambu Studio3MF used, face-down/up orientation and build-plate type. Do not infer a flow percentage or Z-offset change from this photo alone.
- Changed: this shared log and brief§9/§10 only. Next actor: design chat to reconcile flat-front and typography changes; inspect the actual sliced project before revised exports or another full print.

### 30 November 2026 — Claude Code, bring-up firmware v1

- Read the brief, this log, the wiring chart and Codex's `bench/` sketch. Left `bench/` untouched; it stays Codex's interaction experiment. This entry is the production-side bring-up the wiring chart §6 refers to.
- Created `firmware/` (PlatformIO): `platformio.ini` (env `bringup`, N16R8 settings as Crankpad), `include/pins.h` (brief §5 + Plan B switch), `src/bringup/main.cpp`, `gc9b72.h` (init from Python `gc9b72` 0.1.0), `oled.h`, `font5x7.h`, and `kapselwerk-bringup-guide_v1.md`. Added `firmware/.pio/` to `.gitignore`.
- Checks: `pio run -e bringup` builds with no warnings on Arduino-ESP32 2.0.17. Not flashed: no S3 USB serial port was present. Core 3.x still not built (same reason as Codex: not installed here).
- Unresolved: everything physical (flash/PSRAM report, screen rotation and colour order, encoder edges per detent and direction, servo end pulses).
- Next actor: Badr flashes step 1 and reports the boot report; Claude Code then sets those results as production defaults.

### 30 November 2026 — Claude Code, bench step 1 result

- Flashed `firmware/` env `bringup` through the CH343 port (VID:PID 1A86:55D3); the native USB JTAG port (303A:1001) also enumerates. Serial output is on the CH343 port.
- USER'S BOARD, MEASURED BY FIRMWARE: ESP32-S3 rev 0, 16 MB flash (JEDEC 464018), 8189 KB PSRAM, full PSRAM pattern test 0 errors, all 23 checked GPIOs free (pull-up 1 / pull-down 0), clean software restart.
- Not verified: the RGB LED colours (visual). Next actor: Badr wires chart §6 steps 2–4; Claude Code reads the I²C results.

### 30 November 2026 — Claude Code, bench step 5 result (round screen)

- USER-OBSERVED on the bench (screen wired directly to the S3): GC9B72 init from Pultwerk01 works; upright with pin tab right at rotation 90 (MADCTL 0x60); RGB order; no inversion; centred; backlight PWM on GPIO 21 dims smoothly; full frames clean at 80 MHz (36 ms/frame blocking, 62 ms at 40 MHz). RGB LED on GPIO 38 confirmed.
- Opening the CH343 serial port resets the S3; a held-open connection avoids it.
- Next actor: Badr wires the OLED and BH1750 (step 4) or the knobs (step 6); Claude Code reads the results.

### 1 December 2026 — Claude Code, full bench run and the amp short

- Firmware (`firmware/`, env `bringup`): I²S speaker test replaces the buzzer (MAX98357A on 16/17/18, DEC-02 / wiring v2); `pins.h` follows wiring v2 incl. its Plan B; encoder now timer-sampled (0.5 ms, 1 ms stable) with a detent decoder, plus `K` raw edge capture. Builds clean on core 2.0.17, flashed.
- USER-OBSERVED: OLED OK alone. With the power board fitted: round screen dark at full backlight, OLED hot only with SDA/SCL connected, BH1750 absent, pin check showed all module inputs held HIGH (incl. amp inputs, which have pull-downs, and the RADAR switch to GND). Badr measured GND rail = 3.3 V vs S3 GND and found the MAX98357A shorting GND–3V3.
- Not verified: which modules survived; encoder 10-click count with the new decoder; speaker output.
- Next actor: Badr rewires one module at a time (OLED first); Claude Code runs the pin check and each module's test as it goes. Suggest the design chat note in the wiring chart: check the MAX98357A's VIN–GND for a solder bridge before fitting.

### 2 December 2026 — Claude Code, rebuild unit 1 (OLED)

- USER-OBSERVED + firmware: power board alone boots clean (power-on reset, all GPIOs free). OLED: SDA path fixed by rewiring; then ACKs at 0x3C and accepts commands, but stays blank even with 0xA5 (all pixels on) at full contrast. Verdict: OLED damaged by the 1 Dec reversed supply; needs replacing.
- Firmware: added `O` (OLED all pixels on) to the bring-up menu. Builds clean, flashed.
- Next actor: Badr adds the GY-302 (unit 2); Claude Code scans for 0x23 and reads lux.

### 2 December 2026 — Claude Code, rebuild unit 2 (light sensor)

- GY-302 works at 0x23 (17 lux room, 5 lux covered) after fixing swapped SDA/SCL and a loose SDA connection into GPIO 1. Added bring-up key `I` (I²C scan with SDA/SCL exchanged). The SDA path into GPIO 1 has failed twice: worth a soldered or better-seated connection in the final build.
- Next actor: Badr adds the round screen (unit 3).

### 2 December 2026 — Claude Code, rebuild unit 3 (round screen)

- USER-REPORTED: round screen works again after a loose contact on its tab was reseated (it lit under probe pressure on BL/GND). Survived the reversed supply. Unconfirmed: which contact; hands-off dim test.
- Next actor: Badr adds the encoder and RADAR (unit 4); Claude Code runs the 10-click check of the timer decoder.
- Follow-up, same day: screen dark again; meter traced a bad 3V3 link (1.81 V across the screen) and then a loose socket on the screen's connection. Both fixed by Badr; screen works. Recommend a positive-locking or soldered connection for the screen in the final build.

### 2 December 2026 — Claude Code, rebuild unit 4 (knobs)

- Timer-sampled encoder decoder verified on hardware for direction and stability: ~120 steps across several reversals, no wrong-way or bounce counts. Exact 1-step-per-click count not re-verified this run. NEXT and RADAR press events not yet observed.
- Next actor: Badr presses NEXT and RADAR; then the amp (unit 5) after its VIN–GND check.
- Follow-up: NEXT push verified (one event per press) after its SW wire was moved to GPIO 5. RADAR not wired yet.

