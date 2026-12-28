"""ww_skin.py - the skin of Bowz, Flutez and Pluckz: the live parts on top of the rendered panels.

    python tools/ww_skin.py build/params.json skins --preview docs/skin-preview

Needs only Pillow + NumPy; the 3D pictures in tools/chassis/ were rendered once (ww_render.py, and the handbook's shared/world) and are checked in.
Knobs: the plate holds the knob, one film strip its pointer line. Keys: cut from the plate and its lit twin. PLAY: the plugin's tools/stage.py
puts what moves over the close-up of the instrument. Master: GreasyCratez-Handbook/shared/world/tools.
"""
import argparse
import json
import math
import os
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

here = Path(__file__).resolve().parent
sdk = Path(os.getenv("MPC_SDK", here.parents[2]))
sys.path.insert(0, str(sdk / "tools"))
from gen_ui import (  # noqa: E402
    Obj, obj, entry, component_definition as comp, action, button_data, HIT_IMAGE,
    knob_filmstrip_data, overlay_component, knob_overlay_data, dump_json,
)
import ww_geom as G  # noqa: E402
import ww_paint  # noqa: E402  # prints the Greasy.wtf mark with gc_mark
import panel  # noqa: E402
from knob_indent_line import indent_line_strip  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument("params", type=Path)
ap.add_argument("out", type=Path)
ap.add_argument("--preview", type=Path, required=True)
args = ap.parse_args()
for path in (args.out, args.preview):
    path.mkdir(parents=True, exist_ok=True)

P = json.loads(args.params.read_text(encoding="utf-8"))["params"]
assert len(P) >= len(panel.params) and all(p["name"] == q[1] for p, q in zip(P, panel.params)), "tools/panel.py and %s disagree" % args.params
ID, T, CHASSIS = panel.ID, panel.THEME, Path(G.CHASSIS)
PTR = json.loads((CHASSIS / "pointer.json").read_text(encoding="utf-8"))
KNOB, FRAMES, SIZES = 72, 101, (28, 25, 22)
WARM, FOCUS = T["warm"], T["focus"]
SHOW = {ID[k]: v for k, v in panel.DEMO.items()}                    # what the previews show where the engine writes while it plays


def handle(i): return "Parameter %d" % i
def rect(*v): return " ".join(str(int(round(x))) for x in v)
def argb(c): return "ff%02x%02x%02x" % tuple(c[:3])
def norm(i): return SHOW.get(i, P[i]["default"])
def on_index(k, n, i): return ["IndexedEnabling/%d/%d/%s" % (k, n, handle(i))]
def ttf(size): return ww_paint.font(size * 0.72, "bold", 1)


assets = {HIT_IMAGE: Image.new("RGBA", (8, 8), (0, 0, 0, 0))}
defs = {"knob overlay": overlay_component("KnobOverlay", knob_overlay_data(False), "ff1a1c1c")}
tabs, links, touch = [], [], []
ACTS = [action("Mouse Down", "Q-Link", "Data", ""), action("Double Click", "Show Overlay", "Data", "knob overlay"),
        action("Enter Pressed", "Show Overlay", "Data", "knob overlay")]


def asset(name, make):
    if name not in assets:
        assets[name] = make()
        assert assets[name].height <= 8192, name
    return name


def frame_of(name, frames, v):
    im = assets[name]
    h = im.height // frames
    f = min(frames - 1, max(0, int(round(v * (frames - 1)))))
    return im.crop((0, f * h, im.width, (f + 1) * h)).convert("RGBA")


def value_label(col, size, just="left"):
    return obj(("version", 1), ("textStyle", obj(
        ("version", 1), ("font", obj(("version", 1), ("name", "Titillium Web"), ("style", "SemiBold"), ("height", float(size)))),
        ("colour", argb(col)), ("justification", just + " verticallyCentred"), ("case", "Original"))), ("type", "Value"), ("handleName", "Data"))


def picture(name, file, frames, i, x, y, when=None):
    """A film strip that shows a parameter; it takes no touch of its own. when: (k, n, parameter) shows it only while that choice stands at k."""
    im = assets[file]
    data = Obj([("version", 2), ("imageType", "FilmStrip"), ("colour", "0"), ("image", file), ("numFrames", frames), ("handleName", "Data")])
    kids.append(entry(name, "Image", data, rect(x, y, im.width, im.height // frames), "No", "Hide" if when else "Show", "Always",
                      remap=[("Data", handle(i))], invalidating=on_index(*when) if when else None))
    if not when or int(round(norm(when[2]) * (when[1] - 1))) == when[0]:
        fg.alpha_composite(frame_of(file, frames, norm(i)), (int(x), int(y)))


def still(name, file, x, y, when=None):
    """A picture that stands still; with `when` only while a choice stands at k."""
    im = assets[file]
    data = Obj([("version", 2), ("imageType", "Regular"), ("colour", "0"), ("image", file)])
    kids.append(entry(name, "Image", data, rect(x, y, im.width, im.height), "No", "Hide" if when else "Show", "Always", invalidating=on_index(*when) if when else None))
    if not when or int(round(norm(when[2]) * (when[1] - 1))) == when[0]:
        fg.alpha_composite(im.convert("RGBA"), (int(x), int(y)))


def load(name):
    return lambda: Image.open(CHASSIS / name)


def xy_pad(name, px, py, file):
    """The whole close-up is one touch pad."""
    x0, y0, x1, y1 = G.STAGE
    kids.append(entry(name, "XYPad", obj(("version", 1), ("xPositionHandle", handle(ID[px])), ("yPositionHandle", handle(ID[py])), ("image", file)),
                      rect(x0, y0, x1 - x0, y1 - y0), "No", "Show", "Always"))
    touch.append((len(tabs), name, x0, y0, x1 - x0, y1 - y0))
    im = assets[file]
    fg.alpha_composite(im, (int(x0 + norm(ID[px]) * (x1 - x0) - im.width / 2), int(y0 + (1 - norm(ID[py])) * (y1 - y0) - im.height / 2)))


def pointer_strip():
    c = KNOB / 2.0
    return indent_line_strip(KNOB, FRAMES, (c, c + PTR["dy"]), (PTR["rx"], 0), (0, -PTR["ry"]), sweep=G.SWEEP, rho=(0.16, 0.95), width=0.19, depth=1.0,
                             paint=T["pointer"])


def widest(i):
    """Every text this read-out can show, as far as it is known here."""
    par = panel.params[i]
    return max([P[i]["display"]] + list(par[7] or []), key=ttf(28).getlength)


def cell(i, q):
    """One knob with its live value: the whole cell selects its Q-Link column, the knob's own box turns it."""
    x0, y0, x1, y1 = q
    w, h, p = x1 - x0, y1 - y0, G.parts(q)
    kx, ky = p["knob"]
    a, b, c, e = p["window"]
    room = c - a - 13
    size = next((s for s in SIZES if ttf(s).getlength(widest(i)) <= room), None)
    assert size, "value too wide: %s (%d of %d)" % (widest(i), ttf(22).getlength(widest(i)), room)
    file = asset("pointer.png", pointer_strip)
    key = "cell %d %d" % (w, size)
    if key not in defs:
        defs[key] = comp(ACTS, [
            entry("focus", "Focus", obj(("version", 1), ("backgroundColour", "14ffffff"), ("outlineColour", argb(FOCUS)), ("backgroundInset", 1.0),
                                        ("outlineThickness", 2.0)), rect(0, 0, w, h), "No", "Show", "WhenFocussed"),
            entry("knob", "Knob", knob_filmstrip_data(file, FRAMES), rect(kx - x0 - KNOB / 2, ky - y0 - KNOB / 2, KNOB, KNOB), "No", "Show", "Always"),
            entry("value", "Label", value_label(WARM, size), rect(a - x0 + 9, b - y0, room, e - b), "No", "Show", "Always")], "00000000")
    kids.append(entry(P[i]["name"], key, obj(("version", 1), ("handleName", "Data")), rect(x0, y0, w, h), "Yes", "Hide", "Always", remap=[("Data", handle(i))]))
    touch.append((len(tabs), P[i]["name"], x0, y0, w, h))
    ImageDraw.Draw(fg).text((a + 9, (b + e) / 2.0), P[i]["display"], font=ttf(size), fill=WARM, anchor="lm")
    fg.alpha_composite(frame_of(file, FRAMES, norm(i)), (int(kx - KNOB / 2), int(ky - KNOB / 2)))


# ---- keys -----------------------------------------------------------------------------------------------------------------
def keys(page):
    """Every key off and on, cut from the page's plate and its lit twin."""
    for name, v in G.keys(page).items():
        x, y, w, h = v["box"]
        i, group = ID[v["pid"]], v["group"]
        off, on = (asset("%s_%s_%s.png" % (page.lower(), name, s), lambda im=im: im.crop((x, y, x + w, y + h)).convert("RGB")) for s, im in (("off", bg), ("on", lit)))
        number = v["number"]
        down = norm(i) > 0.5 if group == 1 else int(round(norm(i) * (group - 1))) == number
        if down:
            fg.paste(assets[on], (x, y))
        kids.append(entry(name, "Button", button_data(on, off, 1 if group == 1 else number, group), rect(x, y, w, h), "No", "Show", "Always", remap=[("Data", handle(i))]))
        touch.append((len(tabs), P[i]["name"], x, y, w, h))


# ---- what moves on PLAY ---------------------------------------------------------------------------------------------------------
def swing_strip(w, h, frames, gauge, tint, x0=0.0, x1=None, swing=15.0):
    """A string in motion: nothing in frame 0 (the string at rest is in the picture), then wider and wider. x0, x1: where it is held."""
    q, x1 = 3, x1 or w
    tint = np.array(tint, np.float32)
    yy = (np.arange(h * q) + 0.5)[:, None] / q - h / 2.0
    xx = (np.arange(w) + 0.5)[None, :]
    shape = np.sin(np.pi * np.clip((xx - x0) / (x1 - x0), 0, 1)) ** 0.8
    out = Image.new("RGBA", (w, h * frames), (0, 0, 0, 0))
    for f in range(1, frames):
        amp = swing * (f / (frames - 1.0)) ** 0.9 * shape
        spread = gauge / 2.0 + amp
        u = np.clip(np.abs(yy) / spread, 0, .985)
        body = np.clip((spread - np.abs(yy)) * 1.6, 0, 1)
        edge = 1.0 / np.sqrt(1 - u ** 2)                             # it lingers where it turns round
        a = body * np.clip(gauge / spread * .42 * edge + .13, 0, .95) * np.clip(amp / 1.2, 0, 1)
        light = .72 + .16 * np.clip(edge, 1, 3)
        sh = np.exp(-np.clip(np.abs(yy - 7) - spread * .6, 0, None) ** 2 / 12.0) * .16 * np.clip(amp / 2, 0, 1)
        t = a + sh * (1 - a)
        c = np.clip(tint[None, None] * np.broadcast_to(light, a.shape)[..., None], 0, 255) * (a / np.maximum(t, 1e-4))[..., None]
        im = np.dstack([c, t * 255]).reshape(h, q, w, 4)
        al = im[..., 3:].mean(1)
        rgb = (im[..., :3] * im[..., 3:]).mean(1) / np.maximum(al, 1e-3)
        out.paste(Image.fromarray(np.dstack([rgb, al]).clip(0, 255).astype(np.uint8), "RGBA"), (0, f * h))
    return out


def ball(im, q, cx, cy, r, colour, soft=3):
    d = ImageDraw.Draw(im)
    sh = Image.new("L", im.size, 0)
    ImageDraw.Draw(sh).ellipse([(cx - r + 1) * q, (cy - r + 3) * q, (cx + r + 3) * q, (cy + r + 5) * q], fill=150)
    im.paste((0, 0, 0, 255), (0, 0), sh.filter(ImageFilter.GaussianBlur(soft * q)))
    for k in range(20):
        t = k / 19.0
        rr = r * (1 - t * 0.9)
        c = tuple(int(a + (b - a) * t * 0.55) for a, b in zip(colour, (255, 255, 255)))
        d.ellipse([(cx - rr - 2.6 * t) * q, (cy - rr - 3.0 * t) * q, (cx + rr - 2.6 * t) * q, (cy + rr - 3.0 * t) * q], fill=c + (255,))


def fingertip():
    """What the touch pad shows: a ring of light where the string was plucked."""
    q, n = 4, 80
    im = Image.new("RGBA", (n * q, n * q), (0, 0, 0, 0))
    yy, xx = np.mgrid[0:n * q, 0:n * q] / float(q) - n / 2.0
    r = np.hypot(xx, yy)
    a = np.clip(.95 * np.exp(-((r - 25) / 2.8) ** 2) + .30 * np.exp(-((r - 25) / 8.0) ** 2) + .16 * (r < 25), 0, 1)
    c = np.array(T["touch"], np.float32)
    im = Image.fromarray(np.dstack([np.broadcast_to(c, a.shape + (3,)), a * 255]).astype(np.uint8), "RGBA")
    return im.resize((n, n), Image.LANCZOS)


def frames_of(kind, n, size):
    """tools/chassis/<kind>_00.png ... one under the other."""
    def stack():
        out = Image.new("RGB", (size[0], size[1] * n))
        for k in range(n):
            im = Image.open(CHASSIS / ("%s_%02d.png" % (kind, k))).convert("RGB")
            assert im.size == size, (kind, k, im.size)
            out.paste(im, (0, size[1] * k))
        return out
    return stack


def scene(page):
    if G.has_scene(page):
        pid, kind, n = panel.SCENE_PARAM[page]
        picture(kind, asset({"body": "bodies"}.get(kind, kind) + ".png", frames_of(kind, n, (390, 450))), n, ID[pid], *G.SCENE[:2])


# ---- page plumbing ---------------------------------------------------------------------------------------------------------
def qmap(groups):
    q = {13 + c - 4 * r: v for c, col in enumerate(groups) for r, v in enumerate(col)}
    return Obj(("Q-Link %d" % n, q.get(n, -1)) for n in range(1, 17))


def build_page(name):
    global bg, fg, kids, lit
    bg = Image.open(CHASSIS / ("plate_%s.png" % name.lower())).convert("RGBA")
    assert bg.size == (G.W, G.H)
    if G.keys(name):
        lit = Image.open(CHASSIS / ("plate_%s_on.png" % name.lower())).convert("RGBA")
    fg, kids = Image.new("RGBA", bg.size, (0, 0, 0, 0)), []
    keys(name)
    if name == "PLAY":
        import stage
        stage.place(globals())
    scene(name)
    groups, boxes = [], []
    for _, (fx0, _, fx1, _), col in G.columns(name):
        for i, q in col:
            cell(i, q)
        groups.append([i for i, _ in col])
        boxes.append(rect(fx0 + 3, G.ROW0 - 3, fx1 - fx0 - 6, G.PITCH * (len(col) - 1) + G.CELL_H + 6))
    if name == "PLAY" and not groups:                              # no knob on the page, but the Q-Links go on doing what KNOBS shows
        groups = [ids for _, ids in panel.pages["KNOBS"]]
    assert all(len(g) <= 4 for g in groups)
    num = len(tabs)
    tab, fn, sub = panel.TABS[num]
    file = "page_%d.png" % num
    assets[file] = bg.convert("RGB")
    tabs.append(obj(("version", 1), ("tabName", tab), ("fnKeyIndex", fn), ("fnKeySubIndex", sub),
                    ("componentDefinition", comp([], kids, argb(T["panel"]), bg_image=file)), ("qlinkBoundsData", boxes)))
    links.append(obj(("Tab", fn + 1), ("SubTab", sub + 1), ("Bank Direction", "Column"), ("Q-Links", qmap(groups))))
    im = bg.copy()
    im.alpha_composite(fg)
    im.convert("RGB").save(args.preview / ("%d-%s.png" % (num + 1, name)))
    return im


for name in G.PAGES:
    shot = build_page(name)
    if name == G.PAGES[0]:
        Image.open(CHASSIS / "tile.jpg").save(args.params.parent / "tile_art.png")

# ---- checks ---------------------------------------------------------------------------------------------------------------
for a in range(len(touch)):
    for b in range(a + 1, len(touch)):
        ta, na, ax, ay, aw, ah = touch[a]
        tb, nb, bx, by, bw, bh = touch[b]
        if ta == tb and ax < bx + bw and bx < ax + aw and ay < by + bh and by < ay + ah:
            sys.exit("touch areas overlap on page %d: %s / %s" % (ta + 1, na, nb))
placed = {n for _, n, *_ in touch} | set(getattr(panel, "PLACED", []))
missing = [p[1] for p in panel.params[:panel.SOUND] if p[1] not in placed]
assert not missing, "not on any page: %s" % missing

total = 0
for name, im in assets.items():
    im.save(args.out / name, optimize=True)
    if not name.startswith("page_"):
        total += im.width * im.height * 4
print("skin: %d images, film strips and pictures unpack to %.1f MB (pages %.1f MB)" % (len(assets), total / 1e6, len(tabs) * G.W * G.H * 4 / 1e6))

strings = [obj(("key", handle(p["index"])), ("value", list(panel.params[p["index"]][7]))) for p in P[:len(panel.params)] if panel.params[p["index"]][6] == "choice"]
info = obj(("version", 1), ("type", "CompleteDescription"))
tui = obj(("version", 1), ("componentDefinitions", obj(("version", 2), ("importFiles", []),
                                                       ("localComponentDefinitions", [obj(("key", k), ("value", v)) for k, v in defs.items()]))),
          ("replacementStrings", strings), ("info", info), ("tabs", tabs))
q = obj(("version", 4), ("info", info), ("Screen Mode Q-Links", obj(("version", 4), ("map", links))),
        ("Program Mode Q-Links", qmap([[ID[k] for k in col] for col in panel.PROGRAM_KNOBS])))
for fn, data in (("TUI", obj(("pageData", tui))), ("Q-Links", q)):
    (args.out / (fn + ".json")).write_text(dump_json(data) + "\n", encoding="utf-8")
