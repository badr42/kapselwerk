# Kapselwerk: print guide v1

*28 Nov 2026. This is the first printable set. Nothing has been printed yet, so print the fit-test coupons (step 1) before the big parts.*

The printer is a Bambu A1 mini (180 × 180 bed) with AMS lite. The body is 176 × 90 × 62 mm, so the sleeve and the cap each take a full plate with 2 mm to spare. The ESP32-S3 plugs into a **half-size solderless breadboard** that sits on a printed tray, so nothing is soldered to the S3.

![exploded](previews/kapselwerk-exploded_v1.jpg)

## Files

Everything is in `hardware/` in the Kapselwerk folder:

| Folder | What's in it |
|---|---|
| `hardware/case/` | **What you print:** the 25 parts as `kapselwerk-<part>_v1.stl`, already in print orientation, plus this guide and `previews/` (exploded view, section, plate layout) |
| `hardware/print-tests/` | the 7 fit-test coupons, `kapselwerk-fit-<name>_v1.stl`, cut from the real parts |
| `hardware/src/` | the model and scripts that make the STLs: `enclosure_v1.py` (every part, plus dummies of the bought parts), `export_v1.py`, `check_v1.py` (collisions), `printcheck_v1.py` (overhangs), `plates_v1.py`, `render_v1.py`, the helpers from the concept model, and `fonts/` (Inter, SIL OFL licence) |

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

The model assumes these sizes. If one is off, bring the real number to the design chat in the 3d Print project and it will re-export a v2.

| Part | Assumed | Where it matters |
|---|---|---|
| Half breadboard, both power rails snapped off | 83 × 35.4 × 9 mm | the tray pocket is 83.4 long; the board sits at the front of the floor |
| ESP32-S3 board | 63 × 26 mm | must fit on the breadboard under the chassis plate |
| 2.1" round screen | glass Ø56.0–56.4, pin tab ≤ 33 mm wide | the glass pocket is Ø56.6; the clamp has a 33 mm gap for the tab |
| 0.91" OLED | glass ≤ 30.6 × 12.0, PCB ≤ 38.2 × 12.2 | pockets are 31 × 12.4 (glass) and 38.6 × 12.6 (PCB) |
| GY-302 light sensor | 13.9 × 18.5 mm, chip centred | the cradle is 14.3 × 18.9; the chip must sit behind the star |
| Tact switches | **6 × 6 mm, 5 mm tall**, through-hole | the knob travel is set for a 5 mm switch; other heights won't click |
| Perfboard | 40 × 60 mm, corner holes 56 × 36 apart | standoffs are on the chassis plate |
| Speaker *or* piezo | Ø28 speaker / Ø12 piezo | speaker seat ID 28.4; piezo adapter hole 12.3 |
| USB-C power breakout | ≤ 21 × 13 mm | the frame inside the back is 21.4 × 13.4; the port slot is 9.6 × 3.8 |

## Step 1: fit-test coupons (~25 g)

Print these on one plate, without supports, in the colours you'll use for the real parts. Each coupon is a slice of the real part in its real print orientation, so it tests the actual fit.

| Coupon | Test | Good fit |
|---|---|---|
| `fit-seam-chassis` + `fit-seam-sleeve` + `fit-seam-cap` | Slide the sleeve slice and the cap slice over the chassis ring slice. Melt an insert into the boss and run an M2.5 × 6 screw through each. | Both slide on with light friction (0.25 per side) and meet at the seam with no gap. The screw holes line up. |
| `fit-lip-panel` + `fit-lip-sleeve` | Drop the panel slice into the sleeve slice from the back. | The panel sits flat against the front lip. It rattles less than ~0.3 mm. |
| `fit-knob-sleeve` + a real knob stem and collar | Push the stem up through each hole. | The stem slides freely with no wobble. The collar sits flat on the curved top. |
| `fit-knob-arm` + a tact switch | Drop the switch into its pocket, legs through the holes. Slide a stem flange into the front-open slot. | The switch seats flush. The flange moves up and down freely. |

If the holes are tight everywhere, set Bambu Studio's **X-Y hole compensation** to +0.05–0.1 mm. If parts are tight everywhere, use X-Y contour compensation −0.05. Do this rather than editing the model. If only one fit is off, bring that to the design chat.

## Step 2: print plates

![plates](previews/kapselwerk-print-plates_v1.jpg)

| Plate | Parts | Filament | Layer | Supports | Notes |
|---|---|---|---|---|---|
| 1 | sleeve, needle | matte orange | 0.16 | none | Seam edge down, front lip up. The 1 mm lip ledge at the top prints as a short overhang (hidden behind the panel). |
| 2 | back cap | matte orange | 0.12 (or variable layer height) | **tree, build plate only** | Dome up. The supports grow from the plate inside the open cap up to the inner back. Fine layers keep the R30 dome smooth. |
| 3 | panel-black + panel-inlay-cream + panel-inlay-orange | AMS: matte black / cream / matte orange | 0.2 | none | Face down. Load the three STLs as **one object with three parts**. Colour changes happen only in the first 0.6 mm. |
| 4 | chassis, screen clamp, gauge bracket, ESP tray, piezo adapter, 2 collars | black (collars matte black if you like) | 0.2 | none | Chassis plate down. The switch-pocket ceilings and the horizontal insert holes are short bridges. |
| 5 | dial-cream + dial-inlay-black, 2 bezel rings, knob caps and stems, 2 feet | AMS: cream / matte black | 0.2 | none | Dial face down, loaded as one object with two parts. Black only appears in the first 0.4 mm. |
| 6 | 2 foot pads | black TPU (external spool) | 0.2 | none | Or skip them and use thin silicone bumpers. |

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
| 6 | M2.5 × 4 | screen clamp (4) and gauge bracket (2) into the panel bosses. **Not longer**: a 5 mm screw can mark the panel face. |
| 4 | M2.5 × 5 | perfboard onto the standoffs (drill the board's corner holes to 2.6 if they're 2 mm) |
| 2 | screws from the SG90 bag | servo onto the bracket posts |
| 2 | 6 × 6 × 5 mm tact switches | knobs NEXT (big) and RADAR (small) |
| — | CA glue | knob caps on stems, bezel-ring pegs, feet pegs, OLED, GY-302, foot pads |
| — | double-sided foam tape | breadboard to the tray, tray to the sleeve floor |

## Assembly

1. **Inserts:** melt the 4 inserts into the chassis bottom bosses from below, flush, iron at ~210 °C. The hole steps down to Ø2.7 behind the insert so it can't sink deeper.
2. **Switches:** drop both tact switches into the chassis arm pockets, legs down through the holes. Solder the leads.
3. **Front panel subassembly** (panel face down on a towel):
   - Glue the cream bezel rings on (the 3 pegs locate them).
   - Lay the dial in its recess from the back. Screw the servo to the gauge bracket, then screw the bracket onto its two bosses with 2 × M2.5 × 4. The bracket bar clamps the dial.
   - Drive the servo to the firmware's 0 position. Press the needle onto the spline through the dial window so it points at 0. The full scale is a 120° sweep: 0 is 60° left of straight up, 100 is 60° right.
   - Put the screen glass into its pocket. Screw the clamp ring over it with 4 × M2.5 × 4; the pin tab exits through the clamp's gap.
   - Press the OLED into its pocket with a dot of glue. Seat the GY-302 in its cradle, chip toward the star.
4. **Knobs:** from inside the sleeve, push each stem up through its hole (the flange stops it). Glue the black collars on the top, then glue the cream caps onto the stem pins.
5. **Panel in:** slide the panel subassembly into the sleeve from the back, into the front pocket. Its top edge passes under the knob stems.
6. **ESP:** flash the S3 on the bench first. Every later update goes over OTA, because the board's USB can't be reached once it's closed up. Tape the breadboard onto the tray (front edge against the tray's front wall), plug the S3 in, wire it, and tape the tray to the sleeve floor behind the panel. The back half of the breadboard overhangs the tray above the chassis ring. That's intended.
7. **Chassis:** screw the perfboard onto the standoffs (4 × M2.5 × 5). Slide the chassis in from the back:
   - the four posts press the panel against the lip
   - the switch arm slides under the knob flanges through its front-open slots
   - the ring enters the sleeve up to the seam

   Screw it from below with 2 × M2.5 × 6 through the sleeve.
8. **Cap:** fit the speaker into the seat ring, or the piezo into the adapter and the adapter into the seat. Fit the USB-C breakout into its frame. Slide the cap over the ring and screw it from below with 2 × M2.5 × 6.
9. **Feet:** glue the pegs into the 4 holes under the sleeve, then glue the TPU pads under the feet.

![section](previews/kapselwerk-section_v1.jpg)

## Fits used

| Joint | Value |
|---|---|
| Sliding fits (panel in pocket, tray, chassis) | 0.2 per side |
| Sleeve and cap over the chassis ring | 0.25 per side |
| Knob stem Ø9.8 in hole Ø10.6, flange Ø12.4 under the top | 0.4 per side, 0.8 gap under the top |
| Knob stem to switch plunger | 0.2 pre-travel |
| Heat-set insert hole | Ø3.2 × 3.6 deep, then Ø2.7 |
| M2.5 clearance / self-tap pilot / head counterbore | Ø2.8 / Ø2.1 / Ø5.8 |
| Servo screw pilot | Ø1.6 |
| Panel posts | 0.1 preload on the panel |
| Needle hub on the SG90 spline | bore Ø3.84, press fit |

## Regenerating (for Claude Code)

Run these from `hardware/src/`:

```bash
pip install manifold3d trimesh numpy numba pillow matplotlib
python3 export_v1.py        # rewrites ../case (parts) and ../print-tests (fit coupons)
python3 check_v1.py         # pairs that overlap or sit closer than 0.15 mm
python3 printcheck_v1.py    # overhang area per part in print pose
python3 plates_v1.py render # plate layout check (+ ../case/previews/plates_raw_v1.jpg)
python3 render_v1.py exploded 1600 1100 2
```

All dimensions are constants near the top of `enclosure_v1.py`. The bought-part dummies are named `x-*`. For a change, save a new `enclosure_v2.py` and `_v2` STLs; don't overwrite v1. When v2 parts replace v1, move the v1 files to `hardware/archive/` so `case/` only holds what you print.

## Open items

- **KY-040 encoder for the big knob:** not designed in. v1 uses a push stem on a tact switch. The encoder needs a Ø7.2 hole with an anti-rotation notch and a different arm, which would be a v2 change.
- Measure the parts in the table above, especially the breadboard width, the S3 size and the screen's pin tab.
- The needle-to-dial gap is 1.1 mm. If the needle wobbles enough to touch the dial, push the hub further onto the spline.
