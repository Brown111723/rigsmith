#pragma once

#include "Nodes.h"

namespace rig
{
/** Synsmith's rhythms: up to sixteen steps, each with a level and a pitch, that either chop the sound (Gate) or play
    the held keys again on every step (Strike: one key down is a beat). A layer can follow another layer's pattern, or
    the master's, and keep its own way of playing it. The knobs live in the owning block, from an index `base` on. */
struct RhythmIds
{
    enum { On = 0, From, Mode, Rate, Steps, Swing, Depth, Length, Shape, Chance, Start, L1, P1 = L1 + 16, count = P1 + 16 };
};
void addRhythmSpecs (std::vector<ParamSpec>&, bool master);
const juce::StringArray& rhythmRates();
double rhythmBeats (int rate) noexcept;

class RhythmPlayer
{
public:
    /** Once per chunk, before anything else: leaves this block's pattern where the others find it, picks the one to
        play. slot: 0..3 a layer, 4 the master. */
    void begin (const Block&, int base, int slot, double sampleRate, double freeBpm) noexcept;
    bool on = false, strike = false;
    /** The first key of a phrase: a pattern that starts with the key starts here (as every one does while the song
        is stopped). */
    void firstKey() noexcept { if (fromKey || RigIo::ppq < 0.0) { pos = 0.0; last = -1; } }
    /** Where it is now. */
    struct Now { juce::int64 step = 0; int index = 0; float x = 0, level = 0; int pitch = 0; };
    Now now() const noexcept { return at (pos); }
    /** True once when a new step has begun. */
    bool entered() noexcept { const auto k = now().step; if (k == last) return false; last = k; return true; }
    /** The step it is in has already been played. */
    bool begun() const noexcept { return now().step == last; }
    /** Samples until something happens (the next step, or this one's length running out), 1..most. */
    int until (int most) const noexcept;
    void advance (int n) noexcept { pos += inc * n; }
    bool past() const noexcept { return length < 0.995f && now().x >= length; }
    /** Gate: the chop, over n samples from here (does not advance). */
    void gate (float* l, float* r, int n) noexcept;
    int liveIndex() const noexcept { return now().index; }

private:
    double pos = 0, inc = 0;
    juce::int64 last = -1;
    RigBuses::Pattern p;
    bool fromKey = false;
    float depth = 1, length = 0.5f, shape = 0, gain = 1, smooth = 0.02f;
    int salt = 0;
    Now at (double) const noexcept;
};
} // namespace rig
