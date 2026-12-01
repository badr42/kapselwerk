# Kapselwerk: print guide v2

*28 Nov 2026. **29 Nov: the fit-test coupons are printed and all fit.** The knob stems' 1.35 cross socket (2 notches) is the right one, so the parts in `case/` are ready to print as they are.*

**New in v2:** the round screen now mounts exactly as in Pultwerk01, with the same window, wall, locating ring, clamp and screws. Three files changed for that: `panel-black_v2`, `screen-clamp_v2` and the coupon `fit-screen_v2`. `esp-tray_v2` is sized for your 84 × 35 board. `back-cap_v3` has a wider USB-C opening, 16 × 8, so even a chunky cable's plug body fits into it and the plug seats fully. `chassis_v2` and the knob stems `knob-a-stem_v2` / `knob-b-stem_v2` take MX-style keyboard switches (your 3-pin browns) in place of the 6 × 6 tact switches. Every other part is still its v1 file. `hardware/case/` holds only the STLs to print. This guide, the previews and the replaced files are in `hardware/archive/`.

The printer is a Bambu A1 mini (180 × 180 bed) with AMS lite. The body is 176 × 90 × 62 mm, so the sleeve and the cap each take a full plate with 2 mm to spare. The ESP32-S3 plugs into your **84 × 35 prototyping board**, which sits on a printed tray, so nothing is soldered to the S3.

![exploded](previews/kapselwerk-exploded_v2.jpg)

## Files

Everything is in `hardware/` in the Kapselwerk folder:

| Folder | What's in it |
|---|---|
| `hardware/case/` | **Only what you print:** the 25 parts, each in its current version (`kapselwerk-<part>_v1.stl` or `_v2.stl`) and already in print orientation |
| `hardware/print-tests/` | the 8 fit-test coupons, `kapselwerk-fit-<name>_v*.stl`, cut from the real parts |
| `hardware/src/` | the model and scripts that make the STLs: `enclosure_v2.py` (every part, plus dummies of the bought parts), `export_v2.py`, `check_v2.py` (collisions), `printcheck_v2.py` (overhangs), `plates_v2.py`, `render_v2.py`, the helpers from the concept model, and `fonts/` (Inter, SIL OFL licence) |
| `hardware/archive/` | everything else. `archive/case/` has this guide and `previews/` (exploded view, screen mount, section, plate layout). It also keeps the replaced files: `panel-black_v1`, `screen-clamp_v1`, `esp-tray_v1`, `back-cap_v1` and `_v2`, `chassis_v1`, the v1 knob stems, `fit-lip-panel_v1`, `fit-knob-arm_v1`, the v1 guide, the v1 scripts and the old previews |

## Filament

| Filament | Parts | Approx. |
|---|---|---|
| Matte orange PLA | sleeve, back cap, needle, star inlay | ~115 g + ~20 g of cap supports |
| Matte black PLA | front panel, dial ticks, knob collars | ~30 g |
| Black PLA (regular) | chassis, ESP tray, screen clamp, gauge bracket, piezo adapter | ~65 g |
| Cream PLA | panel inlay lines, bezel rings, dial, knobs, feet | ~15 g |
| Black TPU | two foot pads | <1 g |

Use regular black PLA for the inner parts. They take inserts and screws, and matte PLA is more brittle. Matte black is only for the parts you see.

## Before you print: measure these

The model assumes these sizes. If one is off, bring the real number to the design chat in the 3d Print project and it will export a new version.

| Part | Assumed | Where it matters |
|---|---|---|
| ESP prototyping board | 84 × 35 (you measured it), up to 9 thick | the tray pocket is 84.4 long with walls on three sides; the board sits at the front of the floor |
| ESP32-S3 board | 63 × 26 mm | must fit on the 84 × 35 board, under the chassis plate |
| 2.1" round screen | the same as Pultwerk01's: glass Ø56.1 × 2.0, PCB Ø59, 3.5 thick with the glass, pin tab 30 wide reaching 8 beyond the disc | Pultwerk01's mount: Ø55 window, Ø59.6 ring, 32 mm opening for the tab |
| 0.91" OLED | glass ≤ 30.6 × 12.0, PCB ≤ 38.2 × 12.2 | pockets are 31 × 12.4 (glass) and 38.6 × 12.6 (PCB) |
| GY-302 light sensor | 13.9 × 18.5 mm, chip centred | the cradle is 14.3 × 18.9; the chip must sit behind the star |
| Knob switches | MX-compatible keyboard switches (3-pin, plate mount): 14 × 14 plate cutout, stem top 11.6 above the plate, 4 × 4 cross | the chassis plate has 14.1 cutouts in a 1.5 mm plate; the knob stems push onto the cross |
| Power perfboard (on the chassis, separate from the ESP board) | 40 × 60 mm, corner holes 56 × 36 apart | standoffs are on the chassis plate |
| Speaker *or* piezo | Ø28 speaker / Ø12 piezo | speaker seat ID 28.4; piezo adapter hole 12.3 |
| USB-C power breakout | ≤ 21 × 13 mm | the frame inside the back is 21.4 × 13.4. The opening is 16 × 8, so a cable's plug body up to about 15.5 × 7.5 fits |

## Step 1: fit-test coupons (~35 g)

Print these on one plate, without supports, in the colours you'll use for the real parts. Each coupon is a slice of the real part in its real print orientation, so it tests the actual fit.

| Coupon | Test | Good fit |
|---|---|---|
| `fit-seam-chassis` + `fit-seam-sleeve` + `fit-seam-cap` | Slide the sleeve slice and the cap slice over the chassis ring slice. Melt an insert into the boss and run an M2.5 × 6 screw through each. | Both slide on with light friction (0.25 per side) and meet at the seam with no gap. The screw holes line up. |
| `fit-screen` + the real `screen-clamp_v2` + the screen | Lay the screen in the ring, glass down, with the pin tab toward the ring's open side. Screw the clamp on with 4 × M2.5 × 6 countersunk. Then drop the coupon's left end into `fit-lip-sleeve` from the back. | The screen seats flat, with the glass on the window edge all round, and the window shows only picture. The clamp closes and the screen can't rattle. The panel end sits flat against the sleeve's front lip and rattles less than ~0.3 mm. |
| `fit-knob-sleeve` + a real knob stem and collar | Push the stem up through each hole. | The stem slides freely with no wobble. The collar sits flat on the curved top. |
| `fit-switch-plate` + a switch | Clip the switch into the cutout from the top. | It snaps in, sits flat on the plate and doesn't wobble. Too tight to go in: tell me. Loose: a drop of CA glue on the clips is fine. |
| `fit-mx-stem` + a switch | Push each of the three stems onto the switch's cross. They have 1, 2 and 3 notches (sockets 1.30, 1.35 and 1.40 wide). | Keep the one that pushes on firmly and pulls off with a tug. **Result (29 Nov): 2 notches (1.35)**, which the knob stems already use. |

If the holes are tight everywhere, set Bambu Studio's **X-Y hole compensation** to +0.05–0.1 mm. If parts are tight everywhere, use X-Y contour compensation −0.05. Do this rather than editing the model. If only one fit is off, bring that to the design chat.

## Step 2: print plates

![plates](previews/kapselwerk-print-plates_v2.jpg)

| Plate | Parts | Filament | Layer | Supports | Notes |
|---|---|---|---|---|---|
| 1 | sleeve, needle | matte orange | 0.16 | none | Seam edge down, front lip up. The 1 mm lip ledge at the top prints as a short overhang (hidden behind the panel). |
| 2 | `back-cap_v3` | matte orange | 0.12 (or variable layer height) | **tree, build plate only** | Dome up. The supports grow from the plate inside the open cap up to the inner back. Fine layers keep the R30 dome smooth. |
| 3 | `panel-black_v2` + `panel-inlay-cream_v1` + `panel-inlay-orange_v1` | AMS: matte black / cream / matte orange | 0.2 | none | Face down. Load the three STLs as **one object with three parts**. Colour changes happen only in the first 0.6 mm. |
| 4 | `chassis_v2`, `screen-clamp_v2`, gauge bracket, `esp-tray_v2`, piezo adapter, 2 collars | black (collars matte black if you like) | 0.2 | none | Chassis plate down. The switch cutouts' tops and the horizontal insert holes are short bridges. |
| 5 | dial-cream + dial-inlay-black, 2 bezel rings, knob caps, `knob-a-stem_v2` + `knob-b-stem_v2`, 2 feet | AMS: cream / matte black | 0.2 | none | Dial face down, loaded as one object with two parts. Black only appears in the first 0.4 mm. |
| 6 | 2 foot pads | black TPU (external spool) | 0.2 | none | Or skip them and use thin silicone bumpers. |

**Common settings (Bambu Studio, A1 mini, 0.4 nozzle)**
- **Plate:** the standard textured PEI. Wash it with dish soap first and don't touch the print area.
- **Bed:** 65 °C for the matte PLA (higher than the 55 °C default, for better grip). 55 °C is fine for the regular PLA plates, and 35 °C for TPU.
- **Shells:** 4 walls, 5 top and 5 bottom layers, 15 % gyroid infill.
- **Brim:** none. If the sleeve or cap lifts at its ends, add a 3 mm outer brim.
- **Hole compensation:** 0, unless the fit coupons say otherwise.
- **Prime tower:** on for the AMS plates (3 and 5), with flushing at its default.

**Bambu Studio notes**
- **Multi-colour import:** select the STLs of one set together, drag them in, and answer **Yes** to "Load as a single object with multiple parts". Then set each part's filament in the object list. The files share one coordinate frame, so they line up.
- **Seam:** the sleeve and the cap are exported with the device's underside toward the back of the bed. Set the seam to **Back** and it lands on the underside.
- **Walls:** 4 walls for the sleeve, cap and chassis. Their 2.4 mm walls then print solid. Infill hardly matters (15% gyroid).
- **Matte PLA:** no ironing. Use your profile's temperatures.
- **Panel and dial faces** take the plate's finish. The standard textured PEI gives an even matte face. Don't use the Chameleon-PET plate for these.
- **Text:** the wordmark (2.6 mm caps), the dial numbers (2.1 mm) and the 0.42 mm minor ticks are close to a 0.4 nozzle's limit. Keep "Detect thin walls" on (Arachne, the default).
- **Needle:** tiny. If it lifts, give it a 3 mm brim.

## Hardware

| Qty | Part | Use |
|---|---|---|
| 4 | M2.5 × 3 × 3.5 heat-set inserts (you have these) | chassis bottom bosses |
| 4 | M2.5 × 6 button or socket head (head ≤ 5.5) | sleeve and cap to the chassis, from below |
| 4 | M2.5 × 6 countersunk (self-tapping, as on Pultwerk01) | screen clamp into its 4 posts |
| 2 | M2.5 × 4 | gauge bracket into its 2 panel bosses. **Not longer**: a 5 mm screw can mark the panel face. |
| 4 | M2.5 × 5 | perfboard onto the standoffs (drill the board's corner holes to 2.6 if they're 2 mm) |
| 2 | screws from the SG90 bag | servo onto the bracket posts |
| 2 | MX-style keyboard switches (your 3-pin browns) | knobs NEXT (big) and RADAR (small) |
| — | CA glue | knob caps on stems, bezel-ring pegs, feet pegs, OLED, GY-302, foot pads |
| — | thin double-sided tape | the ESP board to the tray, and the tray to the sleeve floor (it has 0.2 mm under it for the tape) |

## Assembly

1. **Inserts:** melt the 4 inserts into the chassis bottom bosses from below, flush, iron at ~210 °C. The hole steps down to Ø2.7 behind the insert so it can't sink deeper.
2. **Switches:** clip both switches into the chassis plate from the top, pins pointing down and toward the back. Solder two wires to each switch's two metal pins.
3. **Front panel subassembly** (panel face down on a towel):
   - Glue the cream bezel rings on (the 3 pegs locate them).
   - Lay the dial in its recess from the back. Screw the servo to the gauge bracket, then screw the bracket onto its two bosses with 2 × M2.5 × 4. The bracket bar clamps the dial.
   - Drive the servo to the firmware's 0 position. Press the needle onto the spline through the dial window so it points at 0. The full scale is a 120° sweep: 0 is 60° left of straight up, 100 is 60° right.
   - Lay the screen in its ring, glass down, with the pin tab toward the open side of the ring (right, as seen from the front). The glass rests on the panel around the Ø55 window. Put the clamp on, with its open side over the tab, and screw it down with 4 × M2.5 × 6 countersunk.
   - Press the OLED into its pocket with a dot of glue. Seat the GY-302 in its cradle, chip toward the star.
4. **Collars:** glue the black collars around the two holes on the top. Glue each cream cap onto its knob stem's pin now, but don't fit the knobs yet: they go on last (step 10).
5. **Panel in:** slide the panel subassembly into the sleeve from the back, into the front pocket.
6. **ESP:** flash the S3 on the bench first. Every later update goes over OTA, because the board's USB can't be reached once it's closed up. Tape the 84 × 35 board onto the tray (front edge against the tray's front wall), plug the S3 in, wire it, and tape the tray to the sleeve floor behind the panel. The back half of the board overhangs the tray above the chassis ring. That's intended.
7. **Chassis:** screw the perfboard onto the standoffs (4 × M2.5 × 5). Slide the chassis in from the back:
   - the four posts press the panel against the lip
   - the switch shelf slides in under the top, so each switch ends up right under its knob hole
   - the ring enters the sleeve up to the seam

   Screw it from below with 2 × M2.5 × 6 through the sleeve.
8. **Cap:** fit the speaker into the seat ring, or the piezo into the adapter and the adapter into the seat. Fit the USB-C breakout into its frame. Slide the cap over the ring and screw it from below with 2 × M2.5 × 6.
9. **Feet:** glue the pegs into the 4 holes under the sleeve, then glue the TPU pads under the feet.
10. **Knobs:** push each knob's stem down through its hole onto the switch underneath. Turn it slightly until the cross lines up, then press it home. The knob travels 3 mm and stops on its collar, past the switch's 2 mm click point. Pull it straight up to take it off.

![screen mount](previews/kapselwerk-screen-mount_v2.jpg)

![section](previews/kapselwerk-section_v2.jpg)

## Fits used

| Joint | Value |
|---|---|
| Round screen (Pultwerk01's mount) | Ø55 window in a 2.4 mm wall, glass resting on it; locating ring Ø59.6 (0.3 per side on the Ø59 PCB), 2.4 thick, 3.4 tall, open 32 mm at the tab |
| Screen clamp | 1.6 thick, ring Ø64.4 / Ø53 with four arms. It presses the screen 0.1 into the ring. Posts Ø6 at r 35 (Pultwerk01: r 36, moved in 1 mm to stay on the panel at the round end) |
| Sliding fits (panel in pocket, tray, chassis) | 0.2 per side |
| Sleeve and cap over the chassis ring | 0.25 per side |
| Knob stem Ø9.8 in hole Ø10.6 | 0.4 per side |
| Knob on the MX switch | cross socket 1.35 × 4.2 × 4.0 deep in a Ø5.6 boss; the cap stops on its collar after 3.0 (actuation 2.0, switch bottoms at 4.0) |
| MX plate | 14.1 cutouts in a 1.5 plate (the shelf is 4 thick, relieved underneath); 0.4 around the 15.6 top housing |
| Heat-set insert hole | Ø3.2 × 3.6 deep, then Ø2.7 |
| M2.5 clearance / self-tap pilot / head counterbore | Ø2.8 / Ø2.1 / Ø5.8 |
| Servo screw pilot | Ø1.6 |
| Panel posts | 0.1 preload on the panel |
| Needle hub on the SG90 spline | bore Ø3.84, press fit |

## Regenerating (for Claude Code)

Run these from `hardware/src/`:

```bash
pip install manifold3d trimesh numpy numba pillow matplotlib
python3 export_v2.py        # rewrites ../case (parts) and ../print-tests (fit coupons)
python3 check_v2.py         # pairs that overlap or sit closer than 0.15 mm
python3 printcheck_v2.py    # overhang area per part in print pose
python3 plates_v2.py render # plate layout check (+ ../archive/case/previews/plates_raw_v2.jpg)
python3 render_v2.py exploded 1600 1100 2
```

All dimensions are constants near the top of `enclosure_v2.py`, and the screen's are the `SCR_*` ones. The bought-part dummies are named `x-*`. Each part's file version is in `PART_VERSION` at the end of the model. For a change, save a new model version and bump only the parts that change. Move the replaced files to `hardware/archive/`, so `case/` only holds the STLs to print.

## Open items

- **KY-040 encoder for the big knob:** not designed in. The big knob sits on an MX switch. The encoder needs a Ø7.2 hole with an anti-rotation notch and its own mount in place of the switch, so it would be a later version.
- Measure the parts in the table above, especially the S3 size and the height of the 84 × 35 board with the S3 plugged in. Up to 18 mm fits under the chassis plate. A 9 mm breadboard with the S3 on it is about 16 mm.
- **Screen plugs:** as in Pultwerk01, there is 12 mm of room beyond the pin tab. Here it ends 0.2 mm from the dial, so keep the plugs level with or behind the screen's board, not in front of it.
- The needle-to-dial gap is 1.1 mm. If the needle wobbles enough to touch the dial, push the hub further onto the spline.
