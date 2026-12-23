#!/usr/bin/env python3
"""
mkstartpage.py - the header pictures of Apex Thundershock's start page, all drawn here (no photographs).

  2008   pure Frutiger Aero: a bright sky, the sun glowing through, glossy green hills, a lake of light,
         bubbles and water drops - "feels like home"
  2011   still Aero, with a touch of Metro: a clean sky-blue field, soft ribbons of light and a few
         flat squares of colour drifting through it

  python3 tools/mkstartpage.py 2008|2011 out.jpg
"""
import math
import os
import sys
import numpy as np
from PIL import Image

W, H = 1200, 300


def grid(w, h):
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    return x / w, y / h, x, y


def lerp(a, b, t):
    t = np.clip(t, 0, 1)[..., None]
    return np.array(a, np.float32) * (1 - t) + np.array(b, np.float32) * t


def screen(base, add):
    return 1 - (1 - base) * (1 - np.clip(add, 0, 1))


def over(base, col, a):
    a = np.clip(a, 0, 1)[..., None]
    return base * (1 - a) + np.array(col, np.float32) * a


def glow(X, Y, cx, cy, r, col, k=1.0):
    d2 = ((X - cx) ** 2 + (Y - cy) ** 2) / (r * r)
    return np.exp(-d2)[..., None] * np.array(col, np.float32) * k


def bubble(img, X, Y, cx, cy, r, tint=(0.85, 0.95, 1.0), a=0.6):
    """a glossy soap bubble: a clear body, a bright rim, a highlight up-left and a soft glint low-right"""
    d = np.sqrt((X - cx) ** 2 + (Y - cy) ** 2)
    inside = np.clip(r - d, 0, 1.5) / 1.5
    rim = np.exp(-((d - r * 0.93) / (r * 0.09 + 0.8)) ** 2) * inside
    body = inside * 0.10
    hl = np.exp(-(((X - (cx - r * 0.38)) ** 2) / (r * 0.30) ** 2 + ((Y - (cy - r * 0.42)) ** 2) / (r * 0.18) ** 2))
    gl = np.exp(-(((X - (cx + r * 0.35)) ** 2 + (Y - (cy + r * 0.45)) ** 2) / (r * 0.16) ** 2)) * 0.5
    img = screen(img, (rim * 0.75 + body + hl * 0.9 + gl)[..., None] * np.array(tint, np.float32) * a)
    return img


def hills(u, base, amp, f, ph):
    return base - amp * (0.6 * np.sin(u * f * math.pi + ph) + 0.4 * np.sin(u * f * 2.3 * math.pi + ph * 1.7))


def aero2008():
    rng = np.random.default_rng(2008)
    U, V, X, Y = grid(W, H)
    # the sky: deep azure at the top to a bright aqua at the horizon
    img = lerp((0.05, 0.38, 0.80), (0.55, 0.88, 1.0), V ** 0.9)
    # the sun, up on the right, and its haze
    img = screen(img, glow(X, Y, W * 0.80, H * 0.18, W * 0.30, (0.65, 0.85, 1.0), 0.6))
    img = screen(img, glow(X, Y, W * 0.80, H * 0.18, W * 0.07, (1.0, 1.0, 0.92), 1.0))
    # sun rays
    ang = np.arctan2(Y - H * 0.18, X - W * 0.80)
    rays = (np.sin(ang * 14) * 0.5 + 0.5) ** 6 * np.exp(-((X - W * 0.80) ** 2 + (Y - H * 0.18) ** 2) / (W * 0.35) ** 2)
    img = screen(img, rays[..., None] * np.array([1.0, 1.0, 0.95]) * 0.25)
    # soft clouds
    for cx, cy, sx, sy in [(0.18, 0.22, 0.16, 0.06), (0.30, 0.16, 0.10, 0.05), (0.55, 0.30, 0.14, 0.045), (0.62, 0.12, 0.08, 0.035)]:
        c = np.exp(-(((U - cx) / sx) ** 2 + ((V - cy) / sy) ** 2))
        img = screen(img, c[..., None] * np.array([1, 1, 1]) * 0.55)
    # the hills: three, back to front, each glossy along its crest
    u = np.linspace(0, 1, W, dtype=np.float32)
    layers = [(0.60, 0.12, 1.3, 0.4, (0.40, 0.74, 0.36), (0.22, 0.54, 0.22)),
              (0.72, 0.13, 1.0, 2.1, (0.45, 0.82, 0.24), (0.18, 0.55, 0.12)),
              (0.86, 0.10, 0.8, 4.2, (0.58, 0.90, 0.26), (0.22, 0.62, 0.12))]
    for base, amp, f, ph, lit, dark in layers:
        crest = hills(u, base, amp, f, ph)[None, :]
        m = V >= crest
        depth = np.clip((V - crest) / 0.25, 0, 1)
        col = lerp(lit, dark, depth)
        img = np.where(m[..., None], col, img)
        # the gloss: a bright band just under the crest, as if wet with sunlight
        gl = np.exp(-((V - crest - 0.018) / 0.012) ** 2) * m
        img = screen(img, gl[..., None] * np.array([0.85, 1.0, 0.70]) * 0.55)
    # a lake of light on the left, between the hills
    lake = np.exp(-(((U - 0.22) / 0.20) ** 2 + ((V - 0.86) / 0.035) ** 2))
    img = screen(img, lake[..., None] * np.array([0.6, 0.95, 1.0]) * 0.8)
    # a ribbon of aqua light sweeping over everything
    path = 0.55 + 0.18 * np.sin(U * 3.2 + 0.6) - 0.10 * U
    rib = np.exp(-((V - path) * H / 7) ** 2) + 0.35 * np.exp(-((V - path) * H / 26) ** 2)
    fade = np.clip(np.sin(U * math.pi), 0, 1)
    img = screen(img, (rib * fade)[..., None] * np.array([0.75, 1.0, 0.95]) * 0.55)
    # bubbles and water drops
    for _ in range(16):
        cx, cy = rng.uniform(0.05, 0.95) * W, rng.uniform(0.08, 0.75) * H
        r = rng.uniform(8, 34)
        img = bubble(img, X, Y, cx, cy, r, a=rng.uniform(0.45, 0.8))
    for _ in range(40):
        cx, cy, r = rng.uniform(0, W), rng.uniform(0, H * 0.9), rng.uniform(1.2, 3.0)
        img = screen(img, glow(X, Y, cx, cy, r, (1, 1, 1), 0.8))
    # a light vignette, and a white glow along the very bottom so the page flows on from it
    vg = 1 - 0.18 * (((U - 0.5) / 0.7) ** 2)
    img = img * vg[..., None]
    return img


def metro2011():
    rng = np.random.default_rng(2011)
    U, V, X, Y = grid(W, H)
    img = lerp((0.02, 0.33, 0.68), (0.22, 0.60, 0.90), V)
    img = screen(img, glow(X, Y, W * 0.30, H * 0.55, W * 0.35, (0.25, 0.55, 0.85), 0.7))
    img = screen(img, glow(X, Y, W * 0.30, H * 0.50, W * 0.09, (0.80, 0.92, 1.0), 0.5))
    # ribbons of light, as ApexOS 2012's own picture has
    for a, f, ph, wd, col, k in [(0.20, 2.4, 0.3, 5, (1, 1, 1), 0.55), (0.16, 2.8, 1.4, 12, (0.6, 0.85, 1.0), 0.5),
                                 (0.22, 2.1, 2.2, 3, (0.85, 1.0, 0.85), 0.45), (0.12, 3.3, 0.9, 30, (0.40, 0.70, 1.0), 0.35)]:
        path = 0.62 + a * np.sin(U * f + ph) - 0.15 * U
        rib = np.exp(-((V - path) * H / wd) ** 2) + 0.3 * np.exp(-((V - path) * H / (wd * 4)) ** 2)
        fade = np.clip(np.sin(np.clip(U * 1.05, 0, 1) * math.pi) * 1.3, 0, 1)
        img = screen(img, (rib * fade)[..., None] * np.array(col, np.float32) * k)
    # Metro: a tidy grid of flat tiles on the right, some missing, fading out toward the left
    cols = [(0.0, 0.64, 0.0), (0.18, 0.54, 0.94), (1.0, 0.62, 0.0), (0.73, 0.11, 0.28), (0.38, 0.24, 0.73), (0.0, 0.67, 0.66)]
    size, gap = 46, 8
    for r in range(5):
        for c in range(9):
            if rng.random() < 0.35: continue
            x0 = W - (c + 1) * (size + gap) - 20
            y0 = 22 + r * (size + gap)
            span = 2 if rng.random() < 0.15 and c > 0 else 1
            x0 -= (span - 1) * (size + gap)
            w = span * size + (span - 1) * gap
            fade = max(0.0, 1.0 - c / 9.0)
            m = (X >= x0) & (X < x0 + w) & (Y >= y0) & (Y < y0 + size)
            img = over(img, cols[rng.integers(len(cols))], m * (0.85 * fade))
    # small white bokeh
    for _ in range(30):
        cx, cy, r = rng.uniform(0, W), rng.uniform(0, H), rng.uniform(2, 7)
        d = np.sqrt((X - cx) ** 2 + (Y - cy) ** 2)
        img = screen(img, (np.clip(r - d, 0, 1.2) / 1.2 * 0.18)[..., None] * np.array([1, 1, 1]))
    return img


if __name__ == '__main__':
    which, out = sys.argv[1], sys.argv[2]
    img = aero2008() if which == '2008' else metro2011()
    Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)).save(out, 'JPEG', quality=88, optimize=True)


# ---------------------------------------------------------------- ApexOS 2012: Windows 8-style Metro start page
BG2012 = (0x1d, 0x2c, 0x7a)                  # the page's indigo, as the Start screen's background

TILES2012 = {                                # icon name -> the tile's colour (browser.c's StartPage uses the same)
    'NEWS': (0x2d, 0x89, 0xef), 'REF': (0x00, 0xa3, 0x00), 'RADIO': (0xda, 0x53, 0x2c), 'BOOKS': (0x60, 0x3c, 0xba),
    'TECH': (0x00, 0xab, 0xa9), 'SIMPLE': (0xb9, 0x1d, 0x47), 'OLD': (0x1e, 0x71, 0x45), 'FIND': (0xe3, 0x8f, 0x00),
    'FIRST': (0x2b, 0x57, 0x97), 'TIPS': (0x9f, 0x00, 0xa7), 'HELLO': (0x00, 0x7a, 0xcc),
}


def _icon(name, size=48):
    """a white Metro glyph on the tile's colour (opaque, so it sits flush on the tile)"""
    import cairocffi as cairo
    s = cairo.ImageSurface(cairo.FORMAT_RGB24, size, size)
    c = cairo.Context(s)
    r, g, b = TILES2012[name]
    c.set_source_rgb(r / 255, g / 255, b / 255); c.paint()
    c.scale(size / 48, size / 48)
    c.set_source_rgb(1, 1, 1); c.set_line_width(2.6); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_ROUND)
    if name == 'NEWS':                       # a folded paper: a picture block and lines
        c.rectangle(6, 9, 36, 30); c.stroke()
        c.rectangle(11, 14, 11, 10); c.fill()
        for y in (16, 21): c.move_to(26, y); c.line_to(37, y)
        for y in (29, 34): c.move_to(11, y); c.line_to(37, y)
        c.stroke()
    elif name == 'REF':                      # three books on a shelf, one leaning
        c.rectangle(8, 12, 7, 28); c.rectangle(17, 8, 7, 32); c.stroke()
        c.save(); c.translate(31, 40); c.rotate(-0.28); c.rectangle(0, -29, 7, 29); c.restore(); c.stroke()
        c.move_to(5, 41); c.line_to(43, 41); c.stroke()
    elif name == 'RADIO':                    # a mast sending waves
        c.arc(24, 20, 3, 0, 6.3); c.fill()
        c.move_to(24, 23); c.line_to(18, 41); c.move_to(24, 23); c.line_to(30, 41); c.move_to(20, 35); c.line_to(28, 35); c.stroke()
        for rr in (9, 15):
            c.arc(24, 20, rr, -2.5, -0.64); c.stroke()
    elif name == 'BOOKS':                    # an open book
        c.move_to(24, 14); c.curve_to(18, 10, 10, 10, 5, 12); c.line_to(5, 37); c.curve_to(10, 35, 18, 35, 24, 39)
        c.curve_to(30, 35, 38, 35, 43, 37); c.line_to(43, 12); c.curve_to(38, 10, 30, 10, 24, 14); c.close_path(); c.stroke()
        c.move_to(24, 14); c.line_to(24, 39); c.stroke()
    elif name == 'TECH':                     # a chip with its pins
        c.rectangle(14, 14, 20, 20); c.stroke(); c.rectangle(19, 19, 10, 10); c.fill()
        for k in (19, 24, 29):
            c.move_to(k, 8); c.line_to(k, 14); c.move_to(k, 34); c.line_to(k, 40)
            c.move_to(8, k); c.line_to(14, k); c.move_to(34, k); c.line_to(40, k)
        c.stroke()
    elif name == 'SIMPLE':                   # a globe
        c.arc(24, 24, 16, 0, 6.3); c.stroke()
        c.save(); c.translate(24, 24); c.scale(0.45, 1); c.arc(0, 0, 16, 0, 6.3); c.restore(); c.stroke()
        c.move_to(8, 24); c.line_to(40, 24); c.move_to(11, 16); c.line_to(37, 16); c.move_to(11, 32); c.line_to(37, 32); c.stroke()
    elif name == 'OLD':                      # a little all-in-one computer of the old days
        c.rectangle(11, 6, 26, 32); c.stroke(); c.rectangle(15, 10, 18, 14); c.fill()
        c.move_to(27, 31); c.line_to(32, 31); c.move_to(11, 38); c.line_to(9, 42); c.line_to(39, 42); c.line_to(37, 38); c.stroke()
    elif name == 'FIND':                     # a magnifier
        c.set_line_width(3.2); c.arc(21, 21, 11, 0, 6.3); c.stroke()
        c.set_line_width(5); c.move_to(29, 29); c.line_to(40, 40); c.stroke()
    elif name == 'FIRST':                    # a page with its corner folded and a link
        c.move_to(11, 6); c.line_to(29, 6); c.line_to(37, 14); c.line_to(37, 42); c.line_to(11, 42); c.close_path(); c.stroke()
        c.move_to(29, 6); c.line_to(29, 14); c.line_to(37, 14); c.stroke()
        c.move_to(16, 22); c.line_to(32, 22); c.move_to(16, 28); c.line_to(32, 28); c.move_to(16, 34); c.line_to(26, 34); c.stroke()
    elif name == 'TIPS':                     # a light bulb
        c.arc(24, 19, 11, 2.6, 0.54); c.line_to(29, 32); c.line_to(19, 32); c.close_path(); c.stroke()
        c.move_to(19, 36); c.line_to(29, 36); c.move_to(20, 40); c.line_to(28, 40); c.stroke()
    elif name == 'HELLO':                    # ApexOS's mark, in white
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import mklogo
        for poly, rgb in mklogo.parts(48, 0.12, 0.10, 0.76):
            c.move_to(*poly[0])
            for p in poly[1:]: c.line_to(*p)
            c.close_path(); c.fill()
    s.flush()
    a = np.frombuffer(s.get_data(), np.uint8).reshape(size, s.get_stride() // 4, 4)[:, :size, :3][..., ::-1]
    return Image.fromarray(a.copy())


def metro2012_head(w=1600, h=150):
    """the band behind "Start": the page's indigo with a few thin sweeping lines, like the Start screen's own art"""
    import cairocffi as cairo
    s = cairo.ImageSurface(cairo.FORMAT_RGB24, w, h)
    c = cairo.Context(s)
    c.set_source_rgb(*[v / 255 for v in BG2012]); c.paint()
    for i, (y0, y1, a, lw) in enumerate([(150, 20, 0.10, 2), (160, 40, 0.07, 6), (170, 70, 0.05, 14), (140, -10, 0.08, 1.5)]):
        c.set_source_rgba(1, 1, 1, a); c.set_line_width(lw)
        c.move_to(w * 0.45, y0); c.curve_to(w * 0.65, y0 - 30, w * 0.80, y1 + 40, w + 20, y1); c.stroke()
    s.flush()
    a = np.frombuffer(s.get_data(), np.uint8).reshape(h, s.get_stride() // 4, 4)[:, :w, :3][..., ::-1]
    return Image.fromarray(a.copy())


def metro2012(web):
    """ApexOS 2012's start page pictures: TSHOME.JPG and a TSI<name>.PNG icon for each tile, into the WEB folder"""
    metro2012_head().save(os.path.join(web, 'TSHOME.JPG'), quality=94)
    for n in TILES2012:
        _icon(n).save(os.path.join(web, 'TSI%s.PNG' % n))
