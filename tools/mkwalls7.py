#!/usr/bin/env python3
"""
mkwalls7.py - ApexOS 2012's theme pictures, all drawn here (no photographs, no one else's art).

  LUMEN     the ApexOS 2012 theme: deep blue, ribbons of light sweeping across, a glow in the middle
  PEAKS     Landscapes: mountains at dawn above a still lake
  LEAVES    Nature: green leaves against soft out-of-focus light
  SKYLINE   Architecture: glass towers against an evening sky
  DUNES     Scenes: sand dunes under a warm sunset
  PETALS    Characters: bright, playful bubbles and petals
  LOGON     the Welcome screen's background (mkassets.py saves it as WEB/LOGON.JPG)

  python3 tools/mkwalls7.py assets/wallpapers      writes <NAME>.jpg at 1920x1200
"""
import math
import os
import sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

W, H = 1920, 1200
Y, X = np.mgrid[0:H, 0:W].astype(np.float32)
U, V = X / W, Y / H


def save(img, out):
    Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8), 'RGB').save(out, 'JPEG', quality=90, optimize=True)


def lerp(a, b, t):
    t = np.clip(t, 0, 1)[..., None]
    return np.array(a, np.float32) * (1 - t) + np.array(b, np.float32) * t


def grad_v(stops, v=V):
    img = np.zeros((H, W, 3), np.float32) + np.array(stops[0][1], np.float32)
    for (a0, c0), (a1, c1) in zip(stops, stops[1:]):
        t = np.clip((v - a0) / max(a1 - a0, 1e-6), 0, 1)
        t = t * t * (3 - 2 * t)
        m = (v >= a0)[..., None]
        img = np.where(m, lerp(c0, c1, t), img)
    return img


def screen(base, add):
    return 1 - (1 - base) * (1 - np.clip(add, 0, 1))


def over(base, color, alpha):
    a = np.clip(alpha, 0, 1)[..., None]
    return base * (1 - a) + np.array(color, np.float32) * a


def glow(cx, cy, r, color, k=1.0):
    d2 = ((X - cx * W) ** 2 + (Y - cy * H) ** 2) / (r * W) ** 2
    return np.exp(-d2)[..., None] * np.array(color, np.float32) * k


def ribbon(path, width, color, k=1.0, soft=1.0):
    """a band of light along y = path(u) (in 0..1 of the height), bright at its spine"""
    c = path(U)
    d = (V - c) * H
    core = np.exp(-(d / (width * 0.35)) ** 2)
    halo = np.exp(-(d / (width * 1.6 * soft)) ** 2) * 0.35
    return (core + halo)[..., None] * np.array(color, np.float32) * k


def bokeh(rng, n, rmin, rmax, colors, alpha, region=(0, 1, 0, 1)):
    acc = np.zeros((H, W, 3), np.float32)
    for _ in range(n):
        cx = rng.uniform(region[0], region[1]) * W
        cy = rng.uniform(region[2], region[3]) * H
        r = rng.uniform(rmin, rmax)
        x0, x1, y0, y1 = int(max(0, cx - r - 3)), int(min(W, cx + r + 3)), int(max(0, cy - r - 3)), int(min(H, cy + r + 3))
        if x0 >= x1 or y0 >= y1: continue
        d = np.sqrt((X[y0:y1, x0:x1] - cx) ** 2 + (Y[y0:y1, x0:x1] - cy) ** 2)
        disc = np.clip(r - d, 0, 1.5) / 1.5
        rim = np.exp(-((d - r * 0.92) / (r * 0.08 + 1)) ** 2) * 0.5
        a = (disc * 0.55 + rim * disc) * alpha * rng.uniform(0.4, 1.0)
        acc[y0:y1, x0:x1] += a[..., None] * np.array(colors[rng.integers(len(colors))], np.float32)
    return acc


def lumen():
    """the ApexOS 2012 picture: deep blue, a bright heart of light a little left of the middle,
    and curved ribbons of light in white, sky blue, green and a touch of amber sweeping through it"""
    rng = np.random.default_rng(2011)
    img = grad_v([(0, (0.02, 0.17, 0.42)), (0.55, (0.05, 0.36, 0.70)), (1, (0.01, 0.10, 0.30))])
    img += glow(0.46, 0.5, 0.42, (0.10, 0.32, 0.55))
    img = screen(img, glow(0.46, 0.48, 0.18, (0.45, 0.72, 1.0), 0.7))
    img = screen(img, glow(0.46, 0.48, 0.05, (0.9, 0.97, 1.0), 0.6))
    bands = [
        (lambda u: 0.52 + 0.20 * np.sin((u - 0.10) * 2.6) - 0.10 * u, 26, (0.75, 0.92, 1.0), 0.9),
        (lambda u: 0.60 + 0.16 * np.sin((u + 0.30) * 2.9) - 0.12 * u, 14, (0.55, 0.95, 0.55), 0.7),
        (lambda u: 0.44 + 0.22 * np.sin((u - 0.25) * 2.3), 10, (1.0, 0.82, 0.38), 0.55),
        (lambda u: 0.66 + 0.10 * np.sin((u - 0.05) * 3.4) - 0.08 * u, 40, (0.35, 0.65, 1.0), 0.6),
        (lambda u: 0.36 + 0.18 * np.sin((u + 0.05) * 2.1) + 0.06 * u, 7, (1.0, 1.0, 1.0), 0.6),
    ]
    for path, wdt, col, k in bands:
        # fade each ribbon in from the left and out on the right, brightest where it crosses the glow
        fade = np.clip(np.sin(np.clip(U * 1.1, 0, 1) * math.pi), 0, 1)[..., None]
        img = screen(img, ribbon(path, wdt, col, k) * fade)
    img = screen(img, bokeh(rng, 60, 4, 22, [(0.7, 0.9, 1.0), (1, 1, 1), (0.6, 1.0, 0.7)], 0.35, (0.1, 0.9, 0.2, 0.85)))
    # a vignette
    vg = 1 - 0.45 * (((U - 0.48) / 0.75) ** 2 + ((V - 0.5) / 0.8) ** 2)
    return img * np.clip(vg, 0.4, 1)[..., None]


def ridge(rng, base, amp, octaves, seed_shift=0.0):
    u = np.linspace(0, 1, W, dtype=np.float32)
    h = np.zeros(W, np.float32) + base
    a, f = amp, 2.0
    for _ in range(octaves):
        ph = rng.uniform(0, 2 * math.pi)
        h += a * np.sin(u * f * math.pi + ph + seed_shift)
        h += a * 0.5 * np.abs(np.sin(u * f * 1.7 * math.pi + ph * 1.3))
        a *= 0.5; f *= 2.1
    return h


def peaks():
    rng = np.random.default_rng(7)
    sky = grad_v([(0, (0.10, 0.20, 0.45)), (0.35, (0.55, 0.55, 0.75)), (0.52, (1.0, 0.75, 0.55)), (0.6, (1.0, 0.86, 0.70))])
    sky = screen(sky, glow(0.62, 0.55, 0.12, (1.0, 0.85, 0.6), 0.8))
    img = sky.copy()
    horizon = 0.62
    layers = [((0.36, 0.36, 0.52), 0.40, 0.10, 0.0), ((0.25, 0.27, 0.42), 0.47, 0.08, 1.0), ((0.13, 0.16, 0.28), 0.54, 0.06, 2.0)]
    for col, base, amp, sh in layers:
        h = ridge(rng, base, amp, 5, sh)
        m = (V >= h[None, :]) & (V < horizon)
        haze = np.clip((horizon - V) / 0.3, 0, 1)
        c = lerp(col, (0.9, 0.75, 0.7), (1 - haze) * 0.35)
        img = np.where(m[..., None], c, img)
    # the lake: the sky and hills mirrored, darker and rippled
    lake = V >= horizon
    my = np.clip((2 * horizon - V) * H, 0, H - 1).astype(np.int32)
    ripple = (np.sin(Y * 0.9 + np.sin(X * 0.01) * 3) * 2.5 * (V - horizon) * 8).astype(np.int32)
    mx = np.clip(X.astype(np.int32) + ripple, 0, W - 1)
    refl = img[my, mx] * 0.72 + np.array([0.0, 0.02, 0.06])
    img = np.where(lake[..., None], refl, img)
    img = screen(img, np.exp(-((V - horizon) * H / 3) ** 2)[..., None] * np.array([0.8, 0.6, 0.4]) * 0.5)
    return img


def leaves():
    rng = np.random.default_rng(31)
    img = grad_v([(0, (0.06, 0.20, 0.08)), (0.5, (0.18, 0.40, 0.12)), (1, (0.04, 0.14, 0.05))])
    img = screen(img, bokeh(rng, 90, 18, 70, [(0.9, 1.0, 0.6), (0.6, 0.9, 0.4), (1.0, 0.95, 0.7)], 0.35))
    img = gaussian_filter(img, (6, 6, 0))
    img = screen(img, glow(0.8, 0.15, 0.35, (0.9, 1.0, 0.7), 0.5))
    # a few big leaves: an ellipse each with a midrib and veins, lit from the top right
    for cx, cy, L, Wd, ang, col in [(0.30, 0.62, 0.55, 0.17, -0.5, (0.30, 0.62, 0.12)), (0.58, 0.78, 0.45, 0.14, 0.3, (0.24, 0.52, 0.10)),
                                    (0.18, 0.30, 0.32, 0.10, -1.1, (0.40, 0.70, 0.18)), (0.72, 0.40, 0.30, 0.09, 0.9, (0.34, 0.66, 0.14))]:
        ca, sa = math.cos(ang), math.sin(ang)
        dx, dy = (X - cx * W) / W, (Y - cy * H) / W
        a = dx * ca + dy * sa
        b = -dx * sa + dy * ca
        t = np.clip(a / (L / 2), -1, 1)
        half = (Wd / 2) * np.sqrt(np.clip(1 - t * t, 0, 1)) * (1 - 0.25 * t)
        inside = (np.abs(a) < L / 2) & (np.abs(b) < half)
        shade = 0.75 + 0.35 * (b / np.maximum(half, 1e-6)) * -1 * 0.5 + 0.2 * (t + 1) / 2
        leaf = np.array(col, np.float32) * np.clip(shade, 0.4, 1.3)[..., None]
        rib = np.abs(b) < 0.0016
        vein = (np.abs(np.sin((a - np.abs(b) * 1.4) * 70)) < 0.06) & inside
        leaf = np.where((rib | vein)[..., None], leaf * 1.35 + 0.05, leaf)
        edge = np.clip((half - np.abs(b)) * W / 2, 0, 1)
        img = img * (1 - (inside * edge)[..., None]) + leaf * (inside * edge)[..., None]
    img = screen(img, bokeh(rng, 25, 6, 16, [(1, 1, 0.85)], 0.4))
    return img


def skyline():
    rng = np.random.default_rng(99)
    img = grad_v([(0, (0.05, 0.08, 0.25)), (0.45, (0.30, 0.25, 0.55)), (0.72, (0.95, 0.55, 0.40)), (0.85, (1.0, 0.78, 0.55))])
    img = screen(img, glow(0.5, 0.8, 0.25, (1.0, 0.6, 0.3), 0.5))
    ground = 0.86
    x = 0
    towers = []
    while x < W:
        w = int(rng.uniform(50, 150)); top = rng.uniform(0.22, 0.62)
        towers.append((x, w, top)); x += w + int(rng.uniform(-10, 18))
    rng.shuffle(towers)
    for i, (x0, w, top) in enumerate(sorted(towers, key=lambda t: -t[2])):
        x1 = min(W, x0 + w)
        y0 = int(top * H); y1 = int(ground * H)
        depth = (top - 0.22) / 0.4
        body = lerp((0.10, 0.14, 0.30), (0.25, 0.25, 0.45), np.full((y1 - y0, x1 - x0), depth))
        # glass: a vertical gradient catching the sunset, and the lit windows in a grid
        g = np.linspace(0, 1, y1 - y0, dtype=np.float32)[:, None, None]
        body = body + (1 - g) * np.array([0.10, 0.08, 0.12]) + g * np.array([0.25, 0.12, 0.05])
        yy, xx = np.mgrid[0:y1 - y0, 0:x1 - x0]
        win = ((yy % 16) < 7) & ((xx % 14) < 6)
        cells = rng.random(((y1 - y0) // 16 + 1, (x1 - x0) // 14 + 1)) < 0.18
        lit = win & cells[yy // 16, xx // 14]
        body = np.where((win & ~lit)[..., None], body * 0.8, body)
        body = np.where(lit[..., None], np.array([1.0, 0.85, 0.55]), body)
        body[:, :2] += 0.08
        img[y0:y1, x0:x1] = body
    img[int(ground * H):] = grad_v([(0, (0.05, 0.05, 0.10)), (1, (0.02, 0.02, 0.05))])[int(ground * H):]
    return img


def dunes():
    rng = np.random.default_rng(5)
    img = grad_v([(0, (0.25, 0.35, 0.65)), (0.4, (0.85, 0.60, 0.50)), (0.55, (1.0, 0.75, 0.45))])
    img = screen(img, glow(0.30, 0.48, 0.07, (1.0, 0.95, 0.75), 1.0))
    img = screen(img, glow(0.30, 0.48, 0.30, (1.0, 0.6, 0.3), 0.4))
    for i, (base, amp, lit, dark) in enumerate([(0.52, 0.05, (0.92, 0.62, 0.36), (0.62, 0.36, 0.22)),
                                                (0.62, 0.07, (0.95, 0.66, 0.38), (0.55, 0.30, 0.18)),
                                                (0.76, 0.09, (1.0, 0.72, 0.42), (0.45, 0.24, 0.14))]):
        u = np.linspace(0, 1, W, dtype=np.float32)
        ph = rng.uniform(0, 6)
        crest = base + amp * np.sin(u * 3.1 + ph) + amp * 0.4 * np.sin(u * 7.3 + ph * 2)
        slope = np.gradient(crest)
        m = V >= crest[None, :]
        shade = np.clip(0.5 - slope[None, :] * W * 1.6 + (V - crest[None, :]) * 2.5, 0, 1)
        col = lerp(lit, dark, shade)
        ripples = 0.04 * np.sin((V - crest[None, :]) * H * 0.25 + U * 30)
        col = col * (1 + ripples[..., None] * (V > crest[None, :] + 0.02)[..., None])
        img = np.where(m[..., None], col, img)
    return img


def petals():
    rng = np.random.default_rng(12)
    img = grad_v([(0, (0.98, 0.82, 0.30)), (1, (0.98, 0.45, 0.25))])
    img = screen(img, glow(0.5, 0.4, 0.5, (1.0, 1.0, 0.8), 0.4))
    colors = [(0.95, 0.20, 0.45), (0.20, 0.65, 0.95), (0.40, 0.85, 0.30), (0.65, 0.35, 0.90), (1.0, 1.0, 1.0)]
    for _ in range(70):
        cx, cy = rng.uniform(0, W), rng.uniform(0, H)
        r = rng.uniform(20, 140)
        col = np.array(colors[rng.integers(len(colors))], np.float32)
        x0, x1, y0, y1 = int(max(0, cx - r)), int(min(W, cx + r)), int(max(0, cy - r)), int(min(H, cy + r))
        if x0 >= x1 or y0 >= y1: continue
        dx, dy = X[y0:y1, x0:x1] - cx, Y[y0:y1, x0:x1] - cy
        d = np.sqrt(dx * dx + dy * dy)
        k = rng.integers(0, 3)
        if k == 0:      # a glossy bubble
            a = np.clip(r - d, 0, 1) * 0.55
            hl = np.exp(-(((dx + r * 0.35) ** 2 + (dy + r * 0.4) ** 2) / (r * 0.25) ** 2)) * 0.8
            c = col[None, None] * (0.75 + 0.25 * (1 - d / r))[..., None] + hl[..., None]
        else:           # a five-petal flower
            ang = np.arctan2(dy, dx)
            rr = r * (0.55 + 0.45 * np.abs(np.cos(ang * 2.5 + k)))
            a = np.clip(rr - d, 0, 1) * 0.85
            c = col[None, None] * (0.7 + 0.3 * d / r)[..., None]
            centre = d < r * 0.18
            c = np.where(centre[..., None], np.array([1.0, 0.85, 0.2]), c)
        img[y0:y1, x0:x1] = img[y0:y1, x0:x1] * (1 - a[..., None]) + np.clip(c, 0, 1) * a[..., None]
    return img


def logon():
    """ApexOS 2012's Welcome screen: brighter and calmer than 2008's - an even sky blue that deepens
    toward the edges, a soft pool of light where the account picture sits, and a few long arcs of
    light sweeping up from the lower left, with a sprinkling of tiny sparkles along them"""
    rng = np.random.default_rng(611)
    img = grad_v([(0, (0.03, 0.22, 0.48)), (0.5, (0.09, 0.40, 0.72)), (1, (0.02, 0.18, 0.42))])
    img = screen(img, glow(0.5, 0.44, 0.30, (0.20, 0.45, 0.70), 0.7))
    img = screen(img, glow(0.5, 0.42, 0.10, (0.45, 0.70, 0.95), 0.35))
    bands = [(lambda u: 0.86 - 0.16 * np.sin(u * math.pi * 0.9) + 0.04 * u, 16, (0.70, 0.90, 1.0), 0.55),
             (lambda u: 0.89 - 0.15 * np.sin(u * math.pi * 0.85) + 0.05 * u, 6, (1.0, 1.0, 1.0), 0.45),
             (lambda u: 0.93 - 0.12 * np.sin((u - 0.1) * math.pi * 0.9), 40, (0.40, 0.72, 1.0), 0.35),
             (lambda u: 0.80 - 0.10 * np.sin((u + 0.2) * math.pi * 0.8) + 0.12 * u, 4, (0.75, 0.92, 1.0), 0.35)]
    for path, wdt, col, k in bands:
        fade = np.clip(np.sin(np.clip(U * 1.05, 0, 1) * math.pi) * 1.3, 0, 1)[..., None]
        img = screen(img, ribbon(path, wdt, col, k) * fade)
    img = screen(img, bokeh(rng, 60, 2, 8, [(0.8, 0.95, 1.0), (1, 1, 1)], 0.4, (0.0, 1.0, 0.62, 0.98)))
    vg = 1 - 0.5 * (((U - 0.5) / 0.8) ** 2 + ((V - 0.45) / 0.9) ** 2)
    img = img * np.clip(vg, 0.45, 1)[..., None]
    img += rng.uniform(-0.5, 0.5, img.shape).astype(np.float32) / 255
    return img


ALL = {'LUMEN': lumen, 'PEAKS': peaks, 'LEAVES': leaves, 'SKYLINE': skyline, 'DUNES': dunes, 'PETALS': petals, 'LOGON': logon}

if __name__ == '__main__':
    out = sys.argv[1] if len(sys.argv) > 1 else 'assets/wallpapers'
    names = sys.argv[2:] or list(ALL)
    os.makedirs(out, exist_ok=True)
    for n in names:
        save(ALL[n](), os.path.join(out, n + '.jpg'))
        print(n)
