"""Pultwerk v0.2 capsule - parametric concept model (mm).
X = length (left to right seen from the front), Y = depth (front face y=0, back y=D), Z = up.
"""
import math
import numpy as np
from manifold3d import CrossSection, Manifold

SEG = 160

# ---------------- main parameters ----------------
L, H, D = 176.0, 90.0, 62.0          # body length, height, depth
R = H / 2                            # end radius
XL, XR = R, L - R                    # centres of the two rounded ends
ZC = H / 2
FIL = 4.0                            # front edge fillet
RB = 30.0                            # back rounding radius (pill back)
SEAM = D - RB                        # front sleeve / back cap seam, at the start of the rounding
WALL = 2.4
POCKET_IN = 6.0                      # shell pocket the panel sits in
FIT = 0.2                            # sliding fit per side (PLA, 0.4 nozzle)
PANEL_IN = POCKET_IN + FIT           # black panel outline
LIP_IN = 7.0                         # front lip opening: overlaps the panel edge by 0.8
PANEL_Y0, PANEL_T = 1.2, 3.0         # panel face 1.2 mm behind the lip
TRIM_W = 0.9                         # cream band at the panel edge (AMS inlay)

SCR_C = (45.0, ZC)                   # round screen centre
SCR_WIN = 55.0                       # window dia (glass 56.1, PCB 59)
SCR_RING = (66.0, 62.4)              # cream bezel ring OD / ID
GAU_C = (107.0, ZC)                  # gauge centre
GAU_HOLE = 44.0
GAU_RING = (48.0, 45.0)
OLED_C = (148.5, ZC)
OLED_WIN = (24.0, 9.0)
LOGO_C = (148.5, 31.0)
EYE = (153.6, 32.6)                  # star in the logo = light-sensor window
WORD_C = (148.5, 58.0)

KNOB_A = dict(x=100.0, y=18.0, d=22.0, h=9.0)   # NEXT (big, knurled); collar stays 1 mm clear of the seam
KNOB_B = dict(x=128.0, y=18.0, d=14.0, h=6.0)   # RADAR (small)
FEET_X = (58.0, 118.0)
FOOT = (16.0, 40.0, 5.0)             # x, y (front-back), height below the floor
FOOT_Y = (6.0, 40.0)

BACK_IN = 4.5
SPK_C = (60.0, ZC)                   # speaker behind the flat back oval
USB_C = (120.0, ZC)


def stadium(inset, segs=SEG):
    r = R - inset
    return CrossSection.batch_hull([
        CrossSection.circle(r, segs).translate((XL, ZC)),
        CrossSection.circle(r, segs).translate((XR, ZC)),
    ])


def slab(cs, y0, y1):
    """Extrude a cross-section drawn in (x, z) between depth y0..y1."""
    return cs.extrude(y1 - y0).rotate((90, 0, 0)).translate((0, y1, 0))


def ycyl(x, z, d, y0, y1, segs=96):
    return Manifold.cylinder(y1 - y0, d / 2, -1, segs).rotate((-90, 0, 0)).translate((x, y0, z))


def zcyl(x, y, d, z0, z1, segs=96, d_top=None):
    rt = -1 if d_top is None else d_top / 2
    return Manifold.cylinder(z1 - z0, d / 2, rt, segs).translate((x, y, z0))


def box(x0, x1, y0, y1, z0, z1):
    return Manifold.cube((x1 - x0, y1 - y0, z1 - z0)).translate((x0, y0, z0))


def rrect(w, h, r, segs=24):
    pts = []
    for cx, cy in ((w/2 - r, h/2 - r), (-w/2 + r, h/2 - r), (-w/2 + r, -h/2 + r), (w/2 - r, -h/2 + r)):
        pts.append(CrossSection.circle(r, segs).translate((cx, cy)))
    return CrossSection.batch_hull(pts)


# ---------------- parts ----------------
def body_solid(t=0.0, y_front=None):
    """Convex body (or its inner offset by wall t): front fillet FIL, straight, back rounding RB."""
    layers = []
    if y_front is None:
        n = 14
        for i in range(n + 1):
            a = math.pi / 2 * i / n
            inset = FIL - FIL * math.sin(a)
            y = FIL - FIL * math.cos(a)
            layers.append(slab(stadium(inset + t), y, y + 0.01))
    else:
        layers.append(slab(stadium(t), y_front, y_front + 0.01))
    n = 28
    r = RB - t
    for i in range(n + 1):
        a = math.pi / 2 * i / n
        y = SEAM + r * math.sin(a)
        inset = RB - r * math.cos(a)
        layers.append(slab(stadium(inset), y - 0.01, y))
    return Manifold.batch_hull(layers)


def shell():
    """Front sleeve: front lip to the seam, with a 4 mm lip that slides into the cap."""
    outer = body_solid() ^ box(-5, L + 5, -1, SEAM, -5, H + 5)
    cut = [
        slab(stadium(LIP_IN), -1, PANEL_Y0),
        slab(stadium(POCKET_IN), PANEL_Y0 - 0.01, PANEL_Y0 + PANEL_T),
        slab(stadium(WALL), PANEL_Y0 + PANEL_T - 0.01, SEAM + 1),
    ]
    for k in (KNOB_A, KNOB_B):
        cut.append(zcyl(k["x"], k["y"], 10.6, H - 6, H + 2, 48))
    sleeve = outer - sum_m(cut)
    lip = slab(stadium(WALL + 0.25), SEAM - 0.01, SEAM + 4.0) - slab(stadium(WALL + 1.85), SEAM - 1, SEAM + 5)
    groove = slab(stadium(-1), SEAM - 0.6, SEAM + 0.01) - slab(stadium(0.5), SEAM - 1, SEAM + 1)
    return (sleeve - groove) + lip


def back_cap():
    outer = body_solid() ^ box(-5, L + 5, SEAM, D + 1, -5, H + 5)
    inner = body_solid(WALL, y_front=SEAM - 1) + slab(stadium(WALL), SEAM - 1, SEAM + 4.5)   # straight bore for the lip
    cap = outer - inner
    groove = slab(stadium(-1), SEAM - 0.01, SEAM + 0.6) - slab(stadium(0.5), SEAM - 1, SEAM + 1)
    cap = cap - groove
    cut = []
    sx, sz = SPK_C
    pitch = 2.5
    for i in range(-6, 7):
        for j in range(-6, 7):
            px = sx + i * pitch + (pitch / 2 if j % 2 else 0)
            pz = sz + j * pitch * 0.866
            if (px - sx) ** 2 + (pz - sz) ** 2 <= 11.0 ** 2:
                cut.append(ycyl(px, pz, 1.4, D - 6, D + 1, 12))
    cut.append(slab(rrect(9.6, 3.8, 1.6).translate(USB_C), D - 6, D + 1))
    for i in range(7):   # vents underneath
        cut.append(box(70 + i * 7, 72.2 + i * 7, SEAM + 6, SEAM + 20, -2, 6))
    return cap - sum_m(cut)


def sum_m(ms):
    out = ms[0]
    for m in ms[1:]:
        out = out + m
    return out


def panel():
    p = slab(stadium(PANEL_IN), PANEL_Y0, PANEL_Y0 + PANEL_T)
    cut = [
        ycyl(*SCR_C, SCR_WIN, -1, 9, 160),
        ycyl(*SCR_C, 60.0, PANEL_Y0 + 1.0, 9, 160),       # counterbore for glass + PCB (0.5 per side)
        box(SCR_C[0] + 21, SCR_C[0] + 42, PANEL_Y0 + 2.6, 9, SCR_C[1] - 15.5, SCR_C[1] + 15.5),   # pin-tab recess
        ycyl(*GAU_C, 40.4, -1, 9, 128),                    # dial window; the fixed dial sits behind the panel
        slab(rrect(*OLED_WIN, 1.2).translate(OLED_C), -1, 9),
        slab(rrect(31.0, 12.4, 0.8).translate(OLED_C), PANEL_Y0 + 1.0, 9),
        slab(rrect(38.6, 12.6, 0.5).translate((OLED_C[0] - 1.0, OLED_C[1])), PANEL_Y0 + 2.0, 9),
        ycyl(*EYE, 2.2, -1, 9, 24),
    ]
    return p - sum_m(cut)


def ring(c, od, idd, y0, y1, segs=160):
    return ycyl(*c, od, y0, y1, segs) - ycyl(*c, idd, y0 - 1, y1 + 1, segs)


def screen_glass():
    return ycyl(*SCR_C, 56.1, PANEL_Y0 + 1.0, PANEL_Y0 + 2.8, 160)


def screen_pcb():
    x, z = SCR_C
    disc = ycyl(x, z, 59.0, PANEL_Y0 + 2.8, PANEL_Y0 + 4.4, 160)
    tab = box(x + 22, x + 29.5 + 10, PANEL_Y0 + 2.8, PANEL_Y0 + 4.4, z - 15, z + 15)  # tab turned to point right
    return disc + tab


DIAL_Y = PANEL_Y0 + PANEL_T          # dial face sits on the back of the panel: 3 mm deep, like a meter


def dial_face():
    """Fixed dial: Ø42.4 disc held against the back of the panel, seen through the Ø40.4 window."""
    return ycyl(*GAU_C, 42.4, DIAL_Y, DIAL_Y + 1.6, 128) - ycyl(*GAU_C, 8.0, 0, 20, 32)


NEEDLE_DEG = -60 + 120 * 0.62          # 62 % on a -60..+60 degree arc


def needle():
    x, z = GAU_C
    hub = ycyl(x, z, 7.4, PANEL_Y0 + 1.0, PANEL_Y0 + 5.2, 48)      # passes through the Ø8 hole in the dial
    blade_cs = CrossSection.batch_hull([
        CrossSection.circle(0.9, 16).translate((0, -4.5)),
        CrossSection.circle(0.35, 16).translate((0, 16.5)),
    ])
    blade = slab(blade_cs, PANEL_Y0 + 1.2, PANEL_Y0 + 1.9)
    blade = blade.rotate((0, NEEDLE_DEG, 0)).translate((x, 0, z))
    return hub, blade


def oled_glass():
    return box(OLED_C[0] - 15, OLED_C[0] + 15, PANEL_Y0 + 1.0, PANEL_Y0 + 2.2, ZC - 5.75, ZC + 5.75)


def oled_pcb():
    x0 = OLED_C[0] - 20.0
    pcb = box(x0, x0 + 38, PANEL_Y0 + 2.2, PANEL_Y0 + 3.2, ZC - 6, ZC + 6)
    holes = sum_m([ycyl(x0 + 35.6, ZC - 3.81 + i * 2.54, 1.0, 0, 10, 12) for i in range(4)])
    return pcb - holes


KNOB_Z0 = H + 1.2 + 0.8                # 0.8 mm air gap above the collar so the cap never binds


def knob(k, knurl):
    x, y, d, h = k["x"], k["y"], k["d"], k["h"]
    body = zcyl(x, y, d, KNOB_Z0, KNOB_Z0 + h - 1.0, 128) + zcyl(x, y, d, KNOB_Z0 + h - 1.0, KNOB_Z0 + h, 128, d - 2.0)
    stem = zcyl(x, y, 9.8, H - WALL - 1.5, KNOB_Z0 + 0.01, 64)
    flange = zcyl(x, y, 12.4, H - WALL - 1.5, H - WALL - 0.3, 64)
    if knurl:
        n = 40
        g = [zcyl(x + (d / 2 + 0.25) * math.cos(2 * math.pi * i / n), y + (d / 2 + 0.25) * math.sin(2 * math.pi * i / n),
                  1.3, KNOB_Z0 + 1.2, KNOB_Z0 + h + 1, 12) for i in range(n)]
        body = body - sum_m(g)
    dish = Manifold.sphere(d * 2.2, 128).translate((x, y, KNOB_Z0 + h + d * 2.2 - 0.8))
    body = body - dish + stem + flange
    collar = zcyl(x, y, d + 3.0, H - 0.6, H + 1.2, 96) - zcyl(x, y, 10.6, H - 2, H + 3, 48)
    return body, collar


def foot(x, body=None):
    fx, fy, fh = FOOT
    y0, y1 = FOOT_Y
    cs = CrossSection.batch_hull([CrossSection.circle(fx / 2, 48).translate((0, y0 + fx / 2)),
                                  CrossSection.circle(fx / 2, 48).translate((0, y1 - fx / 2))])
    top = cs.extrude(fh + 7.0).translate((x, 0, -fh + 1.0))
    bot = cs.scale((0.88, 0.96)).extrude(1.0).translate((x * 0.88, 0, -fh)) if False else \
        CrossSection.batch_hull([CrossSection.circle(fx / 2 - 1, 48).translate((0, y0 + fx / 2)),
                                 CrossSection.circle(fx / 2 - 1, 48).translate((0, y1 - fx / 2))]).extrude(1.0).translate((x, 0, -fh))
    f = Manifold.batch_hull([top, bot])
    if body is not None:
        f = f - body
    return f


def back_cover():
    c = slab(stadium(BACK_IN + 0.15), D - 3.0, D - 0.4)
    cut = []
    # speaker grille: hex pattern inside a 24 mm circle
    sx, sz = SPK_C
    pitch = 2.6
    for i in range(-6, 7):
        for j in range(-6, 7):
            px = sx + i * pitch + (pitch / 2 if j % 2 else 0)
            pz = sz + j * pitch * 0.866
            if (px - sx) ** 2 + (pz - sz) ** 2 <= 11.5 ** 2:
                cut.append(ycyl(px, pz, 1.5, D - 4, D + 1, 12))
    # USB-C power port
    cut.append(slab(rrect(9.6, 3.8, 1.6).translate(USB_C), D - 4, D + 1))
    # vent slots, upper area
    for i in range(9):
        cut.append(slab(rrect(2.2, 16, 1.1).translate((112 + i * 5.0, 66)), D - 4, D + 1))
    # screw counterbores
    for sx2, sz2 in ((60, 10), (116, 10), (60, 80), (116, 80)):
        cut.append(ycyl(sx2, sz2, 5.8, D - 1.0, D + 1, 32))
        cut.append(ycyl(sx2, sz2, 2.8, D - 4, D + 1, 24))
    cover = c - sum_m(cut)
    screws = sum_m([ycyl(sx2, sz2, 5.4, D - 1.0, D - 0.5, 32) for sx2, sz2 in ((60, 10), (116, 10), (60, 80), (116, 80))])
    return cover, screws


# ---- internal electronics (simplified blocks) ----
def servo():
    x, z = GAU_C
    y_t = PANEL_Y0 + 1.4                 # servo 3.6 mm further forward than with the cartridge
    body = box(x - 5.75, x + 17.25, y_t + 8.0, y_t + 28.0, z - 5.75, z + 5.75)
    ears = box(x - 10.25, x + 21.75, y_t + 11.2, y_t + 13.7, z - 5.75, z + 5.75)
    tower = ycyl(x, z, 11.7, y_t + 4.0, y_t + 8.0, 48)
    shaft = ycyl(x, z, 4.8, y_t, y_t + 4.0, 24)
    return body + ears + tower, shaft


CH_Y = SEAM + 4.5          # chassis plate front face


def chassis():
    plate = slab(stadium(WALL + 1.9), CH_Y, CH_Y + 2.0) - slab(rrect(30, 16, 2).translate((112.0, ZC)), CH_Y - 1, CH_Y + 3)
    return plate - box(-5, L + 5, CH_Y - 1, CH_Y + 3, -5, 24.0)      # open at the bottom for the breadboard + S3


# half-size breadboard (power rails off) on a printed floor tray; the S3 just plugs in
BB_L, BB_W, BB_T = 83.0, 35.4, 9.0
BB_X0, BB_Y0, BB_Z0 = 47.0, 7.0, 5.0


def tray():
    fl = box(BB_X0 - 1.7, BB_X0 + BB_L + 1.7, BB_Y0 - 1.0, SEAM - 0.5, WALL + 0.05, BB_Z0)
    walls = (box(BB_X0 - 1.7, BB_X0 - 0.2, BB_Y0 - 1.0, SEAM - 0.5, BB_Z0 - 0.01, BB_Z0 + 4.0)
             + box(BB_X0 + BB_L + 0.2, BB_X0 + BB_L + 1.7, BB_Y0 - 1.0, SEAM - 0.5, BB_Z0 - 0.01, BB_Z0 + 4.0)
             + box(BB_X0 - 1.7, BB_X0 + BB_L + 1.7, BB_Y0 - 1.0, BB_Y0 - 0.2, BB_Z0 - 0.01, BB_Z0 + 4.0))
    return fl + walls


def breadboard():
    return box(BB_X0, BB_X0 + BB_L, BB_Y0, BB_Y0 + BB_W, BB_Z0, BB_Z0 + BB_T)


def s3_board():
    """S3 dev board (assumed 63 x 26) on its header pins in the breadboard, USB-C end to the right."""
    z = BB_Z0 + BB_T + 2.5
    yc = BB_Y0 + BB_W / 2
    x0, x1 = 66.0, 129.0
    pcb = box(x0, x1, yc - 13, yc + 13, z, z + 1.6)
    pins = box(x0 + 1, x1 - 1, yc - 11.4, yc - 9.4, BB_Z0 + BB_T, z) + box(x0 + 1, x1 - 1, yc + 9.4, yc + 11.4, BB_Z0 + BB_T, z)
    module = box(x0, x0 + 18, yc - 8.9, yc + 8.9, z + 1.6, z + 4.8)
    usb = box(x1 - 7.5, x1 + 1.0, yc - 9, yc - 0.5, z + 1.6, z + 4.4) + box(x1 - 7.5, x1 + 1.0, yc + 0.5, yc + 9, z + 1.6, z + 4.4)
    return pcb + pins, module, usb


def perfboard():
    y = CH_Y + 4.5
    return box(34, 94, y, y + 1.6, 25, 65)


def amp():
    y = CH_Y + 6.1
    return box(60, 79, y, y + 1.6, 42, 60)


def speaker():
    sx, sz = SPK_C
    return ycyl(sx, sz, 28.0, D - WALL - 5.0, D - WALL, 64)


def usb_board():
    x, z = USB_C
    y = D - WALL - 3.4
    return box(x - 10.5, x + 10.5, y, y + 1.6, z - 6.5, z + 6.5)


def usb_socket():
    x, z = USB_C
    return slab(rrect(8.94, 3.26, 1.6).translate((x, z)), D - WALL - 1.8, D - 0.8)


def light_sensor():
    return box(EYE[0] - 7.0, EYE[0] + 7.0, PANEL_Y0 + 3.4, PANEL_Y0 + 5.0, 19.0, 37.5)


def switches():
    out = []
    for k in (KNOB_A, KNOB_B):
        out.append(box(k["x"] - 3, k["x"] + 3, k["y"] - 3, k["y"] + 3, H - WALL - 6.7, H - WALL - 1.7))   # 0.2 pre-travel to the stem
    return sum_m(out)


def build():
    """Returns list of dicts: name, manifold, color, mat, group, tex."""
    hub, blade = needle()
    ka, kac = knob(KNOB_A, True)
    kb, kbc = knob(KNOB_B, False)
    body = body_solid()
    sbody, sshaft = servo()
    pcb, module, usb = s3_board()
    parts = [
        dict(name="shell", m=shell(), color="body", mat="pla", group="shell"),
        dict(name="panel", m=panel(), color="black", mat="gloss", group="panel", tex=("panel", -1)),
        dict(name="screen_ring", m=ring(SCR_C, *SCR_RING, PANEL_Y0 - 1.2, PANEL_Y0 + 0.01), color="cream", mat="satin", group="rings"),
        dict(name="gauge_ring", m=ring(GAU_C, *GAU_RING, PANEL_Y0 - 1.0, PANEL_Y0 + 0.01, 128), color="cream", mat="satin", group="rings"),
        dict(name="screen_glass", m=screen_glass(), color="glass", mat="screen", group="screen", tex=("screen", -1)),
        dict(name="screen_pcb", m=screen_pcb(), color="pcb_dark", mat="pla", group="screen"),
        dict(name="dial", m=dial_face(), color="dial", mat="paper", group="cart", tex=("dial", -1)),
        dict(name="needle_hub", m=hub, color="black", mat="satin", group="needle"),
        dict(name="needle", m=blade, color="orange_acc", mat="satin", group="needle"),
        dict(name="oled_glass", m=oled_glass(), color="glass", mat="screen", group="oled", tex=("oled", -1)),
        dict(name="oled_pcb", m=oled_pcb(), color="pcb_blue", mat="pla", group="oled"),
        dict(name="light_sensor", m=light_sensor(), color="pcb_blue", mat="pla", group="sensor"),
        dict(name="servo", m=sbody, color="servo", mat="satin", group="servo"),
        dict(name="servo_shaft", m=sshaft, color="white", mat="pla", group="servo"),
        dict(name="knob_a", m=ka, color="cream", mat="satin", group="knobs"),
        dict(name="knob_a_collar", m=kac, color="black", mat="satin", group="knobs"),
        dict(name="knob_b", m=kb, color="cream", mat="satin", group="knobs"),
        dict(name="knob_b_collar", m=kbc, color="black", mat="satin", group="knobs"),
        dict(name="switches", m=switches(), color="black", mat="pla", group="switches"),
        dict(name="foot_l", m=foot(FEET_X[0], body), color="cream", mat="pla", group="feet"),
        dict(name="foot_r", m=foot(FEET_X[1], body), color="cream", mat="pla", group="feet"),
        dict(name="back_cap", m=back_cap(), color="cap", mat="pla", group="back", tex=("back", 1)),
        dict(name="chassis", m=chassis(), color="black", mat="pla", group="back_e"),
        dict(name="tray", m=tray(), color="black", mat="pla", group="base_e"),
        dict(name="breadboard", m=breadboard(), color="white", mat="satin", group="base_e"),
        dict(name="s3_pcb", m=pcb, color="pcb_dark", mat="pla", group="base_e"),
        dict(name="s3_module", m=module, color="steel", mat="metal", group="base_e"),
        dict(name="s3_usb", m=usb, color="steel", mat="metal", group="base_e"),
        dict(name="perfboard", m=perfboard(), color="perf", mat="pla", group="back_e"),
        dict(name="speaker", m=speaker(), color="black", mat="satin", group="back"),
        dict(name="amp", m=amp(), color="pcb_purple", mat="pla", group="back_e"),
        dict(name="usb_board", m=usb_board(), color="pcb_blue", mat="pla", group="back"),
        dict(name="usb_socket", m=usb_socket(), color="steel", mat="metal", group="back"),
    ]
    return parts


if __name__ == "__main__":
    ps = build()
    for p in ps:
        bb = p["m"].bounding_box()
        print(f'{p["name"]:14s} tris={p["m"].num_tri():7d} bbox={tuple(round(v,1) for v in bb)}')
