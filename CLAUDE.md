# Kapselwerk

Read `kapselwerk-brief_v1.md` first, or the highest-numbered `kapselwerk-brief_v*.md`. It holds the hardware, pin map, decisions and port plan for this ESP32-S3 capsule version of Pultwerk.

- Read `kapselwerk-collaboration_v1.md` for the shared Codex/Claude review queue and dated handoffs; re-read it before updating, and preserve the other assistant's entries.
- The Python files here are Pultwerk01's Raspberry Pi code, copied as the reference implementation. They do not run on the ESP32.
- Record progress in the brief's §9 Status and open questions in §10.
- Don't change a decision in §6 without logging it in §10 first.
- Use versioned names (`_v1`, `_v2`) for new files made for Badr.
- No new STL files without asking Badr.
- `hardware/` is the printable enclosure, owned by the design chat. `case/` holds only the STLs to print, `print-tests/` holds the fit coupons, and `src/` holds the model scripts. The print guide (`archive/case/kapselwerk-print-guide_v3.md`), the previews and the replaced versions are in `archive/`. You can run the scripts, but propose changes in the brief's §10 rather than editing the model (`src/enclosure_v*.py`) or the STLs. Replaced versions live in `archive/`.
- `hardware/wiring/` holds the wiring chart (`kapselwerk-wiring_v2.md`) and schematic, also owned by the design chat. Firmware pins live in one `pins.h` that must match the chart and brief §5; if they ever differ, ask in §10.
- Published 2 Dec 2026 as the public repo github.com/badr42/kapselwerk (Badr's decision, brief §10 OTA-01). Firmware releases come from GitHub Actions on a `v*` tag; the capsule updates itself from them.
