// GreasyCratez Flutez: concert flute, alto flute, pan flute, shakuhachi, bansuri, ney and tin whistle.
// SPDX-License-Identifier: MIT. Copyright (c) 2026 GreasyCratez
//
// Signal flow (air-jet waveguide in src/fl_tube.h, the seven flutes and ornaments in src/fl_engine.h, effects in src/fl_fx.h):
//   MIDI -> keys -> players (1..4 per note, 8 waveguides max). Breath, Angle (Meri/Kari), Overblow, Ornaments,
//   Vibrato, Flutter and Sing-Growl -> air-jet delay + labium nonlinearity -> open or stopped bore waveguide
//   (+ Pan Flute adjacent-pipe bleed) -> body formants + key/finger noise -> wah -> talk -> grit -> warmth/preamp
//   -> tone -> squeeze -> phaser -> chorus -> tremolo -> echo -> lo-fi -> room -> width -> volume -> out.
//
// Parameters (tools/panel.py writes src/fl_params.h; order and ids are permanent once released):
//   0 Volume (harmless; MPC nudges param 0 on load), then PLAY, JET, BORE, PLAYER, KEYS, COLOR, MOTION, LO-FI, SPACE,
//   then what only PLAY uses: 11 display values (flute, live angle, live overblow, breath, 7 lit holes), Touch Key, Touch Scale, Touch
//   Octave, their arrows, the finger (x, y) and the 7 note names,
//   and finally the standard MPE parameters via enableMpe().
//
// MPE: per-note pitch bend, Press = breath, Slide = embouchure Angle (Meri/Kari). Without MPE, aftertouch adds breath. CC 2 (breath
// controller) takes the breath over once it has moved; CC 11 is expression.
// Realtime: zero allocation, locks, files, or logging in process().
#include "fl_engine.h"
#include "fl_fx.h"
#include "fl_touch.h"
#include "fl_params.h"
#include "fl_bank.h"
#include "gc_preset_report.h"
#include "dsp/mpe.h"

#include <memory>

using namespace fl;

class Flutez : public mpc::Plugin {
    std::unique_ptr<Band> band;
    std::unique_ptr<Fx> fx;
    FxSet set_;
    std::atomic<bool> clear{true};
    float sr = 44100.0f, wheel = 0;
    bool wheelMoved = false, blown = false;
    static constexpr int kLive = 4 + 2 * kHoles;
    int shown[kLive] = {}, want[kLive] = {}, liveClock = 0, liveQuiet = 0, nextShown = 0, program_ = -1;
    mpc::dsp::MpeInput mpeIn;
    Finger hand;
    float known[kSound] = {};
    int handNote = -1, stepSeen = 0;
    bool mpeOn = false, pressOn = true, slideOn = true;

    static mpc::PluginInfo infoForHost() {
        mpc::PluginInfo i;
        i.name = "Flutez";
        i.vendor = "GreasyCratez";
        i.isInstrument = true;
        i.uniqueId = MPC_FOURCC('F', 'l', 't', 'z');     // == "uid" in plugin.json
        i.version = 3000;                                // 0.3.0
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 441000;
        return i;
    }

    static int pick(float x, int n) { return std::min(n - 1, std::max(0, int(x + 0.5f))); }
    static int whole(float x) { return int(std::floor(x + 0.5f)); }

    void derive(const float* p, const mpc::ProcessContext& ctx) {
        auto pc = [&](int k) { return p[k] * 0.01f; };
        auto on = [&](int k) { return p[k] > 0.5f; };
        Ctl& c = band->ctl;
        FxSet& f = set_;
        c.sr = f.sr = sr;

        f.wah = pick(p[kwah], 5);
        const int wh = f.wah == 4 ? 6 : pick(p[kwheel], 8);
        const float w = wheelMoved ? wheel : 0.0f;

        c.flute = pick(p[kflute], kNumFlutes);
        c.angle = pc(kangle); c.over = pc(kover); c.size = pc(ksize);
        c.breath = pc(kbreath); c.wind = pc(kwind); c.chiff = pc(kchiff); c.vib = pc(kvib);
        c.jetLen = pc(kjetlen); c.labium = pc(klabium); c.meriDepth = pc(kmeridepth);
        c.focus = pc(kfocus); c.subtone = pc(ksubtone); c.shine = pc(kshine);
        c.airTone = pc(kairtone); c.muraiki = pc(kmuraiki); c.leak = pc(kleak);
        c.byTouch = pc(kbytouch); c.byKey = pc(kbykey); c.wander = pc(kwander); c.wrate = p[kwrate];

        c.stop = pc(kstop); c.ring = pc(kring); c.bright = pc(kbright); c.crook = pc(kcrook);
        c.material = pick(p[kmaterial], 7); c.body = pc(kbody); c.shift = pc(kshift); c.mic = pc(kmic);
        c.keyNoise = pc(kkeynoise); c.panBleed = pc(kpanbleed); c.sizeKey = pc(ksizekey); c.pDrift = pc(kpdrift);

        c.atk = p[katk] * 0.001f; c.tongue = pc(ktongue); c.scoop = pc(kscoop);
        c.dec = p[kdec] * 0.001f; c.sus = pc(ksus); c.rel = p[krel] * 0.001f; c.fall = pc(kfall);
        c.orn = pick(p[korn], 8); c.ornAmt = pc(kornamt); c.ornSpeed = pc(kornspeed); c.ornProb = pc(kornprob);
        c.key = pick(p[ktkey], 12); c.scale = pick(p[ktscale], kScales);
        c.vrate = p[kvrate]; c.vdelay = p[kvdelay] * 0.001f; c.vstyle = pick(p[kvstyle], 3); c.flutter = pc(kroll);

        c.curve = pc(kcurve); c.dyn = pc(kdyn); c.vtongue = pc(kvtongue); c.glide = p[kglide] * 0.001f;
        c.voices = pick(p[kvoices], 3); c.players = 1 + pick(p[kplayers], 4); c.detune = p[kdetune]; c.apart = pc(kapart);
        c.trans = whole(p[ktrans]); c.tune = p[ktune]; c.bendRange = float(whole(p[kbend])); c.spread = pc(kspread);
        c.pressBreath = pc(kpbreath); c.slideAngle = pc(ksangle); c.growl = pc(kgrowl);
        c.human = pc(khuman); c.swell = pc(kswell);

        c.wVib = wh == 0 ? w : 0;
        c.wAngle = wh == 1 ? (c.angle > 0.0f ? -w : w) : 0;
        c.wOver = wh == 2 ? w : 0;
        c.wBreath = wh == 3 ? w : 0;
        c.wGrowl = wh == 4 ? w : 0;
        c.wFlutter = wh == 5 ? w : 0;

        float bpm = float(ctx.transport.bpm);
        if (!ctx.transport.tempoValid || !(bpm >= 20 && bpm <= 400)) bpm = 120.0f;
        f.amp = pick(p[kamp], 5); f.drive = pc(kdrive); f.bassDb = p[kbass]; f.trebleDb = p[khitone];
        f.lo = pc(kgritlo); f.mid = pc(kgritmid); f.hi = pc(kgrithi); f.squeeze = pc(ksqueeze);
        f.wFreq = pc(kwfreq); f.wDepth = pc(kwdepth); f.wReso = pc(kwreso); f.wheel = wheel; f.push = wh == 6 && f.wah != 4 ? w : 0.0f;
        f.ampFirst = on(korder);
        f.talk = pc(ktalk); f.vowel = pc(kvowel); f.vTouch = pc(kvtouch); f.vSweep = pc(kvsweep);

        static const float beats[] = {0, 4, 2, 1, 0.75f, 0.5f, 1.0f / 3.0f, 0.25f};
        const int ts = pick(p[ktsync], 8), ps = pick(p[kpsync], 8);
        f.tType = pick(p[kttype], 4); f.tHz = ts ? bpm / (60.0f * beats[ts]) : p[ktrate];
        f.tDepth = pc(ktdepth); f.tShape = pc(ktshape);
        c.noteTrem = f.tType == 2 ? f.tDepth : 0.0f; c.tremHz = f.tHz; c.tremShape = f.tShape;
        f.cType = pick(p[kctype], 5); f.cHz = p[kcrate]; f.cDepth = pc(kcdepth); f.cMix = pc(kcmix);
        f.pHz = ps ? bpm / (60.0f * beats[ps]) : p[kprate]; f.pDepth = pc(kpdepth); f.pFb = pc(kpfb); f.pMix = pc(kpmix);

        f.lofi = pc(klofi); f.lcut = p[klcut]; f.hcut = p[khcut]; f.mono = pc(kmono);
        f.wow = pc(kwow); f.flutter = pc(kflutter); f.tape = pc(ktape); f.drops = pc(kdrops);
        f.dust = pc(kdust); f.hiss = pc(khiss); f.hum = pc(khum); f.warp = pc(kwarp);
        f.bits = pc(kbits); f.rate = pc(ksrate); f.alias = pc(kalias); f.pump = pc(kpump);

        static const float eb[] = {0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f};
        const int et = pick(p[ketime], 9);
        f.eMix = pc(kemix); f.eTape = et == 8; f.eSamples = (et < 7 ? eb[et] * 60.0f / bpm : et == 7 ? 0.105f : 0.34f) * sr;
        f.eFb = pc(kefb); f.eTone = pc(ketone);
        f.rMix = pc(krmix); f.rSize = pc(krsize); f.rDamp = pc(krdamp); f.air = pc(kair);
        f.width = pc(kwidth); f.volume = dB(p[kvolume]);
    }

    void midi(const mpc::MidiEvent& e) {
        const int ch = e.channel();
        if (mpeIn.handle(e)) {
            if (ch == band->master) { band->bend = mpeIn.masterBend(); band->zonePress = pressOn ? mpeIn.masterPressure() : 0.0f; }
            else voiceOf(ch);
            return;
        }
        if (e.isNoteOn()) { if (mpeOn) voiceOf(ch); band->noteOn(ch, e.note() & 127, float(e.velocity()) / 127.0f); return; }
        if (e.isNoteOff()) { band->noteOff(ch, e.note() & 127); return; }
        if (e.isPitchBend()) { band->bend = float(e.pitchBend()) / 8192.0f; return; }
        if (e.isAftertouch()) { band->touch[ch].press = float(e.data[1] & 127) / 127.0f; return; }
        if ((e.data[0] & 0xF0) == 0xA0) { band->keyPressure(ch, e.data[1] & 127, float(e.data[2] & 127) / 127.0f); return; }
        if (!e.isController()) return;
        const int cc = e.controller(), v = e.controllerValue();
        if (cc == 1) { wheel = float(v) / 127.0f; wheelMoved = true; }
        else if (cc == 2) {                              // the first real breath makes the controller the breath, until Reset Controllers
            if (v > 0) blown = true;
            if (blown) wind(float(v) / 127.0f);
        }
        else if (cc == 11) band->ctl.express = float(v) / 127.0f;
        else if (cc == 64) band->setPedal(ch, v >= 64);
        else if (cc == 121) { band->bend = 0; band->zonePress = 0; band->touch[ch] = Touch{}; wheel = 0; wheelMoved = false; band->setPedal(ch, false); calm(); }
        else if (cc == 120 || cc == 123) { band->setPedal(ch, false); band->allOff(ch, cc == 120); if (cc == 120 && handNote >= 0) { band->allOff(kFinger, true); handNote = -1; } }
    }

    void wind(float v) { for (int i = 0; i < kFinger; ++i) band->touch[i].wind = v; }
    void calm() { blown = false; wind(-1.0f); band->ctl.express = 1.0f; }

    void voiceOf(int ch) {
        Touch& t = band->touch[ch];
        t.bend = mpeIn.bendSemitones(ch);
        t.press = pressOn ? mpeIn.pressure(ch) : 0.0f;
        t.slide = slideOn ? mpeIn.slide(ch) * 2.0f - 1.0f : 0.0f;
        if (std::fabs(t.slide) < 0.01f) t.slide = 0;
    }

    // ---- the flute on PLAY, played by a finger (src/fl_touch.h) ----
    int wanted(int hole) const { return holeNote(getInt(kflute), getInt(ktkey), getInt(ktscale), getInt(ktoct), hole); }

    // Transpose moves the holes by whole octaves only, so that a hole always sounds the note that is written on it.
    int offKey(const float* p) const { const int t = whole(p[ktrans]); return t - 12 * int(std::floor(t / 12.0f + 0.5f)); }

    void finger(const float* p, int frames) {
        int changed = 0;
        for (int j = 0; j < kSound; j++) if (p[j] != known[j]) { known[j] = p[j]; changed++; }
        const float dt = float(frames) / sr;
        const Finger::Act act = hand.step(p[ktouchx], p[ktouchy], dt, changed > 3);
        Touch& t = band->touch[kFinger];
        t.blow = hand.breath;
        t.bend = hand.bend;
        if (act == Finger::Lift) { if (handNote >= 0) band->noteOff(kFinger, handNote); handNote = -1; liveClock = 0; }
        if (act != Finger::Tap && act != Finger::Slur) return;
        const bool slur = act == Finger::Slur && handNote >= 0;
        if (!slur && handNote >= 0) band->noteOff(kFinger, handNote);
        handNote = std::min(127, std::max(0, wanted(hand.hole) - offKey(p)));
        band->noteOn(kFinger, handNote, 0.45f + 0.5f * hand.breath, slur);
        liveClock = 0;                                   // the light follows the finger at once
    }

    // KEY, SCALE and OCTAVE each have an arrow on both sides. An arrow is a button that springs back.
    void arrows(int frames) {
        const int s = getInt(ktstep);
        if (s == 0) { stepSeen = 0; return; }
        if (stepSeen == 0) {
            static const int id[] = {ktkey, ktscale, ktoct}, n[] = {12, kScales, 3};
            const int k = std::min(2, (s - 1) / 2), up = s % 2 == 0 ? 1 : -1, now = getInt(id[k]) + up;
            set(id[k], float(k == 2 ? std::min(2, std::max(0, now)) : (now + n[k]) % n[k]));
            notifyHostParameterChanged(id[k]);
            stepSeen = 1;
        }
        if ((stepSeen += frames) > int(0.12f * sr)) { set(ktstep, 0); notifyHostParameterChanged(ktstep); stepSeen = 0; }
    }

    void show(int frames) {
        if (currentProgram() != program_) { program_ = currentProgram(); liveQuiet = int(2 * sr); }
        if (liveQuiet > 0 && handNote < 0) { liveQuiet -= frames; return; }
        if ((liveClock -= frames) <= 0) {
            liveClock = int(sr / 11);
            want[0] = std::min(kFlutes - 1, std::max(0, band->fluteNow));
            want[1] = std::min(20, std::max(0, int(sat(band->angleNow) * 20.0f + 0.5f)));
            want[2] = std::min(20, std::max(0, int(sat(band->overNow) * 20.0f + 0.5f)));
            want[3] = std::min(kAirs - 1, int(sat(band->airNow) * float(kAirs - 1) + 0.5f));
            int names[kHoles];
            for (int k = 0; k < kHoles; k++) { names[k] = wanted(k); want[4 + kHoles + k] = ((names[k] % 12) + 12) % 12; }
            const int lit = handNote >= 0 && hand.hole >= 0 ? 1 << hand.hole : band->noteNow < 0 ? 0 : holesFor(band->noteNow + whole(get(ktrans)), names);
            for (int k = 0; k < kHoles; k++) want[4 + k] = (lit >> k) & 1;
        }
        int left = 8;
        for (int j = 0; j < kLive && left > 0; j++) {
            const int k = nextShown;
            nextShown = (nextShown + 1) % kLive;
            const int n = k == 0 ? kFlutes : (k == 1 || k == 2) ? 21 : k == 3 ? kAirs : k < 4 + kHoles ? 2 : 12;
            const float value = float(want[k]) / float(n - 1);
            const int id = k < 4 + kHoles ? kSound + k : kname0 + k - 4 - kHoles;
            if (want[k] == shown[k] && std::fabs(get(id) - value) < 1e-3f) continue;
            shown[k] = want[k];
            set(id, value);
            notifyHostParameterChanged(id);
            left--;
        }
    }

  public:
    Flutez() : mpc::Plugin(infoForHost()), band(std::make_unique<Band>()), fx(std::make_unique<Fx>()) {
        std::vector<float> seed(Count);
        for (int j = 0; j < Count; j++) {
            auto d = descriptor(j);
            if (j >= kSound) d.automatable = false;
            addParam(d);
            seed[j] = d.def;
        }
        for (const auto& program : factoryBank) {
            std::vector<float> v(seed.begin(), seed.begin() + kSound);      // a program leaves the picture, and the key you play in, alone
            for (int j = 0; j < program.count; j++) v[program.values[j].id] = program.values[j].value;
            addProgram(program.name, v);
        }
        band->reset(sr); fx->reset(sr);
        enableMpe();                                     // after every parameter of our own. Fixed roles: Press=Breath, Slide=Angle
    }

    bool formatValue(int index, float value, std::string& out) override {
        if (index >= Count) return false;                // MPE parameters keep their own choice names!
        if (index >= ktkey && index <= ktoct) return false;
        if (index >= kSound) { out.clear(); return true; }
        char b[32];
        const int n = whole(value);
        auto two = [&](const char* lo, const char* hi, const char* mid) {
            if (n == 0) out = mid; else { std::snprintf(b, sizeof b, "%s %d", n < 0 ? lo : hi, std::abs(n)); out = b; }
            return true;
        };
        switch (index) {
            case kangle: return two("Meri", "Kari", "Even");
            case ksize: return two("Small", "Large", "Stock");
            case kstop: return two("Open", "Stop", "Stock");
            case kbytouch: case kbykey: return two("Meri", "Kari", "Off");
            case kshift: return two("Bigger", "Smaller", "Stock");
            case kscoop: return two("Below", "Above", "Off");
            case kfall: return two("Down", "Up", "Off");
            case kswell: return two("Fade", "Grow", "Off");
            case kcurve: return two("Light", "Heavy", "Even");
            case kvtouch: return two("Down", "Up", "Off");
            case ktrans: std::snprintf(b, sizeof b, "%+d st", n); out = n ? b : "0 st"; return true;
            case kbend: case kglide: if (n == 0) { out = "Off"; return true; } break;
            case kvowel: {
                static const char* const v[] = {"A", "A-E", "E", "E-I", "I", "I-O", "O", "O-U", "U"};
                out = v[std::min(8, std::max(0, whole(value * 0.08f)))]; return true;
            }
            case klcut: case khcut:
                if (value >= 1000) std::snprintf(b, sizeof b, "%.1f kHz", value * 0.001f); else std::snprintf(b, sizeof b, "%d Hz", n);
                out = b; return true;
            default: break;
        }
        const char* u = unitOf[index];
        if (!*u) return false;
        out = param(index).display(value) + " " + u;
        return true;
    }

    void prepare(double, int) override { reset(); }
    void reset() override { clear.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numOutputs < 1) return;
        float p[Count];
        for (int j = 0; j < Count; j++) {
            const float x = get(j);
            p[j] = std::isfinite(x) ? x : param(j).def;
        }
        const float rate = ctx.sampleRate >= 16000 && ctx.sampleRate <= 192000 ? float(ctx.sampleRate) : 44100.0f;
        if (clear.exchange(false, std::memory_order_acq_rel) || sr != rate) {
            sr = rate;
            band->ctl.sr = sr;
            band->reset(sr); fx->reset(sr); mpeIn.reset();
            wheel = 0; wheelMoved = false; calm();
            liveQuiet = int(2 * sr); liveClock = 0;
            std::fill(shown, shown + kLive, 0); std::fill(want, want + kLive, 0);
            hand.reset(p[ktouchx], p[ktouchy]); handNote = -1; stepSeen = 0;
            std::copy(p, p + kSound, known);
        }
        const mpc::MpeSettings ms = mpe();
        const mpc::MpePerformance perf = mpePerformance();
        mpeIn.setSettings(ms);
        if (ms.enabled != mpeOn) {
            mpeOn = ms.enabled;
            band->allOff(-1, true); handNote = -1;
            mpeIn.reset();
        }
        band->master = ms.enabled ? ms.masterChannel() : 0;
        pressOn = !ms.enabled || perf.pressOn;
        slideOn = !ms.enabled || perf.slideOn;

        derive(p, ctx);
        arrows(ctx.numFrames);
        finger(p, ctx.numFrames);
        int ev = 0, pos = 0;
        float* L = ctx.outputs[0];
        float* R = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        float tmpL[TICK], tmpR[TICK];
        while (pos < ctx.numFrames) {
            while (ev < ctx.numMidiEvents && ctx.midi[ev].sampleOffset <= pos) midi(ctx.midi[ev++]);
            int next = std::min(ctx.numFrames, pos + TICK);
            if (ev < ctx.numMidiEvents && ctx.midi[ev].sampleOffset < next) next = ctx.midi[ev].sampleOffset;
            const int n = next - pos;
            if (n > 0) {
                band->render(tmpL, tmpR, n);
                fx->process(set_, tmpL, tmpR, n, band->sounding > 0);
                for (int i = 0; i < n; ++i) {
                    L[pos + i] = tmpL[i];
                    if (R) R[pos + i] = tmpR[i];
                }
                pos += n;
            }
        }
        while (ev < ctx.numMidiEvents) midi(ctx.midi[ev++]);
        show(ctx.numFrames);
    }
};

GC_PLUGIN_ENTRY(Flutez)
