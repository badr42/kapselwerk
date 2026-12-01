"""Suggested print plates (180 x 180 A1 mini bed) + an overview render."""
import os
import sys, numpy as np
import render_lib_v1 as R, concept_model_v1 as M, enclosure_v2 as E
from manifold3d import Manifold

R.COLORS["tpu"] = "#232323"; R.COLORS["bed"] = "#3A3D42"
PLATES = [
    ("1 · matte orange", ["sleeve", "needle"]),
    ("2 · matte orange, tree supports", ["back-cap"]),
    ("3 · AMS: matte black + cream + orange", ["panel-black+panel-inlay-cream+panel-inlay-orange"]),
    ("4 · black", [("chassis", 0, 2, 2), ("screen-clamp", 0, 2, 91), ("gauge-bracket", 90, 68, 91),
                   ("esp-tray", 0, 68, 128), ("piezo-adapter", 0, 131, 91), ("collar-a", 0, 68, 152),
                   ("collar-b", 0, 97, 152)]),
    ("5 · AMS: cream + black", ["dial-cream+dial-inlay-black", "ring-screen", "ring-gauge", "knob-a-cap", "knob-b-cap",
                                "knob-a-stem", "knob-b-stem", "foot-left", "foot-right"]),
    ("6 · black TPU", ["foot-pad-left", "foot-pad-right"]),
]
P = E.build_parts()
GAP = 4.0


def posed(names):
    base = names[0]
    m0 = P[base]["m"].rotate(E.PRINT_ROT[P[base]["rot"]]); b = m0.bounding_box()
    t = (-b[0], -b[1], -b[2])
    return [(n, P[n]["m"].rotate(E.PRINT_ROT[P[n]["rot"]]).translate(t), P[n]["color"]) for n in names]


def manual(items):
    out = []
    for n, rz, x, y in items:
        (nn, m, c), = posed([n])
        m = m.rotate((0, 0, rz)); b = m.bounding_box()
        m = m.translate((x - b[0], y - b[1], -b[2])); b = m.bounding_box()
        assert b[3] <= 178.5 and b[4] <= 178.5, (n, b)
        out.append((nn, m, c))
    for i in range(len(out)):
        for j in range(i + 1, len(out)):
            assert (out[i][1] ^ out[j][1]).is_empty() and E.min_gap(out[i][1], out[j][1], 3.0) >= 2.0 \
                if hasattr(E, "min_gap") else (out[i][1] ^ out[j][1]).is_empty(), (out[i][0], out[j][0])
    return out


def pack(items):
    """guillotine packing, largest first; returns placed (name, manifold, colour)"""
    if isinstance(items[0], tuple):
        return manual(items)
    groups = []
    for it in items:
        g = posed(it.split("+"))
        bb = g[0][1].bounding_box()
        for _, m, _ in g[1:]:
            b2 = m.bounding_box(); bb = (min(bb[0], b2[0]), min(bb[1], b2[1]), 0, max(bb[3], b2[3]), max(bb[4], b2[4]), 0)
        w, h = bb[3] - bb[0], bb[4] - bb[1]
        if w < h and h <= 176:                           # lay long side along x
            g = [(n, m.rotate((0, 0, 90)), c) for n, m, c in g]
            bb2 = g[0][1].bounding_box()
            for _, m, _ in g[1:]:
                b2 = m.bounding_box(); bb2 = (min(bb2[0], b2[0]), min(bb2[1], b2[1]), 0, max(bb2[3], b2[3]), max(bb2[4], b2[4]), 0)
            bb = bb2; w, h = bb[3] - bb[0], bb[4] - bb[1]
        groups.append((w, h, bb, g))
    groups.sort(key=lambda t: -(t[0] * t[1]))
    free = [(2.0, 2.0, 176.0, 176.0)]                      # guillotine free rectangles (x, y, w, h)
    out = []
    for w, h, bb, g in groups:
        best = None
        for i, (fx, fy, fw, fh) in enumerate(free):
            for rot in (0, 1):
                ww, hh = (w, h) if not rot else (h, w)
                if ww + GAP * (fx + ww < 177) <= fw + 0.01 and hh <= fh + 0.01:
                    key = (fy, fx)
                    if best is None or key < best[0]:
                        best = (key, i, rot, ww, hh)
        assert best is not None, ("does not fit", [n for n, _, _ in g])
        _, i, rot, ww, hh = best
        fx, fy, fw, fh = free.pop(i)
        if rot:
            g = [(n, m.rotate((0, 0, 90)), c) for n, m, c in g]
            bb = g[0][1].bounding_box()
            for _, m, _ in g[1:]:
                b2 = m.bounding_box(); bb = (min(bb[0], b2[0]), min(bb[1], b2[1]), 0, max(bb[3], b2[3]), max(bb[4], b2[4]), 0)
        for n, m, c in g:
            out.append((n, m.translate((fx - bb[0], fy - bb[1], 0)), c))
        # split: right of the item (same height band) and above it (full width)
        free.append((fx + ww + GAP, fy, fw - ww - GAP, hh + GAP))
        free.append((fx, fy + hh + GAP, fw, fh - hh - GAP))
        free = [r for r in free if r[2] > 3 and r[3] > 3]
    return out


if __name__ == "__main__":
    parts = []
    for i, (title, items) in enumerate(PLATES):
        ox, oy = (i % 3) * 215.0, -(i // 3) * 215.0
        placed = pack(items)
        print(title, "ok", len(placed), "parts")
        parts.append(dict(name=f"bed{i}", m=Manifold.cube((180, 180, 1.0)).translate((ox, oy, -1.0)), color="bed", mat="satin", group="x"))
        for n, m, c in placed:
            parts.append(dict(name=n, m=m.translate((ox, oy, 0)), color=c, mat="pla", group="x"))
    if len(sys.argv) > 1:
        M.build = lambda: parts
        W, H, ss = 1800, 1250, 2
        tgt = np.array([307.0, -18.0, 0.0])
        cam = R.camera(R.look(0, 62, 1500, tgt), tgt, 24, W, H)
        scene = R.build_scene("orange", None, (), None)
        sm = R.shadow_map(scene, [-0.42, -0.62, 0.78])
        R.render(scene, cam, sm, ss, out=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "archive", "case", "previews", "plates_raw_v2.jpg"))
