import numpy as np
import enclosure_v1 as E
P = E.build_parts()
print(f"{'part':20s} {'size (mm)':>22s}  overhang>45deg(mm2)  of which flat ceilings")
for n, p in P.items():
    if not p["printed"]:
        continue
    m = E.print_pose(p["m"], p["rot"])
    mesh = m.to_mesh()
    v = np.asarray(mesh.vert_properties)[:, :3]; f = np.asarray(mesh.tri_verts)
    a, b, c = v[f[:, 0]], v[f[:, 1]], v[f[:, 2]]
    nrm = np.cross(b - a, c - a); area = np.linalg.norm(nrm, axis=1) / 2
    nz = nrm[:, 2] / (np.linalg.norm(nrm, axis=1) + 1e-12)
    zmin = np.minimum(np.minimum(a[:, 2], b[:, 2]), c[:, 2])
    down = (nz < -0.7072) & (zmin > 0.05)        # facing down steeper than 45 deg, not on the bed
    flat = (nz < -0.99) & (zmin > 0.05)
    bb = m.bounding_box()
    size = f"{bb[3]-bb[0]:.0f} x {bb[4]-bb[1]:.0f} x {bb[5]-bb[2]:.1f}"
    print(f"{n:20s} {size:>22s}  {area[down].sum():10.0f}           {area[flat].sum():8.0f}")
