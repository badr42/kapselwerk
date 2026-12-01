"""Check renders of the real v1 printable parts (exploded + section)."""
import os
import sys, time, numpy as np
import render_lib_v1 as R, concept_model_v1 as M, enclosure_v2 as E
from manifold3d import Manifold

R.COLORS["tpu"] = "#232323"
MAT = {"steel": "metal"}


def parts(cut_x=None):
    out = []
    for n, p in E.build_parts().items():
        m = p["m"]
        if cut_x is not None:
            m = m ^ Manifold.cube((cut_x + 50, 400, 400)).translate((-50, -100, -100))
            if m.is_empty():
                continue
        out.append(dict(name=n, m=m, color=p["color"], mat=MAT.get(p["color"], "pla"), group=p["group"]))
    return out


view = sys.argv[1]
W, H, ss = int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
t0 = time.time()
tgt = np.array([M.L / 2, M.D / 2, 42.0])
explode = None
if view == "exploded":
    M.build = lambda: parts()
    explode = {"rings": (0, -150, 0), "panel": (0, -122, 0), "needle": (0, -98, 0), "cart": (0, -82, 0),
               "screen": (0, -54, 0), "oled": (0, -54, 0), "sensor": (0, -54, 0), "servo": (0, -24, 0),
               "knobs": (0, 0, 40), "back_e": (0, 52, 0), "back": (0, 104, 0),
               "feet": (0, 0, -20), "base_e": (0, 14, -66)}
    tgt = np.array([M.L / 2, M.D / 2 - 14, 46.0])
    cam = R.camera(R.look(-38, 20, 900, tgt), tgt, 19, W, H)
elif view == "section":
    cx = float(sys.argv[5]) if len(sys.argv) > 5 else 100.0
    M.build = lambda: parts(cx)
    tgt = np.array([cx - 40, M.D / 2, 45.0])
    cam = R.camera(R.look(68, 12, 640, tgt), tgt, 19, W, H)
scene = R.build_scene("orange", explode, (), None)
sm = R.shadow_map(scene, [-0.42, -0.62, 0.78])
R.render(scene, cam, sm, ss, out=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "archive", "case", "previews", f"v2_{view}.jpg"))
print(view, "tris", len(scene["F"]), round(time.time() - t0, 1), "s")
