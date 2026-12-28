"""Flutez factory programs: source of truth. Writes src/fl_bank.h.

    python tools/bank.py            write src/fl_bank.h (uses tools/bank_levels.json when present)
    python tools/bank.py --level    read build/levels.txt (written by probe) and level every program
"""
import json, pathlib, sys
import panel

root = pathlib.Path(__file__).resolve().parents[1]
TARGET_DB = -17.0
PEAK_MAX = 0.78
FLOOR_DB = -23.0


def prog(name, **kw):
    v = {}
    for k, x in kw.items():
        assert k in panel.ID, (name, k)
        p = panel.params[panel.ID[k]]
        if isinstance(x, str):
            assert p[6] == "choice" and x in p[7], (name, k, x)
            x = p[7].index(x)
        v[k] = x
    return name, v


SOLO = dict(voices="Legato")

PROGRAMS = [
    # ---- Concert Flute (0) ----
    prog("Silver Concert", **SOLO),                                                                      # defaults
    prog("Recital Hall", breath=74, wind=18, chiff=26, vib=32, vrate=5.4, vdelay=280, rmix=42, rsize=72, air=48, **SOLO),
    prog("Piccolo Bright", size=-72, trans=12, bright=74, chiff=46, wind=14, vib=22, vrate=5.8, rmix=28, **SOLO),
    prog("Jazz Sing Flute", growl=42, breath=84, chiff=48, wind=34, vib=18, scoop=-22, drive=14, squeeze=24, rmix=18, **SOLO),
    prog("Flutter Lead", roll=78, breath=82, tongue=64, chiff=44, bright=64, vib=0, rmix=22, **SOLO),
    prog("Woodwind Trio", players="Three", apart=58, detune=9, breath=66, wind=20, atk=44, vib=20, rmix=40, rsize=68),

    # ---- Alto Flute (1) ----
    prog("Velvet Alto", flute="Alto", trans=-5, breath=68, wind=30, chiff=24, vib=28, vrate=4.8, vdelay=340, rmix=34, rsize=62, **SOLO),
    prog("Low Mist Alto", flute="Alto", trans=-12, size=34, subtone=36, wind=42, atk=65, rel=320, vib=22, rmix=48, rsize=76, air=46, **SOLO),
    prog("Nocturne Chamber", flute="Alto", players="Two", apart=44, detune=7, breath=62, wind=26, atk=90, rel=420, vib=20, rmix=46, rsize=74),
    prog("Bass Silver", flute="Alto", trans=-12, size=82, bright=38, breath=70, wind=34, keynoise=38, vib=14, rmix=30, **SOLO),

    # ---- Pan Flute (2) ----
    prog("Andean Pan", flute="Pan Flute", breath=74, wind=28, chiff=48, panbleed=44, vib=24, rmix=38, rsize=66, **SOLO),
    prog("Mountain Brush", flute="Pan Flute", orn="Pan Brush", ornamt=64, ornspeed=62, ornprob=72, chiff=58, panbleed=56, rmix=44, rsize=74, emix=22, etime="1/4 D", **SOLO),
    prog("Canyon Echoes", flute="Pan Flute", breath=66, wind=38, chiff=44, panbleed=48, atk=34, rel=280, emix=46, etime="1/4 D", efb=48, rmix=52, rsize=82),
    prog("Hollow Choir", flute="Pan Flute", players="Four", apart=68, detune=11, breath=60, atk=220, rel=760, vib=16, cmix=24, rmix=50, rsize=80),
    prog("Low Zampona", flute="Pan Flute", trans=-12, size=56, breath=72, wind=44, chiff=52, panbleed=60, rmix=40, rsize=70, **SOLO),

    # ---- Shakuhachi (3) ----
    prog("Bamboo Honkyoku", flute="Shakuhachi", breath=68, wind=34, chiff=40, muraiki=58, meridepth=74, vib=26, vstyle="Lip", atk=42, rmix=42, rsize=72, **SOLO),
    prog("Meri Lament", flute="Shakuhachi", angle=-46, meridepth=82, subtone=28, wind=46, muraiki=52, orn="Kari Flick", ornamt=58, atk=55, rel=340, rmix=48, rsize=78, **SOLO),
    prog("Temple Wind", flute="Shakuhachi", breath=78, muraiki=88, chiff=64, wind=52, over=26, orn="Kari Flick", ornamt=72, ornspeed=58, emix=26, etime="1/2", rmix=58, rsize=88, **SOLO),
    prog("Deep Root Cane", flute="Shakuhachi", trans=-12, size=48, breath=66, wind=44, muraiki=66, meridepth=70, rmix=44, rsize=76, **SOLO),
    prog("Breath Only", flute="Shakuhachi", breath=44, subtone=72, wind=82, leak=62, muraiki=80, atk=120, rel=480, rmix=50, rsize=80),

    # ---- Bansuri (4) ----
    prog("Dawn Bansuri", flute="Bansuri", breath=70, wind=20, chiff=22, glide=110, orn="Meend", ornamt=48, ornspeed=42, vib=24, rmix=38, rsize=66, **SOLO),
    prog("Evening Raga", flute="Bansuri", trans=-5, size=28, breath=64, wind=24, glide=150, orn="Meend", ornamt=66, ornspeed=34, vib=32, vrate=4.6, rmix=46, rsize=76, **SOLO),
    prog("Silk Bamboo", flute="Bansuri", breath=66, wind=16, bright=44, atk=52, rel=260, players="Two", apart=36, detune=6, rmix=42, rsize=70),
    prog("Monsoon Glide", flute="Bansuri", breath=72, glide=220, scoop=-38, orn="Meend", ornamt=72, ornspeed=28, emix=28, etime="1/4", efb=40, rmix=50, rsize=82, **SOLO),

    # ---- Ney (5) ----
    prog("Desert Ney", flute="Ney", breath=70, wind=42, chiff=46, muraiki=56, meridepth=72, vib=28, vstyle="Throat", rmix=44, rsize=74, **SOLO),
    prog("Whisper Dem", flute="Ney", trans=-5, breath=54, subtone=44, wind=62, leak=36, atk=74, rel=320, rmix=52, rsize=82, **SOLO),
    prog("Searing Overblow", flute="Ney", breath=84, over=52, angle=26, wind=48, muraiki=64, vib=34, vstyle="Throat", vrate=6.0, rmix=36, **SOLO),
    prog("Caravan Dusk", flute="Ney", players="Two", apart=50, detune=12, breath=66, wind=48, scoop=-28, emix=34, etime="1/8 D", efb=44, rmix=48, rsize=78),

    # ---- Tin Whistle (6) ----
    prog("Irish Penny", flute="Tin Whistle", breath=76, chiff=64, wind=16, orn="Cut", ornamt=52, ornspeed=72, ornprob=74, vib=18, rmix=26, rsize=50, **SOLO),
    prog("Session Roll", flute="Tin Whistle", breath=78, chiff=68, orn="Roll", ornamt=58, ornspeed=68, ornprob=78, vib=22, vrate=5.8, rmix=30, rsize=54, **SOLO),
    prog("Low Whistle", flute="Tin Whistle", trans=-12, size=62, bright=48, breath=72, chiff=52, wind=28, orn="Tap", ornamt=46, ornspeed=54, rmix=40, rsize=68, **SOLO),
    prog("High Jig", flute="Tin Whistle", trans=12, size=-30, breath=80, chiff=72, tongue=70, orn="Cut", ornamt=48, ornspeed=84, vib=12, rmix=24, **SOLO),

    # ---- Hybrids, Ensembles & Creative FX ----
    prog("Stopped Silver", flute="Concert", stop=92, focus=20, wind=26, chiff=42, panbleed=24, rmix=38, rsize=66),
    prog("Glass Shakuhachi", flute="Shakuhachi", material="Glass", bright=72, over=24, wind=30, cmix=32, emix=28, etime="1/4 D", rmix=56, rsize=86),
    prog("Bamboo Pipe Organ", flute="Pan Flute", material="Wood", players="Four", apart=76, detune=8, breath=68, atk=160, rel=620, rmix=58, rsize=86),
    prog("Dusty Crate Flute", flute="Alto", lofi=64, wow=52, dust=44, hiss=28, hcut=4200, bits=28, srate=24, wind=32, rmix=24),
    prog("Tape Melody", flute="Bansuri", lofi=54, wow=64, flutter=42, tape=52, drops=24, hcut=4600, emix=32, etime="Tape", efb=44, rmix=38),
    prog("Dub Whistle", flute="Tin Whistle", emix=62, etime="1/8 D", efb=64, etone=32, dec=220, sus=40, tongue=70, rmix=34, vib=0),
    prog("Cloud Ensemble", flute="Concert", players="Four", apart=82, detune=11, atk=420, rel=1100, breath=56, wind=32, cmix=42, ctype="Ensemble", rmix=62, rsize=88, air=64),
    prog("Phased Ney", flute="Ney", pmix=78, prate=0.22, pdepth=72, pfb=44, wind=42, rmix=44, rsize=74, **SOLO),
    prog("Overblown Crystal", flute="Concert", material="Glass", over=74, breath=82, wind=24, crook=24, emix=34, etime="1/4", efb=48, rmix=60, rsize=90),
    prog("Vintage Radio Flute", flute="Alto", amp="Vintage Mic", drive=24, lofi=46, mono=95, hum=18, hiss=30, dust=26, vib=34, rmix=18),
    # ---- Added in 0.3.0 (always at the end: projects remember programs by number) ----
    prog("Court Trill", orn="Trill", ornamt=50, ornspeed=62, ornprob=30, breath=72, chiff=22, wind=16, vib=12, rmix=36, rsize=64, **SOLO),
    prog("Whistle Trill", flute="Tin Whistle", orn="Trill", ornamt=50, ornspeed=74, ornprob=30, breath=74, chiff=56, vib=8, rmix=28, **SOLO),
]


def main():
    levels_file = root / "tools/bank_levels.json"
    levels = json.loads(levels_file.read_text(encoding="utf-8")) if levels_file.exists() else {}
    if "--level" in sys.argv:
        for path in sorted((root / "build").glob("levels*.txt")):
            for line in path.read_text(encoding="utf-8").splitlines():
                parts = line.split("\t")
                if len(parts) >= 4:
                    name, rms, peak = parts[0], float(parts[1]), float(parts[2])
                    cur = levels.get(name, panel.params[0][2])
                    want = cur + (TARGET_DB - rms)
                    if peak > 1e-4:
                        import math
                        cap = cur + 20.0 * math.log10(PEAK_MAX / peak)
                        want = min(want, max(cap, cur + (FLOOR_DB - rms)))
                    levels[name] = round(max(-24.0, min(5.5, want)), 1)
        levels_file.write_text(json.dumps(levels, indent=2) + "\n", encoding="utf-8")

    out = [
        "// Written by tools/bank.py: do not edit.",
        "#pragma once",
        '#include "fl_params.h"',
        "namespace fl {",
        "struct PVal { int id; float value; };",
        "struct Program { const char* name; const PVal* values; int count; };",
    ]
    for idx, (name, vals) in enumerate(PROGRAMS):
        v = dict(vals)
        if name in levels:
            v["volume"] = levels[name]
        items = ", ".join("{k%s, %sf}" % (k, ("%.4f" % float(val)).rstrip("0").rstrip(".") + (".0" if "." not in ("%.4f" % float(val)).rstrip("0").rstrip(".") else "")) for k, val in v.items())
        out.append("static const PVal kProg%d[] = {%s};" % (idx, items or "{kvolume, -5.5f}"))
    out.append("static const Program factoryBank[] = {")
    for idx, (name, vals) in enumerate(PROGRAMS):
        n = len(vals) + (1 if name in levels and "volume" not in vals else 0)
        out.append('  {"%s", kProg%d, %d},' % (name, idx, max(1, n)))
    out.append("};")
    out.append("constexpr int kNumPrograms = %d;" % len(PROGRAMS))
    out.append("}  // namespace fl")
    (root / "src/fl_bank.h").write_text("\n".join(out) + "\n", encoding="utf-8")
    print("bank: %d programs written to src/fl_bank.h" % len(PROGRAMS))


if __name__ == "__main__":
    main()
