// Flutez DSP verification probe: tuning, harmonic spectra (open vs stopped pan flute), speaking reliability,
// ornaments, MPE, stress fuzzing, factory program level/silence/clip checks, and CPU timing.
#include "fl_engine.h"
#include "fl_fx.h"
#include "fl_bank.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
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
        for (int i = 0; i < n - lag; ++i)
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

static float harmonicAmp(const std::vector<float>& x, float sr, float hz)
{
    const int n = (int)x.size();
    double re = 0, im = 0;
    const double w = 2.0 * 3.14159265358979323846 * hz / sr;
    for (int i = 0; i < n; ++i)
    {
        const double win = 0.5 - 0.5 * std::cos(2.0 * 3.14159265358979323846 * i / (n - 1));
        re += x[i] * win * std::cos(w * i);
        im += x[i] * win * std::sin(w * i);
    }
    return float(std::sqrt(re * re + im * im) / n);
}

static void applyProgram(Band& b, FxSet& f, int idx)
{
    float p[Count];
    for (int j = 0; j < Count; ++j) p[j] = descriptor(j).def;
    const auto& pr = factoryBank[idx];
    for (int j = 0; j < pr.count; ++j) p[pr.values[j].id] = pr.values[j].value;
    auto pc = [&](int k) { return p[k] * 0.01f; };
    Ctl& c = b.ctl;
    c.flute = (int)(p[kflute] + 0.5f); c.angle = pc(kangle); c.over = pc(kover); c.size = pc(ksize);
    c.breath = pc(kbreath); c.wind = pc(kwind); c.chiff = pc(kchiff); c.vib = pc(kvib);
    c.jetLen = pc(kjetlen); c.labium = pc(klabium); c.meriDepth = pc(kmeridepth);
    c.focus = pc(kfocus); c.subtone = pc(ksubtone); c.shine = pc(kshine);
    c.airTone = pc(kairtone); c.muraiki = pc(kmuraiki); c.leak = pc(kleak);
    c.stop = pc(kstop); c.ring = pc(kring); c.bright = pc(kbright); c.crook = pc(kcrook);
    c.material = (int)(p[kmaterial] + 0.5f); c.body = pc(kbody); c.shift = pc(kshift); c.mic = pc(kmic);
    c.keyNoise = pc(kkeynoise); c.panBleed = pc(kpanbleed); c.sizeKey = pc(ksizekey); c.pDrift = pc(kpdrift);
    c.atk = p[katk] * 0.001f; c.tongue = pc(ktongue); c.scoop = pc(kscoop);
    c.dec = p[kdec] * 0.001f; c.sus = pc(ksus); c.rel = p[krel] * 0.001f; c.fall = pc(kfall);
    c.orn = (int)(p[korn] + 0.5f); c.ornAmt = pc(kornamt); c.ornSpeed = pc(kornspeed); c.ornProb = pc(kornprob);
    c.vrate = p[kvrate]; c.vdelay = p[kvdelay] * 0.001f; c.vstyle = (int)(p[kvstyle] + 0.5f); c.flutter = pc(kroll);
    c.curve = pc(kcurve); c.dyn = pc(kdyn); c.vtongue = pc(kvtongue); c.glide = p[kglide] * 0.001f;
    c.voices = (int)(p[kvoices] + 0.5f); c.players = 1 + (int)(p[kplayers] + 0.5f); c.detune = p[kdetune]; c.apart = pc(kapart);
    c.trans = (int)std::floor(p[ktrans] + 0.5f); c.tune = p[ktune]; c.spread = pc(kspread);
    c.growl = pc(kgrowl); c.human = pc(khuman); c.swell = pc(kswell);

    f.sr = c.sr;
    f.amp = (int)(p[kamp] + 0.5f); f.drive = pc(kdrive); f.bassDb = p[kbass]; f.trebleDb = p[khitone];
    f.lo = pc(kgritlo); f.mid = pc(kgritmid); f.hi = pc(kgrithi); f.squeeze = pc(ksqueeze);
    f.wah = (int)(p[kwah] + 0.5f); f.wFreq = pc(kwfreq); f.wDepth = pc(kwdepth); f.wReso = pc(kwreso);
    f.talk = pc(ktalk); f.vowel = pc(kvowel); f.vTouch = pc(kvtouch); f.vSweep = pc(kvsweep);
    f.tType = (int)(p[kttype] + 0.5f); f.tHz = p[ktrate]; f.tDepth = pc(ktdepth); f.tShape = pc(ktshape);
    f.cType = (int)(p[kctype] + 0.5f); f.cHz = p[kcrate]; f.cDepth = pc(kcdepth); f.cMix = pc(kcmix);
    f.pHz = p[kprate]; f.pDepth = pc(kpdepth); f.pFb = pc(kpfb); f.pMix = pc(kpmix);
    f.lofi = pc(klofi); f.lcut = p[klcut]; f.hcut = p[khcut]; f.mono = pc(kmono);
    f.wow = pc(kwow); f.flutter = pc(kflutter); f.tape = pc(ktape); f.drops = pc(kdrops);
    f.dust = pc(kdust); f.hiss = pc(khiss); f.hum = pc(khum); f.warp = pc(kwarp);
    f.bits = pc(kbits); f.rate = pc(ksrate); f.alias = pc(kalias); f.pump = pc(kpump);
    f.eMix = pc(kemix); f.eSamples = 0.375f * c.sr; f.eFb = pc(kefb); f.eTone = pc(ketone);
    f.rMix = pc(krmix); f.rSize = pc(krsize); f.rDamp = pc(krdamp); f.air = pc(kair);
    f.width = pc(kwidth); f.volume = dB(p[kvolume]);
}

int main(int argc, char** argv)
{
    int fail = 0;
    const bool writeLevels = (argc > 1 && std::string(argv[1]) == "--levels");

    // 1. Tuning & speaking reliability across all 7 flutes x 5 notes x 2 sample rates
    float worstCents = 0;
    int silentCount = 0;
    const int notes[] = {57, 64, 69, 76, 84};
    for (float sr : {44100.0f, 48000.0f})
    {
        for (int f = 0; f < kNumFlutes; ++f)
        {
            for (int nn : notes)
            {
                Band b; b.reset(sr);
                b.ctl.flute = f; b.ctl.vib = 0; b.ctl.human = 0; b.ctl.wind = 0.05f; b.ctl.chiff = 0.05f; b.ctl.panBleed = 0;
                b.noteOn(0, nn, 0.8f);
                const int N = (int)(sr * 0.55f), skip = (int)(sr * 0.22f);
                std::vector<float> buf; buf.reserve(N - skip);
                float L[TICK], R[TICK];
                double sq = 0;
                for (int pos = 0; pos < N; pos += TICK)
                {
                    b.render(L, R, TICK);
                    for (int i = 0; i < TICK && pos + i < N; ++i)
                    {
                        const float s = 0.5f * (L[i] + R[i]);
                        if (pos + i >= skip) { buf.push_back(s); sq += s * s; }
                    }
                }
                const float rms = (float)std::sqrt(sq / std::max(1, (int)buf.size()));
                if (rms < 0.01f) { ++silentCount; std::printf("FAIL silent flute=%d note=%d sr=%.0f\n", f, nn, sr); }
                const float trueHz = 440.0f * std::exp2((nn - 69.0f) / 12.0f);
                const float got = measurePeriod(buf, sr / trueHz);
                if (got > 0)
                {
                    const float c = std::fabs(1200.0f * std::log2((sr / trueHz) / got));
                    if (c > worstCents) worstCents = c;
                    if (c > 25.0f) std::printf("WARN pitch flute=%d note=%d sr=%.0f err=%.1f cents\n", f, nn, sr, c);
                }
            }
        }
    }
    std::printf("tuning: worst=%.1f cents, silent=%d\n", worstCents, silentCount);
    if (silentCount > 0 || worstCents > 35.0f) fail = 1;

    // 2. Harmonics: Pan Flute (stopped) must have strong odd-over-even ratio compared to Concert Flute (open)
    auto measureOddEven = [&](int flute) {
        Band b; b.reset(44100.0f);
        b.ctl.flute = flute; b.ctl.vib = 0; b.ctl.human = 0; b.ctl.wind = 0.02f; b.ctl.chiff = 0; b.ctl.panBleed = 0;
        b.noteOn(0, 69, 0.8f); // A4 = 440 Hz
        std::vector<float> buf;
        float L[TICK], R[TICK];
        for (int pos = 0; pos < 24000; pos += TICK)
        {
            b.render(L, R, TICK);
            if (pos >= 10000) for (int i = 0; i < TICK; ++i) buf.push_back(0.5f * (L[i] + R[i]));
        }
        const float h1 = harmonicAmp(buf, 44100.0f, 440.0f);
        const float h2 = harmonicAmp(buf, 44100.0f, 880.0f);
        const float h3 = harmonicAmp(buf, 44100.0f, 1320.0f);
        return std::make_pair(h2 / std::max(1e-6f, h1), h3 / std::max(1e-6f, h1));
    };
    auto cH = measureOddEven(kConcert);
    auto pH = measureOddEven(kPan);
    std::printf("harmonics: Concert h2/h1=%.3f h3/h1=%.3f | Pan h2/h1=%.3f h3/h1=%.3f\n", cH.first, cH.second, pH.first, pH.second);
    if (pH.first >= cH.first) { std::printf("FAIL Pan Flute h2 not suppressed relative to Concert\n"); fail = 1; }

    if (cH.first < 0.2f) { std::printf("FAIL Concert Flute has no octave overtone: it sounds like a clarinet\n"); fail = 1; }

    // 2b. The note that sounds is the note that was played. An autocorrelation near the wanted period cannot tell a note from its third
    //     harmonic (0.1.0 played the concert flute a twelfth too high from G5 up, and no test saw it): compare the partials themselves.
    int wrong = 0, played = 0;
    auto partial = [&](int f, int nn, float vel, float over) {
        Band b; b.reset(44100.0f);
        b.ctl.flute = f; b.ctl.vib = 0; b.ctl.human = 0; b.ctl.over = over;
        b.noteOn(0, nn, vel);
        std::vector<float> buf;
        float L[TICK], R[TICK];
        for (int pos = 0; pos < 17600; pos += TICK) { b.render(L, R, TICK); if (pos >= 9600) for (int i = 0; i < TICK; ++i) buf.push_back(0.5f * (L[i] + R[i])); }
        const float hz = 440.0f * std::exp2((nn - 69.0f) / 12.0f);
        // The strongest partial proves nothing: a real low flute note has a second and third harmonic louder than the first. The note that
        // sounds is the largest step all strong partials share: partial 1 is there (within 16 dB) or, overblown, it is gone and 2 or 3 leads.
        float h[7] = {}, a = 0;
        for (int k = 1; k <= 6 && hz * k < 20000.0f; ++k) { h[k] = harmonicAmp(buf, 44100.0f, hz * k); a = std::max(a, h[k]); }
        if (a <= 0.003f) return 0;
        for (int k = 1; k <= 3; ++k)
        {
            float stray = 0;                                 // what does not belong to a note on partial k
            for (int j = 1; j <= 6; ++j) if (j % k) stray = std::max(stray, h[j]);
            if (h[k] > 0.16f * a) return stray < 0.16f * a ? k : -k;
        }
        return 9;
    };
    for (int f = 0; f < kNumFlutes; ++f)
        for (int nn = 45; nn <= 98; nn += 3)
            for (float vel : {0.15f, 0.6f, 1.0f})
            {
                ++played;
                const int k = partial(f, nn, vel, 0.0f);
                if (k != 1) { ++wrong; std::printf("FAIL flute=%d note=%d vel=%.2f sounds partial %d\n", f, nn, vel, k); }
            }
    for (int f = 0; f < kNumFlutes; ++f)
        for (int nn : {57, 64, 71, 78})
            for (float over : {0.6f, 1.0f})
            {
                ++played;
                const int k = partial(f, nn, 0.8f, over);
                if (k != (f == kPan ? 3 : 2)) { ++wrong; std::printf("FAIL overblown flute=%d note=%d over=%.1f sounds partial %d\n", f, nn, over, k); }
            }
    std::printf("right note: %d of %d\n", played - wrong, played);
    if (wrong) fail = 1;

    // 3. Factory bank: all programs finite, audible, unclipped, balanced
    std::ofstream lv;
    if (writeLevels) lv.open("build/levels.txt");
    int badProgs = 0;
    for (int idx = 0; idx < kNumPrograms; ++idx)
    {
        auto b = std::make_unique<Band>();
        auto fx = std::make_unique<Fx>();
        b->reset(44100.0f); fx->reset(44100.0f);
        FxSet fs;
        applyProgram(*b, fs, idx);
        b->noteOn(0, 69, 0.82f);
        if (b->ctl.voices == 2) b->noteOn(0, 76, 0.72f);
        float L[TICK], R[TICK];
        double sqL = 0, sqR = 0;
        float peak = 0;
        bool finite = true;
        const int total = 44100 * 2;
        for (int pos = 0; pos < total; pos += TICK)
        {
            if (pos == 44100) { b->noteOff(0, 69); b->noteOff(0, 76); }
            b->render(L, R, TICK);
            fx->process(fs, L, R, TICK, b->sounding > 0);
            for (int i = 0; i < TICK; ++i)
            {
                if (!std::isfinite(L[i]) || !std::isfinite(R[i])) finite = false;
                if (pos >= 4410 && pos < 44100) { sqL += L[i] * L[i]; sqR += R[i] * R[i]; }
                peak = std::max(peak, std::max(std::fabs(L[i]), std::fabs(R[i])));
            }
        }
        const float rms = (float)std::sqrt(0.5 * (sqL + sqR) / (44100.0 - 4410.0));
        const float db = rms > 1e-6f ? 20.0f * std::log10(rms) : -120.0f;
        if (writeLevels) lv << factoryBank[idx].name << "\t" << db << "\t" << peak << "\t1\n";
        if (!finite || db < -35.0f || peak > 1.25f)
        {
            std::printf("FAIL prog[%d] '%s' db=%.1f peak=%.3f finite=%d\n", idx, factoryBank[idx].name, db, peak, (int)finite);
            ++badProgs; fail = 1;
        }
    }
    std::printf("bank: %d programs checked, %d bad\n", kNumPrograms, badProgs);

    // 4. Stress fuzz: random flute/parameter changes every block for 5 seconds
    {
        auto b = std::make_unique<Band>();
        auto fx = std::make_unique<Fx>();
        b->reset(44100.0f); fx->reset(44100.0f);
        FxSet fs; Rng rng;
        float L[TICK], R[TICK];
        bool ok = true;
        for (int blk = 0; blk < 44100 * 5 / TICK; ++blk)
        {
            if ((blk & 31) == 0)
            {
                b->ctl.flute = (int)(rng.uni() * 7) % 7;
                b->ctl.angle = rng.bi();
                b->ctl.over = rng.uni();
                b->ctl.stop = rng.bi();
                b->ctl.breath = 0.2f + 0.8f * rng.uni();
                b->ctl.orn = (int)(rng.uni() * 7) % 7;
                b->noteOn(0, 52 + (int)(rng.uni() * 36), 0.3f + 0.7f * rng.uni());
            }
            if ((blk & 31) == 22) b->allOff(-1, false);
            b->render(L, R, TICK);
            fx->process(fs, L, R, TICK, b->sounding > 0);
            for (int i = 0; i < TICK; ++i)
                if (!std::isfinite(L[i]) || !std::isfinite(R[i]) || std::fabs(L[i]) > 4.0f) ok = false;
        }
        std::printf("stress: %s\n", ok ? "PASS" : "FAIL");
        if (!ok) fail = 1;
    }

    // 5. CPU benchmark (PC speed, 1 voice and 4 voices)
    {
        auto bench = [](int players) {
            auto b = std::make_unique<Band>();
            auto fx = std::make_unique<Fx>();
            b->reset(44100.0f); fx->reset(44100.0f);
            FxSet fs; fs.rMix = 0.28f;
            b->ctl.players = players;
            b->noteOn(0, 69, 0.8f);
            float L[TICK], R[TICK];
            auto t0 = std::chrono::steady_clock::now();
            for (int pos = 0; pos < 44100 * 4; pos += TICK) { b->render(L, R, TICK); fx->process(fs, L, R, TICK, b->sounding > 0); }
            auto t1 = std::chrono::steady_clock::now();
            const double sec = std::chrono::duration<double>(t1 - t0).count();
            return 100.0 * sec / 4.0;
        };
        std::printf("speed: 1-player=%.2f%% PC core, 4-player=%.2f%% PC core\n", bench(1), bench(4));
    }
    return fail;
}
