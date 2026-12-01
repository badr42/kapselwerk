# Kapselwerk: print guide v3

> **Update 1 Dec: `dial-cream_v3` and `dial-inlay-black_v3` replace v1: the marks cover 180° (brief DEC-03) and there are no numbers. Print them with the 0.4 nozzle at 0.1 mm layers (the black marks are a 0.4 mm slab = 4 layers, the disc 16), face down on the textured PEI plate.**
>
> **Update 30 Nov (evening): sound is the amp and Ø28 speaker (brief DEC-02). `piezo-adapter_v1` is no longer printed (plate 4 and the black filament line drop it); 23 parts.**
>
> **Update 30 Nov (afternoon): `back-cap_v5` replaces `back-cap_v4`.** The speaker grille uses Pultwerk01's pattern (31 holes of Ø2.2 at 3.8 pitch, 1.6 mm webs) because v4's fine grille printed brittle. The USB-C tab is shorter (10.6 mm out from the wall, 22.5 wide) with a 45° brace underneath; the board's far 3 mm hangs past the tip. Coupon `fit-usb-shelf_v2` tests the new tab. `back-cap_v4` and `fit-usb-shelf_v1` are in `archive/`.

*30 Nov 2026. The v2 coupons passed on 29 Nov (MX cross socket 1.35, 2 notches). v3 adds three new coupons for the new parts: print those first.*

**New in v3:**
- **NEXT is now a rotary encoder.** Your KY-040 (turn and push) replaces the MX switch under the big knob. Four files change: `sleeve_v2` gets an M7 hole with a spacer boss and two anti-twist ribs inside the top; `knob-a-cap_v2` is 14.5 mm tall and pushes straight onto the shaft, which you don't have to cut; `collar-a_v2` is 3.2 mm tall and hides the nut; `chassis_v3`'s switch shelf only serves the small RADAR knob. `knob-a-stem` is no longer used.
- **The USB-C board is screwed down.** In `back-cap_v5` your red board (21.5 × 12.5 × 1.5) lies on a shelf with its socket pointing out through the 16 × 8 opening. Two screws hold it. The old frame is gone: it held the board flat against the wall, where its edge socket would have pointed sideways.
- **The front panel is cleaner.** `panel-black_v4` with `panel-inlay-cream_v2` and `panel-inlay-orange_v2` drops the KAPSELWERK wordmark. The logo is 1.45 × bigger, so nothing in it is under 0.9 mm wide and the orbit is 1.1 (the v2 strokes were 0.3–0.55 mm, too thin for a 0.4 nozzle). The star is a bigger four-point sparkle round the light window, with rounded tips, and the orbit stops 1 mm short of it.
- **Pegs kept, holes hidden.** The bezel rings keep their pegs (`ring-screen_v1` and `ring-gauge_v1`, unchanged). Their six peg holes are 1.2 mm deep, don't go through, and sit under the rings, so once the rings are on, the only openings in the face are the screen, dial and OLED windows and the light sensor's 2.2 mm hole in the star. (`panel-black_v3`, the same panel without peg holes, and flat-backed rings with jigs were made and dropped the same morning; they're in the archive.)

Every other part keeps its file. `hardware/case/` holds only the STLs to print. This guide, the previews and the replaced files are in `hardware/archive/`.

The printer is a Bambu A1 mini (180 × 180 bed) with AMS lite. The body is 176 × 90 × 62 mm, so the sleeve and the cap each take a full plate with 2 mm to spare.

![exploded](previews/kapselwerk-exploded_v3.jpg)

## Files

| Folder | What's in it |
|---|---|
| `hardware/case/` | **Only what you print:** 23 parts, each in its current version and already in print orientation |
| `hardware/print-tests/` | 9 fit-test coupons, `kapselwerk-fit-<name>_v*.stl`, cut from the real parts. New in v3: `fit-encoder-top_v1`, `fit-usb-shelf_v2`, `fit-knob-bore_v1` |
| `hardware/src/` | `enclosure_v3.py` (every part, plus dummies of the bought parts), `export_v3.py`, `check_v3.py`, `printcheck_v3.py`, `plates_v3.py`, `render_v3.py`, the concept-model helpers and `fonts/` |
| `hardware/archive/` | everything else: this guide, `previews/`, the replaced STLs (`sleeve_v1`, `back-cap_v1`–`_v4`, `panel-black_v1`–`_v3`, the v1 inlays, `chassis_v1`/`_v2`, `knob-a-cap_v1`, `collar-a_v1`, the knob-A stems, the unused flat-backed rings and ring jigs), the old coupons (`fit-knob-sleeve_v1`, `fit-switch-plate_v1`, …), the older guides and scripts, and your `back-cap_v3.3mf` |

## Filament

| Filament (Bambu Studio preset) | Parts | Approx. |
|---|---|---|
| SUNLU PLA Matte, red (`SUNLU PLA Matte @BBL A1M`) | sleeve, back cap, needle, star inlay | ~120 g + ~20 g of cap supports |
| eSUN PLA+, black (`eSUN PLA+ @BBL A1M`) | front panel, chassis, ESP tray, screen clamp, gauge bracket, collars, dial ticks | ~100 g |
| eSUN PLA+, cream (`eSUN PLA+ @BBL A1M`) | panel band and logo, bezel rings, dial, knobs, feet | ~20 g |
| Black TPU (`Generic TPU @BBL A1M`) | two foot pads | <1 g |

The presets print both PLAs at 220 °C. On the textured PEI plate they use a 65 °C bed; SUNLU's own range is 50–60 °C, but 65 helps matte PLA grip.

## Bought parts, as measured

| Part | Size used | Where it matters |
|---|---|---|
| USB-C board (red, 6 pads, 5.1 kΩ) | 21.5 × 12.5 × 1.5, socket 3.0 tall on top (you measured); holes Ø3.3 at 16.5, 2.3 from the socket edge, socket 1.5 past the edge (from your scan) | shelf top 1.5 below the socket centre, so the socket sits centred in the 16 × 8 opening, its mouth 0.4 mm into the wall |
| KY-040 encoder | board 26 × 18.7 (30 with the pins, you measured); body ~12 × 11.6, 6.5 tall above the board; M7 bushing 7.3 long; shaft Ø6 sticking out 12.9 past the bushing (2.7 round, then a flat to the tip); nut 9.5 across flats × 2.0; washer 11.5 / 7.4 × 0.9 (from your scans) | Ø7.4 hole, ribs 12.6 apart, the knob's D bore |
| ESP prototyping board | 84 × 35, up to 9 thick | tray |
| 2.1" round screen | Pultwerk01's | Ø55 window, Ø59.6 ring |
| 0.91" OLED, GY-302, MAX98357A amp, Ø28 × 5 speaker, power perfboard | as in v2 | unchanged |

## Step 1: fit-test coupons (~15 g, new ones only)

| Coupon | Filament | Test | Good fit |
|---|---|---|---|
| `fit-encoder-top_v1` | red matte | A slice of the sleeve's top round the NEXT hole, printed standing like the sleeve (it has a small foot). Push the encoder up through the hole from the inside, washer and nut on top, and tighten. | The bushing goes through, the encoder body drops between the two ribs, and it can't twist once the nut is snug. The nut sits flat. If the body won't go between the ribs, tell me its width across them. |
| `fit-usb-shelf_v2` | red matte | The back wall round the USB opening with the shelf, printed back face down. Lay the board on the shelf, socket against the wall, and drive 2 × M2.5 × 6 self-tapping screws through its holes. Plug in your cable. | The holes line up, the socket sits centred in the opening, and the plug goes all the way in. |
| `fit-knob-bore_v1` | cream | Three hubs with D bores (1, 2, 3 notches: 6.00/4.45, 6.15/4.60, 6.30/4.75). Push each onto the flat end of the shaft. | Keep the one that pushes on firmly and still pulls off. The knob uses 2 notches; tell me if it's another. |

The v2 coupons you already printed still match the parts (seam, lip, screen, MX stem).

## Step 2: print plates

![plates](previews/kapselwerk-print-plates_v3.jpg)

| Plate | Parts | Filament | Layer | Supports | Notes |
|---|---|---|---|---|---|
| 1 | `sleeve_v2`, needle | red matte | 0.16 | none | Seam edge down, front lip up. The boss and ribs inside the top have 45° undersides and need nothing. |
| 2 | `back-cap_v5` | red matte | 0.12 (or variable layer height) | **tree, build plate only** | Dome up. The tab's 45° brace needs no support; the trees are for the dome's inside. |
| 3 | `panel-black_v4` + `panel-inlay-cream_v2` + `panel-inlay-orange_v2` | AMS: black / cream / red | 0.2 | none | **Face down on the textured PEI plate.** One object with three parts. |
| 4 | `chassis_v3`, `screen-clamp_v2`, gauge bracket, `esp-tray_v2`, `collar-a_v2`, `collar-b_v1` | black | 0.2 | none | Chassis plate down. |
| 5 | `dial-cream_v3` + `dial-inlay-black_v3` (180° marks, no numbers, 1 Dec), `ring-screen_v1`, `ring-gauge_v1`, `knob-a-cap_v2`, knob-b cap, `knob-b-stem_v2`, 2 feet | AMS: cream / black | 0.1 for the dial, 0.2 for the rest (print the dial as its own plate if you want both) | none | The NEXT cap prints upright, bore down. |
| 6 | 2 foot pads | black TPU (external spool) | 0.2 | none | Or skip them and use thin silicone bumpers. |

**About the face of the panel**
- The panel and dial faces print on the bed, so they copy the plate. The smooth Cool Plate shows every first-layer line, which is what made the diagonal stripes on your v2 panel. The **textured PEI plate** gives an even, matte face that hides them.
- If you print it on the Cool Plate anyway: set **Bottom surface pattern** to *Concentric* (the lines then follow the panel's outline), slow the first layer down, and check the first layer is squished (no gaps between lines).
- The six small holes in your v2 face were the bezel rings' peg holes, not screw holes. They stay, because you're keeping the pegs, but they don't go through and the rings cover them.
- **The screws stay, and none of them shows at the front.** The screen clamp (4) and the gauge bracket (2) screw in from behind into blind holes that stop 1.4 mm short of the face. With the lengths in the hardware table, every screw tip ends at least 2.2 mm behind the face.

**Common settings (A1 mini, 0.4 nozzle)**
- **Plate:** textured PEI, washed with dish soap.
- **Shells:** 4 walls, 5 top and 5 bottom layers, 15 % gyroid infill.
- **Brim:** none. If the sleeve or cap lifts at its ends, add a 3 mm outer brim.
- **Seam:** Back (the sleeve and cap are exported with the underside toward the back of the bed).
- **Multi-colour sets:** select the STLs of one set together, drag them in and answer **Yes** to "Load as a single object with multiple parts". Then set each part's filament.
- **Prime tower:** on for plates 3 and 5.

## Hardware

| Qty | Part | Use |
|---|---|---|
| 4 | M2.5 × 3 × 3.5 heat-set inserts | chassis bottom bosses |
| 4 | M2.5 × 6 button or socket head (head ≤ 5.5) | sleeve and cap to the chassis, from below |
| 4 | **M2.5 × 5** countersunk, self-tapping (a 6 mm one just reaches the bottom of its hole; never longer) | screen clamp, into blind holes |
| 2 | M2.5 × 4 | gauge bracket into the panel, into blind holes. **Not longer.** |
| 4 | M2.5 × 5 | power perfboard onto its standoffs |
| 2 | **M2.5 × 6 self-tapping, pan head** | USB-C board onto its shelf |
| 2 | screws from the SG90 bag | servo onto the bracket posts |
| 1 | KY-040 with its washer and nut | NEXT knob |
| 1 | MX-style keyboard switch (your 3-pin browns) | RADAR knob |
| — | CA glue, thin double-sided tape | as in v2 |

## Assembly (what changed)

1. **Bezel rings (first, before the dial, needle and screen go in):** a dot of CA glue on each peg, press the ring on; the three pegs locate it, as in v2.
2. **Inserts, rest of the panel subassembly, panel in, ESP:** as in v2.
3. **Encoder:** from inside the sleeve, push the KY-040's bushing up through the NEXT hole with its pins pointing **left** (toward the screen) and its mounting holes toward the back. The body sits between the two ribs. Put the washer and the nut on from outside and tighten gently: PLA cracks before the nut is tight in metal terms. The board itself isn't screwed to anything.
   - Pins: you can keep them and use Dupont plugs (there is room over the screen), or take them off and solder 5 wires.
   - Wiring: **CLK → GPIO 39, DT → GPIO 40, SW → GPIO 5** (key A's pin), **GND**, and **+ to 3.3 V, not 5 V**. The KY-040's pull-ups go to its + pin, and the S3's pins only take 3.3 V.
4. **Switch:** clip the one MX switch into the chassis plate under RADAR.
5. **Chassis:** slide it in from the back as before. The switch shelf now starts right of the encoder board, 1.7 mm clear of it.
6. **Cap:** drop the Ø28 speaker into its seat ring behind the grille, face toward the grille, and hold it with a ring of foam tape or a few dabs of hot glue (no adapter part). Solder the 2-pin lead to it first. Lay the USB-C board on the shelf, socket against the back wall and in the opening, and screw it down with 2 × M2.5 × 6 self-tapping. Slide the cap on, 2 screws from below.
7. **Collars and knobs:** glue `collar-a_v2` round the encoder nut and `collar-b_v1` round the RADAR hole. Push the NEXT cap straight down onto the shaft (turn it until the D bore meets the flat). It stops 1.2 mm above the collar, so pressing it clicks the encoder's switch. RADAR's knob goes on as in v2.

![encoder](previews/kapselwerk-encoder-mount_v3.jpg)

![usb](previews/kapselwerk-usb-mount_v4.jpg)

![grille](previews/kapselwerk-back-grille_v1.jpg)

## Fits used

| Joint | Value |
|---|---|
| Encoder bushing in the top | Ø7.4 teardrop hole for the M7 bushing, through 2.4 wall + 1.5 boss; 0.5 mm of thread left above the nut |
| Encoder body | face against the boss; ribs 12.6 apart, 2.5 deep (0.3 per side on a 12.0 body) |
| NEXT cap on the shaft | D bore 6.15 / flat 4.60 over the flat part, Ø6.3 over the round part; cap underside 1.0 above the bushing, 1.2 above the collar; 1.3 mm of cap above the shaft tip |
| USB-C board | tab 22.5 wide, 10.6 out from the wall, 45° brace underneath (v5; v4 was a 25 × 14.5 × 6 shelf); pilots Ø2.1, 5.3 deep; board overhangs the tip by 3; plug body up to 15.5 × 7.5 clears the 16 × 8 opening by 0.25 |
| Screws into the panel | blind pilots Ø2.1 from the back, ending 1.4 behind the face; clamp M2.5 × 5 tip 2.4 behind the face, bracket M2.5 × 4 tip 2.2 behind it |
| Bezel rings | three Ø1.6 × 1.0 pegs each, in Ø1.8 holes 1.2 deep (blind, under the rings) |
| Everything else | as in v2 (sliding fits 0.2, seam 0.25, MX plate 14.1, inserts Ø3.2, M2.5 2.8 / 2.1 / 5.8, servo pilot 1.6, needle bore 3.84) |

## Regenerating (for Claude Code)

From `hardware/src/`:

```bash
pip install manifold3d trimesh numpy numba pillow matplotlib
python3 export_v3.py        # rewrites ../case (parts) and ../print-tests (coupons)
python3 check_v3.py         # pairs that overlap or sit closer than 0.15 mm
python3 printcheck_v3.py    # overhang area per part in print pose
python3 plates_v3.py render
python3 render_v3.py exploded 1600 1100 2   # also: section, encoder, usb, tab, grille
```

The encoder's constants are `ENC_*` and `KY_*`, the USB board's `USB_*`, the logo's `LOGO_K`, `STAR_S` and `STAR_W`. Each part's file version is in `PART_VERSION`.

## Open items

- Print the three new coupons before the sleeve and cap (`fit-usb-shelf_v2` for back-cap_v5's tab).
- The S3 size and the height of the 84 × 35 board with the S3 on it are still assumed (up to 18 mm fits).
- **Screen plugs:** keep them level with or behind the screen's board (as in v2).
