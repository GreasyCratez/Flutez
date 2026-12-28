// Flutez calibration probe: measures fundamental period and RMS for all 7 flutes x 11 pitches.
#include "fl_engine.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace fl;

static float measurePeriod(const std::vector<float>& x, float expect)
{
    const int n = (int)x.size();
    const int lo = std::max(6, (int)(expect * 0.72f));
    const int hi = std::min(n / 2 - 2, (int)(expect * 1.38f));
    if (lo >= hi) return 0;
    double best = -1e30;
    int bestLag = 0;
    std::vector<double> r(hi + 2, 0.0);
    for (int lag = lo; lag <= hi; ++lag)
    {
        double num = 0, da = 0, db = 0;
        const int len = n - lag;
        for (int i = 0; i < len; ++i)
        {
            const double a = x[i], b = x[i + lag];
            num += a * b; da += a * a; db += b * b;
        }
        const double c = (da > 1e-12 && db > 1e-12) ? num / std::sqrt(da * db) : 0.0;
        r[lag] = c;
        if (c > best) { best = c; bestLag = lag; }
    }
    if (best < 0.35 || bestLag <= lo || bestLag >= hi) return 0;
    const double y0 = r[bestLag - 1], y1 = r[bestLag], y2 = r[bestLag + 1];
    const double den = y0 - 2.0 * y1 + y2;
    const double delta = std::fabs(den) > 1e-12 ? 0.5 * (y0 - y2) / den : 0.0;
    return float(bestLag + clampf(float(delta), -0.5f, 0.5f));
}

int main(int argc, char** argv)
{
    const float sr = argc > 1 ? (float)std::atof(argv[1]) : 44100.0f;
    const bool pitch = argc > 3;                             // cal <rate> <flute> pitch
    if (argc > 2 && !pitch)                                           // the harmonics instead: flute, step, 1..16 in dB against the first
    {
        const int only = std::atoi(argv[2]);
        for (int f = only; f <= only; ++f)
            for (int k = 0; k < kVoiceN; ++k)
            {
                Band b; b.reset(sr);
                b.ctl.flute = f; b.ctl.vib = 0; b.ctl.human = 0; b.ctl.wind = 0; b.ctl.chiff = 0; b.ctl.muraiki = 0; b.ctl.leak = 0; b.ctl.keyNoise = 0; b.ctl.panBleed = 0;
                b.noteOn(0, 45 + 3 * k, 0.8f);
                const float hz = 110.0f * std::exp2(0.25f * k);
                std::vector<float> x; float L[TICK], R[TICK];
                for (int i = 0; i < (int)(0.75f * sr); i += TICK) { b.render(L, R, TICK); if (i > 0.4f * sr) x.insert(x.end(), L, L + TICK); }
                std::printf("%d %d", f, k);
                // the true pitch first (a cent at the first is 16 at the last), from how the phase of the first turns between two halves
                auto bin = [&](double at, size_t from, size_t len, double& re, double& im) {
                    const double w = 2 * 3.14159265358979 * at / sr, cw = std::cos(w), sw = std::sin(w), v = 2 * 3.14159265358979 / len, cv = std::cos(v), sv = std::sin(v);
                    double c = 1, s = 0, gc = 1, gs = 0; re = im = 0;
                    for (size_t i = 0; i < len; ++i) { const double y = x[from + i] * (0.5 - 0.5 * gc); re += y * c; im -= y * s; double q = c * cw - s * sw; s = s * cw + c * sw; c = q; q = gc * cv - gs * sv; gs = gs * cv + gc * sv; gc = q; }
                };
                const size_t half = x.size() / 2;
                double r1, i1, r2, i2; bin(hz, 0, half, r1, i1); bin(hz, half, half, r2, i2);
                const double turn = std::remainder(std::atan2(i2, r2) - std::atan2(i1, r1) - 2 * 3.14159265358979 * hz * half / sr, 2 * 3.14159265358979);
                const double f1 = hz + turn * sr / half / 2 / 3.14159265358979;
                double first = 0;
                for (int h = 1; h <= 16; ++h)
                {
                    double re, im; bin(f1 * h, 0, x.size(), re, im);
                    const double a = 10 * std::log10(re * re + im * im + 1e-20);
                    if (h == 1) first = a;
                    std::printf(" %.2f", f1 * h > 0.45 * sr ? -99.0 : a - first);
                }
                std::printf("\n");
            }
        return 0;
    }
    const int total = (int)(sr * 0.65f);
    const int skip = (int)(sr * 0.25f);
    std::vector<float> buf(total - skip);
    const int first_ = pitch ? std::atoi(argv[2]) : 0, last_ = pitch ? first_ : kCalF - 1;
    for (int f = first_; f <= last_; ++f)
    {
        for (int o = 0; o < kCalN; ++o)
        {
            const float hz = 110.0f * std::exp2(0.5f * o);
            const int note = (int)std::round(69.0f + 12.0f * std::log2(hz / 440.0f));
            const float trueHz = 440.0f * std::exp2((note - 69.0f) / 12.0f);
            Band b;
            b.reset(sr);
            b.ctl.flute = f;
            b.ctl.vib = 0;
            b.ctl.human = 0;
            b.ctl.wind = 0.05f;
            b.ctl.chiff = 0.05f;
            b.ctl.muraiki = 0;
            b.ctl.keyNoise = 0;
            b.ctl.panBleed = 0;
            b.ctl.breath = 0.72f;
            b.noteOn(0, note, 0.8f);
            float L[TICK], R[TICK];
            double sq = 0;
            float peak = 0;
            int out = 0;
            for (int pos = 0; pos < total; pos += TICK)
            {
                b.render(L, R, TICK);
                for (int i = 0; i < TICK && pos + i < total; ++i)
                {
                    const float s = 0.5f * (L[i] + R[i]);
                    if (pos + i >= skip)
                    {
                        buf[out++] = s;
                        sq += double(s) * s;
                        if (std::fabs(s) > peak) peak = std::fabs(s);
                    }
                }
            }
            const float rms = (float)std::sqrt(sq / std::max(1, out));
            const float db = rms > 1e-6f ? 20.0f * std::log10(rms) : -120.0f;
            const float want = sr / trueHz;
            const float got = measurePeriod(buf, want);
            std::printf("%d %d %.2f %.4f %.4f %.2f %.4f\n", f, o, trueHz, want, got, db, peak);
        }
    }
    return 0;
}
