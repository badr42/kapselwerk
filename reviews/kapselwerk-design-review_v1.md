# Kapselwerk — design and interaction review v1

30 November 2026, Asia/Riyadh. Codex review requested by Badr. Findings and proposals; the existing build brief remains the contract. Badr wants a distinct experience built around a clickable encoder. The detailed control map and mechanical conversion below are not yet approved design decisions.

## Assessment

Keep the 176 × 90 × 62 mm capsule, orange shell, black front and cream instruments. The front layout already has a convincing visual hierarchy. The large knurled knob looks like a rotary control, so an actual encoder makes the appearance and behaviour agree. Kapselwerk should become an instrument you select and explore, with an ambient home state, rather than relying on a long timed sequence of pages.

Reviewed: all 25 current case STLs, enclosure_v2.py, concept_model_v1.py, export_v2.py, existing exploded/section/back previews, print guide, build brief, shared log, and the reference application's buttons, event handling and feature descriptions.

Validation: independently parsed the binary STLs using NumPy. All 25 have finite sensible bounds, positive signed volumes and exactly two triangle incidences at every welded undirected edge. This is a basic mesh-closure check, not a self-intersection, slicer or complete assembly certification. Existing Boolean collision scripts could not run in this session: manifold3d/trimesh were absent and dependency downloads failed. No STL exports or enclosure source changes were performed.

## Appearance

- Screen bezel OD66 at x45, gauge bezel OD48 at x107: nominal 5 mm gap. Gauge bezel to OLED window at x148.5: nominal 5.5 mm gap. This rhythm is worth preserving.
- The side OLED is small (128 × 32). Give it a stable purpose: the gauge label/value or current action. Avoid an independent stream of unrelated data by default.
- Keep round-screen typography sparse: a large value, a short label, one small contextual line. Cream and orange accents can tie its graphics to the physical dial.
- The black collars and the visible 3 mm push travel are appropriate for the current MX arrangement. The encoder version needs its own shaft hub, operating clearance and push stop; do not copy the MX travel into it.
- Feet are discreet and front-biased. Test clicking and turning on the actual surface with final electronics and power cable installed before changing their size. Stability has not been physically verified.
- The assembled review image uses the existing STL surfaces, inverse print rotations and source dimensions to place exterior parts. Screen glass is schematic, displays are blank, colours/lighting are illustrative, and minor placement rounding makes it unsuitable for clearance measurements. It depicts the current MX design, not an encoder conversion.

## Mechanical findings

| Priority | Finding | Consequence / next action |
|---|---|---|
| Before cap acceptance | USB PCB is USER-MEASURED 21.5 × 12.5 × 1.5, overall socket height 4.5. Source frame aperture is MODEL 21.4 × 13.4. | The long dimension is already too small, before fit clearance. Redesign for the actual edge-entry board. |
| Before cap acceptance | USB frame lies along the rear wall and supplies no positive PCB retention. No USB breakout dummy exists in build_parts(). | Check board orientation perpendicular to the rear wall, socket alignment/setback, mounting holes, insertion stop and removable lead. The archived back preview is not proof of a mount for this board. |
| Before encoder conversion | Both current mounts are MX cutouts, 14.1 in a 1.5 plate. Shell stem holes are 10.6; existing stems are 9.8. | A 10.6 hole is appropriate for those printed stems; it is not an encoder mounting specification. Consider a locating bushing/adapter through the existing sleeve with a mechanically supported encoder mount, washer/nut and anti-rotation feature. |
| Measurement needed | Encoder PCB is USER-MEASURED 18.7 × 26, length 30 with headers; neck/shaft/axial dimensions remain unknown. | Measure threaded neck diameter, shaft diameter/shape and usable projection, mounting shoulder-to-PCB distance, shaft centre on PCB, and components/pins envelope. Check installed body, PCB, nut and full press travel against the shelf and adjacent parts. |
| Before assembly | Screen plug dummy occupies y5.6–7.6; dial front is y3.8 with back y5.4. Their footprints overlap. | Nominal depth separation is only 0.2 mm. Real connectors must stay in/behind the screen PCB plane. Verify with the actual connector housing and wire bend. |
| Before assembly | Breadboard dummy thickness9, board gap2.5 and S3 top components4.8 put the stack top at z22.3. Chassis opening extends below z24. | Nominal upper allowance is 1.7 mm at that opening, using assumptions. Measure the real complete stack and wire exits. |
| Before assembly | Dummies omit USB breakout, encoder, amp, capacitors, loose plugs and wiring; speaker/piezo, OLED and sensor retention rely on assembly methods outside STL geometry. | Coupon success and closed meshes cannot validate the complete fitted device. Include power components, connectors, ESP antenna surroundings and access for service in a full dry fit. |
| Print setup | Sleeve STL is 176 × 90 × 32 in print pose. | A full 3 mm outer brim yields 182 mm along its long axis in this orientation. Review placement, brim type, selective tabs and slicer limits. |
| Documentation | OLED centre is x148.5 in source but x149.5 in brief §3; §8 includes stale undecided notes. | Reconcile before a revised contract. |

The top around the large knob (x100, y18) is on the flat part of the sleeve. That makes preserving the sleeve plausible. It does not establish fit of the unknown encoder shaft/body or prove that the existing chassis shelf can stay. A washer alone should not be assumed to centre a smaller neck in the 10.6 hole.

## Proposed experience

One small, consistent navigation grammar:

| State | Turn large encoder | Click large encoder | Small button |
|---|---|---|---|
| Home / mode chooser | Select a mode around the round screen | Enter selected mode | Return to home |
| Explore a mode | Browse its items or time positions | Open its labelled primary action/detail | Back one level; back at top returns home |
| Editing a value | Adjust value; use acceleration only for long numeric ranges | Confirm | Cancel unconfirmed change |
| Timer ready/running | Adjust duration before start; disable adjustment while running | Start, then pause/resume | Leave view while timer continues; cancellation is an explicit labelled action |
| Asleep | No action by default, to resist accidental movement | Wake and consume this first click | Wake and consume this first press |

Hold the small button for sleep, with the short action suppressed after a hold. This removes the old NEXT long-press conflict. Avoid double-click and two-key chords as required navigation. Keep a visible label on the OLED for unfamiliar actions. Local interaction should suspend unsolicited announcements and ambient page rotation. Ambient home may resume after inactivity; active timers and unconfirmed edits need explicit policies rather than a global timeout.

A mode chooser with perhaps five initial destinations is sufficient: Home, Timer/Focus, Weather, Prayer, Radar. Market data, photos and games can follow. Names, count and order remain proposals.

### Examples

- Timer: turn to set minutes, click to start. Round screen shows countdown, gauge shows elapsed percentage (0 at start,100 at completion), OLED keeps remaining time and state visible. Pause stops elapsed time; resume continues from it. Use a monotonic clock while powered; define restart recovery separately. The timer keeps running when another view is opened.
- Weather: turn through cached forecast hours; round screen shows the selected hour. Gauge can show relative humidity %, with OLED explicitly naming RH and the value. The OLED should mark forecast versus current data.
- Prayer: turn through prayers; round screen shows the selected time. Gauge can show bounded progress from the previous prayer to the selected upcoming prayer, with interval semantics made explicit. Future-day navigation needs the corresponding schedule, not a fabricated time.
- Radar: turn to choose among cached aircraft; click opens details. Keep range changes in a labelled control. Signal freshness and empty/offline states. Avoid interpreting absent network data as zero aircraft.
- Game, later: encoder rotation can control a paddle or orbital position directly; click starts/actions and the small button backs out. The existing two-button game rules would need deliberate redesign.

## Gauge and display roles

Round screen: subject, details and navigation. Physical gauge: meaningful bounded quantity. OLED: gauge identity/value and temporary control prompts. Keep one state snapshot responsible for all three outputs.

The universal 0–100 dial suits timer progress, humidity, daylight fraction and well-defined interval progress. Raw temperature, share prices and signed price changes need an explicit mapping and units. Prefer naturally bounded quantities initially. Do not make the SG90 chase each menu detent: keep navigation feedback on-screen and update the physical needle smoothly after selection. Quiet hours suspend needle movement; mark it parked/inactive so a frozen needle is not mistaken for live data.

## Firmware direction

Use the reference code for data semantics, assets and selected features. Build a new interaction state machine rather than translating A_short/B/AB_long to encoder clicks.

Suggested separation:

- Input: quadrature decoding, calibrated edges per detent, direction, press/hold/release with suppression of click-after-hold.
- Controller: modes, focus, editing, back behaviour, timer, sleep/wake and announcement priority. Physical controls and web actions enter through the same semantic event path.
- State: selected item, live/cached data, timestamps, connectivity, timer and settings; no fetches from draw/input handlers.
- Outputs: round-display renderer, OLED presenter, calibrated gauge controller and sound interface.
- Services: asynchronous network fetches, clock/schedule, settings persistence and OTA.

Keep the proposed pin allocation as an unverified board-specific plan: encoder A/B on39/40, encoder switch5, small button6. Inspect the actual board and encoder module before wiring; if its module has pull-ups, avoid feeding ESP GPIOs a5V logic level. Do not change the contract pin map merely because a generic example uses other pins.

ESP32-S3 PCNT supports quadrature decoding and Espressif supplies an EC11 example. A hardware glitch filter is not, by itself, proof of correct mechanical contact debouncing; validate full-detent behaviour with this encoder. LVGL supports encoder delta and press state. Pin an actual framework/LVGL version and check integration against that version; a custom mode controller can sit above the renderer without adopting every default LVGL gesture.

A full360 ×360 RGB565 frame is259,200bytes. At40MHz SPI its payload alone takes51.84ms (~19.3fps maximum); at80MHz25.92ms (~38.6fps). These are theoretical bus ceilings, not achieved rates or validated screen clocks. Use partial redraws, a short transition and immediate input feedback. Do not specify full-frame60fps animations for either bus speed. Two such buffers need518,400bytes before other allocations; verify DMA-capable staging and actual memory arrangements on the selected stack rather than assuming PSRAM buffers are directly transferable.

Persist committed settings after a quiet interval, not on every detent. Fetch cached data asynchronously. Distinguish monotonic time (timers, holds, animation) from wall time (prayer, calendars, time zones). Keep OTA/hardware recovery practical during the bench stage.

### First vertical slice

1. Bench: actual encoder + switch, round screen, OLED, gauge; reliable counting and no click-after-hold.
2. Mode chooser and timer with all three outputs; demonstrate rapid turns while rendering and network requests run.
3. Weather/prayer using caches and clear stale/offline states; connect the web page to the same controller.
4. Radar and selected remaining features; expand only after the interaction feels right.

Validation should cover reverse direction, bounce, fast turns, press-and-turn, holds, cancellation, wake input consumption, timer across navigation/pause, stale data, and gauge quiet hours. Firmware and physical fit have not been tested on hardware in this review.

## Handoff

Next design work: assess a sleeve-preserving encoder adapter/mount and a positively retained USB bracket with the actual parts. Next firmware work: prototype the encoder interaction and timer. Confirm control semantics with Badr before revising decided items. No new STL files are authorized by this review.

Official references checked:
- https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/pcnt.html
- https://lvgl.io/docs/open/9.4/details/main-modules/indev/encoder.html
