"""stage.py - what moves on Flutez's PLAY page: the flute that is chosen and two places to touch. MOUTH sets the tone (up brighter, right to the
next register; its ring stays where it was left). The HOLES are played (src/fl_touch.h): each has its note written under it and lights up when that
note sounds, from the screen or from the keys. Below them the key, the scale and the octave of the holes."""
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

import panel

HOLE_X = [322 + 72 * k for k in range(7)]      # shared/world/flutes.py
PAN_Y, MOUTH, PAN = 176, 128, 2                  # on the pan flute the same lights stand on the pipes


def breath():
    """Mist that leaves the edge of the mouth hole, a little further with every frame."""
    w, h, n = 200, 150, panel.AIRS
    out = Image.new("RGBA", (w, h * n), (0, 0, 0, 0))
    r = np.random.default_rng(4)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    puffs = [(r.uniform(0, 1), r.uniform(-1, 1), r.uniform(.6, 1.3)) for _ in range(46)]
    for f in range(1, n):
        q = f / (n - 1.0)
        a = np.zeros((h, w), np.float32)
        for t, s, z in puffs:
            t = (t + f * .137) % 1.0
            px, py = 84 + t * (30 + 100 * q), h / 2 + s * (5 + 40 * t)
            a += np.exp(-(((x - px) / (9 + 22 * t * z)) ** 2 + ((y - py) / (6 + 15 * t * z)) ** 2)) * (1 - t) ** 1.2 * .30
        a += .14 * np.exp(-(((x - 84) / 26) ** 2 + ((y - h / 2) / 17) ** 2))
        a = np.clip(a * q ** .8, 0, .82)
        out.paste(Image.fromarray(np.dstack([np.full_like(a, 255), np.full_like(a, 250), np.full_like(a, 236), a * 255]).astype(np.uint8), "RGBA"), (0, f * h))
    return out


def light():
    """A closed hole: a warm ring round it and a soft glow. Frame 0: nothing."""
    n, q = 84, 4
    y, x = (np.mgrid[0:n * q, 0:n * q] + .5) / q - n / 2
    r = np.hypot(x, y)
    a = np.clip(.95 * np.exp(-((r - 28) / 2.3) ** 2) + .34 * np.exp(-((r - 27) / 8.5) ** 2) + .50 * (r < 26) * np.clip(1 - r / 34, 0, 1), 0, 1)
    c = np.array(panel.THEME["finger"], np.float32) + np.exp(-((r - 28) / 1.6) ** 2)[..., None] * np.array((0, 44, 90), np.float32)
    im = Image.fromarray(np.dstack([np.clip(c, 0, 255), a * 255]).astype(np.uint8), "RGBA").resize((n, n), Image.LANCZOS)
    out = Image.new("RGBA", (n, n * 2), (0, 0, 0, 0))
    out.paste(im, (0, n))
    return out


TOP, BOTTOM = 74, 430                            # both touch areas: the flute lies in the middle; the tone ring stays inside its frame
TONE, HOLES = (38, TOP, 226, BOTTOM), (262, TOP, 848, BOTTOM)      # fl_touch.h kPadLeft, kPadWide
BAR = (438, 498)
STEPS = [("KEY", "tkey", 8, 236, 1), ("SCALE", "tscale", 252, 344, 3), ("OCTAVE", "toct", 604, 236, 5)]      # word, parameter, x, width, first arrow
INK, GOLD = (255, 248, 228, 255), (255, 214, 140, 255)


def arrow(d, x, y, way, q, r=8):
    p = {"left": [(-1, 0), (.7, -1), (.7, 1)], "right": [(1, 0), (-.7, -1), (-.7, 1)], "up": [(0, -.9), (-1, .8), (1, .8)], "down": [(0, .9), (-1, -.8), (1, -.8)]}[way]
    d.polygon([((x + a * r) * q, (y + b * r) * q) for a, b in p], fill=GOLD)


def shadowed(im, q):
    sh = Image.new("RGBA", im.size, (0, 0, 0, 0))
    sh.putalpha(im.getchannel("A").filter(ImageFilter.GaussianBlur(3 * q)).point(lambda v: min(235, v * 3)))
    sh.alpha_composite(im)
    return sh


def guide(g):
    """The two frames, what they are for, and the bar under them."""
    w, h, q = 848, 504, 2
    glass, ink = Image.new("RGBA", (w * q, h * q), (0, 0, 0, 0)), Image.new("RGBA", (w * q, h * q), (0, 0, 0, 0))
    d, t = ImageDraw.Draw(glass), ImageDraw.Draw(ink)
    font = g["ww_paint"].font(22, "semi", q)
    box = lambda b, **k: d.rounded_rectangle([v * q for v in b], 12 * q, **k)
    d.rectangle([0, 0, w * q, 40 * q], fill=(10, 8, 8, 150))
    d.rectangle([0, (BAR[0] - 4) * q, w * q, h * q], fill=(10, 8, 8, 165))
    box((8, 44, 254, BOTTOM), fill=(8, 6, 8, 70), outline=(255, 232, 186, 165), width=2 * q)
    box((HOLES[0], 44, 840, BOTTOM), outline=(255, 232, 186, 165), width=2 * q)
    say = lambda x, y, s, a="lm", c=INK: t.text((x * q, y * q), s, font=font, fill=c, anchor=a)
    say(16, 20, "MOUTH: TONE")
    say(270, 20, "HOLES: TOUCH AND SLIDE")
    say(808, 20, "HARDER", "rm")
    arrow(t, 824, 20, "up", q)
    say(131, 62, "BRIGHT", "mm")
    arrow(t, 184, 62, "up", q)
    say(131, 412, "DARK", "mm")
    arrow(t, 174, 412, "down", q)
    say(224, 372, "JUMP UP", "rm")
    arrow(t, 240, 372, "right", q)
    for word, _, x, wide, _ in STEPS:
        d.rounded_rectangle([x * q, BAR[0] * q, (x + wide) * q, BAR[1] * q], 10 * q, fill=(26, 19, 16, 235), outline=(255, 232, 186, 110), width=q)
        say(x + wide / 2, BAR[0] + 17, word, "mm", (226, 206, 168, 255))
    out = glass
    out.alpha_composite(shadowed(ink, q))
    return out.resize((w, h), Image.LANCZOS)


def arrow_key(way, down):
    n, m, q = 64, BAR[1] - BAR[0], 4
    im = Image.new("RGBA", (n * q, m * q), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([4 * q, 4 * q, (n - 4) * q, (m - 4) * q], 8 * q, fill=(176, 96, 40, 255) if down else (72, 50, 36, 255), outline=(255, 232, 186, 150), width=q)
    arrow(d, n / 2, m / 2, way, q, 11)
    return im.resize((n, m), Image.LANCZOS)


def note_names(g):
    """The twelve names on little plates, one under the other: the engine picks one a hole."""
    w, h, q = 56, 34, 4
    out = Image.new("RGBA", (w, h * 12), (0, 0, 0, 0))
    for k, s in enumerate(panel.NOTES):
        im = Image.new("RGBA", (w * q, h * q), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        d.rounded_rectangle([2 * q, q, (w - 2) * q, (h - 1) * q], 9 * q, fill=(20, 14, 12, 225), outline=(255, 232, 186, 120), width=q)
        d.text((w * q / 2, h * q / 2), s, font=g["ww_paint"].font(26, "bold", q), fill=INK, anchor="mm")
        out.paste(im.resize((w, h), Image.LANCZOS), (0, k * h))
    return out


def place(g):
    G, ID, asset, entry, obj, rect, handle = (g[k] for k in ("G", "ID", "asset", "entry", "obj", "rect", "handle"))
    x0, y0 = G.STAGE[:2]
    for k in range(7):
        g["still"]("flute %d" % (k + 1), asset("stage_%d.png" % k, g["load"]("stage_%02d.png" % k)), x0, y0, (k, 7, ID["flute"]))
    g["still"]("guide", asset("guide.png", lambda: guide(g)), x0, y0)
    lit = asset("hole.png", light)
    names = asset("names.png", lambda: note_names(g))
    for k, x in enumerate(HOLE_X):
        g["picture"]("name %d" % (k + 1), names, 12, ID["name%d" % k], x0 + x - 28, y0 + 330)
        g["picture"]("hole %d" % (k + 1), lit, 2, ID["hole%d" % k], x0 + x - 42, y0 + 252 - 42)
    mist = asset("breath.png", breath)
    for f in range(7):
        x, y = (HOLE_X[0] - 72, PAN_Y - 26) if f == PAN else (MOUTH + (10 if f == 4 else -66 if f == 5 else -34 if f == 3 else 4 if f == 6 else 0), 252)
        g["picture"]("breath %d" % (f + 1), mist, panel.AIRS, ID["nair"], x0 + max(0, x - 62), y0 + y - 75, (f, 7, ID["flute"]))

    def pad(name, box, px, py, image, up=""):
        a, b, c, e = box
        g["kids"].append(entry(name, "XYPad", obj(("version", 1), ("xPositionHandle", up + handle(ID[px])), ("yPositionHandle", up + handle(ID[py])), ("image", image)),
                               rect(x0 + a, y0 + b, c - a, e - b), "No", "Show", "Always"))
        g["touch"].append((len(g["tabs"]), name, x0 + a, y0 + b, c - a, e - b))

    ring = asset("touch.png", g["fingertip"])
    pad("mouth: tone", TONE, "over", "angle", ring)
    im = g["assets"][ring]                           # the preview's ring, where the defaults put it
    n = g["norm"]
    g["fg"].alpha_composite(im, (int(max(0, x0 + TONE[0] + n(ID["over"]) * (TONE[2] - TONE[0]) - im.width / 2)), int(y0 + BOTTOM - n(ID["angle"]) * (BOTTOM - TOP) - im.height / 2)))
    pad("holes: play", HOLES, "touchx", "touchy", asset("clear.png", lambda: Image.new("RGBA", (8, 8), (0, 0, 0, 0))), "ResetOnGestureEnd/")

    for word, pid, x, wide, first in STEPS:
        for way, number, ax in (("left", first, x), ("right", first + 1, x + wide - 64)):
            on, off = (asset("arrow_%s_%s.png" % (way, s), lambda down=(s == "on"): arrow_key(way, down)) for s in ("on", "off"))
            g["kids"].append(entry("%s %s" % (word.lower(), way), "Button", g["button_data"](on, off, number, 7), rect(x0 + ax, y0 + BAR[0], 64, 60), "No", "Show", "Always",
                                   remap=[("Data", handle(ID["tstep"]))]))
            g["touch"].append((len(g["tabs"]), "%s %s" % (word.lower(), way), x0 + ax, y0 + BAR[0], 64, 60))
            g["fg"].alpha_composite(g["assets"][off], (x0 + ax, y0 + BAR[0]))
        g["kids"].append(entry(word.lower(), "Label", g["value_label"](INK, 28, "centred"), rect(x0 + x + 66, y0 + BAR[0] + 27, wide - 132, 31), "No", "Show", "Always", remap=[("Data", handle(ID[pid]))]))
        ImageDraw.Draw(g["fg"]).text((x0 + x + wide / 2, y0 + BAR[0] + 42), g["P"][ID[pid]]["display"], font=g["ttf"](28), fill=INK, anchor="mm")
