"""Kapselwerk enclosure v1 - printable parts.

Device coordinates (mm): X = length, left to right seen from the front; Y = depth, front face y=0,
back y=62; Z = up, floor of the body z=0. Every part is built in its assembled position, then
exported turned into its print orientation (see PRINT_ROT).

Hardware: M2.5 x 3 x 3.5 heat-set inserts (holes 3.2), M2.5 screws (clearance 2.8, self-tap pilot 2.1),
SG90 servo screws (pilot 1.6).
"""
import os
import math
import numpy as np
from manifold3d import CrossSection, Manifold, FillRule
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
import concept_model_v1 as M
from concept_model_v1 import (stadium, slab, ycyl, zcyl, box, rrect, sum_m, body_solid,
                   L, H, D, R, XL, XR, ZC, FIL, WALL, RB, SEAM, PANEL_Y0, PANEL_T,
                   POCKET_IN, PANEL_IN, LIP_IN, SCR_C, GAU_C, OLED_C, EYE, LOGO_C, WORD_C,
                   KNOB_A, KNOB_B, USB_C, SPK_C)

FONT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fonts") + os.sep
INS_D, INS_H = 3.2, 3.6          # heat-set insert hole (M2.5 x 3 x 3.5)
CLR, PILOT = 2.8, 2.1            # M2.5 clearance / self-tap pilot
HEAD_D = 5.8                     # M2.5 pan / socket head counterbore

PANEL_BACK = PANEL_Y0 + PANEL_T  # 4.2

# ----------------------------------------------------------------- helpers
def teardrop_z(x, y, d, z0, z1, tip=-1, segs=48):
    """Hole along Z with a 45-degree teardrop point toward Y*tip (print 'up' for parts printed with Y vertical)."""
    r = d / 2
    cs = CrossSection.batch_hull([CrossSection.circle(r, segs),
                                  CrossSection.square((0.01, 0.01), True).translate((0, tip * r * math.sqrt(2)))])
    return cs.extrude(z1 - z0).translate((x, y, z0))


def text_cs(text, cap_h, font="Inter-SemiBold.otf", spacing=0.0):
    """Text outline as a CrossSection, centred on (0,0), cap height cap_h mm."""
    fp = FontProperties(fname=FONT_DIR + font)
    polys = []
    x = 0.0
    size = cap_h / 0.727            # Inter cap height is ~0.727 em
    for ch in text:
        tp = TextPath((x, 0), ch, size=size, prop=fp)
        for p in tp.to_polygons():
            if len(p) >= 3:
                polys.append(np.asarray(p, dtype=np.float64))
        adv = TextPath((0, 0), ch, size=size, prop=fp).get_extents().width if ch != " " else size * 0.3
        x += adv + spacing + size * 0.06
    cs = CrossSection(polys, FillRule.EvenOdd)
    b = cs.bounds()
    return cs.translate((-(b[0] + b[2]) / 2, -(b[1] + b[3]) / 2))


def stroke_ellipse(cx, cz, rx, rz, ang_deg, w, n=180):
    pts_o, pts_i = [], []
    a = math.radians(ang_deg)
    for i in range(n):
        t = 2 * math.pi * i / n
        for rr, lst in ((w / 2, pts_o), (-w / 2, pts_i)):
            ex, ez = (rx + rr) * math.cos(t), (rz + rr) * math.sin(t)
            lst.append((cx + ex * math.cos(a) - ez * math.sin(a), cz + ex * math.sin(a) + ez * math.cos(a)))
    return CrossSection([np.array(pts_o), np.array(pts_i[::-1])], FillRule.EvenOdd)


def star_cs(cx, cz, s, w):
    pts = [(cx, cz + s), (cx + w, cz + w), (cx + s, cz), (cx + w, cz - w), (cx, cz - s), (cx - w, cz - w),
           (cx - s, cz), (cx - w, cz + w)]
    return CrossSection([np.array(pts)], FillRule.EvenOdd)


def cs_slab_front(cs, depth):
    """Inlay on the panel front: cross-section drawn in (x, z), from the panel face back `depth`."""
    return slab(cs, PANEL_Y0, PANEL_Y0 + depth)


# ----------------------------------------------------------------- sleeve (matte orange)
RING_Y0, RING_Y1 = 28.0, 36.0          # joiner ring
RING_OUT, RING_IN = WALL + 0.25, WALL + 1.85
PLATE_Y0, PLATE_Y1, PLATE_IN = 36.0, 38.0, 3.5
SCREW_X = (30.0, L - 30.0)             # screws from below into the ring bosses
SLEEVE_SCREW_Y, CAP_SCREW_Y = 29.0, 34.5
FOOT_X = (58.0, 118.0)
FOOT_Y = (6.0, 31.0)
FOOT_W, FOOT_H = 16.0, 4.2
PAD_T = 0.8
PEG_D, PEG_H = 4.0, 1.4


def floor_z(x, inset=0.0):
    """Lowest z of the stadium outline (inset) at x."""
    r = R - inset
    ex = max(0.0, XL - x, x - XR)
    return ZC - math.sqrt(max(r * r - ex * ex, 0.0))


def sleeve():
    outer = body_solid() ^ box(-5, L + 5, -1, SEAM, -5, H + 5)
    cav = [
        slab(stadium(LIP_IN), -1, PANEL_Y0),                                  # visible opening
        slab(stadium(POCKET_IN), PANEL_Y0 - 0.01, PANEL_BACK),                # panel pocket
        Manifold.batch_hull([slab(stadium(POCKET_IN), PANEL_BACK - 0.01, PANEL_BACK),      # 45 deg underside
                             slab(stadium(WALL), PANEL_BACK + (POCKET_IN - WALL), PANEL_BACK + (POCKET_IN - WALL) + 0.01)]),
        slab(stadium(WALL), PANEL_BACK + (POCKET_IN - WALL), SEAM + 1),
    ]
    s = outer - sum_m(cav)
    # small chamfer on the outside edge at the seam (hides the joint, no elephant foot when printed seam down)
    s = s - (slab(stadium(-2), SEAM - 0.6, SEAM + 1) - Manifold.batch_hull([
        slab(stadium(0.6), SEAM - 0.01, SEAM + 0.01), slab(stadium(0.0), SEAM - 0.6, SEAM - 0.59)]))
    cut = []
    for k in (KNOB_A, KNOB_B):                       # knob stem holes, teardrop pointing to the front (print up)
        cut.append(teardrop_z(k["x"], k["y"], 10.6, H - 8, H + 2))
    for x in SCREW_X:                                # screws from below into the joiner ring
        fz = floor_z(x)
        cut.append(teardrop_z(x, SLEEVE_SCREW_Y, CLR, -2, 12))
        cut.append(teardrop_z(x, SLEEVE_SCREW_Y, HEAD_D, -2, fz + 1.0))
    for fx in FOOT_X:                                # foot pegs
        for fy in (FOOT_Y[0] + 6, FOOT_Y[1] - 6):
            cut.append(teardrop_z(fx, fy, PEG_D + 0.3, -1, PEG_H + 0.2))
    return s - sum_m(cut)


# ----------------------------------------------------------------- back cap (matte orange)
def back_cap():
    outer = body_solid() ^ box(-5, L + 5, SEAM, D + 1, -5, H + 5)
    inner = body_solid(WALL, y_front=SEAM - 1) + slab(stadium(WALL), SEAM - 1, RING_Y1 + 0.5)
    cap = outer - inner
    cap = cap - (slab(stadium(-2), SEAM - 1, SEAM + 0.6) - Manifold.batch_hull([
        slab(stadium(0.6), SEAM - 0.01, SEAM + 0.01), slab(stadium(0.0), SEAM + 0.59, SEAM + 0.6)]))
    # speaker seat ring and USB board frame on the inside of the flat back
    sx, sz = SPK_C
    seat = ycyl(sx, sz, 31.6, D - WALL - 2.5, D - WALL + 0.5, 96) - ycyl(sx, sz, 28.4, D - 10, D + 1, 96)
    ux, uz = USB_C
    frame = slab(rrect(23.8, 15.8, 1.0).translate((ux, uz)), D - WALL - 1.5, D - WALL + 0.5) - \
        slab(rrect(21.4, 13.4, 0.5).translate((ux, uz)), D - 10, D + 1)
    cap = cap + ((seat + frame) ^ body_solid(0.3))
    cut = []
    pitch = 2.5
    for i in range(-6, 7):
        for j in range(-6, 7):
            px = sx + i * pitch + (pitch / 2 if j % 2 else 0)
            pz = sz + j * pitch * 0.866
            if (px - sx) ** 2 + (pz - sz) ** 2 <= 11.0 ** 2:
                cut.append(ycyl(px, pz, 1.4, D - 6, D + 1, 12))
    cut.append(slab(rrect(9.6, 3.8, 1.6).translate(USB_C), D - 6, D + 1))
    for i in range(7):                               # vents underneath
        cut.append(box(70 + i * 7, 72.2 + i * 7, SEAM + 6, SEAM + 20, -2, 6))
    for x in SCREW_X:
        fz = floor_z(x)
        cut.append(teardrop_z(x, CAP_SCREW_Y, CLR, -2, 12, tip=1))
        cut.append(teardrop_z(x, CAP_SCREW_Y, HEAD_D, -2, fz + 1.0, tip=1))
    return cap - sum_m(cut)


# ----------------------------------------------------------------- front panel (black + cream/orange inlays)
CLAMP_Y = 5.65                     # screen clamp front face (screen PCB back ~5.7)
CLAMP_T = 1.6
CLAMP_BOSS = [(SCR_C[0] + 34 * math.cos(math.radians(a)), SCR_C[1] + 34 * math.sin(math.radians(a)))
              for a in (45, 135, 225, 315)]
DIAL_Y0, DIAL_T = PANEL_BACK - 0.4, 1.6          # dial face 2.6 mm behind the panel face
DIAL_D = 42.4
BRK_Y0, BRK_T = DIAL_Y0 + DIAL_T, 2.0             # gauge bracket presses the dial
BRK_BOSS = [(GAU_C[0], GAU_C[1] - 26.0), (GAU_C[0], GAU_C[1] + 26.0)]
PEG_R_SCR, PEG_R_GAU = 32.1, 23.25


def panel_body():
    p = slab(stadium(PANEL_IN), PANEL_Y0, PANEL_BACK)
    # bosses on the back
    for bx, bz in CLAMP_BOSS:
        p = p + ycyl(bx, bz, 7.0, PANEL_BACK - 0.01, CLAMP_Y, 32)
    for bx, bz in BRK_BOSS:
        p = p + ycyl(bx, bz, 7.0, PANEL_BACK - 0.01, BRK_Y0, 32)
    # light-sensor cradle (GY-302, 13.9 x 18.5) behind the eye
    ex, ez = EYE
    cradle = slab(rrect(16.3, 20.9, 1.0).translate((ex, ez - 2.2)), PANEL_BACK - 0.01, PANEL_BACK + 2.6) - \
        slab(rrect(14.3, 18.9, 0.3).translate((ex, ez - 2.2)), PANEL_BACK - 1, PANEL_BACK + 3)
    p = p + cradle
    cut = [
        ycyl(*SCR_C, 55.0, -1, 9, 160),                                  # screen window
        ycyl(*SCR_C, 56.6, PANEL_Y0 + 1.0, 9, 160),                      # glass pocket (glass 56.1 x 2.0)
        ycyl(*GAU_C, 40.4, -1, 9, 128),                                  # dial window
        ycyl(*GAU_C, DIAL_D + 0.4, DIAL_Y0, 9, 128),                      # dial recess
        slab(rrect(24.0, 9.0, 1.2).translate(OLED_C), -1, 9),            # OLED window
        slab(rrect(31.0, 12.4, 0.8).translate(OLED_C), PANEL_Y0 + 1.0, 9),           # OLED glass pocket
        slab(rrect(38.6, 12.6, 0.5).translate((OLED_C[0] - 1.0, OLED_C[1])), PANEL_Y0 + 2.0, 9),   # OLED PCB
        ycyl(*EYE, 2.2, -1, 9, 24),                                     # light window
    ]
    for bx, bz in CLAMP_BOSS + BRK_BOSS:
        cut.append(ycyl(bx, bz, PILOT, PANEL_Y0 + 1.4, 12, 16))
    for (cx, cz), rr in ((SCR_C, PEG_R_SCR), (GAU_C, PEG_R_GAU)):  # ring peg holes
        for a in (90, 210, 330):
            cut.append(ycyl(cx + rr * math.cos(math.radians(a)), cz + rr * math.sin(math.radians(a)), 1.8, -1, PANEL_Y0 + 1.2, 16))
    return p - sum_m(cut)


def panel_inlays():
    d = 0.6
    rp = R - LIP_IN
    band = slab(stadium(LIP_IN - 0.1), PANEL_Y0, PANEL_Y0 + d) - slab(stadium(LIP_IN + 0.9), PANEL_Y0 - 1, PANEL_Y0 + d + 1)
    word = cs_slab_front(text_cs("KAPSELWERK", 2.6, "Inter-SemiBold.otf", 0.32).translate((WORD_C[0], WORD_C[1] - 1.0)), d)
    lx, lz = LOGO_C
    orbit = cs_slab_front(stroke_ellipse(lx, lz, 6.2, 2.2, 14, 0.55), d)
    planet = cs_slab_front(CrossSection.circle(1.35, 32).translate((lx - 0.8, lz - 0.2)), d)
    cream = band + word + orbit + planet
    ex, ez = EYE
    star = cs_slab_front(star_cs(ex, ez, 2.6, 0.75) - CrossSection.circle(1.25, 24).translate((ex, ez)), d)
    cream = cream - star - ycyl(ex, ez, 2.2, -1, 9, 24)
    return cream, star


def panel_parts():
    body = panel_body()
    cream, orange = panel_inlays()
    black = body - cream - orange
    return black, cream ^ body, orange ^ body


# ----------------------------------------------------------------- bezel rings (cream) with pegs
def bezel_ring(c, od, idd, h, peg_r):
    ring = ycyl(*c, od, PANEL_Y0 - h, PANEL_Y0, 160) - ycyl(*c, idd, -5, 9, 160)
    for a in (90, 210, 330):
        px, pz = c[0] + peg_r * math.cos(math.radians(a)), c[1] + peg_r * math.sin(math.radians(a))
        ring = ring + ycyl(px, pz, 1.6, PANEL_Y0 - 0.01, PANEL_Y0 + 1.0, 16)
    return ring


# ----------------------------------------------------------------- dial (cream + black markings)
def dial_parts():
    disc = ycyl(*GAU_C, DIAL_D, DIAL_Y0, DIAL_Y0 + DIAL_T, 128) - ycyl(*GAU_C, 8.0, 0, 20, 32)
    cx, cz = GAU_C
    marks = []
    for v in range(0, 101, 5):
        a = math.radians(-60 + 120 * v / 100)
        major = v % 10 == 0
        r0, r1 = (13.4 if major else 14.6), 16.3
        w = 0.6 if major else 0.42
        seg = CrossSection.square((w, r1 - r0), True).translate((0, (r0 + r1) / 2)).rotate(-math.degrees(a))
        marks.append(seg.translate((cx, cz)))
    arc_pts_o, arc_pts_i = [], []
    for i in range(121):
        a = math.radians(-61 + 122 * i / 120)
        arc_pts_o.append((cx + 16.7 * math.sin(a), cz + 16.7 * math.cos(a)))
        arc_pts_i.append((cx + 16.3 * math.sin(a), cz + 16.3 * math.cos(a)))
    marks.append(CrossSection([np.array(arc_pts_o + arc_pts_i[::-1])], FillRule.EvenOdd))
    for v in range(0, 101, 20):
        a = math.radians(-60 + 120 * v / 100)
        r = 10.9
        t = text_cs(str(v), 2.1, "Inter-SemiBold.otf", 0.05)
        marks.append(t.translate((cx + r * math.sin(a), cz + r * math.cos(a))))
    m = marks[0]
    for x in marks[1:]:
        m = m + x
    black = slab(m, DIAL_Y0, DIAL_Y0 + 0.4) ^ disc
    return disc - black, black


# ----------------------------------------------------------------- needle (orange)
NEEDLE_DEG = -60 + 120 * 0.62
HUB_Y0, HUB_Y1 = 2.0, 6.2


def needle():
    x, z = GAU_C
    hub = ycyl(x, z, 7.4, HUB_Y0, HUB_Y1, 48) - ycyl(x, z, 3.84, HUB_Y0 + 0.7, HUB_Y1 + 1, 32)
    blade_cs = CrossSection.batch_hull([
        CrossSection.circle(1.1, 24).translate((0, -4.5)),
        CrossSection.circle(0.45, 24).translate((0, 16.5)),
    ])
    blade = slab(blade_cs, HUB_Y0, HUB_Y0 + 0.7).rotate((0, NEEDLE_DEG, 0)).translate((x, 0, z))
    return hub + blade


# ----------------------------------------------------------------- screen clamp (black)
def screen_clamp():
    x, z = SCR_C
    ring = ycyl(x, z, 66.0, CLAMP_Y, CLAMP_Y + CLAMP_T, 160) - ycyl(x, z, 50.0, 0, 20, 160)
    for bx, bz in CLAMP_BOSS:
        ring = ring + ycyl(bx, bz, 7.0, CLAMP_Y, CLAMP_Y + CLAMP_T, 32)
    ring = ring - box(x + 21.5, x + 45, 0, 20, z - 16.5, z + 16.5)          # gap for the pin tab
    for bx, bz in CLAMP_BOSS:
        ring = ring - ycyl(bx, bz, CLR, 0, 20, 16)
    return ring


# ----------------------------------------------------------------- servo (SG90) placement
SV_TIP = HUB_Y0 + 0.7                       # spline tip at the bottom of the hub bore
SV_TOWER0 = SV_TIP + 4.0
SV_BODY0 = SV_TOWER0 + 4.0
SV_EAR0 = SV_BODY0 + 3.2                    # ear front face
SV_X0 = GAU_C[0] - 5.75                     # body left end
SV_X1 = SV_X0 + 23.0
SV_Z0, SV_Z1 = GAU_C[1] - 5.75, GAU_C[1] + 5.75


def gauge_bracket():
    x, z = GAU_C
    bar = box(SV_X0 - 4.8, SV_X1 + 5.0, BRK_Y0, BRK_Y0 + BRK_T, z - 29.5, z + 29.5)
    bar = bar ^ ycyl(x, z, 62, 0, 20, 96)            # rounded ends
    for bx, bz in BRK_BOSS:
        bar = bar + ycyl(bx, bz, 7.0, BRK_Y0, BRK_Y0 + BRK_T, 32)
    posts = box(SV_X0 - 4.6, SV_X0 - 0.15, BRK_Y0 + 0.01, SV_EAR0, SV_Z0, SV_Z1) + \
        box(SV_X1 + 0.15, SV_X1 + 4.6, BRK_Y0 + 0.01, SV_EAR0, SV_Z0, SV_Z1)
    b = bar + posts
    b = b - ycyl(x, z, 12.6, 0, 20, 48)               # servo tower / needle hub
    for bx, bz in BRK_BOSS:
        b = b - ycyl(bx, bz, CLR, 0, 20, 16)
    for ex in (SV_X0 - 2.65, SV_X1 + 2.65):            # servo ear screws
        b = b - ycyl(ex, z, 1.6, BRK_Y0 + 1.0, SV_EAR0 + 1, 12)
    return b


def servo_dummy():
    x, z = GAU_C
    body = box(SV_X0, SV_X1, SV_BODY0, SV_BODY0 + 20.0, SV_Z0, SV_Z1)
    ears = box(SV_X0 - 4.5, SV_X1 + 4.5, SV_EAR0, SV_EAR0 + 2.5, SV_Z0, SV_Z1)
    tower = ycyl(x, z, 11.7, SV_TOWER0, SV_BODY0, 48)
    shaft = ycyl(x, z, 3.84, SV_TIP, SV_TOWER0, 24)
    return body + ears + tower + shaft


# ----------------------------------------------------------------- joiner ring + chassis plate + switch arm + panel posts (black)
POSTS = [(30.0, 12.0), (L - 30.0, 12.0), (30.0, 78.0), (L - 30.0, 78.0)]
ARM_X = (90.0, 138.0)
ARM_Y0 = 10.0
SW_TOP = 85.9                             # top of the switch plunger (0.2 pre-travel to the stem)
SW_BODY = (80.9, 84.4)
PERF = (34.0, 94.0, 25.0, 65.0)          # 4 x 6 perfboard, x0 x1 z0 z1 (front face of the plate)
PERF_HOLES = [(36.0, 27.0), (92.0, 27.0), (36.0, 63.0), (92.0, 63.0)]
STANDOFF = 5.0


def chassis():
    ring = slab(stadium(RING_OUT), RING_Y0, PLATE_Y1) - slab(stadium(RING_IN), RING_Y0 - 1, PLATE_Y1 + 1)
    plate = slab(stadium(PLATE_IN), PLATE_Y0 - 0.01, PLATE_Y1) - box(-5, L + 5, PLATE_Y0 - 1, PLATE_Y1 + 1, -5, 24.0)
    part = ring + plate
    # bottom bosses (screws from below: sleeve at y 29, cap at y 34.5)
    for x in SCREW_X:
        blk = box(x - 4.0, x + 4.0, 26.5, PLATE_Y1, 0, 15.0) ^ slab(stadium(RING_OUT), 0, 60)
        part = part + blk
    # panel posts (press the panel against the front lip, 0.1 preload)
    for px, pz in POSTS:
        part = part + ycyl(px, pz, 5.0, PANEL_BACK - 0.1, (RING_Y0 + 1.0) if pz < ZC else PLATE_Y0 + 0.01, 32)
    # switch arm under the top, two 6x6 tact switch pockets
    arm = box(ARM_X[0], ARM_X[1], ARM_Y0, PLATE_Y0 + 0.01, 77.0, 90.0) ^ slab(stadium(RING_OUT), 0, 60)
    part = part + arm
    # perfboard standoffs on the front face of the plate
    for hx, hz in PERF_HOLES:
        part = part + ycyl(hx, hz, 5.0, PLATE_Y0 - STANDOFF, PLATE_Y0 + 0.01, 24)
    cut = []
    for x in SCREW_X:
        for y in (SLEEVE_SCREW_Y, CAP_SCREW_Y):
            cut.append(teardrop_z(x, y, INS_D, 0, floor_z(x, RING_OUT) + INS_H, tip=1))
            cut.append(teardrop_z(x, y, 2.7, 0, floor_z(x, RING_OUT) + 7.0, tip=1))   # screw run-out past the insert (M2.5 x 6)
    for k in (KNOB_A, KNOB_B):
        kx, ky = k["x"], k["y"]
        cut.append(zcyl(kx, ky, 13.0, SW_BODY[1] - 0.2, 95, 64))                         # flange / stem travel
        cut.append(box(kx - 6.5, kx + 6.5, ARM_Y0 - 1, ky, SW_BODY[1] - 0.2, 95))        # open to the front
        cut.append(box(kx - 3.1, kx + 3.1, ky - 3.1, ky + 3.1, SW_BODY[0], SW_BODY[1]))  # switch body
        for sx in (-3.25, 3.25):
            for sy in (-2.25, 2.25):
                cut.append(box(kx + sx - 0.8, kx + sx + 0.8, ky + sy - 0.8, ky + sy + 0.8, 70, SW_BODY[0] + 0.1))
    for hx, hz in PERF_HOLES:
        cut.append(ycyl(hx, hz, PILOT, PLATE_Y0 - STANDOFF - 1, PLATE_Y0 - 1.0, 16))
    # wire passes through the plate
    cut.append(slab(rrect(14, 8, 2).translate((60.0, 72.0)), PLATE_Y0 - 1, PLATE_Y1 + 1))
    cut.append(slab(rrect(14, 8, 2).translate((118.0, 72.0)), PLATE_Y0 - 1, PLATE_Y1 + 1))
    cut.append(slab(rrect(10, 26, 2).translate((112.0, 45.0)), PLATE_Y0 - 1, PLATE_Y1 + 1))
    return (part - sum_m(cut)) ^ body_solid(RING_OUT)      # 0.25 clear of the cap's curve everywhere


# ----------------------------------------------------------------- breadboard tray (black)
BB_L, BB_W, BB_T = 83.0, 35.4, 9.0
BB_X0, BB_Y0, BB_Z0 = 47.0, 9.1, 6.0
TRAY_Y1 = RING_Y0 - 0.5


def tray():
    fl = box(BB_X0 - 1.7, BB_X0 + BB_L + 1.7, BB_Y0 - 1.0, TRAY_Y1, WALL + 0.05, BB_Z0)
    walls = (box(BB_X0 - 1.7, BB_X0 - 0.2, BB_Y0 - 1.0, TRAY_Y1, BB_Z0 - 0.01, BB_Z0 + 4.0)
             + box(BB_X0 + BB_L + 0.2, BB_X0 + BB_L + 1.7, BB_Y0 - 1.0, TRAY_Y1, BB_Z0 - 0.01, BB_Z0 + 4.0)
             + box(BB_X0 - 1.7, BB_X0 + BB_L + 1.7, BB_Y0 - 1.0, BB_Y0 - 0.2, BB_Z0 - 0.01, BB_Z0 + 4.0))
    t = fl + walls
    return t - box(BB_X0 + 20, BB_X0 + BB_L - 20, BB_Y0 + 6, TRAY_Y1 - 4, 0, 20)   # light-weighting window


def breadboard_dummy():
    return box(BB_X0, BB_X0 + BB_L, BB_Y0, BB_Y0 + BB_W, BB_Z0, BB_Z0 + BB_T)


def s3_dummy():
    z = BB_Z0 + BB_T + 2.5
    yc = BB_Y0 + BB_W / 2
    x0, x1 = 66.0, 129.0
    return box(x0, x1, yc - 13, yc + 13, z, z + 1.6) + box(x0, x0 + 18, yc - 8.9, yc + 8.9, z + 1.6, z + 4.8) + \
        box(x1 - 7.5, x1 + 1.0, yc - 9, yc + 9, z + 1.6, z + 4.4)


# ----------------------------------------------------------------- knobs (cream) and collars (black)
KNOB_Z0 = H + 1.2 + 0.8
STEM_D, FLANGE_D = 9.8, 12.4
STEM_Z0 = SW_TOP + 0.2
FLANGE_Z1 = H - WALL - 0.3
PIN_D, PIN_H = 5.0, 4.0


def knob_cap(k, knurl):
    x, y, d, h = k["x"], k["y"], k["d"], k["h"]
    body = zcyl(x, y, d, KNOB_Z0, KNOB_Z0 + h - 1.0, 128) + zcyl(x, y, d, KNOB_Z0 + h - 1.0, KNOB_Z0 + h, 128, d - 2.0)
    if knurl:
        n = 40
        g = [zcyl(x + (d / 2 + 0.25) * math.cos(2 * math.pi * i / n), y + (d / 2 + 0.25) * math.sin(2 * math.pi * i / n),
                  1.3, KNOB_Z0 + 1.2, KNOB_Z0 + h + 1, 12) for i in range(n)]
        body = body - sum_m(g)
    dish = Manifold.sphere(d * 2.2, 128).translate((x, y, KNOB_Z0 + h + d * 2.2 - 0.8))
    return body - dish - zcyl(x, y, PIN_D + 0.1, KNOB_Z0 - 1, KNOB_Z0 + PIN_H + 0.3, 32)


def knob_stem(k):
    x, y = k["x"], k["y"]
    stem = zcyl(x, y, STEM_D, STEM_Z0, KNOB_Z0, 64) + zcyl(x, y, FLANGE_D, STEM_Z0, FLANGE_Z1, 64)
    return stem + zcyl(x, y, PIN_D, KNOB_Z0 - 0.01, KNOB_Z0 + PIN_H, 32)


def collar(k):
    x, y, d = k["x"], k["y"], k["d"]
    c = zcyl(x, y, d + 3.0, H - 3.0, H + 1.2, 96) - zcyl(x, y, 11.0, H - 5, H + 5, 48)
    return c - body_solid()


def switch_dummy(k):
    x, y = k["x"], k["y"]
    return box(x - 3, x + 3, y - 3, y + 3, SW_BODY[0], SW_BODY[1]) + zcyl(x, y, 3.5, SW_BODY[1], SW_TOP, 24)


# ----------------------------------------------------------------- feet (cream) + pads (TPU)
def foot(x):
    y0, y1 = FOOT_Y
    w = FOOT_W
    top = CrossSection.batch_hull([CrossSection.circle(w / 2, 48).translate((x, y0 + w / 2)),
                                   CrossSection.circle(w / 2, 48).translate((x, y1 - w / 2))])
    bot = CrossSection.batch_hull([CrossSection.circle(w / 2 - 1.0, 48).translate((x, y0 + w / 2)),
                                   CrossSection.circle(w / 2 - 1.0, 48).translate((x, y1 - w / 2))])
    f = Manifold.batch_hull([top.extrude(0.01).translate((0, 0, -0.01)), top.extrude(0.01).translate((0, 0, -FOOT_H + 1.0)),
                             bot.extrude(0.01).translate((0, 0, -FOOT_H))])
    for py in (y0 + 6, y1 - 6):
        f = f + zcyl(x, py, PEG_D, -0.02, PEG_H, 24)
    return f


def foot_pad(x):
    y0, y1 = FOOT_Y
    w = FOOT_W
    pad_cs = CrossSection.batch_hull([CrossSection.circle(w / 2 - 1.5, 48).translate((x, y0 + w / 2)),
                                      CrossSection.circle(w / 2 - 1.5, 48).translate((x, y1 - w / 2))])
    return pad_cs.extrude(PAD_T).translate((0, 0, -FOOT_H - PAD_T))


# ----------------------------------------------------------------- piezo adapter (black)
def piezo_adapter():
    sx, sz = SPK_C
    y1 = D - WALL
    plate = ycyl(sx, sz, 28.0, y1 - 1.6, y1, 96)
    sleeve_ = ycyl(sx, sz, 15.6, y1 - 6.0, y1 - 1.59, 64)
    return plate + sleeve_ - ycyl(sx, sz, 12.3, y1 - 10, y1 + 1, 48)


# ----------------------------------------------------------------- parts table
def build_parts():
    black, cream_inlay, orange_inlay = panel_parts()
    dial_cream, dial_black = dial_parts()
    P = {}

    def add(name, m, color, rot, group, printed=True):
        P[name] = dict(m=m, color=color, rot=rot, group=group, printed=printed)

    add("sleeve", sleeve(), "body", "seam_down", "shell")
    add("back-cap", back_cap(), "body", "seam_down_cap", "back")
    add("panel-black", black, "black", "face_down", "panel")
    add("panel-inlay-cream", cream_inlay, "cream", "face_down", "panel")
    add("panel-inlay-orange", orange_inlay, "orange_acc", "face_down", "panel")
    add("ring-screen", bezel_ring(SCR_C, 66.0, 62.4, 1.2, PEG_R_SCR), "cream", "face_down", "rings")
    add("ring-gauge", bezel_ring(GAU_C, 48.0, 45.0, 1.0, PEG_R_GAU), "cream", "face_down", "rings")
    add("dial-cream", dial_cream, "dial", "face_down", "cart")
    add("dial-inlay-black", dial_black, "black", "face_down", "cart")
    add("needle", needle(), "orange_acc", "face_down", "needle")
    add("screen-clamp", screen_clamp(), "black", "face_down", "screen")
    add("gauge-bracket", gauge_bracket(), "black", "face_down", "servo")
    add("chassis", chassis(), "black", "plate_down", "back_e")
    add("esp-tray", tray(), "black", "as_is", "base_e")
    add("knob-a-cap", knob_cap(KNOB_A, True), "cream", "as_is", "knobs")
    add("knob-b-cap", knob_cap(KNOB_B, False), "cream", "as_is", "knobs")
    add("knob-a-stem", knob_stem(KNOB_A), "cream", "as_is", "knobs")
    add("knob-b-stem", knob_stem(KNOB_B), "cream", "as_is", "knobs")
    add("collar-a", collar(KNOB_A), "black", "flip", "knobs")
    add("collar-b", collar(KNOB_B), "black", "flip", "knobs")
    add("foot-left", foot(FOOT_X[0]), "cream", "as_is", "feet")
    add("foot-right", foot(FOOT_X[1]), "cream", "as_is", "feet")
    add("foot-pad-left", foot_pad(FOOT_X[0]), "tpu", "as_is", "feet")
    add("foot-pad-right", foot_pad(FOOT_X[1]), "tpu", "as_is", "feet")
    add("piezo-adapter", piezo_adapter(), "black", "plate_down_back", "back")
    # bought parts, for the fit check and renders only
    add("x-servo", servo_dummy(), "servo", None, "servo", False)
    add("x-breadboard", breadboard_dummy(), "white", None, "base_e", False)
    add("x-s3", s3_dummy(), "pcb_dark", None, "base_e", False)
    add("x-switch-a", switch_dummy(KNOB_A), "steel", None, "knobs", False)
    add("x-switch-b", switch_dummy(KNOB_B), "steel", None, "knobs", False)
    add("x-screen", ycyl(*SCR_C, 56.1, PANEL_Y0 + 1.05, PANEL_BACK, 160) +
        ycyl(*SCR_C, 59.0, PANEL_BACK, CLAMP_Y - 0.05, 160) +
        box(SCR_C[0] + 22, SCR_C[0] + 39.5, PANEL_BACK, CLAMP_Y - 0.05, SCR_C[1] - 15, SCR_C[1] + 15), "pcb_dark", None, "screen", False)
    add("x-oled", box(OLED_C[0] - 15, OLED_C[0] + 15, PANEL_Y0 + 1.05, PANEL_Y0 + 2.2, ZC - 5.75, ZC + 5.75) +
        box(OLED_C[0] - 20, OLED_C[0] + 18, PANEL_Y0 + 2.25, PANEL_Y0 + 3.25, ZC - 6, ZC + 6), "pcb_blue", None, "oled", False)
    add("x-gy302", box(EYE[0] - 6.95, EYE[0] + 6.95, PANEL_BACK + 0.6, PANEL_BACK + 2.2, EYE[1] - 2.2 - 9.25, EYE[1] - 2.2 + 9.25),
        "pcb_blue", None, "sensor", False)
    add("x-perfboard", box(PERF[0], PERF[1], PLATE_Y0 - STANDOFF - 1.6, PLATE_Y0 - STANDOFF, PERF[2], PERF[3]), "perf", None, "back_e", False)
    add("x-speaker", ycyl(*SPK_C, 28.0, D - WALL - 5.0, D - WALL - 0.05, 64), "black", None, "back", False)
    return P


PRINT_ROT = {
    "seam_down": (-90, 0, 180),     # sleeve: seam face on the bed, front lip up, underside to the back (seam: Back)
    "seam_down_cap": (90, 0, 0),    # cap: open seam side on the bed, dome up
    "face_down": (90, 0, 0),        # front faces on the bed
    "plate_down": (-90, 0, 0),      # chassis: plate on the bed, ring/posts/arm up
    "plate_down_back": (-90, 0, 0),
    "flip": (180, 0, 0),
    "as_is": (0, 0, 0),
}


def print_pose(m, rot):
    m2 = m.rotate(PRINT_ROT[rot])
    b = m2.bounding_box()
    return m2.translate((-(b[0] + b[3]) / 2, -(b[1] + b[4]) / 2, -b[2]))
