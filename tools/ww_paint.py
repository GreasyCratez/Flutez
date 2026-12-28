"""ww_paint.py - the print on the panels and keys of Bowz, Flutez and Pluckz, one picture per page (3 x screen pixels).

    python tools/ww_paint.py          writes tools/chassis/print_<page>.png, keys_<page>_off/on.png, cheeks.jpg

From bz_paint.py (Bassz, Uprightz): the Greasy.wtf mark (gc_mark.stamp), the wordmark, inlaid frames with ebony title tabs, scales, names. New: keys
that carry a picture of an instrument or a playing sign, and the wood of the side cheeks. Master: GreasyCratez-Handbook/shared/world/tools.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_mark  # noqa: E402
import ww_geom as G  # noqa: E402
import panel  # noqa: E402

S = 3
T = panel.THEME
OUT = G.CHASSIS


def font(size, kind="semi", s=S):
    name = {"semi": "BarlowSemiCondensed-SemiBold.ttf", "medium": "BarlowSemiCondensed-Medium.ttf",
            "black": "TitilliumWeb-Black.ttf", "bold": "TitilliumWeb-Bold.ttf"}[kind]
    return ImageFont.truetype(os.path.join(HERE, "fonts", name), int(round(size * s)))


def width(s, size, track=0.0, kind="semi"):
    f = font(size, kind)
    return sum(f.getlength(c) for c in s) / S + track * (len(s) - 1) if track else f.getlength(s) / S


def ink(im, box, fill):
    """On a panel that is light in one place and dark in another (THEME["ink_light"]), the ink that reads best at that place."""
    if "ink_light" not in T or tuple(fill[:3]) not in (tuple(T["ink"]), tuple(T["soft"])):
        return fill
    c = np.asarray(im.crop([int(v * S) for v in box]).convert("RGB").resize((1, 1), Image.BOX), np.float32)[0, 0] / 255.0
    lum = float(np.dot(np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4), (.2126, .7152, .0722)))
    return T["ink_light"] if lum < T.get("ink_turn", 0.21) else fill


def text(d, x, y, s, size, fill, anchor="lm", track=0.0, kind="semi"):
    f = font(size, kind)
    if hasattr(d, "_image"):
        w = width(s, size, track, kind)
        left = x - (w / 2 if anchor[0] == "m" else w if anchor[0] == "r" else 0)
        fill = ink(d._image, (left, y - size * .4, left + max(w, 1), y + size * .4), fill)
    if not track:
        d.text((x * S, y * S), s, font=f, fill=fill, anchor=anchor)
        return f.getlength(s) / S
    w = width(s, size, track, kind)
    cx = x - w / 2.0 if anchor[0] == "m" else x - w if anchor[0] == "r" else x
    for c in s:
        d.text((cx * S, y * S), c, font=f, fill=fill, anchor="l" + anchor[1])
        cx += f.getlength(c) / S + track
    return w


def frame(d, box, title, plate=False):
    x0, y0, x1, y1 = box
    q = lambda e: [(x0 + e) * S, (y0 + e) * S, (x1 - e) * S, (y1 - e) * S]
    if plate:                                                      # three layers of plastic, cut at a slant: black, white, black
        for e, c in ((0, T["plate"][0]), (1.4, T["plate"][1]), (3.6, T["plate"][0])):
            d.rounded_rectangle(q(e), radius=(11 - e) * S, fill=c)
        for x, y in ((x0 + 12, y1 - 12), (x1 - 12, y0 + 12), (x1 - 12, y1 - 12))[plate == "caption":]:
            d.ellipse([(x - 4.2) * S, (y - 4.2) * S, (x + 4.2) * S, (y + 4.2) * S], fill=(176, 178, 182))
            d.line([(x - 2.6) * S, (y - 2.6) * S, (x + 2.6) * S, (y + 2.6) * S], fill=(40, 40, 42), width=S)
            d.line([(x - 2.6) * S, (y + 2.6) * S, (x + 2.6) * S, (y - 2.6) * S], fill=(40, 40, 42), width=S)
    elif "purfling" in T:                                          # the inlaid line round the edge of a fiddle: dark, light, dark
        for e, c, wd in ((0, T["purfling"][0], 4.4), (1.5, T["purfling"][1], 1.5)):
            d.rounded_rectangle(q(e), radius=(11 - e) * S, outline=c, width=int(wd * S))
    else:
        d.rounded_rectangle(q(0), radius=9 * S, outline=T["frame"], width=int(1.5 * S))
    w = width(title, 19, 1.8)
    assert x0 + w + 30 < x1, "tab too wide: " + title
    tab, on_tab = (T["plate"][1], T["plate"][0]) if plate else (T["tab"], T["tabtext"])
    d.rounded_rectangle([x0 * S, y0 * S, (x0 + w + 30) * S, (y0 + G.TAB_H) * S], radius=9 * S, fill=tab)
    d.rectangle([x0 * S, (y0 + 12) * S, (x0 + 12) * S, (y0 + G.TAB_H) * S], fill=tab)
    d.rectangle([(x0 + w + 18) * S, y0 * S, (x0 + w + 30) * S, (y0 + 12) * S], fill=tab)
    text(d, x0 + 15, y0 + G.TAB_H / 2.0 - 0.5, title, 19, on_tab, "lm", 1.8)


def scale(d, x, y, bipolar, steps=0):
    r = G.KNOB[0] * G.PPU
    n = steps if 2 <= steps <= 12 else 11
    for i in range(n):
        a = math.radians(-G.SWEEP / 2.0 + G.SWEEP * i / (n - 1))
        major = i in (0, n - 1) or (n % 2 == 1 and i == n // 2) or 2 <= steps <= 12
        centre = bipolar and n % 2 == 1 and i == n // 2
        p = [(x + q * math.sin(a), y - q * math.cos(a)) for q in (r + 5, r + (13.5 if centre else 12 if major else 9.5))]
        d.line([(p[0][0] * S, p[0][1] * S), (p[1][0] * S, p[1][1] * S)], fill=T["accent"] if centre else T["ink"] if major else T["soft"],
               width=int((3.4 if centre else 2.2 if major else 1.5) * S))


def ground(kind, colour, w=G.W * S, h=G.H * S, seed=12, edge=None):
    """The panel's own surface: 'spruce' (close straight grain), 'lacquer' (flat), 'brushed' (fine lines in metal)."""
    if kind == "picture":                                          # the wood of the instrument (gear/paint.py)
        return Image.open(os.path.join(OUT, "ground.jpg")).convert("RGB").resize((w, h))
    raise SystemExit("unknown ground " + kind)


def header(im, d, page):
    gc_mark.stamp(im, 64 * S, int((G.HEADER_Y - 100 / gc_mark.ASPECT / 2) * S), 100 * S, ink(im, (64, 14, 164, 50), T["ink"]))
    x = 182 + text(d, 182, G.HEADER_Y - 1, panel.NAME.upper(), 31, T["ink"], "lm", 5.5, "black") + 20
    if page == "PLAY":                                              # the header of PLAY has keys and the MPE button
        assert x < panel.HEAD_X - 6, "no room for the keys in the header"
        if panel.HEAD_WORD:
            text(d, panel.HEAD_X - 12, G.HEADER_Y, panel.HEAD_WORD, 22, T["ink"], "rm", 1.6)
        end = max(v["box"][0] + v["box"][2] for k, v in G.keys(page).items() if k.startswith("head"))
        assert end <= panel.MPE_X - 6
        end = panel.MPE_X + 120                                    # the SDK's MPE button
    else:
        d.line([x * S, (G.HEADER_Y - 14) * S, x * S, (G.HEADER_Y + 14) * S], fill=ink(im, (x - 4, 18, x + 4, 46), T["soft"]), width=int(1.4 * S))
        end = x + 20 + text(d, x + 20, G.HEADER_Y, panel.SUBTITLE[page], 22, T["soft"], "lm", 0.4, "medium")
    w = text(d, G.W - 74, G.HEADER_Y, page, 22, T["ink"], "rm", 3.2)
    cx, cy = G.W - 74 - w - 26, G.HEADER_Y
    assert end < (cx + 14 if page == "PLAY" else cx - 15), "header text collides on " + page
    if page == "PLAY":                                             # the MPE button needs the room of the sign
        pass
    elif T.get("sign") == "f":                                       # an f hole
        c = ink(im, (cx - 8, cy - 12, cx + 8, cy + 12), T["ink"])
        pts = [(cx - 4.2 * math.sin(t * math.pi), cy + 11.5 * t) for t in np.linspace(-.92, .92, 40)]
        for (a, b_), t in zip(pts, np.linspace(-1, 1, 40)):
            r = 2.3 - 1.3 * abs(t)
            d.ellipse([(a - r) * S, (b_ - r) * S, (a + r) * S, (b_ + r) * S], fill=c)
        for s_ in (-1, 1):
            d.ellipse([(cx - s_ * 1.6 - 2.7) * S, (cy + s_ * 9.4 - 2.7) * S, (cx - s_ * 1.6 + 2.7) * S, (cy + s_ * 9.4 + 2.7) * S], fill=c)
        d.line([(cx - 4) * S, cy * S, (cx + 4) * S, cy * S], fill=c, width=int(1.3 * S))
    elif T.get("sign") == "flute":                                 # a little flute, held up
        c = ink(im, (cx - 10, cy - 10, cx + 10, cy + 10), T["ink"])
        d.line([(cx - 11) * S, (cy + 8) * S, (cx + 11) * S, (cy - 8) * S], fill=c, width=int(6.4 * S))
        for t in (-.62, -.05, .3, .65):
            px, py, rr = cx + 11 * t, cy - 8 * t, 1.8 if t < -.5 else 1.35
            d.ellipse([(px - rr) * S, (py - rr) * S, (px + rr) * S, (py + rr) * S], fill=T["accent"])
    else:                                                          # a plectrum
        pts = []
        for k in range(60):
            a = k * math.tau / 60
            rr = 11 * (1 + 0.17 * math.cos(3 * (a - math.pi / 2)))
            pts.append(((cx + rr * math.cos(a)) * S, (cy + rr * math.sin(a)) * S))
        d.polygon(pts, fill=T["accent"])
    d.line([44 * S, 57 * S, (G.W - 44) * S, 57 * S], fill=T["rule"], width=int(1.2 * S))


# ---- the pictures on keys ------------------------------------------------------------------------------------------------
def sign(d, kind, cx, cy, c, big=1.0):
    """Signs a player knows from sheet music, and a few of our own."""
    q = lambda *v: [(cx + a * big) * S if i % 2 == 0 else (cy + a * big) * S for i, a in enumerate(v)]
    w = int(3.2 * S * big)

    def note(x, y, stem=30):
        d.ellipse(q(x - 7, y - 5.4, x + 7, y + 5.4), fill=c)
        if stem:
            d.line(q(x + 5.6, y - 1, x + 5.6, y - stem), fill=c, width=int(2.6 * S * big))
    if kind == "arco":                               # the down-bow sign over its note
        note(-2, 19, 26)
        d.line(q(-12, -14, -12, -29, 12, -29, 12, -14), fill=c, width=w, joint="curve")
        d.line(q(-12, -27, 12, -27), fill=c, width=int(w * 2.1))
    elif kind == "legato":                           # notes under one slur
        for x, y in ((-26, 19), (-2, 13), (22, 7)):
            note(x, y, 26)
        d.arc(q(-32, -34, 36, 14), 194, 340, fill=c, width=w)
    elif kind == "tremolo":                          # three strokes through the stem
        note(-4, 20, 48)
        for k in range(3):
            d.line(q(-10, -6 - 9 * k, 14, -13 - 9 * k), fill=c, width=int(w * 1.35))
    elif kind == "pizzicato":                        # the snapped string
        note(-2, 20, 24)
        d.ellipse(q(-11, -31, 11, -9), outline=c, width=w)
        d.line(q(0, -35, 0, -20), fill=c, width=w)
    elif kind == "chikari":                          # the high strings, struck twice
        for k, x in enumerate((-20, -7, 6)):
            d.line(q(x, -30, x, 26), fill=c, width=int(w * (.7 + .25 * k)))
        d.polygon(q(16, -20, 34, -12, 16, -4), fill=c)
        d.polygon(q(16, 2, 34, 10, 16, 18), fill=c)
    elif kind == "gliss":                            # a wave that climbs
        pts = []
        for k in range(60):
            t = k / 59.0
            pts += q(-36 + 66 * t, 20 - 40 * t + 5 * math.sin(t * 30))
        d.line(pts, fill=c, width=w, joint="curve")
        d.polygon(q(36, -30, 33, -12, 20, -24), fill=c)
    else:                                            # a step of the scale
        text(d, cx, cy - 1, kind, 50 * big, c, "mm", 1, "bold")


def picture_on(im, box, name):
    """A cut-out of the instrument on the cap, with a soft shade under it."""
    x0, y0, x1, y1 = (v * S for v in box)
    p = Image.open(os.path.join(OUT, name)).convert("RGBA")
    k = min((x1 - x0) / p.width, (y1 - y0) / p.height)
    p = p.resize((max(1, round(p.width * k)), max(1, round(p.height * k))), Image.LANCZOS)
    x, y = round((x0 + x1 - p.width) / 2), round((y0 + y1 - p.height) / 2)
    shade = Image.new("L", im.size, 0)
    shade.paste(p.getchannel("A").point(lambda v: v * 0.55), (x + 2 * S, y + 3 * S))
    im.paste((40, 24, 14), (0, 0), shade.filter(ImageFilter.GaussianBlur(2.2 * S)))
    im.paste(p.convert("RGB"), (x, y), p.getchannel("A"))


def keys_print(page, on):
    im = Image.new("RGB", (G.W * S, G.H * S), T["key_a"])
    for v in G.keys(page).values():
        d = ImageDraw.Draw(im)
        x0, y0, x1, y1 = G.cap(v["box"])
        pad = v["kind"] == "pad"
        fill = T["key_pad_on" if pad else "key_on"] if on else T["key_" + v["kind"]]
        d.rectangle([(x0 - 3) * S, (y0 - 3) * S, (x1 + 3) * S, (y1 + 6) * S], fill=fill)
        c = T["pad_ink"] if pad else T["key_on_ink"] if on else T["key_ink"]
        if not pad:
            size = next(z for z in (24, 23, 22) if width(v["label"], z, 1.2) <= x1 - x0 - 12)
            text(d, (x0 + x1) / 2.0, (y0 + y1) / 2.0 - .5, v["label"], size, c, "mm", 1.2)
            continue
        size = next(z for z in (24, 23, 22) if width(v["label"], z, .8 if z > 22 else 0) <= x1 - x0 - 8)
        text(d, (x0 + x1) / 2.0, y1 - 17, v["label"], size, c, "mm", .8 if size > 22 else 0)
        room = (x0 + 5, y0 + 6, x1 - 5, y1 - 31)
        if v["picture"].endswith(".png"):
            picture_on(im, room, v["picture"])
        else:
            sign(d, v["picture"], (x0 + x1) / 2.0, (room[1] + room[3]) / 2.0 + 1, c)
    im.save(os.path.join(OUT, "keys_%s_%s.png" % (page.lower(), "on" if on else "off")))


# ---- the wood of the cheeks: the side of the instrument -------------------------------------------------------------------------
def blur1(a, k, axis):
    if k < 1:
        return a
    n = 2 * int(3 * k) + 1
    g = np.exp(-.5 * ((np.arange(n) - n // 2) / k) ** 2)
    return np.apply_along_axis(lambda v: np.convolve(np.pad(v, n // 2, mode="wrap"), g / g.sum(), "valid"), axis, a)


def cheeks():
    """One picture as large as the page; the cheeks show its left and right edges."""
    kind, dark, mid, light = T["cheek_wood"]
    w, h, r = 60 * S, (G.H + 40) * S, np.random.default_rng(5)
    dark, mid, light = (np.array(c, np.float32) for c in (dark, mid, light))
    out = Image.new("RGB", (G.W * S, h), tuple(int(v) for v in mid))
    for side in range(2):
        y, x = np.mgrid[0:h, 0:w].astype(np.float32) / S
        rough_ = lambda sy, sx: (lambda a: (a - a.mean()) / a.std())(blur1(blur1(r.standard_normal((h // 2, w // 2)), sy * S / 2, 0), sx * S / 2, 1).repeat(2, 0).repeat(2, 1))
        fibre = rough_(60, .5)
        if kind == "flame":                          # maple ribs: bands of light across the grain
            band = np.sin((y + 5 * rough_(26, 20) + (x - 20) * .22) * 2 * np.pi / 15.5) * (.62 + .25 * rough_(30, 30)) + .30 * rough_(3.2, 12)
            v = .5 + .30 * band + .05 * fibre
        elif kind == "cane":                         # smoked bamboo: long fibres and a node here and there
            v = .52 + .13 * fibre + .10 * rough_(90, 3)
            for n in (150 + 40 * side, 395 - 30 * side):
                q = y - n - .02 * (x - 20) ** 2 * .3
                v += .42 * np.exp(-((q + 5) / 3.4) ** 2) - .62 * np.exp(-(q / 1.6) ** 2) - .20 * np.exp(-((q - 9) / 7) ** 2)
        else:                                        # rosewood: dark veins that wander
            vein = np.sin((x + 3.2 * rough_(70, 6)) * 2 * np.pi / 8.5)
            v = .46 + .24 * vein + .12 * fibre - .22 * np.clip(rough_(9, .4) - 1.3, 0, 1)
        v = np.clip(v, 0, 1)[..., None]
        c = np.where(v < .5, dark + (mid - dark) * v * 2, mid + (light - mid) * (v - .5) * 2)
        out.paste(Image.fromarray(np.clip(c, 0, 255).astype(np.uint8)), (0 if side == 0 else G.W * S - w, 0))
    out.resize((G.W * S, G.H * S), Image.LANCZOS).save(os.path.join(OUT, "cheeks.jpg"), quality=94)


def paint(page, base):
    im = base.copy()
    d = ImageDraw.Draw(im)
    header(im, d, page)
    for caption, box, _ in G.columns(page):
        frame(d, box, caption)
    if page == "PLAY":
        frame(d, G.PAD_FRAME, panel.PAD_TITLE)
        frame(d, G.PLAY_FRAME, panel.STAGE_TITLE)
    if G.chooser(page):
        frame(d, G.CHOOSE_FRAME, panel.CHOOSE_TITLE)
    if G.has_scene(page):
        title, lines = panel.SCENES[page]
        frame(d, G.LEFT_FRAME, title)
        colour = ink(im, (62, 562, 440, 614), T["soft"])             # both lines in one ink
        if colour == T["soft"]:
            colour = tuple(max(0, v - 1) for v in colour)
        for k, line in enumerate(lines):
            assert 62 + text(d, 62, 575 + 26 * k, line, 22, colour, "lm", 0.2, "medium") < G.LEFT_FRAME[2] - 8, line
    for i, cell, name in G.cells(page):
        p = G.parts(cell)
        par = panel.params[i]
        steps = len(par[7]) if par[6] == "choice" else par[4] - par[3] + 1 if par[6] == "int" else 0
        scale(d, p["knob"][0], p["knob"][1], par[3] == -par[4], int(steps))
        assert p["name"][0] + text(d, p["name"][0], p["name"][1], name, 22, T["ink"], "lm", 1.4 if width(name, 22, 1.4) < cell[2] - p["name"][0] else .2) <= cell[2] + 1, "name too wide: " + name
    im.save(os.path.join(OUT, "print_%s.png" % page.lower()))
    if G.keys(page):
        keys_print(page, False)
        keys_print(page, True)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    cheeks()
    base = ground(T["ground"], T["panel"])
    for page in G.PAGES:
        paint(page, base)
    print("print: %d pages" % len(G.PAGES))
