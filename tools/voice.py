"""The seven flutes' tone: which harmonics are heard at which pitch. Writes src/fl_voice.h.

    python tools/voice.py            fits the weights until the finished instrument measures as TARGET says (needs build/cal.exe)

CONCERT comes from CC0 recordings (VSCO 2 Community Edition, "LDFlute susvib"; tools/compare.py measures them the same way). There are no
recordings behind the other six: they are set by ear-knowledge and literature on the instruments, and say so in the README.
Each line: MIDI note, then harmonics 2, 3, ... in dB against the first. Lines are joined smoothly; the rest falls on by `fall` dB each.
"""
import math, pathlib, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
root = pathlib.Path(__file__).resolve().parents[1]
F, N, H = 7, 21, 16
CONCERT = [(60, 5, 4, 0, -9, -12, -11, -15), (64, 4, 6, -2, -4, -11, -14, -16), (69, -1, -4, -7, -12, -19, -25, -29), (72, 2, 0, -9, -8, -19, -26, -30),
           (76, -8, -14, -23, -33, -35, -42, -46), (81, -9, -15, -28, -34, -38, -42, -46), (84, -12, -18, -33, -34, -45, -47, -51), (88, -17, -23, -32, -43, -45, -50, -52),
           (93, -26, -27, -44, -44, -50, -54, -58), (96, -30, -34, -52, -52, -58, -63, -68)]


def moved(rows, semis, *more):
    return [(n + semis, *(x + (more[i] if i < len(more) else more[-1]) for i, x in enumerate(r))) for n, *r in rows]


TARGET = [
    CONCERT,
    moved(CONCERT, -5, 0, -2, -4, -5, -6, -7, -8),                                                        # alto: a fourth lower, softer top
    [(48, -26, -9, -34, -20, -42, -30, -48), (60, -27, -12, -38, -26, -46, -38, -54), (72, -29, -17, -42, -34, -52, -48, -60), (84, -32, -24, -48, -44, -58, -58, -66), (96, -36, -32, -54, -54, -64, -66, -72)],
    [(50, 2, 3, -1, -4, -8, -10, -13), (62, -1, 0, -5, -9, -14, -18, -22), (69, -4, -5, -12, -16, -22, -27, -31), (74, -10, -14, -22, -28, -34, -38, -42), (86, -16, -22, -33, -40, -46, -50, -54), (98, -26, -32, -46, -52, -58, -60, -64)],
    [(52, 2, -1, -5, -12, -17, -21, -25), (62, 0, -5, -10, -18, -24, -28, -32), (70, -5, -11, -19, -27, -33, -38, -42), (76, -12, -19, -28, -36, -42, -46, -50), (88, -19, -27, -39, -46, -52, -56, -60), (98, -28, -35, -50, -55, -60, -64, -68)],
    [(52, 4, 3, 0, -3, -6, -10, -12), (62, 3, 2, -2, -6, -10, -14, -17), (70, 0, -1, -6, -11, -16, -21, -25), (76, -4, -8, -15, -21, -27, -32, -36), (88, -12, -18, -28, -35, -41, -45, -49), (98, -22, -29, -42, -48, -54, -58, -62)],
    [(62, -7, -9, -17, -20, -27, -31, -36), (74, -10, -14, -23, -28, -34, -39, -43), (81, -14, -19, -29, -34, -40, -45, -49), (86, -17, -23, -34, -40, -46, -50, -54), (98, -25, -32, -45, -51, -57, -60, -64)],
]


def target(f, note):
    """Harmonics 2..16 at a note: a weighted mean of the lines around it, so that one odd recording does not make one odd key."""
    rows = TARGET[f]
    note = min(rows[-1][0], max(rows[0][0], note))
    ws = [(math.exp(-0.5 * ((note - r[0]) / 2.6) ** 2) + 1e-9, r[1:]) for r in rows] if len(rows) > 7 else None
    if ws is None:
        k = next(i for i in range(len(rows) - 1) if note <= rows[i + 1][0])
        x = (note - rows[k][0]) / (rows[k + 1][0] - rows[k][0])
        ws = [(1 - x, rows[k][1:]), (x, rows[k + 1][1:])]
    s = sum(w for w, _ in ws)
    v = [sum(w * r[i] for w, r in ws) / s for i in range(7)]
    fall = min(-2.2, (v[6] - v[3]) / 4)
    return v + [v[6] + fall * (i + 1) for i in range(H - 8)]


def write(w):
    text = ["// Written by tools/voice.py: do not edit. Weights of harmonics 1..16, per flute and per quarter octave from 110 Hz up.", "#pragma once", "namespace fl {",
            "constexpr int kVoiceN = %d;" % N, "static const float voiceTable[7][kVoiceN][16] = {"]
    for f in range(F):
        text += ["  {"] + ["    {" + ", ".join("%.5ff" % (10 ** (x / 20)) for x in w[f][k]) + "}," for k in range(N)] + ["  },"]
    (root / "src/fl_voice.h").write_text("\n".join(text + ["};", "}  // namespace fl", ""]), encoding="utf-8")


if __name__ == "__main__":
    goal = [[[0.0] + target(f, 45 + 3 * k) for k in range(N)] for f in range(F)]
    w = [[list(r) for r in fl] for fl in goal]
    write(w)
    for turn in range(3):
        subprocess.run([sys.executable, root / "tools/build_cal.py"], check=True, stdout=subprocess.DEVNULL)
        exe = root / ("build/cal.exe" if sys.platform == "win32" else "build/cal")
        with ThreadPoolExecutor(6) as pool:
            out = "".join(pool.map(lambda f: subprocess.run([str(exe), "44100", str(f)], check=True, capture_output=True, text=True).stdout, range(F)))
        miss = []
        for line in out.splitlines():
            f, k, *got = line.split()
            f, k, got = int(f), int(k), [float(x) for x in got]
            for h in range(1, H):
                if (h + 1) * 110 * 2 ** (k / 4) > 15000 or goal[f][k][h] < -48: continue
                e = goal[f][k][h] - got[h]
                miss.append((abs(e), f, 45 + 3 * k, h + 1, goal[f][k][h], got[h]))
                w[f][k][h] = max(-90.0, min(20.0, w[f][k][h] + 0.9 * e))
        miss.sort(reverse=True)
        print("turn %d: harmonics off by %.1f dB on average, worst %.1f" % (turn + 1, sum(m[0] for m in miss) / len(miss), miss[0][0]))
        if "-v" in sys.argv: print(*("   flute %d note %d harmonic %d: want %.0f got %.0f" % m[1:] for m in miss[:12]), sep="\n")
        if turn < 2: write(w)
