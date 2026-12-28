// GreasyCratez Flutez: the flute on PLAY as something to play. SPDX-License-Identifier: MIT. Copyright (c) 2026 GreasyCratez
//
// Seven holes are seven notes of a scale, low on the left. Touch one and it sounds; slide to the next and it is slurred; higher up on the
// picture is harder breath; a wiggle is finger vibrato; let go and it stops.
//
// The picture is an XYPad with ResetOnGestureEnd: x and y go back to 0 when the finger lifts. x and y arrive one after the other, sometimes
// a block apart, so a change is acted on 6 ms later. An MPC that never sends the lift is noticed: then a note ends 1.5 s after the last
// movement, and a jump after a pause is a new note.
#pragma once
#include "fl_dsp.h"

namespace fl {

constexpr int kHoleCount = 7, kScales = 9;
constexpr float kPadLeft = 262.0f, kPadWide = 586.0f, kHoleFirst = 322.0f, kHoleStep = 72.0f;      // the picture, tools/stage.py

// 0 is the flute's own (own[]); the rest in the order of panel.SCALES
static constexpr int kScaleNotes[kScales][kHoleCount] = {
    {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 7, 9, 12, 14}, {0, 3, 5, 7, 10, 12, 15},
    {0, 3, 5, 6, 7, 10, 12}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 4, 5, 7, 8, 10}, {0, 1, 5, 7, 8, 12, 13}};
static constexpr int kOwnScale[7] = {1, 1, 4, 8, 1, 7, 1};            // concert, alto, pan, shakuhachi, bansuri, ney, whistle
static constexpr int kOwnBase[7] = {72, 60, 72, 60, 60, 60, 72};      // where each sounds best: the C of its middle octave

// What the hole asks for, as it sounds.
inline int holeNote(int flute, int key, int scale, int octave, int hole)
{
    const int f = std::min(6, std::max(0, flute)), s = scale <= 0 || scale >= kScales ? kOwnScale[f] : scale;
    return kOwnBase[f] + (key > 7 ? key - 12 : key) + 12 * (octave - 1) + kScaleNotes[s][std::min(kHoleCount - 1, std::max(0, hole))];
}

// The holes that show a sounding note: its own, else the two it lies between. Bits.
inline int holesFor(int note, const int* names)
{
    for (int k = 0; k < kHoleCount; ++k) if (names[k] == note) return 1 << k;
    int below = -1, above = -1, db = 99, da = 99;
    for (int k = 0; k < kHoleCount; ++k)
    {
        const int up = (((note - names[k]) % 12) + 12) % 12;
        if (up == 0) return 1 << k;
        if (up < db) { db = up; below = k; }
        if (12 - up < da) { da = 12 - up; above = k; }
    }
    return (1 << below) | (1 << above);
}

struct Finger {
    enum Act { None, Tap, Slur, Move, Lift };
    float x = 0, y = 0, slow = 0, bend = 0, breath = 0.6f;
    float wait = -1, idle = 0, held = 0, quiet = 1.0f;
    int hole = -1;
    bool lifts = false;                            // this MPC says when the finger goes

    void reset(float nx, float ny) { x = nx; y = ny; hole = -1; wait = -1; idle = held = bend = 0; quiet = 1.0f; }

    static float place(float px) { return (kPadLeft + px * kPadWide - kHoleFirst) / kHoleStep; }      // in holes: 0 is the middle of the first

    // Once a block. loading: many controls moved at once, so this is a project and no finger.
    Act step(float nx, float ny, float dt, bool loading)
    {
        if (loading) quiet = std::max(quiet, 0.25f);
        const bool moved = nx != x || ny != y;
        const float dx = std::fabs(nx - x), dy = std::fabs(ny - y), rested = idle;
        x = nx; y = ny;
        if (quiet > 0) { quiet -= dt; wait = -1; if (hole >= 0) { hole = -1; bend = 0; return Lift; } return None; }
        if (moved)
        {
            if (hole >= 0 && !lifts && rested > 0.13f && (dx > 0.05f || dy > 0.12f)) again = true;
            idle = 0;
            if (wait < 0) wait = 0.006f;
            else if (half) wait = 0.002f;                                     // the other half has come
            half = false;
        }
        else idle += dt;
        if (hole >= 0)
        {
            held += dt;
            const float at = place(x);
            slow += (at - slow) * std::min(1.0f, dt / 0.25f);
            bend = clampf((at - slow) * 0.9f, -0.8f, 0.8f);
            if ((!lifts && idle > 1.5f) || held > 120.0f) { hole = -1; bend = 0; return Lift; }
        }
        if (wait < 0 || (wait -= dt) > 0) return hole >= 0 ? Move : None;
        wait = -1;
        if (!waited && (x < 1e-4f) != (y < 1e-4f)) { waited = half = true; wait = 0.024f; return hole >= 0 ? Move : None; }   // half a lift, or half a touch
        waited = half = false;
        if (x < 1e-4f && y < 1e-4f)
        {
            lifts = true; again = false;
            if (hole < 0) return None;
            hole = -1; bend = 0;
            return Lift;
        }
        const float at = place(x);
        breath = y;
        const bool fresh = hole < 0 || again;
        again = false;
        if (!fresh && std::fabs(at - (float)hole) < 0.60f) return Move;       // a finger on the border does not chatter
        hole = (int)clampf(at + 0.5f, 0.0f, float(kHoleCount - 1));
        if (!fresh && hole == last) return Move;                              // beyond the last hole
        last = hole; slow = at; bend = 0; held = 0;
        return fresh ? Tap : Slur;
    }

  private:
    bool again = false, half = false, waited = false;
    int last = -1;
};

}  // namespace fl
