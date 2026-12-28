// GreasyCratez Flutez: the seven flutes and players. SPDX-License-Identifier: MIT. Copyright (c) 2026 GreasyCratez
//
// One key starts one to four players (up to eight waveguides total). Each flute (Concert, Alto, Pan Flute, Shakuhachi,
// Bansuri, Ney, Tin Whistle) has its own acoustic profile: open vs stopped bore, jet ratio, labium offset, meri/kari
// pitch-and-timbre coupling, fipple duct lock, breath turbulence, body formants and key/finger noise.
// Expressive ornaments (Cut, Tap, Roll, Meend, Kari Flick, Pan Brush, Trill) shape note starts; grace notes and trills are notes of the key set on PLAY.
// Zero allocation, locks, or I/O on the audio thread.
#pragma once
#include "fl_tube.h"
#include "fl_cal.h"
#include "fl_voice.h"
#include "fl_touch.h"

namespace fl {

constexpr int kTubes = 8;
constexpr int kFinger = 16;                                 // the channel of the finger on the screen, after the sixteen of MIDI
enum FluteKind { kConcert = 0, kAlto, kPan, kShakuhachi, kBansuri, kNey, kWhistle, kNumFlutes };

struct FluteProfile {
    float stop;         // 0 open-open .. 1 stopped quarter-wave
    float jetRatio;     // nominal jet delay / period
    float jetOffset;    // labium asymmetry (even/odd harmonic weight)
    float edge;         // labium sharpness
    float lpMul;        // loop brightness cutoff multiplier relative to f0
    float ring;         // base loop reflection gain
    float airScale;     // steady breath noise multiplier
    float airFc;        // breath noise bandpass centre (Hz)
    float chiffScale;   // attack chiff burst strength
    float muraikiScale; // hard-attack turbulent air bloom
    float meriSemi;     // max semitone pitch bend from Angle (-1..+1)
    float blowSharp;    // pitch sharpening with breath pressure (semitones)
    float bleedBase;    // base adjacent-pipe bleed (Pan Flute)
    float keyHz;        // key clack / finger-hole thump resonant pitch
    float keyMetallic;  // 1 = silver keywork click, 0 = soft bamboo finger thump
    float f1, q1, g1;   // body formant 1 (Hz, Q, dB)
    float f2, q2, g2;   // body formant 2
    float f3, q3, g3;   // body formant 3
    float outGain;      // nominal voicing trim
};

static constexpr FluteProfile kProfiles[kNumFlutes] = {
    // Concert: open silver cylinder, crisp silvery upper harmonics, balanced chiff, padded keywork
    {0.00f, 0.31f, 0.28f, 0.50f, 13.5f, 0.945f, 0.72f, 4300.0f, 0.55f, 0.30f, 0.35f, 0.06f, 0.00f, 3200.0f, 0.95f,
      880.0f, 1.4f, 1.8f,  2450.0f, 2.0f, 2.6f,  4900.0f, 1.8f, 2.0f, 1.00f},
    // Alto: wide-bore silver cylinder in G, velvety low-mid formants, softer top, warm breathy presence
    {0.02f, 0.33f, 0.21f, 0.42f,  8.5f, 0.940f, 1.05f, 2900.0f, 0.48f, 0.38f, 0.45f, 0.05f, 0.00f, 2100.0f, 0.85f,
      480.0f, 1.3f, 3.2f,  1280.0f, 1.8f, 2.2f,  2900.0f, 1.6f, -1.8f, 1.06f},
    // Pan Flute: stopped quarter-wave cane pipes (odd harmonics only), hollow airy chuff, neighbour pipe bleed
    {0.96f, 0.22f, 0.04f, 0.46f, 10.0f, 0.935f, 1.15f, 3600.0f, 0.88f, 0.55f, 0.25f, 0.07f, 0.75f,  820.0f, 0.05f,
      680.0f, 1.6f, 2.5f,  1750.0f, 2.2f, 2.0f,  3600.0f, 1.5f, -1.2f, 1.08f},
    // Shakuhachi: thick root-end bamboo, utaguchi notch, deep meri/kari pitch+timbre bend, raw muraiki breath
    {0.14f, 0.34f, 0.18f, 0.58f,  9.5f, 0.932f, 1.42f, 3350.0f, 0.72f, 1.00f, 2.10f, 0.10f, 0.00f,  920.0f, 0.08f,
      740.0f, 2.2f, 3.6f,  1620.0f, 2.6f, 3.2f,  3150.0f, 2.0f, 1.5f, 1.04f},
    // Bansuri: thin-walled bamboo transverse flute, sweet woody fundamental, gentle breath, smooth meend
    {0.04f, 0.32f, 0.23f, 0.40f,  7.8f, 0.946f, 0.68f, 2650.0f, 0.42f, 0.35f, 0.85f, 0.05f, 0.00f,  760.0f, 0.04f,
      560.0f, 1.8f, 3.4f,  1360.0f, 2.0f, 2.4f,  2650.0f, 1.7f, -2.0f, 1.04f},
    // Ney: oblique open-rim cane flute, high breath turbulence, vocal reedy overtone edge, expressive pitch
    {0.10f, 0.33f, 0.34f, 0.72f, 11.5f, 0.930f, 1.68f, 3950.0f, 0.76f, 0.88f, 1.65f, 0.12f, 0.00f, 1040.0f, 0.08f,
      860.0f, 2.4f, 3.8f,  1980.0f, 2.8f, 3.6f,  3700.0f, 2.1f, 2.4f, 1.02f},
    // Tin Whistle: fixed fipple duct, crisp sharp chiff attack, bright glassy metal bore, slight pressure sharpening
    {0.00f, 0.29f, 0.36f, 0.64f, 16.0f, 0.950f, 0.58f, 5200.0f, 1.25f, 0.25f, 0.14f, 0.18f, 0.00f, 1450.0f, 0.35f,
     1150.0f, 1.7f, 2.2f,  2950.0f, 2.3f, 3.8f,  5600.0f, 1.9f, 2.8f, 0.96f},
};

// Material override formants (index 1..6: Silver, Bamboo, Cane, Wood, Tin, Glass)
struct MatSpec { float f1, g1, f2, g2, f3, g3, damp; };
static constexpr MatSpec kMaterials[6] = {
    { 900.0f, 1.8f, 2500.0f, 2.8f, 5000.0f, 2.2f, 0.00f},   // Silver
    { 720.0f, 3.6f, 1580.0f, 3.0f, 3000.0f, 0.6f, 0.16f},   // Bamboo
    { 820.0f, 3.4f, 1900.0f, 3.2f, 3600.0f, 1.4f, 0.12f},   // Cane
    { 540.0f, 3.8f, 1240.0f, 2.2f, 2400.0f, -2.2f, 0.24f},  // Wood
    {1180.0f, 2.2f, 3050.0f, 4.0f, 5800.0f, 3.0f, -0.04f},  // Tin
    {1400.0f, 2.0f, 3600.0f, 3.2f, 7200.0f, 2.6f, -0.06f},  // Glass
};

struct Ctl {
    float sr = 44100.0f;
    int flute = 0;                                          // 0..6
    float angle = 0, over = 0, size = 0;                    // angle/size -1..1; over 0..1
    float breath = 0.72f, wind = 0.22f, chiff = 0.30f, vib = 0.24f;
    float jetLen = 0.50f, labium = 0.50f, meriDepth = 0.50f, focus = 0.50f, subtone = 0, shine = 0.55f;
    float airTone = 0.50f, muraiki = 0.25f, leak = 0.12f;
    float byTouch = 0, byKey = 0, wander = 0, wrate = 0.25f;
    float stop = 0, ring = 0.65f, bright = 0.50f, crook = 0; // stop -1..1
    int material = 0;                                        // 0 Stock, 1..6 override
    float body = 0.55f, shift = 0, mic = 0.65f;
    float keyNoise = 0.22f, panBleed = 0.20f, sizeKey = 0.35f, pDrift = 0.25f;
    float atk = 0.018f, tongue = 0.45f, scoop = 0;
    float dec = 0.42f, sus = 0.84f, rel = 0.11f, fall = 0;
    int orn = 0, key = 0, scale = 0;                         // key and scale of PLAY: where the grace notes come from
    float express = 1.0f;                                    // CC 11
    float ornAmt = 0.45f, ornSpeed = 0.50f, ornProb = 0.60f;
    float vrate = 5.2f, vdelay = 0.32f, flutter = 0;
    int vstyle = 0;
    float curve = 0, dyn = 0.65f, vtongue = 0.50f, glide = 0;
    int voices = 2, players = 1;
    float detune = 9.0f, apart = 0.40f, tune = 0, bendRange = 2.0f, spread = 0.15f;
    int trans = 0;
    float pressBreath = 0.65f, slideAngle = 0.75f, growl = 0;
    float human = 0.30f, swell = 0;
    float noteTrem = 0, tremHz = 5.0f, tremShape = 0;
    float wVib = 0, wAngle = 0, wOver = 0, wBreath = 0, wGrowl = 0, wFlutter = 0;
};

struct Touch { float bend = 0, press = 0, slide = 0, blow = -1, wind = -1; };  // semitones, 0..1, -1..1; blow (finger) and wind (breath controller) replace velocity, -1: no

struct Player {
    Tube tube;
    TubeSet set;
    int note = -1, ch = 0, who = 0, lastFlute = -1;
    unsigned stamp = 0;
    bool on = false, down = false, held = false;
    float vel = 0.8f, env = 0, level = 0, age = 0, wait = 0;
    float pitch = 60, target = 60, scoop = 0, drop = 0, det = 0, pan = 0, taste = 0;
    float vPhase = 0, gPhase = 0, fPhase = 0, tPhase = 0;
    float drift = 0, driftTo = 0, gust = 0, gustTo = 0;
    int driftClock = 0;
    float press = 0, slide = 0, bend = 0, blowNow = 0.6f;
    float gain = 0, gl = 0, gr = 0, nz = 0, nz2 = 0, nz3 = 0, energy = 0;
    float chiffE = 0, muraikiE = 0, slur = 0, vDeep = 1.0f;
    float graceUp = 2, graceDown = -2, graceDown2 = -4, ornNow = 0, keyPress = 0;
    bool trillUp = false, click = false;
    float ornSemi = 0, ornTimer = 0, ornDur = 0;
    int ornMode = 0;
    float angleNow = 0, overNow = 0, hz = 440.0f;
    bool snap = true, tonguePending = false, quiet = false;
    int attack = 0;                                         // 0 rising, 1 settling, 2 released

    bool free() const { return !on; }
    bool sounding() const { return on; }

    float strengthOf(const Ctl& c, float v) const
    {
        const float x = std::pow(clampf(v, 0.01f, 1.0f), std::exp2(1.3f * c.curve));
        return lerp(1.0f, 0.32f + 0.78f * x, c.dyn);
    }

    void start(const Ctl& c, int n, int channel, float velocity, unsigned st, int player, int of, float from, bool tie, const Touch& t, Rng& rng)
    {
        const bool fresh = !on;
        note = n; ch = channel; who = player; stamp = st; vel = velocity;
        target = (float)n;
        down = true; held = false; on = true;
        if (tie && !fresh)
        {
            attack = env < 0.3f ? 0 : 1;
            aim(c, n);
            if (c.orn == 7 && ornMode == 7) { ornTimer = 0; trillUp = false; }
            drop = 0;
            // The fingers do not land all at once: the tone dips, darkens and breathes for a moment, more over a wide step
            slur = std::min(1.0f, 0.35f + 0.07f * std::fabs(from - target));
            // Subtle slurred finger ornament for Cut/Tap/Meend when playing legato
            if (c.orn == 4 && c.ornAmt > 0.05f) { ornMode = 4; ornTimer = 0; ornDur = lerp(0.32f, 0.09f, c.ornSpeed); ornSemi = (from - target) * 0.6f; }
            return;
        }
        if (fresh)
        {
            tube.clear();
            env = 0; nz = nz2 = nz3 = 0; energy = 0; gain = gl = gr = 0; slur = 0; snap = true;
            pitch = target;
            vPhase = rng.uni(); gPhase = rng.uni(); fPhase = rng.uni(); tPhase = 0.25f;
            drift = gust = 0; driftClock = 0;
            keyPress = 0; press = t.press; slide = t.slide; bend = t.bend; blowNow = std::max(0.0f, t.blow >= 0 ? t.blow : t.wind);
            lastFlute = c.flute;
        }
        else env *= 0.35f;

        if (from >= 0 && c.glide > 0) pitch = from;
        attack = 0; age = 0; drop = 0;
        scoop = c.scoop * (0.7f + 0.6f * rng.uni());
        const float side = of > 1 ? (float)player / (float)(of - 1) * 2.0f - 1.0f : 0.0f;
        det = side * c.detune * (of > 2 ? 1.0f : 0.8f) + (of > 1 ? rng.bi() * 0.25f * c.detune : 0.0f);
        pan = side * c.apart;
        taste = of > 1 ? side * 0.08f * c.apart : 0.0f;
        wait = of > 1 && player ? c.apart * c.apart * (0.01f + 0.05f * rng.uni()) : 0.0f;

        // Arm expressive flute ornaments
        ornMode = 0; ornTimer = 0; ornDur = 0; ornSemi = 0; ornNow = 0;
        if (c.orn > 0 && c.ornAmt > 0.02f && vel >= (1.0f - c.ornProb) * 0.92f)
        {
            ornMode = c.orn;
            const float sp = lerp(1.65f, 0.55f, c.ornSpeed);
            if (ornMode == 1 || ornMode == 2) ornDur = 0.042f * sp;
            else if (ornMode == 3) ornDur = 0.145f * sp;
            else if (ornMode == 4) ornDur = 0.220f * sp;
            else if (ornMode == 5) ornDur = 0.075f * sp;
            else if (ornMode == 6) ornDur = 0.115f * sp;
            else if (ornMode == 7) { ornDur = 1.0f; trillUp = false; }
        }
        aim(c, n);

        const FluteProfile& fp = kProfiles[clampf((float)c.flute, 0.0f, float(kNumFlutes - 1)) > 0 ? std::min(kNumFlutes - 1, std::max(0, c.flute)) : 0];
        const float touchHit = lerp(1.0f, 0.35f + 0.85f * vel, c.vtongue);
        chiffE = c.chiff * fp.chiffScale * touchHit;
        muraikiE = c.muraiki * fp.muraikiScale * (0.3f + 0.9f * vel * vel);
        tonguePending = true;
    }

    void aim(const Ctl& c, int n)                            // Depth: up to two thirds the next note of the scale, above that the one after
    {
        const int steps = c.ornAmt > 0.66f ? 2 : 1, at = n + c.trans;
        graceUp = neighbour(c, at, 1, steps); graceDown = neighbour(c, at, -1, steps); graceDown2 = neighbour(c, at, -1, 2 * steps);
    }

    void off(bool pedal)
    {
        if (pedal) { held = true; down = false; return; }
        down = held = false;
        attack = 2;
    }

    void kill() { on = false; down = held = false; note = -1; env = 0; energy = 0; gain = 0; }

    // The next note of the scale above or below, `steps` away. A note outside the scale counts from where it lies.
    static float neighbour(const Ctl& c, int sounding, int dir, int steps)
    {
        const int f = std::min(kNumFlutes - 1, std::max(0, c.flute)), sc = c.scale <= 0 || c.scale >= kScales ? kOwnScale[f] : c.scale;
        int d = 0;
        while (steps > 0 && std::abs(d) < 9)
        {
            d += dir;
            const int pc = (((sounding + d - c.key) % 12) + 12) % 12;
            for (int k = 0; k < kHoleCount; ++k) if (kScaleNotes[sc][k] % 12 == pc) { --steps; break; }
        }
        return (float)d;
    }

    float evalOrnament(const Ctl& c, float dt, float& puff)
    {
        puff = 0;
        if (ornMode == 0 || ornDur <= 0) return 0;
        ornTimer += dt;
        if (ornMode == 7)                                    // Trill: on and on while the key is down, quicker once it has started
        {
            if (attack == 2) return trillUp ? graceUp : 0.0f;
            const float hz_ = lerp(4.5f, 12.5f, c.ornSpeed) * (0.72f + 0.28f * sat(age * 2.2f)) * (1.0f + 0.10f * c.human * drift);
            if (ornTimer >= 0.5f / hz_) { ornTimer = 0; trillUp = !trillUp; slur = std::max(slur, 0.22f); click = true; }
            return trillUp ? graceUp : 0.0f;
        }
        const float u = ornTimer / ornDur;
        if (u >= 1.0f) { ornMode = 0; return 0; }
        const float depth = 0.4f + 1.6f * c.ornAmt;
        switch (ornMode)
        {
            case 1: return (u < 0.72f ? graceUp : 0.0f);                           // Cut: upper grace
            case 2: return (u < 0.72f ? graceDown : 0.0f);                        // Tap: lower grace
            case 3:                                                                               // Roll: cut -> note -> tap -> note
                if (u < 0.24f) return graceUp;
                if (u < 0.48f) return 0.0f;
                if (u < 0.76f) return graceDown;
                return 0.0f;
            case 4: return -2.5f * depth * (1.0f - u) * (1.0f - u);                               // Meend: liquid slide up
            case 5: puff = (1.0f - u) * 0.45f * c.ornAmt; return 1.6f * c.ornAmt * (1.0f - u);    // Kari flick + breath puff
            case 6:                                                                               // Pan brush: adjacent pipes
                puff = 0.35f * c.ornAmt;
                if (u < 0.33f) return graceDown2;
                if (u < 0.66f) return graceDown;
                return 0.0f;
            default: return 0;
        }
    }

    void plan(const Ctl& c, const Touch& t, float masterBend, float wanderX, float wanderY, int n, Rng& rng)
    {
        const float dt = (float)n / c.sr;
        age += dt;
        const int fi = std::min(kNumFlutes - 1, std::max(0, c.flute));
        const FluteProfile& fp = kProfiles[fi];
        if (fi != lastFlute) { lastFlute = fi; snap = true; }

        const float quick = std::min(1.0f, dt / 0.006f);
        press += (std::max(t.press, keyPress) - press) * std::min(1.0f, dt / 0.015f);
        slide += (t.slide - slide) * std::min(1.0f, dt / 0.012f);
        bend += (t.bend + masterBend * c.bendRange - bend) * quick;

        if ((driftClock -= n) <= 0) { driftTo = rng.bi(); gustTo = rng.bi(); driftClock = (int)(c.sr * (0.07f + 0.16f * rng.uni())); }
        drift += (driftTo - drift) * std::min(1.0f, dt * 7.0f);
        gust += (gustTo - gust) * std::min(1.0f, dt * 9.0f);

        // Breath envelope
        const float goal = attack == 2 ? 0.0f : attack == 0 ? 1.0f : clampf(c.sus + c.swell * sat((age - 0.15f) * 0.45f), 0.02f, 1.25f);
        const float speak = std::exp2(clampf((78.0f - target) / 12.0f, 0.0f, 1.6f));           // a long pipe takes longer to speak
        const float secs = attack == 2 ? c.rel : attack == 0 ? c.atk * speak + 0.004f * (speak - 1.0f) : c.swell != 0 ? 0.25f + 0.3f * c.dec : c.dec;
        if (attack == 0) { env += dt / std::max(0.0015f, secs) * 1.05f; if (env >= 1.0f) { env = 1.0f; attack = 1; } }
        else env += (goal - env) * (1.0f - std::exp(-dt * (attack == 2 ? 3.2f : 2.2f) / std::max(0.002f, secs)));

        // Decay attack chiff and muraiki burst
        chiffE *= std::exp(-dt / 0.036f);
        muraikiE *= std::exp(-dt / 0.068f);
        slur *= std::exp(-dt / 0.022f);

        // Live Angle (-1..+1) and Overblow (0..1)
        const float hard = (vel - 0.55f) * 1.6f, high = clampf((target - 67.0f) / 28.0f, -1.0f, 1.0f);
        const float aGoal = clampf(c.angle + c.slideAngle * slide + c.byTouch * hard + c.byKey * high + c.wAngle + wanderX + taste, -1.15f, 1.15f);
        const float oGoal = sat(c.over + c.wOver + wanderY * 0.5f);
        const float slow = std::min(1.0f, dt / 0.018f);
        if (snap) { angleNow = aGoal; overNow = oGoal; }
        else { angleNow += (aGoal - angleNow) * slow; overNow += (oGoal - overNow) * slow; }

        // Vibrato: Air (amplitude/pressure), Lip (pitch + angle), Throat (faster both)
        const float vamt = sat(c.vib + c.wVib) * sat((age - c.vdelay) * 3.0f + (c.vdelay <= 0 ? 1.0f : 0.0f) + c.wVib * 2.0f);
        vPhase += dt * c.vrate * (c.vstyle == 2 ? 1.32f : 1.0f) * (1.0f + 0.10f * c.human * drift);
        vPhase -= std::floor(vPhase);
        const float vo = sinT(vPhase) * vamt * (1.0f + 0.35f * c.human * gust);                // no two waves are alike
        const float vPitch = vo * (c.vstyle == 0 ? 0.38f : c.vstyle == 1 ? 0.80f : 0.50f);
        const float vAir = vo * (c.vstyle == 0 ? 0.55f : c.vstyle == 1 ? 0.18f : 0.45f);

        // Breath level
        if (t.blow >= 0) blowNow += (t.blow - blowNow) * std::min(1.0f, dt / 0.020f);
        else if (t.wind >= 0) blowNow += (t.wind - blowNow) * std::min(1.0f, dt / 0.008f);
        // A breath controller is the breath: nothing at 0, all the flute has at 127
        const float touch = t.blow >= 0 ? 0.50f + 0.72f * blowNow : t.wind >= 0 ? 1.45f * blowNow * (1.45f - 0.45f * blowNow) / 1.12f : strengthOf(c, vel);
        level = clampf((c.breath + c.wBreath * 0.8f) * touch + c.pressBreath * press * 0.78f + 0.09f * c.human * gust * c.breath * std::min(1.0f, touch * 2.0f), 0.0f, 1.35f) * c.express;
        if (c.breath < 0.004f && c.wBreath < 0.004f && c.pressBreath * press < 0.01f) level = 0;

        // Ornaments & pitch
        float ornPuff = 0;
        const float ornGoal = evalOrnament(c, dt, ornPuff);
        ornNow += (ornGoal - ornNow) * std::min(1.0f, dt / 0.0022f);                             // a finger is quick, not instant
        const float ornPitch = ornNow;
        const float g = c.glide > 0 ? 1.0f - std::exp(-3.0f * dt / c.glide) : std::min(1.0f, dt / 0.003f);
        pitch += (target - pitch) * g;
        scoop *= std::exp(-dt / 0.055f);
        if (attack == 2 && c.fall != 0) drop += (c.fall * 8.0f - drop) * (1.0f - std::exp(-dt * 1.6f / std::max(0.05f, c.rel)));

        // Meri / Kari asymmetric pitch bend: rolling in (angle < 0) bends flat much further than rolling out sharp
        const float meriAmt = angleNow < 0 ? angleNow * 1.15f : angleNow * 0.45f;
        const float meriBend = meriAmt * fp.meriSemi * (0.25f + 1.5f * c.meriDepth);
        const float blowBend = fp.blowSharp * (0.4f + 1.6f * c.pDrift) * (level - 0.65f);
        const float semis = pitch + (float)c.trans + c.tune * 0.01f + det * 0.01f + bend + scoop * 2.2f + drop + ornPitch
                          + vPitch + meriBend + blowBend - 0.14f * c.subtone + c.human * 0.09f * drift;
        hz = clampf(440.0f * std::exp2((semis - 69.0f) / 12.0f), 45.0f, 0.13f * c.sr);

        // Sing / Growl (humming into the flute) & Flutter tongue (rolled R)
        const float gr_ = sat(c.growl + c.wGrowl);
        const float humHz = clampf(hz * 0.5f * (1.0f + 0.04f * drift), 65.0f, 380.0f);
        gPhase += dt * humHz; gPhase -= std::floor(gPhase);
        humInc = humHz / c.sr;
        growlNow = gr_;
        const float flAmt = sat(c.flutter + c.wFlutter);
        fPhase += dt * (23.5f + 3.0f * drift); fPhase -= std::floor(fPhase);
        const float fl = flAmt * (0.5f + 0.5f * shape(3.0f * sinT(fPhase)));

        // Shape waveguide parameters into the calibrated speaking band
        const float blow = clampf(level * (1.0f + vAir) * (1.0f - 0.32f * fl) + ornPuff, 0.0f, 1.4f);
        shapeTube(c, fp, fi, blow);

        // Loudness & stereo pan
        const float cal = levelAt(fi, hz) * fp.outGain;
        const float loud = level <= 0 ? 0.0f : dB(lerp(-19.0f, 0.0f, std::pow(std::min(1.0f, level), 0.72f)) + 2.5f * std::max(0.0f, level - 1.0f)) * sat(6.0f * level);
        const float e2 = env * env * (3.0f - 2.0f * std::min(1.0f, env));
        float to = (attack == 2 ? env * env : e2) * loud * cal * (1.0f - 0.70f * fl) * (1.0f + 1.15f * vAir) * (1.0f - 0.24f * c.subtone) * (1.0f - 0.38f * slur);
        if (c.noteTrem > 0)
        {
            tPhase += dt * c.tremHz; tPhase -= std::floor(tPhase);
            const float o = sinT(tPhase);
            to *= 1.0f - c.noteTrem * 0.90f * (0.5f + 0.5f * lerp(o, shape(o * 5.0f), c.tremShape));
        }
        const float pn = clampf(pan + c.spread * (target - 67.0f) / 28.0f, -1.0f, 1.0f);
        gain = to;
        gl = std::sqrt(0.5f * (1.0f - pn) + 1e-6f) * 1.41421f;
        gr = std::sqrt(0.5f * (1.0f + pn) + 1e-6f) * 1.41421f;

        airGain = (c.wind * fp.airScale * 0.29f + 0.14f * c.subtone + 0.42f * chiffE + 0.38f * muraikiE + 0.10f * slur)
                * (1.0f + 0.35f * std::max(0.0f, -angleNow));
        leakGain = c.leak * c.leak * 0.11f;
        airCenter = fp.airFc * std::exp2(1.6f * (c.airTone - 0.5f));
    }

    float humInc = 0, growlNow = 0, airGain = 0, leakGain = 0, airCenter = 3800.0f;

    void shapeTube(const Ctl& c, const FluteProfile& fp, int fi, float blow)
    {
        const float sr = c.sr;
        // Stop morph: Stock uses fp.stop; negative opens it, positive closes it to a quarter-wave pipe
        const float stopMorph = c.stop >= 0 ? lerp(fp.stop, 1.0f, c.stop) : lerp(fp.stop, 0.0f, -c.stop);
        // Shakuhachi / Ney meri slightly baffles the embouchure, shading even harmonics
        const float meriBaffle = (fi == kShakuhachi || fi == kNey) && angleNow < 0 ? -angleNow * 0.24f * c.meriDepth : 0.0f;
        set.stop = sat(stopMorph + meriBaffle);

        // The jet comes up in a few milliseconds and leaves with the note
        const float ramp = attack == 2 ? sat(env * 4.5f) : sat(age / 0.006f);
        set.pressure = level <= 0 ? 0.0f : ramp * ramp * (3.0f - 2.0f * ramp);

        // Breath, Edge and the player's angle decide how deep the edge bites: that is where the overtones come from.
        // High notes are purer than low ones, as on every flute.
        const float up = std::log2(hz / 440.0f);
        const float bite = lerp(0.62f, 1.60f, c.labium) * (0.70f + 0.60f * fp.edge) * std::exp2(-0.42f * up + 0.35f * angleNow - 0.8f * c.subtone);
        const float push = std::exp2(lerp(0.0f, 7.0f, c.shine) * (blow - 0.62f));
        set.drive = clampf(5.6f * bite * push * (1.0f + 1.6f * overNow * (1.0f - overNow) + 0.3f * overNow), 2.4f, 15.0f);
        set.over = overNow;
        set.tint = 0.16f * std::min(1.0f, chiffE);
        set.jetTune = clampf(lerp(1.16f, 0.84f, c.jetLen) - 0.05f * angleNow, 0.76f, 1.24f);

        // A lopsided edge makes even harmonics: Harmonic, the flute itself, and rolling out
        set.offset = clampf(fp.jetOffset * 3.4f + 1.5f * (c.focus - 0.5f) + 0.30f * angleNow, 0.0f, 1.7f) * (1.0f - 0.98f * set.stop);

        // Wall and tone holes: a fixed colour more than one that follows the key. Bigger pipes (Size, and low keys by Size By Key) are darker.
        const float matDamp = c.material > 0 ? kMaterials[std::min(5, c.material - 1)].damp : 0.0f;
        const float big = c.size + 1.4f * c.sizeKey * clampf(-0.5f * up, -1.0f, 1.0f);
        const float fc = clampf(std::sqrt(hz * 440.0f) * fp.lpMul * std::exp2(2.4f * (c.bright - 0.5f) + 0.30f * angleNow - 0.85f * c.subtone - matDamp * 1.4f - 0.45f * big), 1.2f * hz, 0.42f * sr);
        set.lp = onePole(fc, sr);
        set.loss = clampf(fp.ring - 0.18f + 0.15f * c.ring - 0.06f * c.subtone, 0.72f, 0.965f);
        set.dcCoef = clampf(0.10f * 2.0f * kPi * hz / sr, 0.0005f, 0.10f);
        set.air = 3.3f * (0.42f * c.wind * fp.airScale + 0.30f * c.subtone + 0.55f * muraikiE + 0.60f * chiffE);
        set.crook = c.crook;

        // Pan Flute adjacent-pipe bleed (sympathetic whisper +2 semitones above)
        const float bleedAmt = fi == kPan ? sat(fp.bleedBase * 0.4f + c.panBleed * 1.1f) : c.panBleed * 0.65f * sat(c.panBleed - 0.15f);
        set.bleed = bleedAmt;
        const float raw = sr / hz;
        set.bleedPeriod = raw * 0.890899f;
        set.period = raw - offsetAt(fi, hz) * raw;
        voice(c, fi, blow, matDamp, big);
    }

    // The harmonics that are heard: the flute's own at this pitch (fl_voice.h), then everything a player does to them. A harder breath
    // multiplies harmonic n by q^n, as a gently bent curve does; the brake keeps the top from running away.
    void voice(const Ctl& c, int fi, float blow, float matDamp, float big)
    {
        const bool shut = kProfiles[fi].stop > 0.5f;
        const float at = hz * (overNow > 0.42f ? (set.stop > 0.5f ? 3.0f : 2.0f) : 1.0f);
        const float z = clampf(4.0f * std::log2(at * std::exp2(0.35f * c.size) / 110.0f), 0.0f, float(kVoiceN) - 1.001f);
        const int k = (int)z;
        const float f = z - (float)k, over = blow - 0.70f;
        const float q = clampf((over < 0 ? 5.6f : 2.6f) * 1.8f * c.shine * over                // breath
                      + 0.42f * angleNow * (angleNow < 0 ? 0.6f + 0.8f * c.meriDepth : 1.0f)    // rolled out is bright, in is dark
                      + 1.1f * (c.labium - 0.5f) + 0.9f * (c.bright - 0.5f) + 0.30f * (0.65f - c.mic)
                      - 1.1f * c.subtone - 0.8f * matDamp - 0.22f * big
                      - 1.1f * (1.0f - std::min(1.0f, env)) - 0.5f * slur + 0.25f * chiffE, -2.6f, 1.1f);
        const float q1 = std::exp2(q), q2 = q > 0 ? std::exp2(0.45f * q) : std::exp2(0.75f * q), q3 = q > 0 ? 1.0f : std::exp2(0.4f * q);
        const float even = (1.0f + 1.3f * (c.focus - 0.5f)) * (shut ? 1.0f : clampf((1.0f - set.stop) / (1.0f - kProfiles[fi].stop), 0.02f, 1.3f));
        const float opened = shut ? sat((kProfiles[fi].stop - set.stop) * 1.05f) : 0.0f;       // a pan pipe with its cork out: an open flute
        const float throat = 1.0f + 1.2f * (c.jetLen - 0.5f);                                  // a well aimed jet feeds 2 to 4
        const float top = 0.42f * c.sr;
        const float *a = voiceTable[fi][k], *b = voiceTable[fi][k + 1], *ao = voiceTable[kConcert][k], *bo = voiceTable[kConcert][k + 1];
        float g = 1.0f;
        for (int h = 0; h < kPart; ++h)
        {
            if (h) g *= h < 4 ? q1 : h < 8 ? q2 : q3;
            float w = lerp(a[h], b[h], f);
            if (opened > 0.0f) w = lerp(w, lerp(ao[h], bo[h], f), opened);
            if (h & 1) w *= even;
            if (h >= 1 && h <= 3) w *= throat;
            set.tone[h] = w * g * clampf(5.0f - 5.0f * (float)(h + 1) * at / top, 0.0f, 1.0f);
        }
    }

    void render(const Ctl& c, const Touch& t, float masterBend, float wx, float wy, float* L, float* R, int n, Rng& rng)
    {
        if (wait > 0) { wait -= (float)n / c.sr; if (wait > 0) return; }
        const float g0 = gain;
        plan(c, t, masterBend, wx, wy, n, rng);
        if (snap) { TubeSet s0 = set; s0.pressure = 0; tube.jump(s0); snap = false; }

        if (tonguePending)
        {
            tonguePending = false;
            const float hit = c.tongue * lerp(1.0f, 0.25f + 1.0f * vel, c.vtongue);
            tube.tongue(set, level > 0 ? 0.35f + 0.55f * hit + 0.40f * chiffE : 0.0f);
            quiet = level <= 0;
        }
        else if (quiet && level > 0.004f) { tube.tongue(set, 0.42f); quiet = false; }
        if (level <= 0) quiet = true;

        float x[TICK], puff[TICK];
        const float gd = growlNow * growlNow * 0.32f + growlNow * 0.08f;
        tube.shake = gd * set.pressure;
        tube.shPhase = gPhase;
        tube.shInc = humInc;
        tube.run(set, x, puff, n, rng);

        const float sg = (gain - g0) / (float)n;
        float g = g0, e = 0;
        const float ak = onePole(std::min(airCenter * 0.72f, 0.42f * c.sr), c.sr);
        const float ah = onePole(std::max(180.0f, airCenter * 0.26f), c.sr);
        const float airOut = airGain * (attack == 2 ? env : 1.0f) * std::sqrt(std::max(0.0f, level)) * sat(age * 55.0f);
        const float leak = leakGain * sat(8.0f * level) * sat(age * 180.0f) * sat(1.4f * env + (attack == 0 ? 0.6f : 0.0f));
        const float growlAm = growlNow * 0.45f;
        float gp = gPhase;

        for (int i = 0; i < n; ++i)
        {
            g += sg;
            float v = x[i];
            if (growlAm > 0.003f)
            {
                gp += humInc;
                if (gp >= 1.0f) gp -= 1.0f;
                const float q = 4.0f * std::fabs(gp - 0.5f) - 1.0f;
                v *= 1.0f - growlAm * (0.45f + 0.55f * q);
            }
            const float w = rng.bi();
            nz += ak * (w - nz);
            nz3 += ak * (nz - nz3);                                          // twice: real breath has little left above 6 kHz
            nz2 += ah * (nz3 - nz2);
            const float hiss = (nz3 - nz2) * (0.75f + 0.55f * puff[i]);       // breath comes in puffs, in step with the note

            const float s = v * g + hiss * (airOut * (attack == 2 ? env : (0.4f + 0.6f * env)) + leak);
            L[i] += s * gl;
            R[i] += s * gr;
            e += s * s;
        }
        energy = 0.85f * energy + 0.15f * std::sqrt(e / (float)n);
        if (attack == 2 && env < 0.0008f && energy < 0.0005f) kill();
    }
};

struct Band {
    Ctl ctl;
    Player pl[kTubes];
    Touch touch[kFinger + 1];
    float bend = 0, zonePress = 0;
    bool pedal[kFinger + 1] = {};
    struct Key { int ch, note; float vel; };
    Key keys[16] = {};                                      // what is held, oldest first: Solo and Legato go back to it
    int numKeys = 0;
    int master = 0;
    unsigned clock = 0;
    Rng rng;

    // Body formants (3 parallel/series stereo peaks shaped by Flute, Material and Size)
    Biquad b1[2], b2[2], b3[2], hpOut[2];
    float clackEnv = 0, clackPhase = 0, clackHz = 2800.0f, clackMetal = 0.5f;
    float wanderPhase = 0, wanderX = 0, wanderY = 0;
    int bodySeenF = -1, bodySeenM = -1;
    float bodySeenS = -99.0f, bodySeenAmt = -99.0f, bodySeenSh = -99.0f;

    // Live state reported back to the PLAY screen
    float angleNow = 0.5f, overNow = 0.0f, airNow = 0.0f;
    int fluteNow = 0, noteNow = -1, sounding = 0;

    void reset(float sr)
    {
        ctl.sr = sr;
        for (auto& p : pl) p.kill();
        for (int i = 0; i <= kFinger; ++i) { touch[i] = Touch{}; pedal[i] = false; }
        numKeys = 0;
        bend = zonePress = clackEnv = wanderX = wanderY = 0;
        for (int i = 0; i < 2; ++i) { b1[i].clear(); b2[i].clear(); b3[i].clear(); hpOut[i].clear(); hpOut[i].highpass(55.0f, 0.707f, sr); }
        bodySeenF = bodySeenM = -1;
        bodySeenS = bodySeenAmt = bodySeenSh = -99.0f;
        fluteNow = ctl.flute; angleNow = 0.5f; overNow = 0; airNow = 0; noteNow = -1;
    }

    void triggerKeyNoise(int fi, float vel)
    {
        if (ctl.keyNoise < 0.005f) return;
        const FluteProfile& fp = kProfiles[std::min(kNumFlutes - 1, std::max(0, fi))];
        clackHz = fp.keyHz * (0.85f + 0.30f * rng.uni());
        clackMetal = fp.keyMetallic;
        clackEnv = std::min(1.0f, clackEnv + ctl.keyNoise * (0.28f + 0.52f * vel));
    }

    int allocSlot(int note, int ch, bool preferSame)
    {
        if (preferSame)
            for (int i = 0; i < kTubes; ++i) if (pl[i].sounding() && pl[i].note == note && pl[i].ch == ch) return i;
        for (int i = 0; i < kTubes; ++i) if (pl[i].free()) return i;
        int best = 0;
        for (int i = 1; i < kTubes; ++i)
        {
            const bool aRel = pl[i].attack == 2, bRel = pl[best].attack == 2;
            if (aRel != bRel ? aRel : pl[i].stamp < pl[best].stamp) best = i;
        }
        return best;
    }

    void forget(int ch, int note)                           // note < 0: every key of the channel; ch < 0: all
    {
        int n = 0;
        for (int i = 0; i < numKeys; ++i)
            if (!((ch < 0 || keys[i].ch == ch) && (note < 0 || keys[i].note == note))) keys[n++] = keys[i];
        numKeys = n;
    }

    // slur: a finger that slid from one hole to the next. The breath goes on, whatever Voices says.
    void noteOn(int ch, int note, float vel, bool slur = false)
    {
        ch = std::min(kFinger, std::max(0, ch));
        forget(ch, slur ? -1 : note);
        if (numKeys == 16) { for (int i = 1; i < 16; ++i) keys[i - 1] = keys[i]; --numKeys; }
        keys[numKeys++] = {ch, note, vel};
        const int wantP = std::min(4, std::max(1, ctl.players));
        const bool mono = ctl.voices != 2;
        const bool legato = ctl.voices == 1;
        float from = -1.0f;
        bool anyHeld = false;
        if (mono)
        {
            for (int i = 0; i < kTubes; ++i)
                if (pl[i].sounding() && pl[i].down) { from = pl[i].pitch; anyHeld = true; break; }
            for (int i = 0; i < kTubes; ++i)
                if (pl[i].sounding() && i >= wantP) pl[i].kill();
        }
        triggerKeyNoise(ctl.flute, vel);
        const Touch& t = touch[ch];
        for (int k = 0; k < wantP; ++k)
        {
            int slot = -1;
            if (slur && !mono)
                for (int i = 0; i < kTubes; ++i)
                    if (pl[i].sounding() && pl[i].down && pl[i].ch == ch && pl[i].who == k) slot = i;
            const bool found = slot >= 0;
            if (!found) slot = mono ? k : allocSlot(note, ch, k == 0);
            const bool tie = found || ((legato || slur) && anyHeld && pl[slot].sounding());
            pl[slot].start(ctl, note, ch, vel, ++clock, k, wantP, from, tie, t, rng);
        }
    }

    void noteOff(int ch, int note)
    {
        ch = std::min(kFinger, std::max(0, ch));
        forget(ch, note);
        if (ctl.voices != 2 && numKeys > 0 && !(pedal[ch] || pedal[master]) && pl[0].sounding() && pl[0].down && pl[0].note == note && pl[0].ch == ch)
        {                                                   // a key let go over another one that is still down: slur back to that one
            const Key k = keys[numKeys - 1];
            triggerKeyNoise(ctl.flute, 0.5f * k.vel);
            const int of = std::min(4, std::max(1, ctl.players));
            const float from = pl[0].pitch;
            for (int i = 0; i < of; ++i) pl[i].start(ctl, k.note, k.ch, pl[0].vel, ++clock, i, of, from, true, touch[k.ch], rng);
            return;
        }
        for (int i = 0; i < kTubes; ++i)
            if (pl[i].sounding() && pl[i].note == note && pl[i].ch == ch)
            {
                if (pl[i].down && pl[i].who == 0) triggerKeyNoise(ctl.flute, 0.0f);             // the pad comes back up
                pl[i].off(pedal[ch] || pedal[master]);
            }
    }

    void keyPressure(int ch, int note, float v)             // aftertouch of one key or pad
    {
        for (auto& p : pl) if (p.sounding() && p.note == note && p.ch == ch) p.keyPress = v;
    }

    void setPedal(int ch, bool down)
    {
        ch = std::min(kFinger, std::max(0, ch));
        pedal[ch] = down;
        if (!down)
            for (int i = 0; i < kTubes; ++i)
                if (pl[i].sounding() && pl[i].held && (pl[i].ch == ch || ch == master))
                    pl[i].off(false);
    }

    void allOff(int ch, bool hard)
    {
        forget(ch, -1);
        for (int i = 0; i < kTubes; ++i)
        {
            if (ch >= 0 && pl[i].ch != ch) continue;
            if (hard) pl[i].kill(); else pl[i].off(false);
        }
    }

    void updateBody()
    {
        const int fi = std::min(kNumFlutes - 1, std::max(0, ctl.flute));
        const float sz = clampf(ctl.size, -1.0f, 1.0f);
        if (fi == bodySeenF && ctl.material == bodySeenM && std::fabs(sz - bodySeenS) < 0.005f
            && std::fabs(ctl.body - bodySeenAmt) < 0.005f && std::fabs(ctl.shift - bodySeenSh) < 0.005f) return;
        bodySeenF = fi; bodySeenM = ctl.material; bodySeenS = sz; bodySeenAmt = ctl.body; bodySeenSh = ctl.shift;

        const FluteProfile& fp = kProfiles[fi];
        // Size (-1 Piccolo .. +1 Bass) + Body Shift scales formant frequencies smoothly
        const float scale = std::exp2(-0.65f * sz + 0.55f * ctl.shift);
        float f1 = fp.f1, g1 = fp.g1, f2 = fp.f2, g2 = fp.g2, f3 = fp.f3, g3 = fp.g3;
        if (ctl.material > 0)
        {
            const MatSpec& ms = kMaterials[std::min(5, ctl.material - 1)];
            f1 = ms.f1; g1 = ms.g1; f2 = ms.f2; g2 = ms.g2; f3 = ms.f3; g3 = ms.g3;
        }
        const float amt = ctl.body * 1.45f;
        for (int ch = 0; ch < 2; ++ch)
        {
            b1[ch].peak(clampf(f1 * scale, 120.0f, 0.38f * ctl.sr), fp.q1, g1 * amt, ctl.sr);
            b2[ch].peak(clampf(f2 * scale, 220.0f, 0.40f * ctl.sr), fp.q2, g2 * amt, ctl.sr);
            b3[ch].peak(clampf(f3 * scale, 400.0f, 0.42f * ctl.sr), fp.q3, g3 * amt, ctl.sr);
        }
    }

    void render(float* L, float* R, int n)
    {
        std::memset(L, 0, sizeof(float) * n);
        std::memset(R, 0, sizeof(float) * n);
        updateBody();

        // Slow organic Wander LFO on Angle & Overblow
        const float dt = (float)n / ctl.sr;
        wanderPhase += dt * ctl.wrate;
        wanderPhase -= std::floor(wanderPhase);
        wanderX = ctl.wander * 0.55f * sinT(wanderPhase);
        wanderY = ctl.wander * 0.35f * (0.5f + 0.5f * sinT(wanderPhase * 0.71f + 0.25f));

        int lead = -1;
        unsigned bestStamp = 0;
        float maxAir = 0;
        sounding = 0;
        for (int i = 0; i < kTubes; ++i)
        {
            if (!pl[i].sounding()) continue;
            Touch t = touch[pl[i].ch];
            if (zonePress > t.press) t.press = zonePress;
            pl[i].render(ctl, t, bend, wanderX, wanderY, L, R, n, rng);
            if (pl[i].click) { pl[i].click = false; triggerKeyNoise(ctl.flute, 0.1f); }
            if (pl[i].sounding())
            {
                ++sounding;
                const float a = sat(pl[i].level * pl[i].env);
                if (a > maxAir) maxAir = a;
                if (pl[i].stamp >= bestStamp) { bestStamp = pl[i].stamp; lead = i; }
            }
        }

        // Body formants + key clack / finger-hole thump
        const float cDec = std::exp(-1.0f / (0.009f * ctl.sr));
        const float cInc = clackHz / ctl.sr;
        for (int i = 0; i < n; ++i)
        {
            float ck = 0;
            if (clackEnv > 1e-4f)
            {
                clackPhase += cInc;
                if (clackPhase >= 1.0f) clackPhase -= 1.0f;
                const float tone = sinT(clackPhase) * (0.4f + 0.6f * clackMetal);
                const float tap = rng.bi() * (1.0f - 0.55f * clackMetal);
                ck = (tone + tap) * clackEnv * 0.085f;
                clackEnv *= cDec;
            }
            L[i] = hpOut[0].run(b3[0].run(b2[0].run(b1[0].run(L[i] + ck))));
            R[i] = hpOut[1].run(b3[1].run(b2[1].run(b1[1].run(R[i] + ck))));
        }

        fluteNow = ctl.flute;
        if (lead >= 0)
        {
            angleNow = sat(pl[lead].angleNow * 0.5f + 0.5f);
            overNow = sat(pl[lead].overNow);
            noteNow = pl[lead].note;
            airNow = maxAir;
        }
        else
        {
            angleNow = sat(ctl.angle * 0.5f + 0.5f);
            overNow = sat(ctl.over);
            noteNow = -1;
            airNow = 0;
        }
    }
};

}  // namespace fl
