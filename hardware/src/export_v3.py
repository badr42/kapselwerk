"""Export the printable Kapselwerk parts as STLs in print orientation (v3).
Each part is written with its own version from E.PART_VERSION (unchanged parts keep _v1).
Multi-colour sets share one frame so they load as one object with several parts."""
import os, sys, numpy as np, trimesh
import enclosure_v3 as E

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


FIT_VERSION = {"fit-screen": 2, "fit-usb-shelf": 2}
# (source part, slice box, print rotation or None for the part's own, extra solid or None)
FIT = {
    "fit-seam-sleeve": ("sleeve", boxm(-1, 36, 20, 33, -1, 100), None, None),
    "fit-seam-cap": ("back-cap", boxm(-1, 36, 31, 45, -1, 100), None, None),
    "fit-seam-chassis": ("chassis", boxm(-1, 36, 27, 40, -1, 100), None, None),
    "fit-lip-sleeve": ("sleeve", boxm(-1, 36, -1, 12, -1, 100), None, None),
    # fit-screen_v2 was printed and passed (29 Nov); panel v3 only lost the ring peg holes, so it isn't regenerated
    # v3 coupons
    # sleeve v2 around the encoder (M7 hole, boss, ribs), printed like the sleeve; a 2 mm foot keeps it standing
    "fit-encoder-top": ("sleeve", boxm(86, 114, 6, 33, 76, 100), None, boxm(86, 114, 30.0, 32.0, 66.0, 90.0)),
    "fit-usb-shelf": ("back-cap", boxm(104, 134, 40, 63, 29, 57), "plate_down", None),   # back-cap v5: braced tab + opening, back face down
}
for n, (src, bx, rot, extra) in FIT.items():
    p = P[src]
    m = p["m"] ^ bx
    if extra is not None:
        m = m + extra
    m = E.print_pose(m, rot or p["rot"])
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

# four hubs with D bores 6.15/4.60 (old), 6.20/5.55, 6.20/5.70, 6.30/5.85 (1-4 notches) for the encoder shaft
m = E.knob_bore_test()
mesh = m.to_mesh()
tm = trimesh.Trimesh(np.asarray(mesh.vert_properties)[:, :3], np.asarray(mesh.tri_verts), process=True)
assert tm.is_watertight
tm.export(os.path.join(FIT_OUT, "kapselwerk-fit-knob-bore_v2.stl"))
print("fit-knob-bore", [round(v, 1) for v in (tm.bounds[1] - tm.bounds[0])])
