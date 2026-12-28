// GreasyCratez Flutez: air-jet waveguide flute tube. SPDX-License-Identifier: MIT. Copyright (c) 2026 GreasyCratez
//
// A thin sheet of air (the jet) crosses the mouth hole and hits an edge. The sound already in the pipe pushes the jet in and out, the edge
// turns that into puffs, and the puffs keep the pipe ringing:
//
//   bore (one period long, or half a period and upside down for a stopped pipe) -> wall loss -> ret
//   ret -> time the jet needs to cross the hole -> two low-passes (a real jet cannot follow fast wobble) -> edge (soft, lopsided) -> bore
//
//   - The BORE alone decides the pitch. The jet only decides WHICH of the bore's own notes is fed: its phase is right for one of them, and the
//     two low-passes starve the third harmonic, which would otherwise be fed just as well and take over (it did, up to version 0.1.0).
//   - Blowing harder deepens the saturation at the edge: more overtones, not only more level.
//   - The edge is lopsided (`offset`), which makes the even harmonics of an open flute; a stopped pipe cancels them.
//   - What is HEARD is voiced apart from what keeps the pipe going (step 5): the wave at the edge, near a sine of known size, goes through a
//     curve whose Chebyshev weights are the harmonics themselves. The weights come from recordings, per flute and per pitch (fl_voice.h),
//     and follow the breath. So the pitch stays as steady as before, and the tone is rich low down, pure high up, dull soft and bright loud.
//   - Overblow makes the jet faster until it fits the bore's next note: an octave (open), a twelfth (stopped), and that note is in tune.
//
// Literature: McIntyre, Schumacher & Woodhouse (1983); Fletcher & Rossing; Verge; Smith, Physical Audio Signal Processing.
// All code original. No allocation, locks or libm calls in the per-sample loop.
#pragma once
#include "fl_dsp.h"

namespace fl {

constexpr int kPart = 16;           // harmonics in the voicing

struct TubeSet {
    float period = 100.0f;          // samples in one cycle
    float stop = 0.0f;              // 0 = open pipe (all harmonics), 1 = stopped pipe (odd only)
    float pressure = 0.0f;          // the jet's strength, 0..1 (ramps at the start and the end of a note)
    float drive = 3.0f;             // how deep the edge saturates: breath
    float offset = 0.3f;            // how lopsided the edge is: even harmonics
    float jetTune = 1.0f;           // jet travel time against the ideal one
    float over = 0.0f;              // 0 = first note of the bore, 1 = the next one
    float tint = 0.0f;              // a trace of the octave while the note starts to speak
    float loss = 0.88f;             // reflection
    float lp = 0.55f;               // wall and tone-hole low-pass
    float dcCoef = 0.004f;          // loop DC blocker
    float air = 0.15f;              // turbulence in the jet
    float crook = 0.0f;             // 0..1 bore dispersion
    float bleed = 0.0f;             // neighbouring pipe
    float bleedPeriod = 89.0f;
    float tone[kPart] = {1.0f};     // the harmonics that are heard, 1..16
};

struct Tube {
    static constexpr int NB = 2048, NJ = 1024, NP = 1024;        // 45 Hz at 48 kHz is 1067 samples; checked in delays()
    float bore[NB] = {};
    float jet[NJ] = {};
    float neigh[NP] = {};
    int wb = 0, wj = 0, wp = 0;

    float lpState = 0, dcIn = 0, dcOut = 0, outDc = 0;
    float apz = 0, j1 = 0, j2 = 0, nz = 0, nz2 = 0, nLp = 0;
    float dOpen = 100.0f, dStop = 50.0f, dJet = 32.0f, dBleed = 89.0f, dNext = 50.0f, jetCoef = 0.2f, inject = 0.1f;
    float pres = 0.0f, lpc = 0.55f, stopNow = 0.0f, drv = 3.0f, off = 0.3f;
    float mode = 1.0f, pick = 0.0f, nextSign = 1.0f;
    float pulse = 0.0f;
    int pulseLeft = 0;
    float cheb[kPart] = {1.0f}, power = 0.0f, size = 0.0f, was = 0.0f, inv = 33.0f, r1 = 0.0f, r2 = 0.0f, rate = 0.06f;
    float shake = 0.0f, shPhase = 0.0f, shInc = 0.0f;

    void clear()
    {
        std::memset(bore, 0, sizeof bore);
        std::memset(jet, 0, sizeof jet);
        std::memset(neigh, 0, sizeof neigh);
        wb = wj = wp = 0;
        lpState = dcIn = dcOut = outDc = apz = j1 = j2 = nz = nz2 = nLp = 0;
        pres = 0;
        power = size = was = r1 = r2 = 0; inv = 33.0f;
        pulseLeft = 0;
    }

    static float poleLag(float k, float w)      // samples a one-pole low-pass is late at w
    {
        const float b = 1.0f - k;
        return std::atan2(b * std::sin(w), 1.0f - b * std::cos(w)) / w;
    }

    // Where everything has to stand for this period. to, ts: bore; tj: jet; tn: the tap that picks the next note when overblown.
    void delays(const TubeSet& s, float& to, float& ts, float& tj, float& tn)
    {
        const float shut = clampf((s.stop - 0.35f) * 3.3f, 0.0f, 1.0f);      // the next note of an open pipe is 2, of a stopped one 3
        const float x = clampf((s.over - 0.30f) * 4.0f, 0.0f, 1.0f), step = x * x * (3.0f - 2.0f * x);
        mode = lerp(1.0f, lerp(2.0f, 3.0f, shut), step) + 0.25f * std::min(s.over, 0.3f) * (1.0f - step);
        const float T = std::max(6.0f, s.period), wn = 2.0f * kPi / T, wt = std::min(wn * mode, 2.4f);
        const float wh = std::min(wn * (step > 0.5f ? lerp(2.0f, 3.0f, shut) : 1.0f), 2.4f);        // the note that sounds is the one in tune
        rate = wh;
        const float r = clampf(1.0f - s.dcCoef, 0.85f, 0.9995f);
        const float dcLead = (0.5f * kPi - 0.5f * wh - std::atan2(r * std::sin(wh), 1.0f - r * std::cos(wh))) / wh;
        const float ap = -0.65f * s.crook;
        const float apLag = s.crook > 0.003f ? (1.0f - ap) / (1.0f + ap) : 0.0f;
        const float late = 1.0f + poleLag(s.lp, wh) - dcLead;    // 1: the newest sample in the line is one old
        to = clampf(T - late - apLag, 1.0f, float(NB - 4));
        ts = clampf(0.5f * T - late, 1.0f, float(NB - 4));
        tn = clampf(T * lerp(0.5f, 1.0f / 6.0f, shut) - late, 1.0f, float(NB - 4));

        // The jet turns the wave over (half a turn). Travel time + low-passes make up the other half at the note it feeds.
        jetCoef = 1.0f - std::exp(-1.5f * wt);
        tj = clampf((kPi / wt) * s.jetTune - 2.0f * poleLag(jetCoef, wt), 0.0f, float(NJ - 4));

        // What the bore gives back at the note decides how much it needs: the level then stays the same all over the keyboard.
        const float b = 1.0f - s.lp, mag = s.lp / std::sqrt(1.0f + b * b - 2.0f * b * std::cos(wh));
        inject = 1.0f - s.loss * mag;
        pick = clampf(0.40f * step + s.tint, 0.0f, 0.45f);
        nextSign = 1.0f - 2.0f * shut;
    }

    void jump(const TubeSet& s)
    {
        delays(s, dOpen, dStop, dJet, dNext);
        dBleed = clampf(0.5f * s.bleedPeriod, 2.2f, float(NP - 8));
        std::copy(s.tone, s.tone + kPart, cheb);
        pres = s.pressure; lpc = s.lp; stopNow = s.stop; drv = s.drive; off = s.offset;
    }

    void tongue(const TubeSet& s, float amount)
    {
        pulse = amount;
        pulseLeft = std::max(3, std::min(96, (int)(0.35f * s.period)));
    }

    // out: the flute; puffs: what the edge does (-1..1), for breath noise that comes and goes with the wave
    void run(const TubeSet& s, float* out, float* puffs, int n, Rng& rng)
    {
        float to, ts, tj, tn;
        delays(s, to, ts, tj, tn);
        const float tb = clampf(0.5f * s.bleedPeriod, 2.2f, float(NP - 8));
        const float invN = 1.0f / (float)n;
        const float so = (to - dOpen) * invN, ss = (ts - dStop) * invN, sj = (tj - dJet) * invN, sn = (tn - dNext) * invN, sb = (tb - dBleed) * invN;
        const float sp_ = (s.pressure - pres) * invN, sl = (s.lp - lpc) * invN, sst = (s.stop - stopNow) * invN;
        const float sd = (s.drive - drv) * invN, sf = (s.offset - off) * invN;
        const float ap = -0.65f * s.crook;
        const bool crooked = s.crook > 0.003f, hasBleed = s.bleed > 0.003f;
        const bool next = pick > 0.003f;
        float humP = shPhase;

        // A narrow resonator at the note leaves a clean sine of the edge's wave, and a quarter turn beside it its twin: the two together tell
        // how big the wave is at any phase.
        const float gt = std::tan(0.5f * std::min(rate, 2.4f)), damp = 0.3f, ga = 1.0f / (1.0f + gt * (gt + damp));
        const float si = (0.985f / std::max(size, 0.03f) - inv) * invN, sw = (size - was) * invN;     // just under 1: the curve must never be cut off
        const float follow = std::min(1.0f, 0.22f * rate * (float)n);
        float cs[kPart];
        for (int k = 0; k < kPart; ++k) cs[k] = (s.tone[k] - cheb[k]) * invN;
        float sum = 0.0f;
        int parts = kPart - 1;                               // high notes have few harmonics left: leave out what cannot be heard
        while (parts > 1 && s.tone[parts] < 1e-4f && cheb[parts] < 1e-4f) --parts;

        for (int i = 0; i < n; ++i)
        {
            dOpen += so; dStop += ss; dJet += sj; dNext += sn; dBleed += sb;
            pres += sp_; lpc += sl; stopNow += sst; drv += sd; off += sf;

            // 1. What comes back along the bore: right way up from an open end, upside down from a stopped one
            float ro = stopNow < 0.999f ? hermite(bore, NB - 1, wb, dOpen) : 0.0f;
            if (crooked)
            {
                const float y = ap * ro + apz;
                apz = ro - ap * y;
                ro = y;
            }
            const float rs = stopNow > 0.001f ? hermite(bore, NB - 1, wb, dStop) : 0.0f;
            float back = (1.0f - stopNow) * ro - stopNow * rs;
            if (next)                                            // overblown: half (a sixth of) the way back cancels the old fundamental
            {
                const float t = hermite(bore, NB - 1, wb, dNext);
                back += pick * (nextSign * t - back);
            }
            lpState += lpc * (back - lpState);
            const float raw = s.loss * lpState;
            dcOut = raw - dcIn + (1.0f - s.dcCoef) * dcOut;
            dcIn = raw;
            const float ret = dcOut;

            // 2. The jet on its way across the hole
            wj = (wj + 1) & (NJ - 1);
            jet[wj] = ret;
            const float jd = linear(jet, NJ - 1, wj, dJet);
            j1 += jetCoef * (jd - j1);
            j2 += jetCoef * (j1 - j2);

            // 3. Breath: turbulence, a voice hummed into it, the tongue
            const float w = rng.bi();
            nz += 0.42f * (w - nz);
            nz2 += 0.06f * (nz - nz2);
            float blow = pres;
            if (shake > 0.0f)
            {
                humP += shInc;
                if (humP >= 1.0f) humP -= 1.0f;
                blow *= 1.0f + shake * (4.0f * std::fabs(humP - 0.5f) - 1.0f);
            }
            float push = 0.25f * off + (nz - nz2) * s.air;
            if (pulseLeft > 0) { push += pulse; --pulseLeft; }

            // 4. The edge
            const float v = clampf(1.5f * j2, -1.0f, 1.0f);
            const float puff = shape(push - drv * j2) - off * v * v * (1.7f - 0.7f * v * v);      // the square: even harmonics that cost the start of a note nothing
            const float in = clampf(ret + inject * blow * puff, -3.0f, 3.0f);
            wb = (wb + 1) & (NB - 1);
            bore[wb] = in;
            puffs[i] = puff;

            // 5. What is heard: harmonic n is weight n (Clenshaw's sum over Chebyshev polynomials of a wave of size 1)
            const float v1 = ga * (r1 + gt * (j2 - r2)), v2 = r2 + gt * v1;
            r1 = 2.0f * v1 - r1; r2 = 2.0f * v2 - r2;
            const float pure = damp * v1, twin = damp * v2;
            sum += pure * pure + twin * twin;
            inv += si; was += sw;
            const float x = clampf(pure * inv, -1.0f, 1.0f), x2 = 2.0f * x;
            float c1 = 0.0f, c2 = 0.0f;
            for (int k = parts; k >= 1; --k)
            {
                cheb[k] += cs[k];
                const float c0 = cheb[k] + x2 * c1 - c2;
                c2 = c1; c1 = c0;
            }
            cheb[0] += cs[0];
            const float voiced = x * (cheb[0] + x2 * c1 - c2) - c1;
            float sig = was * voiced;
            if (crooked) sig += 0.6f * s.crook * ret;              // a bent bore's own, out of tune partials

            // 6. The next pipe of a pan flute whispers along
            if (hasBleed)
            {
                const float nr = linear(neigh, NP - 1, wp, dBleed);
                nLp += 0.44f * (nr - nLp);
                wp = (wp + 1) & (NP - 1);
                neigh[wp] = clampf(-0.88f * nLp + pres * (0.05f * (nz - nz2) * s.air + 0.012f * puff), -1.2f, 1.2f);
                sig += s.bleed * 0.42f * (neigh[wp] - nLp * 0.4f);
            }

            outDc += 0.0035f * (sig - outDc);
            out[i] = sig - outDc;
        }
        shPhase = humP;
        power += follow * (sum * invN - power);
        size = std::sqrt(std::max(0.0f, power));
    }
};

}  // namespace fl
