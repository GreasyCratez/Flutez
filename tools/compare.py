"""Measures real flute recordings and Flutez with the same ruler.

    python tools/compare.py [<folder with the VSCO-2-CE flute>]      (CC0; default: briefs/NineLivez-src in the SDK)

Per note: harmonics 2..8 against the first (dB), breath noise between the harmonics per band against the tone (dB), rise time of the tone,
vibrato (rate, cents, dB) and how much the top moves with it.
"""
import os, pathlib, subprocess, sys, tempfile, warnings
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from scipy.io import wavfile
from scipy.fft import next_fast_len
from scipy.ndimage import uniform_filter1d
from scipy.signal import butter, sosfiltfilt, hilbert as _hilbert
root = pathlib.Path(__file__).resolve().parents[1]
REC = root.parents[1] / "briefs/NineLivez-src/VSCO-2-CE/Woodwinds/Flute/susvib"
BANDS = [(300, 1000), (1000, 2500), (2500, 5000), (5000, 9000), (9000, 15000)]


def hilbert(x):
    return _hilbert(x, next_fast_len(len(x)))[:len(x)]


def mean(x, k):
    return uniform_filter1d(x, max(1, k), mode="constant")


def play(script):
    exe = root / "build/play.exe"
    fd, raw = tempfile.mkstemp(".raw", dir=root / "build")
    os.close(fd)
    subprocess.run([str(exe), raw], input=script, text=True, check=True)
    x = np.fromfile(raw, np.float32).reshape(-1, 2)
    os.remove(raw)
    return 48000, x.mean(1).astype(float)


def f0_of(x, sr, guess=None):
    s = x[int(.5 * sr):int(1.5 * sr)]
    s = s - s.mean()
    n = 1 << 18
    p = np.abs(np.fft.rfft(s * np.hanning(len(s)), n)) ** 2
    ac = np.fft.irfft(np.abs(np.fft.rfft(s, n)) ** 2)
    lo, hi = int(sr / 2500), int(sr / 120)
    if guess:
        lo, hi = int(sr / guess / 1.06), int(sr / guess * 1.06) + 1
    ac = ac[:hi + 2] / ac[0] / (1 - np.arange(hi + 2) / len(s))
    m = ac[lo:hi].max()
    k = lo + next(i for i in range(1, hi - lo - 1) if ac[lo + i] > .93 * m and ac[lo + i] >= ac[lo + i - 1] and ac[lo + i] >= ac[lo + i + 1])
    return sr / k


def band(x, sr, lo, hi):
    return sosfiltfilt(butter(3, [lo, min(hi, .49 * sr)], "band", fs=sr, output="sos"), x)


def measure(x, sr, guess=None):
    env = np.sqrt(np.maximum(0, mean(x ** 2, int(.01 * sr))))
    on = np.argmax(env > .02 * env.max())
    x = x[max(0, on - int(.02 * sr)):]
    f = f0_of(x, sr, guess)
    s = x[int(.4 * sr):int(min(1.9 * sr, len(x) - .1 * sr))]
    # follow the pitch, then unwarp: a vibrato must not count as noise
    h = hilbert(band(s, sr, .75 * f, 1.3 * f))
    ph = np.unwrap(np.angle(h)) / 2 / np.pi
    fi = np.gradient(ph) * sr
    k = int(.02 * sr); smooth = mean(fi, k)[k:-k]
    N = 96
    grid = np.arange(ph[0], ph[-1], 1 / N)
    ph = np.maximum.accumulate(ph)
    y = np.interp(grid, ph, s)
    cyc = 16; L = cyc * N
    frames = [y[i:i + L] * np.hanning(L) for i in range(0, len(y) - L, L // 2)]
    P = np.mean([np.abs(np.fft.rfft(q)) ** 2 for q in frames], 0)
    har = np.array([P[cyc * m - 1:cyc * m + 2].sum() for m in range(1, 13)])
    har[[m for m in range(12) if (m + 1) * f > .45 * sr]] = 1e-12
    out = {"f": f, "har": 10 * np.log10(har / har[0])}
    # noise: the bins midway between harmonics
    noise = []
    for lo, hi in BANDS:
        e = c = 0
        for m in range(0, 47):
            for b in range(cyc * m + 4, cyc * m + 13):
                hz = b / cyc * f
                if lo <= hz < hi and hz < .45 * sr: e += P[b]; c += 1
        noise.append(10 * np.log10(e / c * (hi - lo) / (f / cyc) / har.sum()) if c else np.nan)
    out["noise"] = np.array(noise)
    # rise: 10 % to 80 % of the first harmonic, and the pitch there
    a = np.abs(hilbert(band(x[:int(1.0 * sr)], sr, .75 * f, 1.3 * f))); a = mean(a, k // 2)
    top = np.median(a[int(.4 * sr):int(.8 * sr)])
    i1, i2 = np.argmax(a > .1 * top), np.argmax(a > .8 * top)
    out["rise"] = 1000 * (i2 - i1) / sr
    v = 1200 * np.log2(np.clip(smooth, 1, None) / np.median(smooth))
    amp = np.abs(h); amp = 20 * np.log10(mean(amp, k)[k:-k] + 1e-9)
    hi = np.abs(hilbert(band(s, sr, 2.6 * f, 5.4 * f))); hi = 20 * np.log10(mean(hi, k)[k:-k] + 1e-9)

    def wob(q):
        q = q - mean(q, int(.4 * sr))
        q = q[int(.25 * sr):-int(.25 * sr)]
        S = np.abs(np.fft.rfft(q * np.hanning(len(q)), 1 << 19)); fr = np.fft.rfftfreq(1 << 19, 1 / sr)
        w = (fr > 3) & (fr < 8); j = np.argmax(S * w)
        return fr[j], 4 * S[j] / len(q)
    r, c = wob(v); out["vib"] = (r, c, wob(amp)[1], wob(hi)[1])
    out["level"] = 20 * np.log10(np.sqrt(np.mean(s ** 2)) + 1e-9)
    return out


def row(name, m):
    print("%-22s %6.0f | %s | %s | %4.0f ms | %.1f Hz %4.0f ct %4.1f dB top %4.1f" % (name, m["f"], " ".join("%4.0f" % max(-99, q) for q in m["har"][1:8]),
          " ".join("%4.0f" % q for q in m["noise"]), m["rise"], *m["vib"]))


HEAD = "%-22s %6s | %s | %s | %s | %s" % ("", "Hz", "harmonics 2..8 (dB)              ", "noise .3-1-2.5-5-9-15k  ", "rise", "vibrato")
DRY = "set rmix 0\nset emix 0\nset volume 0\n"
if __name__ == "__main__":
    rec = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else REC
    warnings.filterwarnings("ignore")

    def pair(p):
        sr, x = wavfile.read(p)
        x = x.astype(float) / (np.abs(x).max() + 1e-9)
        x = x.mean(1) if x.ndim > 1 else x
        a = measure(x[:3 * sr], sr)
        note = round(69 + 12 * np.log2(a["f"] / 440))
        sr, x = play(DRY + "run .2\non %d 100\nrun 2.6\noff %d\nrun .3\n" % (note, note))
        return p.stem.replace("LDFlute_susvib_", "real "), a, note, measure(x, sr, 440 * 2 ** ((note - 69) / 12))
    print(HEAD)
    with ThreadPoolExecutor(6) as pool:
        for name, a, note, b in sorted(pool.map(pair, rec.glob("*.wav")), key=lambda q: q[2]):
            row(name, a); row("  Flutez %d" % note, b)
