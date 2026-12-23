#!/usr/bin/env python3
"""
mkwalls8.py - ApexOS 2012's theme pictures, all drawn here (no photographs, no one else's art).
ApexOS 2012 sits between ApexOS 2011 and Apex Touch: the same desktop, with a Metro update. Its
default picture is a bright blue sky of light; the other five are Metro - flat shapes, crisp edges,
solid colours, no gloss.

  LIGHT     the ApexOS 2012 theme: saturated blue, thin threads of light curving across it, a glow
            low on the right and a little paper bird resting in it
  FLATPEAK  Landscapes: flat, faceted mountains in layers against a banded dawn
  FLATLEAF  Nature: big flat leaves, each in two tones, on spring green
  FLATCITY  Architecture: a skyline of flat towers and lit squares against a magenta dusk
  FLATDUNE  Scenes: sunset dunes in flat bands of orange and plum
  FLATPLAY  Characters: bright circles, squares and petals tumbling across teal
  LOCK      the lock screen's picture (saved as WEB/LOGON.JPG by mkassets.py)

  python3 tools/mkwalls8.py assets/wallpapers [NAME ...]     writes <NAME>.jpg at 1920x1200
"""
import math
import os
import sys
import numpy as np
import cairocffi as cairo
from PIL import Image

W, H = 1920, 1200


def surface():
    s = cairo.ImageSurface(cairo.FORMAT_RGB24, W, H)
    return s, cairo.Context(s)


def to_image(s):
    buf = np.frombuffer(s.get_data(), np.uint8).reshape(H, s.get_stride() // 4, 4)[:, :W]
    return Image.fromarray(buf[:, :, [2, 1, 0]].copy(), 'RGB')


def rgb(h):
    h = h.lstrip('#')
    return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4))


def vgrad(c, stops, x0=0, y0=0, x1=0, y1=H):
    g = cairo.LinearGradient(x0, y0, x1, y1)
    for at, col in stops:
        g.add_color_stop_rgb(at, *rgb(col))
    c.set_source(g)
    c.paint()


def radial(c, x, y, r, col, a0, a1=0.0):
    g = cairo.RadialGradient(x, y, 0, x, y, r)
    g.add_color_stop_rgba(0, *rgb(col), a0)
    g.add_color_stop_rgba(1, *rgb(col), a1)
    c.set_source(g)
    c.paint()


def poly(c, pts, col, a=1.0):
    c.move_to(*pts[0])
    for p in pts[1:]:
        c.line_to(*p)
    c.close_path()
    c.set_source_rgba(*rgb(col), a)
    c.fill()


# ------------------------------------------------------------------ the default: threads of light
def current():
    rng = np.random.default_rng(2012)
    s, c = surface()
    vgrad(c, [(0, '#0b4fb0'), (0.55, '#1a86dc'), (1, '#2aa6ee')], 0, 0, W * 0.4, H)
    radial(c, W * 0.80, H * 0.68, W * 0.55, '#7fdcff', 0.65)
    radial(c, W * 0.80, H * 0.68, W * 0.16, '#ffffff', 0.85)
    radial(c, W * 0.15, H * 0.10, W * 0.45, '#0a3f99', 0.5)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    # long threads of light: families of gentle curves sweeping from the upper left down through the glow,
    # each family a few near-parallel strands, as light caught on fine wire
    fams = [((-0.10, 0.05), (0.35, 0.10), (0.65, 0.55), (1.10, 0.95), '#ffffff', 6),
            ((-0.10, 0.30), (0.30, 0.25), (0.62, 0.70), (1.10, 0.62), '#9fe6ff', 5),
            ((0.10, -0.10), (0.30, 0.40), (0.70, 0.62), (1.05, 0.30), '#b8ff6a', 4),
            ((-0.10, 0.75), (0.40, 0.55), (0.70, 0.70), (1.10, 0.80), '#d9f6ff', 4),
            ((0.40, -0.10), (0.55, 0.30), (0.78, 0.60), (0.90, 1.10), '#b8ff6a', 3)]
    for (p0, p1, p2, p3, col, n) in fams:
        for k in range(n):
            d = (k - n / 2) * 0.012
            jitter = lambda p: (p[0] * W + rng.normal(0, 8), (p[1] + d * rng.uniform(0.6, 1.4)) * H)
            q0, q1, q2, q3 = jitter(p0), jitter(p1), jitter(p2), jitter(p3)
            width = rng.uniform(0.8, 2.2) * (1.5 if col == '#b8ff6a' else 1)
            for w_mul, a in ((8, 0.035), (3, 0.10), (1, rng.uniform(0.35, 0.75))):
                c.move_to(*q0)
                c.curve_to(*q1, *q2, *q3)
                c.set_line_width(width * w_mul)
                c.set_source_rgba(*rgb(col), a)
                c.stroke()
    # a soft sweep of light up from the lower left
    c.move_to(-50, H * 0.95)
    c.curve_to(W * 0.35, H * 0.75, W * 0.6, H * 0.85, W * 1.05, H * 0.45)
    c.set_line_width(90)
    c.set_source_rgba(1, 1, 1, 0.05)
    c.stroke()
    # tiny sparkles
    for _ in range(40):
        x, y, r = rng.uniform(0.45, 1.0) * W, rng.uniform(0.35, 1.0) * H, rng.uniform(1.2, 4.0)
        radial(c, x, y, r * 4, '#ffffff', rng.uniform(0.3, 0.8))
    # a little paper bird in the glow: two flat folded wings and a body, lime and white
    bx, by, k = W * 0.80, H * 0.62, 1.0
    poly(c, [(bx - 46 * k, by - 30 * k), (bx, by + 6 * k), (bx - 8 * k, by + 22 * k)], '#c6ff62', 0.95)
    poly(c, [(bx + 40 * k, by - 40 * k), (bx, by + 6 * k), (bx + 6 * k, by + 20 * k)], '#e7ff9e', 0.95)
    poly(c, [(bx - 8 * k, by + 22 * k), (bx + 6 * k, by + 20 * k), (bx + 34 * k, by + 34 * k)], '#8fe23a', 0.95)
    poly(c, [(bx + 34 * k, by + 34 * k), (bx + 52 * k, by + 26 * k), (bx + 40 * k, by + 40 * k)], '#ffffff', 0.9)
    return to_image(s)


# ------------------------------------------------------------------ Landscapes: faceted mountains
def flatpeak():
    rng = np.random.default_rng(81)
    s, c = surface()
    bands = ['#2b2a6b', '#433d8b', '#6a4fa3', '#a15fa8', '#e0779b', '#ff9f80', '#ffc98a']
    for i, col in enumerate(bands):                  # a dawn in flat bands
        c.rectangle(0, i * H * 0.09, W, H * 0.09 + 1)
        c.set_source_rgb(*rgb(col))
        c.fill()
    c.rectangle(0, len(bands) * H * 0.09, W, H)
    c.set_source_rgb(*rgb('#ffe0a8'))
    c.fill()
    c.arc(W * 0.66, H * 0.56, 90, 0, 2 * math.pi)
    c.set_source_rgb(*rgb('#fff4d6'))
    c.fill()
    layers = [(0.52, 0.30, ['#5b4b9a', '#4a3d86']), (0.62, 0.26, ['#3d3478', '#322a66']),
              (0.74, 0.22, ['#2a2558', '#221d4a']), (0.88, 0.14, ['#191638', '#14112e'])]
    for base, amp, (lit, dark) in layers:
        x = -100
        while x < W + 100:
            w = rng.uniform(220, 420)
            top = (base - amp * rng.uniform(0.4, 1.0)) * H
            peak_x = x + w * rng.uniform(0.35, 0.65)
            poly(c, [(x, base * H + 40), (peak_x, top), (peak_x, H), (x, H)], lit)
            poly(c, [(peak_x, top), (x + w, base * H + 40), (x + w, H), (peak_x, H)], dark)
            x += w * rng.uniform(0.55, 0.8)
        c.rectangle(0, base * H + 40, W, H)
        c.set_source_rgb(*rgb(dark))
        c.fill()
    return to_image(s)


# ------------------------------------------------------------------ Nature: flat leaves
def flatleaf():
    s, c = surface()
    vgrad(c, [(0, '#bff07a'), (1, '#7cc93c')])
    leaves = [(0.20, 0.72, 1100, -0.6, '#2f9e44', '#237a34'), (0.66, 0.86, 1250, 0.30, '#3fb34f', '#2c8a3b'),
              (0.84, 0.26, 900, 2.5, '#59c25a', '#3f9c44'), (0.42, 0.22, 760, -2.1, '#1f7d3a', '#18612d'),
              (0.02, 0.10, 620, 0.9, '#4fb85a', '#3a9446')]
    for cx, cy, L, ang, lit, dark in leaves:
        c.save()
        c.translate(cx * W, cy * H)
        c.rotate(ang)
        half = L / 2
        for side, col in ((-1, lit), (1, dark)):     # each half of the leaf its own flat tone
            c.move_to(-half, 0)
            c.curve_to(-half * 0.4, side * L * 0.34, half * 0.4, side * L * 0.30, half, 0)
            c.close_path()
            c.set_source_rgb(*rgb(col))
            c.fill()
        c.move_to(-half * 1.15, 0)                    # the stem and midrib
        c.line_to(half * 0.95, 0)
        c.set_line_width(5)
        c.set_source_rgba(*rgb('#e8ffc8'), 0.8)
        c.stroke()
        for k in range(-3, 4):                        # straight veins
            x = k * L * 0.12
            for side in (-1, 1):
                c.move_to(x, 0)
                c.line_to(x + L * 0.08, side * L * 0.13)
                c.set_line_width(3)
                c.set_source_rgba(*rgb('#e8ffc8'), 0.45)
                c.stroke()
        c.restore()
    return to_image(s)


# ------------------------------------------------------------------ Architecture: flat skyline
def flatcity():
    rng = np.random.default_rng(83)
    s, c = surface()
    vgrad(c, [(0, '#3a1460'), (0.55, '#a2236b'), (0.85, '#f0567a')])
    c.arc(W * 0.30, H * 0.62, 120, 0, 2 * math.pi)
    c.set_source_rgb(*rgb('#ffb3a1'))
    c.fill()
    for layer, (col, win, top0, top1) in enumerate([('#5b1d6e', '#ff8fb0', 0.28, 0.55), ('#3a1452', '#ffd27a', 0.35, 0.70),
                                                    ('#21093a', '#ffe9a8', 0.50, 0.82)]):
        x = -20
        while x < W:
            w = rng.uniform(70, 170)
            top = rng.uniform(top0, top1) * H
            c.rectangle(x, top, w, H - top)
            c.set_source_rgb(*rgb(col))
            c.fill()
            if rng.random() < 0.3:                    # a spire or a stepped crown
                poly(c, [(x + w * 0.3, top), (x + w * 0.5, top - rng.uniform(40, 120)), (x + w * 0.7, top)], col)
            for wy in np.arange(top + 18, H - 20, 26):
                for wx in np.arange(x + 10, x + w - 14, 20):
                    if rng.random() < 0.22:
                        c.rectangle(wx, wy, 10, 12)
                        c.set_source_rgba(*rgb(win), 0.9)
                        c.fill()
            x += w + rng.uniform(4, 24)
    return to_image(s)


# ------------------------------------------------------------------ Scenes: flat dunes
def flatdune():
    s, c = surface()
    vgrad(c, [(0, '#ff7a3d'), (0.45, '#ffb054'), (0.6, '#ffd88a')])
    c.arc(W * 0.5, H * 0.52, 150, 0, 2 * math.pi)
    c.set_source_rgb(*rgb('#fff3c4'))
    c.fill()
    cols = ['#e8783a', '#d15f33', '#b4472f', '#8f3530', '#6a2631', '#4a1b2e']
    for i, col in enumerate(cols):
        y = H * (0.50 + i * 0.09)
        ph = i * 1.7
        c.move_to(0, H)
        c.line_to(0, y)
        for k in range(0, 41):
            x = k * W / 40
            c.line_to(x, y - 60 * math.sin(x / W * 3.2 + ph) - 25 * math.sin(x / W * 7.1 + ph * 2))
        c.line_to(W, H)
        c.close_path()
        c.set_source_rgb(*rgb(col))
        c.fill()
    return to_image(s)


# ------------------------------------------------------------------ Characters: playful flat shapes
def flatplay():
    rng = np.random.default_rng(85)
    s, c = surface()
    vgrad(c, [(0, '#00a8a8'), (1, '#00838f')])
    cols = ['#ff5a5f', '#ffd23f', '#3ec46d', '#5b8def', '#b469e6', '#ff9a3c', '#ffffff']
    for _ in range(34):
        x, y, r = rng.uniform(0, W), rng.uniform(0, H), rng.uniform(30, 150)
        col = cols[rng.integers(len(cols))]
        kind = rng.integers(0, 3)
        c.save()
        c.translate(x, y)
        c.rotate(rng.uniform(0, math.pi))
        if kind == 0:
            c.arc(0, 0, r, 0, 2 * math.pi)
        elif kind == 1:
            c.rectangle(-r * 0.8, -r * 0.8, r * 1.6, r * 1.6)
        else:                                          # a five-petal flower
            for p in range(5):
                a = p * 2 * math.pi / 5
                c.arc(math.cos(a) * r * 0.55, math.sin(a) * r * 0.55, r * 0.45, 0, 2 * math.pi)
                c.new_sub_path()
        c.set_source_rgba(*rgb(col), rng.uniform(0.75, 1.0))
        c.fill()
        if kind == 2:
            c.arc(0, 0, r * 0.25, 0, 2 * math.pi)
            c.set_source_rgb(*rgb('#ffd23f' if col != '#ffd23f' else '#ff5a5f'))
            c.fill()
        c.restore()
    return to_image(s)


# ------------------------------------------------------------------ the lock screen
def lock():
    """a calm Metro picture for the lock screen: a deep teal-blue field folded into flat panes of light,
    so the big white clock in the lower left reads clearly over it"""
    rng = np.random.default_rng(612)
    s, c = surface()
    vgrad(c, [(0, '#063a6b'), (1, '#0b5f8f')], 0, 0, W, H)
    # large flat folded panes, like light through tall windows
    for i in range(9):
        x = rng.uniform(-0.2, 1.0) * W
        w = rng.uniform(0.08, 0.3) * W
        skew = rng.uniform(0.15, 0.45) * W
        poly(c, [(x, 0), (x + w, 0), (x + w + skew, H), (x + skew, H)], '#7fd3ff', rng.uniform(0.04, 0.12))
    radial(c, W * 0.75, H * 0.25, W * 0.5, '#5fc8ff', 0.35)
    # a band of darker blue along the bottom, where the clock sits
    g = cairo.LinearGradient(0, H * 0.55, 0, H)
    g.add_color_stop_rgba(0, 0, 0, 0, 0)
    g.add_color_stop_rgba(1, 0.0, 0.05, 0.15, 0.55)
    c.set_source(g)
    c.paint()
    return to_image(s)


ALL = {'LIGHT': current, 'FLATPEAK': flatpeak, 'FLATLEAF': flatleaf, 'FLATCITY': flatcity, 'FLATDUNE': flatdune,
       'FLATPLAY': flatplay, 'LOCK': lock}

if __name__ == '__main__':
    out = sys.argv[1] if len(sys.argv) > 1 else 'assets/wallpapers'
    names = sys.argv[2:] or [n for n in ALL if n != 'LOCK']
    os.makedirs(out, exist_ok=True)
    for n in names:
        ALL[n]().save(os.path.join(out, n + '.jpg'), 'JPEG', quality=90)
        print(n)
