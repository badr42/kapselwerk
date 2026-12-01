"""Textures for the capsule renders, each mapped by planar projection in world mm."""
import os
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont
import concept_model_v1 as M

FD = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fonts") + os.sep


def font(name, px):
    return ImageFont.truetype(FD + name, int(round(px)))


def hexrgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def spaced_text(draw, cx, cy, text, fnt, fill, spacing):
    widths = [draw.textlength(ch, font=fnt) for ch in text]
    total = sum(widths) + spacing * (len(text) - 1)
    x = cx - total / 2
    for ch, w in zip(text, widths):
        draw.text((x, cy), ch, font=fnt, fill=fill, anchor="lm")
        x += w + spacing


def panel_tex():
    """Front panel: black with cream trim band, wordmark, OLED frame line, orbit logo."""
    x0, x1, z0, z1 = 6.0, 170.0, 6.0, 84.0
    ppm = 20
    W, Hh = int((x1 - x0) * ppm), int((z1 - z0) * ppm)
    xs = x0 + (np.arange(W) + 0.5) / ppm
    zs = z1 - (np.arange(Hh) + 0.5) / ppm
    X, Z = np.meshgrid(xs, zs)
    # distance to the stadium spine
    px = np.clip(X, M.XL, M.XR)
    d = np.hypot(X - px, Z - M.ZC)
    rp = M.R - M.LIP_IN
    img = np.zeros((Hh, W, 3), np.float32)
    black = np.array(hexrgb("#121314"), np.float32)
    cream = np.array(hexrgb("#E9E1CA"), np.float32)
    img[:] = black
    t = np.clip((d - (rp - M.TRIM_W)) * ppm, 0, 1)[..., None]
    img = img * (1 - t) + cream * t
    im = Image.fromarray(img.astype(np.uint8))
    dr = ImageDraw.Draw(im)

    def P(x, z):
        return ((x - x0) * ppm, (z1 - z) * ppm)

    # OLED frame line
    ox, oz = M.OLED_C
    fw, fh = 27.2, 12.0
    a = P(ox - fw / 2, oz + fh / 2)
    b = P(ox + fw / 2, oz - fh / 2)
    dr.rounded_rectangle([a, b], radius=1.6 * ppm, outline=(70, 70, 72), width=int(0.3 * ppm))
    # wordmark above the OLED
    wx, wz = M.WORD_C
    spaced_text(dr, *P(wx, wz - 1.0), "KAPSELWERK", font("Inter-SemiBold.otf", 2.55 * ppm), tuple(int(c) for c in cream), 0.32 * ppm)
    # orbit logo: tilted ellipse + planet, the star sits on the orbit (sensor window)
    lx, lz = M.LOGO_C
    pts = []
    for i in range(361):
        t_ = math.radians(i)
        ex, ez = 6.2 * math.cos(t_), 2.2 * math.sin(t_)
        ang = math.radians(14)
        rx = ex * math.cos(ang) - ez * math.sin(ang)
        rz = ex * math.sin(ang) + ez * math.cos(ang)
        pts.append(P(lx + rx, lz + rz))
    dr.line(pts, fill=tuple(int(c) for c in cream), width=int(0.32 * ppm))
    cx, cz = P(lx - 0.8, lz - 0.2)
    r = 1.35 * ppm
    dr.ellipse([cx - r, cz - r, cx + r, cz + r], fill=tuple(int(c) for c in cream))
    # four-point star outline around the eye
    ex, ez = M.EYE
    sx, sz = P(ex, ez)
    s = 2.4 * ppm
    w = 0.55 * ppm
    star = [(sx, sz - s), (sx + w, sz - w), (sx + s, sz), (sx + w, sz + w), (sx, sz + s), (sx - w, sz + w), (sx - s, sz), (sx - w, sz - w)]
    dr.polygon(star, fill=(232, 89, 26))
    rr = 1.25 * ppm
    dr.ellipse([sx - rr, sz - rr, sx + rr, sz + rr], fill=(20, 20, 22))
    return np.asarray(im), (x0, z1, x1 - x0, z1 - z0), False


def screen_tex():
    d_mm = 56.1
    ppm = 22
    S = int(d_mm * ppm)
    im = Image.new("RGB", (S, S), (3, 3, 4))
    dr = ImageDraw.Draw(im)
    c = S / 2
    ra = 52.9 / 2 * ppm
    # day-progress ring
    rr = 24.6 * ppm
    w = int(0.55 * ppm)
    dr.ellipse([c - rr, c - rr, c + rr, c + rr], outline=(34, 32, 30), width=w)
    frac = (22 * 60 + 34) / 1440
    dr.arc([c - rr, c - rr, c + rr, c + rr], start=-90, end=-90 + 360 * frac, fill=(232, 89, 26), width=w)
    # tip dot
    ang = math.radians(-90 + 360 * frac)
    tx, ty = c + rr * math.cos(ang), c + rr * math.sin(ang)
    dr.ellipse([tx - 1.0 * ppm, ty - 1.0 * ppm, tx + 1.0 * ppm, ty + 1.0 * ppm], fill=(255, 140, 70))
    spaced_text(dr, c, c - 10.5 * ppm, "THU 26 NOV", font("Inter-Medium.otf", 3.0 * ppm), (176, 170, 158), 0.45 * ppm)
    dr.text((c, c + 0.6 * ppm), "22:34", font=font("Inter-ExtraLight.otf", 15.5 * ppm), fill=(245, 240, 230), anchor="mm")
    spaced_text(dr, c, c + 11.2 * ppm, "FAJR  04:58", font("Inter-Medium.otf", 2.5 * ppm), (232, 89, 26), 0.4 * ppm)
    arr = np.asarray(im).astype(np.float32)
    yy, xx = np.mgrid[0:S, 0:S]
    rad = np.hypot(xx + 0.5 - c, yy + 0.5 - c)
    arr[rad > ra] = (3, 3, 4)
    x0 = M.SCR_C[0] - d_mm / 2
    z1 = M.SCR_C[1] + d_mm / 2
    return arr.astype(np.uint8), (x0, z1, d_mm, d_mm), False


def dial_tex():
    """Universal 0-100 dial for the fixed gauge face (works for most metrics)."""
    d_mm = 44.0
    ppm = 30
    S = int(d_mm * ppm)
    im = Image.new("RGB", (S, S), hexrgb("#F2EAD3"))
    dr = ImageDraw.Draw(im)
    c = S / 2
    ink = (40, 36, 30)
    for v in range(0, 101, 5):
        a = math.radians(-60 + 120 * v / 100)
        major = v % 10 == 0
        r0 = (13.6 if major else 14.8) * ppm
        r1 = 16.2 * ppm
        dr.line([(c + r0 * math.sin(a), c - r0 * math.cos(a)), (c + r1 * math.sin(a), c - r1 * math.cos(a))],
                fill=ink, width=int((0.34 if major else 0.2) * ppm))
    rr = 16.3 * ppm
    dr.arc([c - rr, c - rr, c + rr, c + rr], start=-90 - 61, end=-90 + 61, fill=ink, width=int(0.16 * ppm))
    f = font("Inter-Medium.otf", 2.3 * ppm)
    for v in range(0, 101, 20):
        a = math.radians(-60 + 120 * v / 100)
        r = 11.2 * ppm
        dr.text((c + r * math.sin(a), c - r * math.cos(a)), str(v), font=f, fill=ink, anchor="mm")
    arr = np.asarray(im)
    x0 = M.GAU_C[0] - d_mm / 2
    z1 = M.GAU_C[1] + d_mm / 2
    return arr, (x0, z1, d_mm, d_mm), False


def oled_tex():
    # glass 30 x 11.5 mm, lit area 22.38 x 5.58 (128 x 32)
    gw, gh = 30.0, 11.5
    ppm = 48
    W, Hh = int(gw * ppm), int(gh * ppm)
    base = np.zeros((Hh, W, 3), np.float32)
    base[:] = (8, 9, 11)
    bm = Image.new("1", (128, 32), 0)
    d = ImageDraw.Draw(bm)
    d.fontmode = "1"
    # cloud icon
    for (cx, cy, r) in ((9, 19, 5), (16, 14, 7), (24, 18, 6)):
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=1)
    d.rectangle([9, 18, 25, 24], fill=1)
    d.text((36, 16), "21.6°C", font=ImageFont.truetype(FD + "Inter-SemiBold.otf", 25), fill=1, anchor="lm")
    px = np.asarray(bm, dtype=np.float32)
    pitch = 22.38 / 128
    lit = np.array((236, 244, 255), np.float32)
    xs = (np.arange(W) + 0.5) / ppm - (gw - 22.38) / 2
    zs = (np.arange(Hh) + 0.5) / ppm - (gh - 5.58) / 2
    X, Z = np.meshgrid(xs, zs)
    ix = np.floor(X / pitch).astype(int)
    iz = np.floor(Z / pitch).astype(int)
    inside = (ix >= 0) & (ix < 128) & (iz >= 0) & (iz < 32)
    fx = X / pitch - ix
    fz = Z / pitch - iz
    cell = (fx > 0.08) & (fx < 0.92) & (fz > 0.08) & (fz < 0.92)
    on = np.zeros_like(X, bool)
    on[inside] = px[iz[inside], ix[inside]] > 0
    m = on & cell
    base[m] = lit
    x0 = M.OLED_C[0] - gw / 2
    z1 = M.ZC + gh / 2
    return base.astype(np.uint8), (x0, z1, gw, gh), False


def back_tex(body_hex):
    x0, x1, z0, z1 = 4.6, 171.4, 4.6, 85.4
    ppm = 14
    W, Hh = int((x1 - x0) * ppm), int((z1 - z0) * ppm)
    body = hexrgb(body_hex)
    im = Image.new("RGB", (W, Hh), body)
    dr = ImageDraw.Draw(im)
    dark = tuple(int(c * 0.62) for c in body)

    def P(x, z):  # mirrored: seen from the back, x grows to the left
        return ((x1 - x) * ppm, (z1 - z) * ppm)

    spaced_text(dr, *P(91.0, 45.0), "KAPSELWERK", font("Inter-SemiBold.otf", 3.0 * ppm), dark, 0.5 * ppm)
    spaced_text(dr, *P(120.0, 38.6), "5 V  2 A", font("Inter-Medium.otf", 2.2 * ppm), dark, 0.35 * ppm)
    return np.asarray(im), (x1, z1, x1 - x0, z1 - z0), True


def all_textures(body_hex):
    return {"panel": panel_tex(), "screen": screen_tex(), "dial": dial_tex(), "oled": oled_tex(), "back": back_tex(body_hex)}


if __name__ == "__main__":
    t = all_textures("#A94E2B")
    os.makedirs(os.path.join(os.path.dirname(os.path.abspath(__file__)), "out"), exist_ok=True)
    for k, (a, m, mir) in t.items():
        Image.fromarray(a).save(os.path.join(os.path.dirname(os.path.abspath(__file__)), "out", f"tex_{k}.png"))
        print(k, a.shape, m, mir)
