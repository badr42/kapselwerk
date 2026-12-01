"""Export the printable Kapselwerk parts as STLs in print orientation (v2).
Each part is written with its own version from E.PART_VERSION (unchanged parts keep _v1).
Multi-colour sets share one frame so they load as one object with several parts."""
import os, sys, numpy as np, trimesh
import enclosure_v2 as E

HERE = os.path.dirname(os.path.abspath(__file__))
# default: printed parts -> ../case, fit coupons -> ../print-tests; with an argument, both go there
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "..", "case")
FIT_OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "..", "print-tests")
os.makedirs(OUT, exist_ok=True); os.makedirs(FIT_OUT, exist_ok=True)
SETS = {"panel-inlay-cream": "panel-black", "panel-inlay-orange": "panel-black",
        "dial-inlay-black": "dial-cream"}
P = E.build_parts()


def pose_tf(m, rot):
    m2 = m.rotate(E.PRINT_ROT[rot]); b = m2.bounding_box()
    return (-(b[0] + b[3]) / 2, -(b[1] + b[4]) / 2, -b[2])


rows = []
for n, p in P.items():
    if not p["printed"]:
        continue
    base = SETS.get(n, n)
    t = pose_tf(P[base]["m"], P[base]["rot"])
    m = p["m"].rotate(E.PRINT_ROT[p["rot"]]).translate(t)
    mesh = m.to_mesh()
    tm = trimesh.Trimesh(np.asarray(mesh.vert_properties)[:, :3], np.asarray(mesh.tri_verts), process=True)
    assert tm.is_watertight and tm.is_winding_consistent, n
    path = os.path.join(OUT, f"kapselwerk-{n}_v{E.PART_VERSION.get(n, 1)}.stl")
    tm.export(path)
    b = tm.bounds
    rows.append((n, p["color"], b[1] - b[0], tm.volume / 1000.0, os.path.getsize(path)))
for n, c, s, vol, sz in rows:
    print(f"{n:20s} {c:10s} {s[0]:6.1f} x {s[1]:5.1f} x {s[2]:5.1f}  {vol:6.2f} cm3  {sz/1e6:5.2f} MB")

# ---------------------------------------------------------------- fit-test coupons (print these first)
from manifold3d import Manifold


def boxm(x0, x1, y0, y1, z0, z1):
    return Manifold.cube((x1 - x0, y1 - y0, z1 - z0)).translate((x0, y0, z0))


FIT_VERSION = {"fit-screen": 2}
FIT = {
    "fit-seam-sleeve": ("sleeve", boxm(-1, 36, 20, 33, -1, 100)),
    "fit-seam-cap": ("back-cap", boxm(-1, 36, 31, 45, -1, 100)),
    "fit-seam-chassis": ("chassis", boxm(-1, 36, 27, 40, -1, 100)),
    "fit-lip-sleeve": ("sleeve", boxm(-1, 36, -1, 12, -1, 100)),
    "fit-screen": ("panel-black", boxm(-1, 86, -1, 20, 4, 86)),     # v2: screen ring, posts and window + the left end of the lip
    "fit-knob-sleeve": ("sleeve", boxm(86, 142, -1, 33, 76, 100)),
    "fit-switch-plate": ("chassis", boxm(86, 113, 6, 40, 58, 90)),   # chassis v2: one MX cutout with its shelf and ribs
}
for n, (src, bx) in FIT.items():
    p = P[src]
    m = E.print_pose(p["m"] ^ bx, p["rot"])
    mesh = m.to_mesh()
    tm = trimesh.Trimesh(np.asarray(mesh.vert_properties)[:, :3], np.asarray(mesh.tri_verts), process=True)
    assert tm.is_watertight, n
    path = os.path.join(FIT_OUT, f"kapselwerk-{n}_v{FIT_VERSION.get(n, 1)}.stl")
    tm.export(path)
    b = tm.bounds
    s = b[1] - b[0]
    print(f"{n:20s} {s[0]:6.1f} x {s[1]:5.1f} x {s[2]:5.1f}  {tm.volume/1000:6.2f} cm3")

# three stems with 1.30 / 1.35 / 1.40 cross sockets (1 / 2 / 3 notches): keep the one that grips the switch
m = E.mx_stem_test()
mesh = m.to_mesh()
tm = trimesh.Trimesh(np.asarray(mesh.vert_properties)[:, :3], np.asarray(mesh.tri_verts), process=True)
assert tm.is_watertight
tm.export(os.path.join(FIT_OUT, "kapselwerk-fit-mx-stem_v1.stl"))
print("fit-mx-stem", [round(v, 1) for v in (tm.bounds[1] - tm.bounds[0])])
