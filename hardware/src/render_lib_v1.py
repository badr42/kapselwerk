"""Small software renderer for the capsule concept (numba z-buffer + numpy deferred shading)."""
import os
import math
import sys
import numpy as np
import trimesh
from numba import njit
from PIL import Image
import concept_model_v1 as M
import textures_v1 as T

# ---------------- colours ----------------
PALETTES = {
    "terracotta": "#A94E2B",
    "orange": "#DF5F22",
    "red": "#C2352F",
    "blue": "#2F5C9E",
}
COLORS = {
    "cream": "#E8E0C9", "black": "#18181A", "glass": "#050506", "dial": "#F2EAD3",
    "orange_acc": "#E8591A", "pcb_dark": "#1F2A24", "pcb_blue": "#22489E", "pcb_purple": "#3B2C68",
    "perf": "#2F6A3A", "servo": "#2F5FB5", "steel": "#A8ACB1", "white": "#EDEDED", "frost": "#DCDCD8",
}
MATS = {  # ks, shininess, reflectivity, emissive
    "pla": (0.05, 14, 0.02, 0.0),
    "satin": (0.14, 32, 0.035, 0.0),
    "gloss": (0.50, 160, 0.06, 0.0),
    "screen": (0.55, 260, 0.05, 1.0),
    "paper": (0.02, 10, 0.0, 0.10),
    "metal": (0.40, 50, 0.45, 0.0),
}
BG = "#F3EEE2"
GZ = -5.0


def srgb2lin(c):
    c = np.asarray(c, np.float32) / 255.0
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def lin2srgb(c):
    c = np.clip(c, 0, 1)
    return np.where(c <= 0.0031308, c * 12.92, 1.055 * np.power(c, 1 / 2.4) - 0.055)


def hexlin(h):
    return srgb2lin(T.hexrgb(h))


def nrm(v):
    v = np.asarray(v, np.float64)
    return v / np.linalg.norm(v)


# ---------------- raster kernels ----------------
@njit(cache=True, fastmath=True)
def raster(sx, sy, iw, faces, W, H, zbuf, fid, bb0, bb1):
    for f in range(faces.shape[0]):
        i0, i1, i2 = faces[f, 0], faces[f, 1], faces[f, 2]
        w0, w1, w2 = iw[i0], iw[i1], iw[i2]
        if w0 <= 0 or w1 <= 0 or w2 <= 0:
            continue
        x0, y0, x1, y1, x2, y2 = sx[i0], sy[i0], sx[i1], sy[i1], sx[i2], sy[i2]
        area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
        if abs(area) < 1e-12:
            continue
        ia = 1.0 / area
        xmin = max(int(math.floor(min(x0, x1, x2))), 0)
        xmax = min(int(math.ceil(max(x0, x1, x2))), W - 1)
        ymin = max(int(math.floor(min(y0, y1, y2))), 0)
        ymax = min(int(math.ceil(max(y0, y1, y2))), H - 1)
        for py in range(ymin, ymax + 1):
            fy = py + 0.5
            for px in range(xmin, xmax + 1):
                fx = px + 0.5
                e0 = ((x1 - fx) * (y2 - fy) - (x2 - fx) * (y1 - fy)) * ia
                if e0 < -1e-7:
                    continue
                e1 = ((x2 - fx) * (y0 - fy) - (x0 - fx) * (y2 - fy)) * ia
                if e1 < -1e-7:
                    continue
                e2 = 1.0 - e0 - e1
                if e2 < -1e-7:
                    continue
                z = e0 * w0 + e1 * w1 + e2 * w2
                if z > zbuf[py, px]:
                    zbuf[py, px] = z
                    fid[py, px] = f
                    bb0[py, px] = e0 * w0 / z
                    bb1[py, px] = e1 * w1 / z


@njit(cache=True, fastmath=True)
def raster_depth(sx, sy, dz, faces, W, H, zbuf):
    for f in range(faces.shape[0]):
        i0, i1, i2 = faces[f, 0], faces[f, 1], faces[f, 2]
        x0, y0, x1, y1, x2, y2 = sx[i0], sy[i0], sx[i1], sy[i1], sx[i2], sy[i2]
        area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
        if abs(area) < 1e-12:
            continue
        ia = 1.0 / area
        xmin = max(int(math.floor(min(x0, x1, x2))), 0)
        xmax = min(int(math.ceil(max(x0, x1, x2))), W - 1)
        ymin = max(int(math.floor(min(y0, y1, y2))), 0)
        ymax = min(int(math.ceil(max(y0, y1, y2))), H - 1)
        for py in range(ymin, ymax + 1):
            fy = py + 0.5
            for px in range(xmin, xmax + 1):
                fx = px + 0.5
                e0 = ((x1 - fx) * (y2 - fy) - (x2 - fx) * (y1 - fy)) * ia
                if e0 < -1e-7:
                    continue
                e1 = ((x2 - fx) * (y0 - fy) - (x0 - fx) * (y2 - fy)) * ia
                if e1 < -1e-7:
                    continue
                e2 = 1.0 - e0 - e1
                if e2 < -1e-7:
                    continue
                z = e0 * dz[i0] + e1 * dz[i1] + e2 * dz[i2]
                if z < zbuf[py, px]:
                    zbuf[py, px] = z


# ---------------- scene ----------------
def build_scene(palette, explode=None, hide=(), cap=None):
    parts = M.build()
    cap_hex = PALETTES[palette] if cap is None else COLORS[cap]
    texs = T.all_textures(cap_hex)
    tex_names = list(texs.keys())
    V, N, F, PF, TF = [], [], [], [], []
    mat_rows = []
    voff = 0
    for pi, p in enumerate(parts):
        if p["name"] in hide:
            continue
        mm = p["m"].to_mesh()
        verts = np.asarray(mm.vert_properties)[:, :3].astype(np.float64)
        tris = np.asarray(mm.tri_verts).astype(np.int64)
        tm = trimesh.Trimesh(verts, tris, process=False)
        tm = tm.smooth_shaded if p["mat"] != "metal" or True else tm
        v = np.asarray(tm.vertices, np.float64).copy()
        n = np.asarray(tm.vertex_normals, np.float64)
        f = np.asarray(tm.faces, np.int64)
        if explode and p["group"] in explode:
            v = v + np.asarray(explode[p["group"]], np.float64)
        fn = np.asarray(tm.face_normals)
        tid = np.full(len(f), -1, np.int64)
        if "tex" in p:
            key, facing = p["tex"]
            ok = fn[:, 1] * facing > 0.95
            tid[ok] = tex_names.index(key)
        col = PALETTES[palette] if p["color"] == "body" else (cap_hex if p["color"] == "cap" else COLORS[p["color"]])
        ks, sh, refl, em = MATS[p["mat"]]
        mat_rows.append((*hexlin(col), ks, sh, refl, em))
        V.append(v); N.append(n); F.append(f + voff)
        PF.append(np.full(len(f), len(mat_rows) - 1, np.int64)); TF.append(tid)
        voff += len(v)
    scene = dict(V=np.concatenate(V), N=np.concatenate(N), F=np.concatenate(F),
                 PF=np.concatenate(PF), TF=np.concatenate(TF), MAT=np.array(mat_rows, np.float64))
    tl = []
    for k in tex_names:
        arr, (x0, z1, sxm, szm), mirror = texs[k]
        tl.append((srgb2lin(arr).astype(np.float32), x0, z1, sxm, szm, mirror))
    scene["TEX"] = tl
    return scene


def camera(eye, target, fov_deg, W, H):
    eye = np.asarray(eye, np.float64)
    fwd = nrm(np.asarray(target) - eye)
    right = nrm(np.cross(fwd, [0, 0, 1]))
    up = np.cross(right, fwd)
    f_px = (H / 2) / math.tan(math.radians(fov_deg) / 2)
    return dict(eye=eye, fwd=fwd, right=right, up=up, f=f_px, W=W, H=H)


def project(cam, P):
    d = P - cam["eye"]
    xc = d @ cam["right"]; yc = d @ cam["up"]; zc = d @ cam["fwd"]
    iw = 1.0 / np.maximum(zc, 1e-6)
    sx = cam["W"] / 2 + xc * iw * cam["f"]
    sy = cam["H"] / 2 - yc * iw * cam["f"]
    iw[zc <= 1e-6] = -1
    return sx, sy, iw


def shadow_map(scene, ldir, res=3600):
    l = nrm(ldir)
    u = nrm(np.cross(l, [0, 0, 1]) if abs(l[2]) < 0.99 else np.cross(l, [1, 0, 0]))
    v = np.cross(l, u)
    P = scene["V"]
    pu, pv = P @ u, P @ v
    # include ground footprint area
    g = np.array([[x, y, GZ] for x in (-80, 260) for y in (-90, 160)])
    gu, gv = g @ u, g @ v
    umin, umax = min(pu.min(), gu.min()), max(pu.max(), gu.max())
    vmin, vmax = min(pv.min(), gv.min()), max(pv.max(), gv.max())
    s = res / max(umax - umin, vmax - vmin)
    sx = (pu - umin) * s
    sy = (vmax - pv) * s
    dz = -(P @ l)
    zb = np.full((res, res), np.inf, np.float64)
    raster_depth(sx, sy, dz, scene["F"], res, res, zb)
    return dict(l=l, u=u, v=v, umin=umin, vmax=vmax, s=s, zb=zb, res=res)


def shadow_lookup(sm, P, bias=0.35):
    sx = (P @ sm["u"] - sm["umin"]) * sm["s"]
    sy = (sm["vmax"] - P @ sm["v"]) * sm["s"]
    d = -(P @ sm["l"]) - bias
    lit = np.zeros(len(P), np.float64)
    k = 0
    for ox in (-1.5, 0, 1.5):
        for oy in (-1.5, 0, 1.5):
            ix = np.clip((sx + ox).astype(np.int64), 0, sm["res"] - 1)
            iy = np.clip((sy + oy).astype(np.int64), 0, sm["res"] - 1)
            lit += (d <= sm["zb"][iy, ix])
            k += 1
    return lit / k


def sample_tex(tex, P):
    arr, x0, z1, sxm, szm, mirror = tex
    h, w = arr.shape[:2]
    u = ((x0 - P[:, 0]) if mirror else (P[:, 0] - x0)) / sxm * w - 0.5
    v = (z1 - P[:, 2]) / szm * h - 0.5
    u0 = np.clip(np.floor(u).astype(np.int64), 0, w - 1); v0 = np.clip(np.floor(v).astype(np.int64), 0, h - 1)
    u1 = np.clip(u0 + 1, 0, w - 1); v1 = np.clip(v0 + 1, 0, h - 1)
    fu = np.clip(u - u0, 0, 1)[:, None]; fv = np.clip(v - v0, 0, 1)[:, None]
    c = (arr[v0, u0] * (1 - fu) * (1 - fv) + arr[v0, u1] * fu * (1 - fv) + arr[v1, u0] * (1 - fu) * fv + arr[v1, u1] * fu * fv)
    return c


def env(r):
    # soft studio: dark-ish floor, bright large softbox above-front-left, gentle sky
    z = r[:, 2]
    floor = 0.55 * np.clip(-z * 4, 0, 1)
    sky = 0.30 + 0.45 * np.clip(z, 0, 1)
    base = np.where(z < 0, floor + (1 - np.clip(-z * 4, 0, 1)) * 0.22, sky)
    sb = np.clip((r @ nrm([-0.45, -0.55, 0.7]) - 0.80) / 0.12, 0, 1) ** 2 * 3.0
    side = np.clip((r @ nrm([0.85, -0.45, 0.05]) - 0.90) / 0.06, 0, 1) * 1.2
    return (base + sb + side)[:, None] * np.array([1.0, 0.98, 0.95])


def render(scene, cam, sm, ss=2, out=None):
    W, H = cam["W"] * ss, cam["H"] * ss
    c2 = dict(cam); c2["W"], c2["H"], c2["f"] = W, H, cam["f"] * ss
    sx, sy, iw = project(c2, scene["V"])
    zb = np.full((H, W), -1.0, np.float64)
    fid = np.full((H, W), -1, np.int64)
    b0 = np.zeros((H, W), np.float64); b1 = np.zeros((H, W), np.float64)
    raster(sx, sy, iw, scene["F"], W, H, zb, fid, b0, b1)

    bg = hexlin(BG).astype(np.float64)
    img = np.zeros((H, W, 3), np.float64)
    keyd = nrm([-0.42, -0.62, 0.78]); keyc = 1.05
    fill = nrm([0.88, -0.30, 0.30]); fillc = 0.30
    rim = nrm([0.35, 0.85, 0.55]); rimc = 0.50
    V, N, F, MAT = scene["V"], scene["N"], scene["F"], scene["MAT"]
    ys, xs = np.mgrid[0:H, 0:W]
    flat_f = fid.ravel(); hit = flat_f >= 0
    # rays for every pixel (for ground)
    dx = (xs.ravel() + 0.5 - W / 2) / c2["f"]; dy = -(ys.ravel() + 0.5 - H / 2) / c2["f"]
    rays = (c2["fwd"][None, :] + dx[:, None] * c2["right"][None, :] + dy[:, None] * c2["up"][None, :])
    rays /= np.linalg.norm(rays, axis=1)[:, None]
    out_rgb = np.tile(bg, (H * W, 1))
    # ---- ground ----
    gidx = np.where(~hit & (rays[:, 2] < -1e-4))[0]
    t = (GZ - c2["eye"][2]) / rays[gidx, 2]
    G = c2["eye"][None, :] + t[:, None] * rays[gidx]
    sh = shadow_lookup(sm, G, bias=0.2)
    ddx = np.maximum(np.maximum(-G[:, 0], G[:, 0] - M.L), 0); ddy = np.maximum(np.maximum(-G[:, 1], G[:, 1] - M.D), 0)
    cx = np.clip(G[:, 0], 0, M.L)
    ex = np.where(cx < M.XL, M.XL - cx, np.where(cx > M.XR, cx - M.XR, 0))
    hb = M.R - np.sqrt(np.clip(M.R ** 2 - ex ** 2, 0, None))
    gap = -GZ + hb
    eff = np.sqrt(ddx ** 2 + ddy ** 2 + gap ** 2)
    ao = 1 - 0.62 * np.exp(-eff / 9.0)
    shade = (0.70 + 0.30 * sh) * ao
    out_rgb[gidx] = bg[None, :] * shade[:, None]
    # ---- surfaces, in chunks ----
    hidx = np.where(hit)[0]
    CH = 400000
    for s0 in range(0, len(hidx), CH):
        idx = hidx[s0:s0 + CH]
        f = flat_f[idx]
        e0 = b0.ravel()[idx][:, None]; e1 = b1.ravel()[idx][:, None]; e2 = 1 - e0 - e1
        tri = F[f]
        P = e0 * V[tri[:, 0]] + e1 * V[tri[:, 1]] + e2 * V[tri[:, 2]]
        n = e0 * N[tri[:, 0]] + e1 * N[tri[:, 1]] + e2 * N[tri[:, 2]]
        n /= np.linalg.norm(n, axis=1)[:, None] + 1e-12
        vdir = c2["eye"][None, :] - P; vdir /= np.linalg.norm(vdir, axis=1)[:, None]
        flip = (n * vdir).sum(1) < 0
        n[flip] *= -1
        m = MAT[scene["PF"][f]]
        alb = m[:, 0:3].copy(); ks = m[:, 3:4]; shn = m[:, 4:5]; refl = m[:, 5:6]; em = m[:, 6:7]
        tid = scene["TF"][f]
        emis = np.zeros_like(alb)
        for k, tex in enumerate(scene["TEX"]):
            mk = tid == k
            if mk.any():
                c = sample_tex(tex, P[mk])
                alb[mk] = c
        # emissive surfaces carry their texture as light
        emis = alb * em
        nd = lambda L: np.clip(n @ L, 0, None)[:, None]
        shk = shadow_lookup(sm, P + n * 0.15)[:, None]
        hemi = (0.20 + 0.10 * n[:, 2:3]) * np.array([1.0, 0.98, 0.94])
        diff = hemi + keyc * nd(keyd) * shk + fillc * nd(fill) + rimc * nd(rim) * 0.6
        spec = np.zeros_like(alb)
        for L, c, s_ in ((keyd, keyc, shk), (fill, fillc, 1.0), (rim, rimc, 1.0)):
            hv = vdir + L[None, :]; hv /= np.linalg.norm(hv, axis=1)[:, None]
            spec += (c * np.clip((n * hv).sum(1), 0, 1)[:, None] ** shn) * s_
        r = 2 * (n * vdir).sum(1)[:, None] * n - vdir
        cosv = np.clip((n * vdir).sum(1), 0, 1)[:, None]
        fres = 0.04 + 0.96 * (1 - cosv) ** 5
        envc = env(r)
        isem = (em > 0.5)[:, 0]
        F0 = refl
        fr = F0 + (1 - F0) * (1 - cosv) ** 5 * np.clip(refl * 12, 0, 1)
        col = alb * diff + ks * spec + fr * envc
        col[isem] = emis[isem] + fr[isem] * envc[isem] + ks[isem] * spec[isem] * 0.4
        col = col + emis * (~isem)[:, None]
        out_rgb[idx] = col
    img = out_rgb.reshape(H, W, 3)
    srgb = (lin2srgb(img) * 255 + 0.5).astype(np.uint8)
    im = Image.fromarray(srgb)
    if ss > 1:
        im = im.resize((cam["W"], cam["H"]), Image.LANCZOS)
    if out:
        os.makedirs(os.path.dirname(out), exist_ok=True)
        im.save(out, quality=92)
    return im


def look(az_deg, el_deg, dist, target):
    a, e = math.radians(az_deg), math.radians(el_deg)
    d = np.array([math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)])
    return np.asarray(target) + d * dist


if __name__ == "__main__":
    import time
    view = sys.argv[1] if len(sys.argv) > 1 else "hero"
    pal = sys.argv[2] if len(sys.argv) > 2 else "terracotta"
    W, H = int(sys.argv[3]) if len(sys.argv) > 3 else 1200, int(sys.argv[4]) if len(sys.argv) > 4 else 800
    ss = int(sys.argv[5]) if len(sys.argv) > 5 else 2
    t0 = time.time()
    tgt = np.array([M.L / 2, M.D / 2, 42.0])
    explode = None
    hide = ()
    fov = float(sys.argv[6]) if len(sys.argv) > 6 else 19
    cap = None
    if view.endswith("_2tone"):
        cap = "cream"; view = view[:-6]
    if view == "hero":
        cam = camera(look(-34, 17, 560, tgt), tgt, fov, W, H)
    elif view == "side":
        cam = camera(look(90, 5, 1400, tgt), tgt, fov, W, H)
    elif view == "front":
        cam = camera(look(0, 4, 900, tgt), tgt, 15, W, H)
    elif view == "back":
        cam = camera(look(142, 20, 560, tgt), tgt, fov, W, H)
    elif view == "exploded":
        explode = {"rings": (0, -150, 0), "panel": (0, -122, 0), "needle": (0, -98, 0), "cart": (0, -82, 0),
                   "screen": (0, -54, 0), "oled": (0, -54, 0), "sensor": (0, -54, 0), "servo": (0, -24, 0),
                   "knobs": (0, 0, 36), "switches": (0, 0, 16), "back_e": (0, 46, 0), "back": (0, 96, 0),
                   "feet": (0, 0, -18), "base_e": (0, 10, -62)}
        az = float(sys.argv[7]) if len(sys.argv) > 7 else -40
        dist = float(sys.argv[8]) if len(sys.argv) > 8 else 900
        tgt = np.array([M.L / 2, M.D / 2 - 14, 46.0])
        cam = camera(look(az, 20, dist, tgt), tgt, fov, W, H)
    scene = build_scene(pal, explode, hide, cap)
    sm = shadow_map(scene, [-0.42, -0.62, 0.78])
    render(scene, cam, sm, ss, out=os.path.join(os.path.dirname(os.path.abspath(__file__)), "out", f"r_{view}{'_2tone' if cap else ''}_{pal}.jpg"))
    print(view, pal, "tris", len(scene["F"]), "time", round(time.time() - t0, 1))
