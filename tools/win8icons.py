"""win8icons.py - ApexOS 2012's and ApexOS Touch's icons, drawn in the manner of Windows 8's desktop icons (its own
drawings, not Windows 8's): seen straight on rather than turned, cleaner and a little flatter than Vista's, with soft
gradients, crisp light edges and only a faint shadow.

Redrawn here: the folders (a manila folder face on, its back with a tab at the left, white paper inside, the front
open at the right), the user folders (the folder with what's in it showing, or a mark in front), the computer (a
silver-framed screen with a tower behind it), the Garbage Bin (clear glass with a silver rim and a blue swirl),
the Command Prompt (a black window in a light frame), documents and text files. The rest are vistaicons.py's, so
every name still has an icon.
"""
import numpy as np
from PIL import Image, ImageFilter
import vistaicons, xpicons
from vistaicons import Pen, _page, _glossy_disc
from xpicons import WHITE, mix, light

# the Windows 8 manila: a warm, pale yellow, lighter at the top
FRONT = ((255, 236, 160), (240, 202, 96))
BACK = ((238, 204, 110), (214, 170, 66))
EDGE = (200, 160, 70)


def faint(im):
    """Windows 8's shadow: short and faint, just below"""
    N = im.size[0]
    a = im.split()[3].filter(ImageFilter.GaussianBlur(N / 48 * 1.0))
    sh = Image.new('RGBA', im.size, (0, 0, 0, 0))
    off = int(round(N / 48 * 0.9))
    sh.paste(Image.new('RGBA', im.size, (20, 20, 30, 255)), (0, off), a.point(lambda v: int(v * 0.28)))
    sh.alpha_composite(im)
    return sh


def _folder(p, inside=None, front_alpha=255):
    """face on: the back with its tab, the paper, the front panel open towards the right"""
    p.poly([(4, 8), (16, 8), (19, 11), (42, 11), (42, 40), (4, 40)], BACK[0], BACK[1], EDGE)
    if inside: inside(p)
    else:
        p.rect(8, 13, 38, 34, WHITE, (236, 238, 242), (196, 200, 208))
        p.rect(10, 15.5, 39.5, 36, (252, 252, 252), (232, 234, 240), (196, 200, 208))
    # the front: full height at the left, leaning back to the right, so the folder looks open
    p.poly([(4, 21), (37, 18), (46, 20.5), (42, 42), (4, 42)], FRONT[0], FRONT[1], EDGE, 95, front_alpha)
    p.poly([(4, 21), (37, 18), (46, 20.5), (45.6, 22.4), (37, 20), (4, 23)], WHITE, WHITE, None, 90, 120)   # its lit top edge


def folder(N, inside=None):
    p = Pen(N)
    _folder(p, inside)
    return p.im


def _emblem(N, draw, inside=None):
    p = Pen(N)
    _folder(p, inside)
    draw(p)
    return p.im


def f_documents(N):
    def inside(p):
        _page(p, 9, 5, 22, 28, 6, 6)
        _page(p, 15, 8, 22, 28, 6, 6, tint=(90, 130, 200))
    return folder(N, inside)


def f_pictures(N):
    def inside(p):
        p.rect(8, 6, 40, 32, WHITE, (236, 238, 242), (180, 186, 196))
        p.rect(10, 8, 38, 29, (90, 170, 240), (200, 232, 255), None)
        p.poly([(10, 29), (18, 18), (25, 25), (30, 20), (38, 29)], (90, 180, 80), (40, 120, 40), None)
    return folder(N, inside)


def f_music(N):
    def e(p):
        p.ellipse(26, 33, 34, 40, (80, 160, 240), (20, 90, 200))
        p.ellipse(36, 30, 44, 37, (80, 160, 240), (20, 90, 200))
        p.poly([(32, 36), (34, 36), (34, 22), (44, 19), (44, 33), (42, 33), (42, 23), (34, 25.5), (34, 37)], (80, 160, 240), (20, 90, 200))
    return _emblem(N, e)


def f_videos(N):
    def e(p):
        p.rrect(24, 26, 45, 41, 1.2, (60, 64, 72), (24, 26, 30))
        for k in range(5):
            p.rect(25.5 + k * 4, 27, 27.5 + k * 4, 28.5, (230, 230, 230), None, None)
            p.rect(25.5 + k * 4, 38.5, 27.5 + k * 4, 40, (230, 230, 230), None, None)
        p.rect(26, 30, 43, 37, (70, 160, 240), (20, 80, 190), None)
    return _emblem(N, e)


def f_desktop(N):
    def e(p):
        p.rect(20, 22, 46, 39, (210, 214, 222), (160, 166, 178), (120, 126, 138))
        p.rect(21.5, 23.5, 44.5, 37.5, (40, 120, 230), (10, 50, 150), None)
        p.poly([(21.5, 33), (44.5, 25), (44.5, 28), (21.5, 37.5)], (120, 200, 255), (60, 150, 240), None, 0, 120)
    return _emblem(N, e)


def f_downloads(N):
    def e(p):
        p.ellipse(27, 25, 45, 43, (90, 200, 90), (30, 140, 40))
        p.poly([(33.5, 28.5), (38.5, 28.5), (38.5, 34), (41.5, 34), (36, 40), (30.5, 34), (33.5, 34)], WHITE, (236, 244, 236), None)
    return _emblem(N, e)


def f_options(N):
    def e(p):
        xpicons._gear(p, 36, 33, 9, (170, 176, 190))
    return _emblem(N, e)


def zipf(N):
    def e(p):
        for k in range(8):
            p.rect(22.5, 19 + k * 2.7, 25.5, 20.4 + k * 2.7, (150, 156, 170), None, None)
        p.rrect(21, 40, 27, 45, 1, (226, 230, 238), (150, 158, 172))
    return _emblem(N, e)


def _screen(p, x0, y0, x1, y1):
    """a flat screen in a silver frame: a blue picture with a sweep of light"""
    p.rect(x0, y0, x1, y1, (236, 238, 242), (180, 186, 196), (130, 136, 148))
    sx0, sy0, sx1, sy1 = x0 + 1.8, y0 + 1.8, x1 - 1.8, y1 - 1.8
    p.rect(sx0, sy0, sx1, sy1, (30, 110, 230), (8, 40, 140), None)
    w, h = sx1 - sx0, sy1 - sy0
    p.poly([(sx0, sy0 + h * 0.7), (sx1, sy0 + h * 0.15), (sx1, sy0 + h * 0.45), (sx0, sy1)], (110, 190, 255), (50, 140, 240), None, 0, 110)


def computer(N):
    p = Pen(N)
    p.rect(4, 10, 15, 40, (220, 224, 230), (150, 156, 168), (120, 126, 138))     # the tower, behind
    p.rect(6, 13, 13, 14.5, (120, 126, 138), None, None)
    p.ellipse(8.5, 34, 10.5, 36, (110, 220, 110), (40, 160, 40), None)
    p.poly([(28, 34), (32, 34), (33.5, 39), (26.5, 39)], (200, 204, 212), (150, 156, 168))
    p.rect(20, 39, 40, 41.5, (230, 232, 238), (170, 176, 188))
    _screen(p, 11, 8, 46, 35)
    return p.im


def display(N):
    p = Pen(N)
    p.poly([(22, 35), (26, 35), (27.5, 40), (20.5, 40)], (200, 204, 212), (150, 156, 168))
    p.rect(13, 40, 35, 42.5, (230, 232, 238), (170, 176, 188))
    _screen(p, 3, 8, 45, 36)
    return p.im


def garbage(N, full=False):
    """the Garbage Bin: clear glass, slightly tapered, a silver rim, a blue swirl on the front"""
    p = Pen(N)
    p.poly([(10, 11), (38, 11), (35, 44), (13, 44)], (226, 236, 248), (176, 196, 222), (150, 170, 200), 90, 150)
    for k in range(6):
        p.line([(13.5 + k * 4.2, 13), (15.5 + k * 3.4, 42.5)], (190, 208, 232), 0.45)
    if full:
        _page(p, 15, 4, 14, 14, 3, 2)
        p.poly([(22, 2), (34, 5), (31, 14), (19, 12)], (255, 252, 232), (232, 226, 200), (180, 176, 160))
    p.arc(17, 20, 31, 34, 200, 470, (40, 130, 230), 2.2)                        # the swirl (ApexOS's own mark)
    p.poly([(29.5, 21), (33.5, 23.5), (29, 26)], (40, 130, 230), None, None)
    p.rrect(8.5, 8, 39.5, 13, 2, (246, 248, 250), (186, 192, 204), (140, 146, 160))
    p.poly([(11, 13), (20, 13), (18, 44), (14, 44)], WHITE, WHITE, None, 90, 70)   # light down the glass
    return p.im


def cmd(N):
    p = Pen(N)
    p.rect(3, 7, 45, 41, (232, 234, 238), (196, 200, 208), (140, 146, 158))
    p.rect(5, 11, 43, 39, (12, 12, 12), (24, 24, 28), None)
    p.text(7.5, 14, 'C:\\_', (210, 210, 210), 1.0)
    return p.im


def document(N, lines=True):
    p = Pen(N)
    _page(p, 9, 3, 30, 41, 8, 9 if lines else 0, tint=(150, 160, 175))
    return p.im


REDRAWN = dict(vistaicons.REDRAWN)
REDRAWN.update({
    'PC': computer, 'FOLDER': folder, 'FDOCS': f_documents, 'FDESK': f_desktop, 'FDOWN': f_downloads, 'FMUSIC': f_music,
    'FPICS': f_pictures, 'FVIDS': f_videos, 'FOLDOPT': f_options, 'ZIP': zipf, 'DISPLAY': display,
    'GARBAGE': garbage, 'GARBFULL': lambda N: garbage(N, True), 'CMD': cmd,
    'DOC': lambda N: document(N, False), 'TXT': document,
})
MINE = {'PC', 'FOLDER', 'FDOCS', 'FDESK', 'FDOWN', 'FMUSIC', 'FPICS', 'FVIDS', 'FOLDOPT', 'ZIP', 'DISPLAY', 'GARBAGE', 'GARBFULL',
        'CMD', 'DOC', 'TXT'}


def draw(name, size):
    if name in MINE:
        return faint(REDRAWN[name](max(192, size * 4)))
    return vistaicons.draw(name, size)


if __name__ == '__main__':
    import sys
    names = sorted(MINE)
    cols = 8
    sheet = Image.new('RGBA', (cols * 60, ((len(names) + cols - 1) // cols) * 60), (255, 255, 255, 255))
    for i, n in enumerate(names):
        im = draw(n, 48).resize((48, 48), Image.LANCZOS)
        sheet.alpha_composite(im, ((i % cols) * 60 + 6, (i // cols) * 60 + 6))
    sheet.resize((sheet.width * 2, sheet.height * 2), Image.LANCZOS).save(sys.argv[1] if len(sys.argv) > 1 else 'win8.png')
