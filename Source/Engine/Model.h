#pragma once

#include <juce_core/juce_core.h>
#include "Own.h"
#include <array>
#include <vector>

namespace rig
{
/** Synsmith's modelled sources: things that ring, worked out as they sound, no recordings. Six kinds, each a
    slider between two objects - a girder and a sheet of steel, a bell and a gong, a string and a bridge cable,
    a drum and a room-sized membrane, a pipe and a throat, a spring and a chain - in any material, of any size,
    and hammered, picked, bowed, blown or driven by another layer. Every knob can move while it rings.

    Bars, bells, skins and springs are banks of resonances (each a damped rotating phasor, so size and stiffness
    may glide without a click); strings and pipes are waveguides. One instance is one voice. */
class ModelVoice
{
public:
    enum Kind { Bar = 0, Bell, Wire, Skin, Pipe, Coil, numKinds };
    enum Exciter { Hammer = 0, Pick, Bow, Breath, Layer, numExciters };

    static const juce::StringArray& kindNames();
    /** The two ends of a kind's slider. */
    static std::pair<const char*, const char*> ends (int kind);
    static const juce::StringArray& exciterNames();
    static const juce::StringArray& materialNames();   // along the Material knob

    struct Settings
    {
        int kind = Bar, exciter = Hammer;
        float morph = 0, size = 0.5f, material = 0.75f, stiff = 0.5f, ring = 6.0f, body = 0.2f,
              force = 0.6f, rough = 0.3f, chaos = 0.1f, place = 0.18f, earL = 0.3f, earR = 0.75f;
        const OwnObject* own = nullptr;      // a thing of your own instead of the kind (then morph pulls its tones into tune)
    };

    void prepare (double sampleRate);
    void reset() noexcept;
    /** A note: strikes the object (or starts bowing / blowing it). fresh: it was silent. */
    void start (double hz, float velocity, bool fresh, juce::uint32 seed) noexcept;
    void stop() noexcept { held = false; }
    /** Adds n (<= 32) samples. drive: another layer's sound (or null), for the Layer exciter. */
    void render (const Settings&, double hz, const float* drive, float* l, float* r, int n) noexcept;

    /** The object's shape for the display: where its first modes are (ratios) and how loud. */
    static int modeRatios (const Settings&, float* ratios, int maxModes) noexcept;
    static constexpr int maxModes = 48;

private:
    double sr = 48000.0;
    static constexpr int P = maxModes * 2;             // each mode twice, a hair apart: they beat
    alignas (32) std::array<float, P> re {}, im {}, cc {}, ss {}, gin {}, gk {}, gl {}, gr {};
    std::array<float, maxModes> split {}, wob {};
    int partials = 0;
    bool designed = false;
    /** The bank for these settings at this pitch. Only what has moved is worked out again: nothing at all while the knobs and
        the pitch stand still, just the tuning while it drifts or glides a little. */
    void design (const Settings&, double hz) noexcept;
    Settings made; float madeBase = 0, base = 0, refLog = 0; int wait = 0;
    alignas (32) std::array<float, P> fr {}, rr {};      // each mode's pitch against the base, and what is left of it a sample later
    // the strike
    double t = 0;                // samples since the note
    int hitLeft = 0, hitLen = 1;
    float hitAmp = 0, vel = 0;
    double untilBounce = 0; float bounce = 0;
    // bow and breath
    double slip = 0; float slipJit = 1, exLp = 0, exLp2 = 0, contEnv = 0, gust = 0.5f, gustTo = 0.5f; int gustLeft = 0;
    bool held = false;
    float loud = 0, bloom = 0;   // how hard it is ringing: gongs bloom, skins sag, links rattle
    // waveguides
    std::vector<float> line, line2;
    int at = 0, at2 = 0;
    float lp1 = 0, dcX = 0, dcY = 0, ap[8][2] {}, lenNow = 0, reedLp = 0, tailLp = 0;
    // the body: four resonances
    float bz[4][2][2] {};
    float bodyA[4] {}, bodyB[4] {}, bodyG[4] {}, bodyFor = -1, bodySize = -1;
    float hpL = 0, hpR = 0;
    juce::uint32 seed = 1;
    float rnd() noexcept { seed = seed * 1664525u + 1013904223u; return (float) (int) seed * (1.0f / 2147483648.0f); }
    float rnd01() noexcept { return 0.5f + 0.5f * rnd(); }
    float excite (const Settings&, double hz, const float* drive, int i, bool guide, float& strike) noexcept;
    void renderGuide (const Settings&, double hz, const float* drive, float* l, float* r, int n) noexcept;
};
} // namespace rig
