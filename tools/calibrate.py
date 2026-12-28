"""Measures pitch and loudness across all 7 flutes x 11 pitches and writes src/fl_cal.h.

    python tools/calibrate.py [--fresh]
"""
import math, pathlib, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
root = pathlib.Path(__file__).resolve().parents[1]
F, N = 7, 11
TARGET = -15.0
head = (root / "src/fl_cal.h").read_text(encoding="utf-8")


def table(name):
    m = re.search(name + r"\[kCalF\]\[kCalN\] = \{(.*?)\};", head, re.S)
    v = [float(x.rstrip("f")) for x in re.findall(r"-?\d+\.?\d*f?", m[1])]
    return v if len(v) == F * N and "--fresh" not in sys.argv else [0.0] * (F * N)


def write(off, lev):
    text = head
    for name, t in (("calOffset", off), ("calLevel", lev)):
        rows = ",\n".join("  {" + ", ".join("%.5ff" % t[f * N + o] for o in range(N)) + "}" for f in range(F))
        text = re.sub(name + r"\[kCalF\]\[kCalN\] = \{.*?\};", lambda _: name + "[kCalF][kCalN] = {\n" + rows + "};", text, flags=re.S)
    (root / "src/fl_cal.h").write_text(text, encoding="utf-8")


def play():
    subprocess.run([sys.executable, root / "tools/build_cal.py"], check=True)
    exe = root / ("build/cal.exe" if sys.platform == "win32" else "build/cal")
    with ThreadPoolExecutor(6) as pool:
        out = "".join(pool.map(lambda f: subprocess.run([str(exe), "44100", str(f), "pitch"], check=True, capture_output=True, text=True).stdout, range(F)))
    return [[float(x) for x in l.split()] for l in out.splitlines() if l.strip()]


off, lev = table("calOffset"), table("calLevel")
write(off, lev)
for turn in range(5):
    worst = 0.0
    silent = 0
    for f, o, hz, want, got, level, peak in play():
        i = int(f) * N + int(o)
        if got > 0 and level > -50:
            c = 1200.0 * math.log2(want / got)
            worst = max(worst, abs(c))
            if abs(c) < 240:
                lim = 0.03
                off[i] = max(-lim, min(lim, off[i] + 0.7 * (got - want) / want))
        else:
            silent += 1
        if level > -60:
            lev[i] = max(-18.0, min(12.0, lev[i] + 0.85 * (TARGET - level)))
    write(off, lev)
    print("turn %d: worst %.1f cents, silent %d" % (turn + 1, worst, silent))
