"""Kapselwerk wiring schematic v1 (30 Nov 2026).

Writes hardware/wiring/kapselwerk-schematic_v1.svg (raw SVG, Inter font).
Render: rsvg-convert -z 1.5 kapselwerk-schematic_v1.svg -o kapselwerk-schematic_v1.png
Pin map = kapselwerk-brief_v1.md §5. Keep it in step with hardware/wiring/kapselwerk-wiring_v1.md.
"""
from pathlib import Path
from PIL import ImageFont

OUT = Path(__file__).resolve().parents[1] / "wiring" / "kapselwerk-schematic_v1.svg"
FONTS = "/usr/share/fonts/opentype/inter/"
_f = {}


def tw(s, size=12, weight="Medium"):
    key = (size, weight)
    if key not in _f:
        _f[key] = ImageFont.truetype(FONTS + f"Inter-{weight}.otf", size)
    return _f[key].getlength(s)


W, H = 2200, 1440
COL = {  # wire colours, as the Crankpad chart
    "gnd": "#1f1f1f", "5v": "#f28c28", "vbus": "#d63a2f", "3v3": "#f3cd1f",
    "scr": "#2f6fd6", "btn": "#2e9e4f", "i2c": "#ffffff", "aud": "#9a9a9a",
    "misc": "#8b5a2b",
}
NAME = {"gnd": "GND", "5v": "5 V", "vbus": "VBUS (unfused)", "3v3": "3V3",
        "scr": "screen", "btn": "knobs", "i2c": "I²C", "aud": "buzzer", "misc": "servo signal"}
INK, SOFT, FAINT, BAD = "#1b1b1b", "#5b5b5b", "#9a9a9a", "#b0473b"
el = []


def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def text(x, y, s, size=12, weight="Medium", fill=INK, anchor="start", italic=False):
    st = ' font-style="italic"' if italic else ""
    wmap = {"Regular": 400, "Medium": 500, "SemiBold": 600, "Bold": 700}
    el.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" font-weight="{wmap[weight]}"'
              f' fill="{fill}" text-anchor="{anchor}"{st}>{esc(s)}</text>')


def line(pts, stroke=INK, w=1.6, dash=None, cap="round"):
    d = " ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
    da = f' stroke-dasharray="{dash}"' if dash else ""
    el.append(f'<polyline points="{d}" fill="none" stroke="{stroke}" stroke-width="{w}"'
              f' stroke-linecap="{cap}" stroke-linejoin="round"{da}/>')


def wire(pts, c, core=3.0):
    line(pts, "#2b2b2b", core + 2.2)
    line(pts, COL[c], core)


def rect(x, y, w, h, fill="none", stroke=INK, sw=1.4, rx=0, dash=None):
    da = f' stroke-dasharray="{dash}"' if dash else ""
    el.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="{rx}"'
              f' fill="{fill}" stroke="{stroke}" stroke-width="{sw}"{da}/>')


def dot(x, y, r=4.2, fill=INK):
    el.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" fill="{fill}" stroke="#2b2b2b" stroke-width="1"/>')


def tint(c, k=0.82):
    c = c.lstrip("#")
    r, g, b = (int(c[i:i + 2], 16) for i in (0, 2, 4))
    return "#%02x%02x%02x" % tuple(int(v + (255 - v) * k) for v in (r, g, b))


def tag(x, y, s, c, anchor="start"):
    """Net label: x is the end that touches the wire."""
    w = tw(s, 12) + 14
    x0 = x if anchor == "start" else x - w
    fill = "#ffffff" if c == "i2c" else ("#e6e6e6" if c == "gnd" else tint(COL[c]))
    stroke = "#666" if c in ("i2c", "gnd") else COL[c]
    rect(x0, y - 10, w, 20, fill, stroke, 1.4, rx=4)
    text(x0 + 7, y + 4.3, s, 12)


# ---------------------------------------------------------------- frame and title
el.append(f'<rect width="{W}" height="{H}" fill="#fbfaf6"/>')
text(40, 58, "Kapselwerk · wiring schematic v1", 30, "Bold")
text(40, 86, "ESP32-S3 N16R8 · 30 Nov 2026 · piezo buzzer, no dial light, 3 A polyfuse · pins = brief §5 · "
     "details and checks: kapselwerk-wiring_v1.md", 14, "Regular", SOFT)
lx = 1250
text(lx, 52, "Wire colours", 13, "SemiBold", SOFT)
for i, k in enumerate(["gnd", "vbus", "5v", "3v3", "scr", "btn", "i2c", "aud", "misc"]):
    cx, cy = lx + (i % 5) * 185, 70 + (i // 5) * 24
    wire([(cx, cy), (cx + 26, cy)], k)
    text(cx + 34, cy + 4.5, NAME[k], 12, "Regular")
text(lx, 128, "Tags name the other end of each wire. Jn = a pin header on the power board.", 12, "Regular", SOFT)


# ---------------------------------------------------------------- ESP32-S3
BX0, BX1, BY0, P = 1030, 1250, 205, 30
LEFT = [  # (label, net colour or None, tag or note)
    ("GND", None, "spare GND"), ("19", None, "USB"), ("20", None, "USB"),
    ("21", "scr", "Screen BL"), ("47", None, "spare"), ("48", None, "RGB LED"),
    ("45", None, "strap"), ("0", None, "strap · BOOT"), ("35", None, "PSRAM"),
    ("36", None, "PSRAM"), ("37", None, "PSRAM"), ("38", None, "RGB LED"),
    ("39", "btn", "Encoder CLK"), ("40", "btn", "Encoder DT"), ("41", None, "spare"),
    ("42", None, "spare"), ("2", "i2c", "SCL → J2"), ("1", "i2c", "SDA → J2"),
    ("RX", None, "UART0"), ("TX", None, "UART0"), ("GND", None, "spare GND"),
]
RIGHT = [
    ("GND", "gnd", "GND → J2"), ("5V", "5v", "5V → J2"), ("14", "scr", "Screen RST"),
    ("13", None, "spare"), ("12", "scr", "Screen SCL (clock)"), ("11", "scr", "Screen SDA (data)"),
    ("10", "scr", "Screen CS"), ("9", "scr", "Screen DC"), ("46", None, "strap"),
    ("3", None, "strap"), ("8", None, "spare"), ("18", None, "spare"), ("17", None, "spare"),
    ("16", "aud", "Buzzer → J2"), ("15", None, "spare"), ("7", None, "spare"),
    ("6", "btn", "RADAR switch"), ("5", "btn", "Encoder SW"), ("4", "misc", "Servo → J2"),
    ("RST", None, "reset"), ("3V3", "3v3", "3V3 → J2"), ("3V3", None, "spare"),
]
BAD_NOTES = {"USB", "strap", "strap · BOOT", "PSRAM", "RGB LED", "UART0", "reset"}
BY1 = BY0 + 45 + P * 22
rect(BX0, BY0, BX1 - BX0, BY1 - BY0, "#24324a", "#1a2436", 2, rx=10)
rect((BX0 + BX1) / 2 - 34, BY0 - 14, 68, 26, "#c9ced6", "#6d7480", 1.4, rx=4)
text((BX0 + BX1) / 2, BY0 + 4, "USB-C", 11, "SemiBold", INK, "middle")
for i, (lab, c, note) in enumerate(LEFT):
    y = BY0 + 45 + i * P
    dot(BX0, y, 4.6, "#d9b54a")
    text(BX0 + 12, y + 4.5, lab, 13, "SemiBold", "#ffffff")
    if c:
        wire([(BX0 - 4, y), (BX0 - 40, y)], c)
        tag(BX0 - 42, y, note, c, "end")
    else:
        text(BX0 - 12, y + 4.3, note, 11.5, "Regular", BAD if note in BAD_NOTES else FAINT, "end", True)
for i, (lab, c, note) in enumerate(RIGHT):
    y = BY0 + 45 + i * P
    dot(BX1, y, 4.6, "#d9b54a")
    text(BX1 - 12, y + 4.5, lab, 13, "SemiBold", "#ffffff", "end")
    if c:
        wire([(BX1 + 4, y), (BX1 + 40, y)], c)
        tag(BX1 + 42, y, note, c)
    else:
        text(BX1 + 12, y + 4.3, note, 11.5, "Regular", BAD if note in BAD_NOTES else FAINT, "start", True)
cx = (BX0 + BX1) / 2
for j, (s, sz, wt) in enumerate([("ESP32-S3", 20, "Bold"), ("N16R8", 15, "SemiBold"),
                                 ("chip side up", 12, "Regular"), ("USB-C at the top", 12, "Regular")]):
    text(cx, 430 + j * 24, s, sz, wt, "#ffffff", "middle")
for j, s in enumerate(["In the case the USB-C", "points right: this left", "row is the BACK row,",
                       "the right row the FRONT", "row (toward the panel)."]):
    text(cx, 600 + j * 18, s, 11.5, "Regular", "#c6d0e0", "middle")
text(cx, BY1 + 22, "Check every label against the board's silkscreen.", 12, "Regular", SOFT, "middle")
text(BX0 - 12, BY0 + 20, "red = never use", 11, "Regular", BAD, "end", True)


# ---------------------------------------------------------------- modules (right column)
MX0, MX1 = 1790, 2160


def module(y, title, pins, notes, pitch=26):
    h = 40 + pitch * len(pins) + 8
    rect(MX0, y, MX1 - MX0, h, "#ffffff", "#3a3a3a", 1.6, rx=8)
    text(MX0 + 14, y + 25, title, 15, "SemiBold")
    for i, (lab, c, t) in enumerate(pins):
        py = y + 40 + 12 + i * pitch
        dot(MX0, py, 4.2, "#d9b54a")
        text(MX0 + 12, py + 4.5, lab, 13, "SemiBold")
        if c:
            wire([(MX0 - 4, py), (MX0 - 44, py)], c)
            tag(MX0 - 46, py, t, c, "end")
        else:
            text(MX0 - 12, py + 4.3, t, 11.5, "Regular", FAINT, "end", True)
    for j, s in enumerate(notes):
        text(MX0 + 92, y + 40 + 16 + j * 18, s, 12, "Regular", SOFT)
    return y + h + 16


y = 160
y = module(y, "Round screen · 2.1″ GC9B72", [
    ("GND", "gnd", "GND · J4"), ("VCC", "3v3", "3V3 · J4"), ("SCL", "scr", "GPIO 12"),
    ("SDA", "scr", "GPIO 11"), ("RST", "scr", "GPIO 14"), ("DC", "scr", "GPIO 9"),
    ("CS", "scr", "GPIO 10"), ("BL", "scr", "GPIO 21"), ("SDO", None, "not connected"),
    ("TE", None, "not connected")],
    ["EstarDyn, 360 × 360, SPI.", "SCL = clock, SDA = data", "(not I²C, despite the names).",
     "Tab points right in the case.", "Check GND and VCC on the", "tab before power: a reversed",
     "plug killed a backlight once.", "VCC is 3.3 V only."])
y = module(y, "OLED · 0.91″ SSD1306 · 0x3C", [
    ("GND", "gnd", "GND · J5"), ("VCC", "3v3", "3V3 · J5"), ("SCL", "i2c", "SCL · J5"),
    ("SDA", "i2c", "SDA · J5")],
    ["128 × 32. Pin order on the", "board: GND first."])
y = module(y, "Light sensor · GY-302 · 0x23", [
    ("VCC", "3v3", "3V3 · J6"), ("GND", "gnd", "GND · J6"), ("SCL", "i2c", "SCL · J6"),
    ("SDA", "i2c", "SDA · J6"), ("ADDR", "gnd", "GND · J6 (sets 0x23)")],
    ["BH1750, behind the orange", "star window under the OLED.", "Has its own pull-ups,", "as the OLED does."])
y = module(y, "NEXT knob · KY-040 encoder", [
    ("CLK", "btn", "GPIO 39"), ("DT", "btn", "GPIO 40"), ("SW", "btn", "GPIO 5"),
    ("+", "3v3", "3V3 · J7"), ("GND", "gnd", "GND · J7")],
    ["+ to 3V3, never 5 V: its", "pull-ups go to +.", "Pins point left in the case."])
y = module(y, "RADAR knob · MX switch", [
    ("pin 1", "btn", "GPIO 6"), ("pin 2", "gnd", "GND · J7")],
    ["Either pin either way.", "Internal pull-up, ~10 ms debounce."])
y = module(y, "Gauge · SG90 servo", [
    ("brown", "gnd", "GND · J3"), ("red", "5v", "5V · J3"), ("orange", "misc", "SIG · J3 (GPIO 4)")],
    ["Its own 3-pin plug onto J3.", "Brown/red/orange are the", "servo's colours, not ours."])
MOD_END = y


# ---------------------------------------------------------------- back cap
rect(40, 160, 740, 190, "#f4efe4", "#8a7f6a", 1.4, rx=10, dash="6 4")
text(58, 184, "Back cap (comes off: both leads end in a plug)", 15, "SemiBold")


def mini(x, y, title, pins, notes, w=190):
    h = 40 + 26 * len(pins) + 8
    rect(x, y, w, h, "#ffffff", "#3a3a3a", 1.6, rx=8)
    text(x + 12, y + 24, title, 14, "SemiBold")
    for i, (lab, c, t) in enumerate(pins):
        py = y + 52 + i * 26
        dot(x + w, py, 4.2, "#d9b54a")
        text(x + w - 12, py + 4.5, lab, 13, "SemiBold", INK, "end")
        wire([(x + w + 4, py), (x + w + 36, py)], c)
        tag(x + w + 38, py, t, c)
    for j, s in enumerate(notes):
        text(x + 12, y + h + 18 + j * 16, s, 11.5, "Regular", SOFT)


mini(58, 198, "USB-C board", [("VBUS", "vbus", "J1 VBUS"), ("GND", "gnd", "J1 GND")],
     [], 150)
text(58, 318, "CC1 / CC2 need 5.1 kΩ to GND (two resistors", 11.5, "Regular", SOFT)
text(58, 334, "marked 512), or a C-to-C charger gives 0 V.", 11.5, "Regular", SOFT)
mini(430, 198, "Buzzer", [("+", "aud", "J8 BUZ+"), ("−", "aud", "J8 BUZ−")], [], 110)
text(430, 318, "12 mm buzzer: identify it first", 11.5, "Regular", SOFT)
text(430, 334, "(chart §3: magnetic or disc, passive?).", 11.5, "Regular", SOFT)


# ---------------------------------------------------------------- power board
PB0, PB1, PBY0, PBY1 = 40, 780, 366, 1400
rect(PB0, PBY0, PB1 - PB0, PBY1 - PBY0, "#f1f4ee", "#5f7f55", 1.6, rx=10)
text(58, 392, "Power board · 4 × 6 cm perfboard on the chassis plate", 15, "SemiBold")
text(58, 411, "Soldered. Every lead that leaves it plugs onto a male pin header (Jn).", 12, "Regular", SOFT)
R5V, RGND, R33, RSDA, RSCL = 500, 560, 620, 680, 740
RX0, RX1 = 150, 720
for yy, c, lab in [(R5V, "5v", "5V"), (RGND, "gnd", "GND"), (R33, "3v3", "3V3"),
                   (RSDA, "i2c", "SDA"), (RSCL, "i2c", "SCL")]:
    wire([(RX0, yy), (RX1, yy)], c, 4.0)
    text(RX1 + 8, yy + 4.5, lab, 12, "SemiBold")


def colabel(x, a, b):
    text(x, 440, a, 12.5, "Bold", INK, "middle")
    text(x, 456, b, 11, "Regular", SOFT, "middle")


def pin(x, y, lab=None, side="r"):
    rect(x - 4.5, y - 4.5, 9, 9, "#d9b54a", "#2b2b2b", 1.0)
    if lab:
        text(x + (8 if side == "r" else -8), y - 7, lab, 10, "Regular", SOFT,
             "start" if side == "r" else "end")


# J1 + F1
colabel(70, "J1", "USB-C in")
colabel(121, "F1", "3 A")
pin(70, R5V)
pin(70, RGND)
wire([(74, R5V), (98, R5V)], "vbus", 3)
rect(98, R5V - 8, 46, 16, "#ffffff", INK, 1.5)
line([(104, R5V + 12), (112, R5V + 12), (140, R5V - 12)], INK, 1.4)
wire([(144, R5V), (RX0, R5V)], "5v", 3)
wire([(74, RGND), (RX0, RGND)], "gnd", 3)


def ecap(x, ytop, ybot, lab=None):
    """Polarised cap between two rails, + at the top."""
    mid = (ytop + ybot) / 2
    line([(x, ytop), (x, mid - 4)], INK, 1.6)
    line([(x - 11, mid - 4), (x + 11, mid - 4)], INK, 2.2)
    el.append(f'<path d="M{x - 11},{mid + 6} Q{x},{mid + 1} {x + 11},{mid + 6}" fill="none" stroke="{INK}" stroke-width="2.2"/>')
    line([(x, mid + 3), (x, ybot)], INK, 1.6)
    text(x - 15, mid - 6, "+", 11, "SemiBold", INK, "middle")
    dot(x, ytop, 3.2)
    dot(x, ybot, 3.2)


colabel(185, "C1", "1000 µF")
ecap(185, R5V, RGND)

# J2 from S3 (7 pins)
JX = 250
colabel(JX, "J2", "from the S3")
for yy in (R5V, RGND, R33, RSDA, RSCL):
    pin(JX, yy)
G4Y, G16Y = 790, 822
pin(JX, G4Y, "GPIO 4", "l")
pin(JX, G16Y, "GPIO 16", "l")

# J3 servo
colabel(320, "J3", "servo")
pin(320, R5V)
pin(320, RGND)
pin(320, G4Y, "SIG", "r")
wire([(JX + 5, G4Y), (320 - 5, G4Y)], "misc", 2.6)

# J4 screen power + C2 C3
colabel(392, "J4", "screen")
pin(392, RGND)
pin(392, R33)
colabel(455, "C2 · C3", "100 µF")
ecap2_x = (440, 470)
for x in ecap2_x:  # + to 3V3 (bottom rail): draw flipped
    mid = (RGND + R33) / 2
    line([(x, R33), (x, mid + 4)], INK, 1.6)
    line([(x - 9, mid + 4), (x + 9, mid + 4)], INK, 2.2)
    el.append(f'<path d="M{x - 9},{mid - 6} Q{x},{mid - 1} {x + 9},{mid - 6}" fill="none" stroke="{INK}" stroke-width="2.2"/>')
    line([(x, mid - 3), (x, RGND)], INK, 1.6)
    dot(x, RGND, 3.2)
    dot(x, R33, 3.2)
text(483, (RGND + R33) / 2 + 16, "+", 11, "SemiBold", INK, "middle")

colabel(540, "J5", "OLED")
for yy in (RGND, R33, RSDA, RSCL):
    pin(540, yy)
colabel(608, "J6", "GY-302")
for yy in (R33, RGND, RSDA, RSCL):
    pin(600, yy)
pin(616, RGND, "ADDR", "r")
colabel(680, "J7", "knobs")
pin(672, R33)
pin(672, RGND)
pin(688, RGND)
text(694, RGND + 22, "enc · RADAR", 10, "Regular", SOFT, "end")

# buzzer driver
DY0 = 860
rect(58, DY0, 704, 520, "#ffffff", "#9bb393", 1.2, rx=8, dash="5 4")
text(268, DY0 + 26, "Buzzer driver (on the power board)", 14, "SemiBold")
text(268, DY0 + 46, "GPIO 16 switches Q1; the buzzer runs on 5 V.", 12, "Regular", SOFT)


def res_v(x, y0, y1, lab, val, dash=None):
    n, a = 6, 7
    top, bot = y0 + (y1 - y0) * 0.25, y0 + (y1 - y0) * 0.75
    pts = [(x, y0), (x, top)]
    for k in range(n):
        pts.append((x + (a if k % 2 == 0 else -a), top + (bot - top) * (k + 0.5) / n))
    pts += [(x, bot), (x, y1)]
    line(pts, INK, 1.8, dash)
    text(x + 13, (y0 + y1) / 2 - 2, lab, 12, "Bold")
    text(x + 13, (y0 + y1) / 2 + 13, val, 11.5, "Regular", SOFT)


def res_h(x0, x1, y, lab, val):
    n, a = 6, 7
    l, r = x0 + (x1 - x0) * 0.22, x0 + (x1 - x0) * 0.78
    pts = [(x0, y), (l, y)]
    for k in range(n):
        pts.append((l + (r - l) * (k + 0.5) / n, y + (a if k % 2 == 0 else -a)))
    pts += [(r, y), (x1, y)]
    line(pts, INK, 1.8)
    text((x0 + x1) / 2, y - 14, f"{lab} {val}", 12, "SemiBold", INK, "middle")


def gnd_sym(x, y):
    line([(x, y - 10), (x, y)], INK, 1.6)
    for k, w in enumerate((14, 9, 4)):
        line([(x - w, y + k * 5), (x + w, y + k * 5)], INK, 1.8)


def v5_flag(x, y):
    line([(x, y), (x, y + 14)], INK, 1.6)
    line([(x - 12, y), (x + 12, y)], INK, 2.2)
    text(x, y - 7, "5V rail", 11.5, "SemiBold", "#b8611a", "middle")


QX, QY = 430, 1200          # transistor base bar position
BPY, BMY = 1030, 1110       # BUZ+ and BUZ- rows
v5_flag(QX + 30, 945)
res_v(QX + 30, 959, BPY, "R3", "47 Ω (22–100: loudness)")
dot(QX + 30, BPY, 3.4)
dot(QX + 30, BMY, 3.4)
line([(QX + 30, BPY), (676, BPY)], INK, 1.8)
line([(QX + 30, BMY), (676, BMY)], INK, 1.8)
# D1 across the buzzer, cathode (bar) to BUZ+
dx = 520
line([(dx, BPY), (dx, BPY + 26)], INK, 1.6)
line([(dx - 10, BPY + 26), (dx + 10, BPY + 26)], INK, 2.4)
el.append(f'<path d="M{dx - 10},{BPY + 46} L{dx + 10},{BPY + 46} L{dx},{BPY + 27} Z" fill="{INK}"/>')
line([(dx, BPY + 46), (dx, BMY)], INK, 1.6)
dot(dx, BPY, 3.2)
dot(dx, BMY, 3.2)
text(dx - 14, BPY + 32, "D1", 12, "Bold", INK, "end")
text(dx - 14, BPY + 47, "1N4004", 11, "Regular", SOFT, "end")
# R4 dashed (piezo disc only)
res_v(585, BPY, BMY, "R4", "", dash="4 3")
text(476, BMY + 22, "R4 1 kΩ (dashed): only for a bare", 11, "Regular", SOFT)
text(476, BMY + 37, "piezo disc. D1 matters for a magnetic one.", 11, "Regular", SOFT)
dot(585, BPY, 3.2)
dot(585, BMY, 3.2)
pin(680, BPY, "BUZ+", "r")
pin(680, BMY, "BUZ−", "r")
text(672, BPY - 46, "J8 → buzzer", 12, "Bold", INK, "middle")
text(672, BPY - 31, "(back cap)", 11, "Regular", SOFT, "middle")
text(dx - 14, BPY + 62, "stripe up", 10.5, "Regular", SOFT, "end")
# Q1 NPN
el.append(f'<circle cx="{QX + 14}" cy="{QY}" r="27" fill="none" stroke="{INK}" stroke-width="1.6"/>')
line([(QX, QY - 15), (QX, QY + 15)], INK, 3)
line([(QX, QY - 7), (QX + 30, QY - 26), (QX + 30, BMY)], INK, 1.8)
line([(QX, QY + 7), (QX + 30, QY + 26), (QX + 30, QY + 70)], INK, 1.8)
el.append(f'<path d="M{QX + 30},{QY + 26} l-12,-2 l5,-8 Z" fill="{INK}"/>')
text(QX + 50, QY - 4, "Q1 2N2222", 12, "Bold")
text(QX + 50, QY + 12, "C top, E bottom", 11, "Regular", SOFT)
# base network
wire([(JX, G16Y + 5), (JX, QY)], "aud", 2.6)
text(JX + 10, (G16Y + QY) / 2, "GPIO 16 from J2", 11, "Regular", SOFT)
res_h(JX, QX - 48, QY, "R1", "1 kΩ")
line([(QX - 48, QY), (QX, QY)], INK, 1.8)
dot(QX - 36, QY, 3.2)
res_v(QX - 36, QY, QY + 70, "", "")
text(QX - 52, QY + 34, "R2", 12, "Bold", INK, "end")
text(QX - 52, QY + 49, "10 kΩ", 11.5, "Regular", SOFT, "end")
line([(QX - 36, QY + 70), (QX + 30, QY + 70)], INK, 1.8)
dot(QX + 30, QY + 70, 3.2)
gnd_sym(QX - 3, QY + 92)
line([(QX - 3, QY + 70), (QX - 3, QY + 82)], INK, 1.8)
text(QX + 20, QY + 112, "GND rail", 11.5, "SemiBold", INK, "start")
for j, s in enumerate(["R2 keeps it silent while", "the S3 boots (pin floating).",
                       "Q1 pinout varies: PN2222A is", "E-B-C, P2N2222A is C-B-E", "(flat face toward you).",
                       "Check it with the meter", "(chart §3)."]):
    text(74, 960 + j * 17, s, 11.5, "Regular", SOFT)


# ---------------------------------------------------------------- rules box
RY0 = BY1 + 44
rect(840, RY0, 700, 275, "#fff7f2", "#d49a72", 1.4, rx=10)
text(860, RY0 + 28, "Before power", 15, "SemiBold")
rules = [
    "1  Bench first: power from the S3's own USB with the external USB-C unplugged. Never both at once.",
    "2  Only the S3's 5V pin, the servo and the buzzer driver use the 5 V rail. Nothing on 5 V touches a GPIO.",
    "3  The screen, OLED, GY-302 and encoder all run on 3V3 from the S3's own regulator.",
    "4  Each S3 pin in use needs one free breadboard hole beside it. Count them first (chart §1, Plan B).",
    "5  Polarity: screen GND/VCC, C1–C3 (stripe = −), D1 (stripe to BUZ+), buzzer + (long leg or red).",
]
for j, s in enumerate(rules):
    text(860, RY0 + 56 + j * 22, s, 12.5, "Regular", INK)
py = RY0 + 56 + len(rules) * 22 + 18
text(860, py, "Plan B, only if the S3's back row has no free hole: move its five wires to the front row", 12.5, "SemiBold")
for j, (a, b, c) in enumerate([("Screen BL", "21", "13"), ("Encoder CLK", "39", "15"), ("Encoder DT", "40", "17"),
                               ("I²C SCL", "2", "18"), ("I²C SDA", "1", "8")]):
    x = 860 + j * 134
    text(x, py + 24, a, 12, "Regular", SOFT)
    text(x, py + 42, f"GPIO {b} → {c}", 13, "SemiBold")
text(860, py + 68, "Then change pins.h to match. GPIO 7 stays spare either way.", 12, "Regular", SOFT)

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}"'
       f' font-family="Inter, sans-serif">\n' + "\n".join(e for e in el if e) + "\n</svg>\n")
OUT.parent.mkdir(parents=True, exist_ok=True)
OUT.write_text(svg, encoding="utf-8")
print(OUT, len(el), "elements; modules end at", MOD_END, "rules box at", RY0)
