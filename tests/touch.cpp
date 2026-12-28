// The flute on PLAY as an instrument, and the keys around it: which note a hole sounds, slides, lifts (with and without the MPC's help), breath,
// arrows, silence while a project loads, lights and names, and Solo / Legato going back to the key that is still down.
#include "../src/Flutez.cpp"
#include <cstdio>
#include <vector>
struct Rig {
    Flutez b; std::vector<float> out; std::vector<mpc::MidiEvent> ev; int block = 128;
    Rig(int program = -1) { if (program >= 0) b.setProgram(program); dry(); b.prepare(48000, 512); run(1.2f); }
    void dry() { b.set(krmix, 0); b.set(kemix, 0); b.set(kvib, 0); b.set(khuman, 0); b.set(kglide, 0); b.set(korn, 0); b.set(kpdrift, 0); }
    void run(float secs) {
        for (int t = 0; t < int(secs * 48000); t += block) {
            float l[512] = {}, r[512] = {}; float* o[] = {l, r};
            mpc::ProcessContext c; c.numFrames = block; c.numOutputs = 2; c.outputs = o; c.midi = ev.data(); c.numMidiEvents = int(ev.size());
            c.sampleRate = 48000;
            b.process(c); ev.clear();
            for (int i = 0; i < block; i++) out.push_back(l[i]);
        }
    }
    void midi(int s, int n, int v) { mpc::MidiEvent e{}; e.sampleOffset = 0; e.data[0] = uint8_t(s); e.data[1] = uint8_t(n); e.data[2] = uint8_t(v); ev.push_back(e); }
    float level(float secs) { const int n = int(secs * 48000); double s = 0; for (size_t i = out.size() - n; i < out.size(); i++) s += out[i] * out[i]; return float(std::sqrt(s / n)); }
    float power(float hz, int n) { double re = 0, im = 0; const float* a = out.data() + out.size() - n; for (int i = 0; i < n; i++) { const double w = .5 - .5 * std::cos(6.283185307 * i / n), p = 6.283185307 * hz * i / 48000; re += a[i] * w * std::cos(p); im += a[i] * w * std::sin(p); } return float(re * re + im * im); }
    float note() {                                       // the lowest strong semitone over seven octaves (a flute's second harmonic may be its loudest)
        float best = 0, at = -1, p[115] = {};
        for (int k = 36; k < 115; k++) { p[k] = power(440 * std::exp2((k - 69) / 12.f), 9600); best = std::max(best, p[k]); }
        for (int k = 37; k < 114; k++) if (p[k] > .03f * best && p[k] >= p[k - 1] && p[k] >= p[k + 1]) { at = float(k); break; }
        return level(.1f) < 1e-3f ? -1 : at;
    }
    void put(float hole, float up = .6f) { b.set(ktouchx, (322 + 72 * hole - 262) / 586); b.set(ktouchy, up); }
    void lift() { b.set(ktouchx, 0); b.set(ktouchy, 0); }
};
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main() {
    { Rig r; const int major[] = {72, 74, 76, 77, 79, 81, 83};
      CHECK(r.level(.2f) < 1e-5f);
      for (int k = 0; k < 7; k++) { r.put(float(k)); r.run(.35f); CHECK(r.note() == major[k]); r.lift(); r.run(.6f); CHECK(r.level(.05f) < 2e-3f); }
      std::puts("seven holes, seven notes, each stops with the finger"); }
    { Rig r; r.put(0); r.run(.3f); float low = 1;                                          // a slide is slurred: no gap, in Poly too
      for (int i = 1; i <= 60; i++) { r.put(i * .1f); r.run(.02f); if (i > 5) low = std::min(low, r.level(.02f)); }
      r.run(.3f); CHECK(r.note() == 83); CHECK(low > .02f);
      r.put(6.7f); r.run(.2f); CHECK(r.note() == 83); r.lift(); r.run(.6f); CHECK(r.level(.05f) < 2e-3f);
      std::printf("a slide never falls silent (lowest %.3f)\n", low); }
    { Rig r; r.put(2); r.run(.3f); r.lift(); r.run(.5f); r.put(2); r.run(8); CHECK(r.note() == 76); std::puts("a still finger holds its note once a lift was seen");
      r.lift(); r.run(.5f); r.put(2, .1f); r.run(.5f); const float soft = r.level(.2f); r.put(2, 1); r.run(.5f); const float hard = r.level(.2f); CHECK(hard > 1.8f * soft);
      std::printf("breath: %.3f at the bottom, %.3f at the top\n", soft, hard); }
    { Rig r; r.put(2); r.run(1.2f); CHECK(r.note() == 76); r.run(1.6f); CHECK(r.level(.05f) < 2e-3f);           // an MPC that never says "lifted"
      r.put(4); r.run(.3f); CHECK(r.note() == 79); r.run(.2f); r.put(1); r.run(.3f); CHECK(r.note() == 74); std::puts("works without the lift as well"); }
    { Rig r; for (int blk : {32, 128, 512}) { r.block = blk; r.b.set(ktouchx, (322 + 72 * 5 - 262) / 586.f); r.run(blk / 48000.f); r.b.set(ktouchy, .6f); r.run(.4f); CHECK(r.note() == 81);
        const size_t from = r.out.size(); r.b.set(ktouchx, 0); r.run(blk / 48000.f); r.b.set(ktouchy, 0); r.run(.5f); CHECK(r.level(.05f) < 2e-3f); (void)from; }
      std::puts("x and y a block apart"); }
    { Rig r; for (int i = 0; i < 40; i++) r.b.set(i, r.b.get(i) * .9f + .3f); r.put(3); r.run(.8f); CHECK(r.level(.3f) < 1e-3f); std::puts("loading is silent"); }
    { Rig r; auto tap = [&](int s) { r.b.set(ktstep, float(s)); r.run(.3f); return r.b.getInt(ktstep) == 0; };
      CHECK(tap(2) && r.b.getInt(ktkey) == 1); CHECK(tap(2) && r.b.getInt(ktkey) == 2); CHECK(tap(1) && tap(1) && tap(1) && r.b.getInt(ktkey) == 11); CHECK(tap(2) && r.b.getInt(ktkey) == 0);
      CHECK(tap(4) && tap(4) && r.b.getInt(ktscale) == 2); CHECK(tap(5) && r.b.getInt(ktoct) == 0); CHECK(tap(5) && r.b.getInt(ktoct) == 0);
      r.put(2); r.run(.4f); CHECK(r.note() == 63); r.lift(); r.run(.4f); CHECK(std::fabs(r.b.get(kname0 + 2) * 11 - 3) < .01f);
      r.b.setProgram(6); r.run(.4f); CHECK(r.b.getInt(ktscale) == 2 && r.b.getInt(ktoct) == 0); std::puts("arrows; a program keeps the key and the scale"); }
    { Rig r(6); r.run(2.2f); r.put(0); r.run(.5f); CHECK(r.note() == 60); std::puts("a program with Transpose -5 still sounds the note on the hole"); }
    for (int f = 0; f < 7; f++) { Rig r; r.b.set(kflute, float(f)); r.run(.3f); for (int k : {0, 3, 6}) { r.put(float(k)); r.run(.35f); CHECK(r.note() == holeNote(f, 0, 0, 1, k)); r.lift(); r.run(.3f); } }
    std::puts("all seven flutes");
    { Rig r; r.run(2); r.midi(0x90, 64, 100); r.run(.5f); CHECK(r.b.get(khole0 + 2) == 1 && r.b.get(khole0) == 0); r.midi(0x80, 64, 0); r.midi(0x90, 66, 100); r.run(.5f);
      CHECK(r.b.get(khole0 + 3) == 1 && r.b.get(khole0 + 4) == 1 && r.b.get(khole0 + 2) == 0); r.midi(0x80, 66, 0); r.run(1); for (int k = 0; k < 7; k++) CHECK(r.b.get(khole0 + k) == 0); std::puts("the keys light the holes"); }
    for (int v : {0, 1}) { Rig r; r.b.set(kvoices, float(v)); r.run(.3f); r.midi(0x90, 60, 100); r.run(.3f); r.midi(0x90, 67, 100); r.run(.3f); CHECK(r.note() == 67); r.midi(0x80, 67, 0); r.run(.3f); CHECK(r.note() == 60);
      r.midi(0x90, 64, 100); r.run(.2f); r.midi(0x80, 60, 0); r.run(.2f); CHECK(r.note() == 64); r.midi(0x80, 64, 0); r.run(.6f); CHECK(r.level(.05f) < 2e-3f); }
    std::puts("Solo and Legato go back to the key that is still down");
    // 0.3.0: breath controller, expression, one pad's pressure, grace notes and trills in the key
    { Rig r; r.midi(0xB0, 2, 0); r.midi(0x90, 72, 100); r.run(.5f); CHECK(r.level(.1f) > .01f);                    // a controller that says 0 at power-up silences nothing
      const float keys = r.level(.1f); r.midi(0xB0, 2, 20); r.run(.4f); const float soft = r.level(.1f); r.midi(0xB0, 2, 120); r.run(.4f); const float hard = r.level(.1f);
      CHECK(hard > 2.0f * soft); r.midi(0xB0, 2, 0); r.run(.5f); CHECK(r.level(.1f) < 2e-3f); r.midi(0xB0, 2, 90); r.run(.4f); CHECK(r.level(.1f) > .02f && r.note() == 72);
      r.midi(0xB0, 121, 0); r.run(.6f); CHECK(std::fabs(r.level(.1f) / keys - 1) < .3f); std::printf("breath controller: %.3f soft, %.3f hard, silent at 0\n", soft, hard); }
    { Rig r; r.midi(0x90, 72, 100); r.run(.5f); const float full = r.level(.1f); r.midi(0xB0, 11, 40); r.run(.3f); CHECK(r.level(.1f) < .6f * full); r.midi(0xB0, 11, 127); r.run(.3f); CHECK(r.level(.1f) > .8f * full); std::puts("expression pedal"); }
    { Rig r; r.midi(0x90, 72, 60); r.midi(0x90, 79, 60); r.run(.6f); const float a = r.power(523.25f, 4800), b = r.power(783.99f, 4800); r.midi(0xA0, 79, 127); r.run(.4f);
      CHECK(r.power(783.99f, 4800) > 1.5f * b); CHECK(r.power(523.25f, 4800) < 1.3f * a); std::puts("a pad's pressure moves its own note only"); }
    { Rig r; r.b.set(korn, 7); r.b.set(kornamt, 50); r.b.set(kornspeed, 0); r.b.set(ktscale, 1); r.midi(0x90, 76, 110); r.run(.4f); int seen[128] = {};          // E in C major trills with F, in D major with F#
      auto look = [&] { for (int i = 0; i < 40; i++) { r.run(.025f); float best = 0; int at = 0; for (int k = 70; k < 84; k++) { const float p = r.power(440 * std::exp2((k - 69) / 12.f), 3600); if (p > best) { best = p; at = k; } } seen[at]++; } };
      look(); std::printf("trill: E %d F %d F# %d\n", seen[76], seen[77], seen[78]); CHECK(seen[76] > 5 && seen[77] > 5 && seen[78] == 0); r.b.set(ktkey, 2); r.midi(0x80, 76, 0); r.run(.5f); r.midi(0x90, 76, 110); r.run(.4f); std::fill(seen, seen + 128, 0);
      look(); CHECK(seen[76] > 5 && seen[78] > 5); r.midi(0x80, 76, 0); r.run(.8f); CHECK(r.level(.05f) < 2e-3f); std::puts("trills stay in the key"); }
    std::puts("touch: PASS");
}
