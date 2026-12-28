"""ww_geom.py - where everything sits on the pages of Bowz, Flutez and Pluckz, in final screen pixels (1280 x 628).

Master copy: GreasyCratez-Handbook/shared/world/tools (python wpack.py copies it into the three plugins). Same places and sizes as
bz_geom.py (Bassz, Uprightz), so the whole string family feels alike. The painter (ww_paint.py), the Blender bake (ww_render.py) and the
skin (ww_skin.py) read this file and the plugin's own panel.py, so art, hardware and touch areas cannot drift apart.
"""
import math
import os

import panel

T = panel.THEME
W, H = 1280, 628
PPU = 100.0
TILT = 15.0
CT = math.cos(math.radians(TILT))
PANEL_Z = 0.42
CHEEK = 36
KNOB = (0.33, 0.37)               # skirt radius and height, in units (1 unit = PPU pixels)
CAP = 0.56
SWEEP = 270.0
HEADER_Y = 32
COL_TOP, COL_BOT = 64, 620
TAB_H = 26
ROW0, PITCH, CELL_H = 98, 129, 124
WIN_H = 42

PAGES = [t[0] for t in panel.TABS]

# ---- PLAY: eight pads for one hand, the instrument itself for the other, no knobs
PAD_FRAME = (44, COL_TOP, 352, COL_BOT)
PLAY_FRAME = (360, COL_TOP, 1236, COL_BOT)
STAGE = (374, 100, 1222, 604)              # 848 x 504: the close-up (shared/world); all of it is played by touch
PAD_X, PAD_Y, PAD_W, PAD_H, PAD_GAP = 56, 100, 138, 120, 8
HEAD_Y, HEAD_H = 2, 53

# ---- pages with a picture on the left, and the page where an instrument is chosen
LEFT_FRAME = (44, COL_TOP, 462, COL_BOT)
SCENE = (58, 98, 448, 548)                 # 390 x 450
CHOOSE_FRAME = (470, COL_TOP, 978, COL_BOT)
CARD = (482, 100, 115, 164, 8)             # first x, first y, width, height, gap: four across, three down


def has_scene(page):
    return page in panel.SCENES


def chooser(page):
    return getattr(panel, "CHOOSER", {}).get(page, [])


def columns_x(page):
    """(x of the first column, column width, gap)."""
    if chooser(page):
        return (986, 250, 8)
    return (470, 250, 8) if has_scene(page) else (44, 292, 8)


def cell_rect(page, c, r):
    x0, w, gap = columns_x(page)
    x = x0 + (w + gap) * c
    return (x + 5, ROW0 + PITCH * r, x + w - 5, ROW0 + PITCH * r + CELL_H)


def parts(cell):
    x0, y0, x1, y1 = cell
    return dict(knob=(x0 + 50, y0 + 66), name=(x0 + 104, y0 + 36), window=(x0 + 100, y0 + 56, x1 - 9, y0 + 56 + WIN_H))


def columns(page):
    x0, w, gap = columns_x(page)
    return [(cap, (x0 + (w + gap) * c, COL_TOP, x0 + (w + gap) * c + w, COL_BOT), [(i, cell_rect(page, c, r)) for r, i in enumerate(ids)])
            for c, (cap, ids) in enumerate(panel.pages.get(page, []))]


def short(i, page=""):
    pid, name = panel.params[i][:2]
    return (panel.SHORT.get(pid, name)).upper()


def cells(page):
    return [(i, q, short(i, page)) for _, _, col in columns(page) for i, q in col]


# ---- keys: name -> dict(box, kind, pid, number, group, label, picture)
def keys(page):
    out = {}
    if page == "PLAY":
        for k, (label, pid, number, group, pic, span) in enumerate(panel.PADS):
            x, y = PAD_X + (PAD_W + PAD_GAP) * (k % 2), PAD_Y + (PAD_H + PAD_GAP) * (k // 2)
            out["pad%d" % (k + 1)] = dict(box=(x, y, PAD_W * span + PAD_GAP * (span - 1), PAD_H), kind="pad", pid=pid, number=number, group=group, label=label, picture=pic)
        x = panel.HEAD_X
        for k, (label, pid, number, group, w) in enumerate(panel.HEAD):
            out["head%d" % (k + 1)] = dict(box=(x, HEAD_Y, w, HEAD_H), kind="a", pid=pid, number=number, group=group, label=label, picture=None)
            x += w + 4
    for k, (label, pid, number, group, pic) in enumerate(chooser(page)):
        x, y, w, h, gap = CARD
        out["card%d" % (k + 1)] = dict(box=(x + (w + gap) * (k % 4), y + (h + gap) * (k // 4), w, h), kind="pad", pid=pid, number=number, group=group, label=label, picture=pic)
    return out


def cap(box):
    x, y, w, h = box
    return (x + 2, y + 2, x + w - 2, y + h - 5)


CHASSIS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "chassis")
