#include "Motion.h"
#include "Rhythm.h"

namespace rig
{
namespace
{
/** Sixteen steps (0..1 level). */
struct MotionPattern { const char* name; float steps[16]; };
const MotionPattern motionPatterns[] {
    { "Pulse 8ths",     { 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0 } },
    { "Pulse 16ths",    { 1, .55f, .8f, .55f, 1, .55f, .8f, .55f, 1, .55f, .8f, .55f, 1, .55f, .8f, .55f } },
    { "Trance Gate",    { 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1 } },
    { "Dotted",         { 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0 } },
    { "Offbeat",        { 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0 } },
    { "Gallop",         { 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1 } },
    { "Stutter",        { 1, 1, 1, 1, 0, 0, 1, 0, 1, 1, 1, 1, 0, 1, 0, 1 } },
    { "Heartbeat",      { 1, 0, .6f, 0, 0, 0, 0, 0, 1, 0, .6f, 0, 0, 0, 0, 0 } },
    { "Swell",          { .1f, .2f, .3f, .4f, .5f, .6f, .7f, .8f, .9f, 1, 1, 1, .9f, .7f, .4f, .2f } },
    { "Ramp Down",      { 1, .9f, .8f, .7f, 1, .9f, .8f, .7f, 1, .9f, .8f, .7f, 1, .9f, .8f, .7f } },
    { "Broken",         { 1, 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0, 0, 0 } },
    { "Machine",        { 1, .3f, 1, .3f, 1, 1, .3f, 1, .3f, 1, .3f, 1, 1, .3f, 1, .3f } },
    { "Triplet Feel",   { 1, 0, .7f, 1, 0, .7f, 1, 0, .7f, 1, 0, .7f, 1, 0, .7f, 0 } },
    { "Sparse",         { 1, 0, 0, 0, 0, 0, 0, 0, .7f, 0, 0, 0, 0, 0, 0, 0 } },
    // (v0.32) more for heavy, rhythmic scores
    { "Four on Floor",  { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0 } },
    { "Clave 3-2",      { 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0 } },
    { "Tresillo",       { 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "Djent Chug",     { 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0 } },
    { "Blast",          { 1, .8f, 1, .8f, 1, .8f, 1, .8f, 1, .8f, 1, .8f, 1, .8f, 1, .8f } },
    { "War March",      { 1, 0, .5f, .5f, 1, 0, 0, 0, 1, 0, .5f, .5f, 1, 0, .7f, 0 } },
    { "Ostinato",       { 1, .4f, .7f, .4f, 1, .4f, .7f, 1, 1, .4f, .7f, .4f, 1, .4f, 1, .7f } },
    { "Glitch",         { 1, 1, 0, 0, 1, 0, 1, 1, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "Half Time",      { 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, .5f, 0 } },
    { "Build",          { .2f, 0, .3f, 0, .4f, 0, .5f, .5f, .6f, .6f, .7f, .7f, .8f, .9f, 1, 1 } } };

constexpr double rateBeats[] { 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 1.0, 2.0, 4.0 };
// its filters after the first four are the synths' (keys::filterTypes)
constexpr int sharedFilter[] { 1, 10, 9, 13, 14, 15, 16, 17, 18 };
const char* const echoTimes[] { "1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2", "1 bar" };
constexpr double echoBeats[] { 0.125, 1.0 / 6.0, 0.25, 0.375, 1.0 / 3.0, 0.5, 0.75, 2.0 / 3.0, 1.0, 1.5, 2.0, 4.0 };

// the module orders: Gate, Filter, Echoes, Space
enum Module { G, F, E, S };
const int orders[][4] { { G, F, E, S }, { F, G, E, S }, { E, S, G, F }, { S, G, F, E }, { G, E, S, F }, { F, E, S, G }, { E, G, F, S }, { S, E, G, F } };

double tempo() { return RigIo::bpm > 1.0 ? RigIo::bpm : 120.0; }

//==============================================================================
// The impulse responses
//==============================================================================
struct IrDef { const char* name; int kind; float t60; };   // kind: 0 space, 1 rhythmic, 2 texture
const IrDef irDefs[] {
    { "Room", 0, 0.6f }, { "Chamber", 0, 1.2f }, { "Hall", 0, 2.6f }, { "Cathedral", 0, 5.0f }, { "Plate", 0, 2.0f }, { "Bunker", 0, 0.9f },
    { "Pulse 8ths", 1, 0 }, { "Pulse 16ths", 1, 0 }, { "Dotted Echo", 1, 0 }, { "Triplet Echo", 1, 0 }, { "Gallop", 1, 0 },
    { "Broken Grid", 1, 0 }, { "Machine Clank", 1, 0 }, { "Stutter Tail", 1, 0 },
    { "Metal Shimmer", 2, 3.0f }, { "Rust", 2, 2.0f }, { "Grain Cloud", 2, 2.5f }, { "Reverse Swell", 2, 1.6f }, { "Sub Bloom", 2, 3.0f },
    { "Glass Air", 2, 2.4f }, { "Engine Room", 2, 2.0f }, { "Debris", 2, 2.2f } };
constexpr int numIrs = (int) std::size (irDefs);

/** Decaying, darkening stereo noise from `from` to the end (t60 seconds), added in. */
void tail (juce::AudioBuffer<float>& b, double sr, int from, float t60, float bright, juce::Random& rng, float gain = 1.0f, float density = 1.0f)
{
    const int n = b.getNumSamples();
    for (int c = 0; c < 2; ++c)
    {
        auto* d = b.getWritePointer (c);
        float lp = 0.0f;
        for (int i = from; i < n; ++i)
        {
            const float t = (float) ((i - from) / sr);
            const float env = std::exp (-6.9f * t / juce::jmax (0.05f, t60));
            // high frequencies die first: the low-pass closes as it decays
            const float a = juce::jlimit (0.02f, 0.98f, bright * std::exp (-t * (1.6f - bright)));
            float x = rng.nextFloat() * 2.0f - 1.0f;
            if (density < 1.0f && rng.nextFloat() > density) x = 0.0f;
            lp += a * (x - lp);
            d[i] += gain * env * lp;
        }
    }
}

/** A short hit at `at` seconds: a burst of noise, rung through a resonance when `pitch` > 0. */
void burst (juce::AudioBuffer<float>& b, double sr, double at, float amp, float len, float pitch, float bright, float pan, juce::Random& rng)
{
    const int start = (int) (at * sr), n = b.getNumSamples(), m = (int) (len * sr);
    Biquad res;
    if (pitch > 0.0f) res.setBandPass (sr, pitch, 12.0);
    for (int c = 0; c < 2; ++c)
    {
        auto* d = b.getWritePointer (c);
        const float g = amp * (c == 0 ? juce::jmin (1.0f, 1.0f - pan) : juce::jmin (1.0f, 1.0f + pan));
        float lp = 0.0f;
        res.reset();
        for (int i = 0; i < m && start + i < n; ++i)
        {
            const float t = (float) i / (float) juce::jmax (1, m);
            const float env = std::exp (-5.0f * t) * juce::jmin (1.0f, (float) i / (float) (sr * 0.0015));
            float x = rng.nextFloat() * 2.0f - 1.0f;
            lp += bright * (x - lp);
            float y = pitch > 0.0f ? res.process (lp, c) * 4.0f + lp * 0.25f : lp;
            d[start + i] += g * env * y;
        }
    }
}
}

const juce::StringArray& MotionBlock::irNames()
{
    static const juce::StringArray n = [] { juce::StringArray a; for (auto& d : irDefs) a.add (d.name); return a; }();
    return n;
}

bool MotionBlock::isRhythmicIr (int ir) { return irDefs[juce::jlimit (0, numIrs - 1, ir)].kind == 1; }

juce::AudioBuffer<float> MotionBlock::makeImpulse (int ir, float size, float tone, bool reverse, double bpm, double sr)
{
    ir = juce::jlimit (0, numIrs - 1, ir);
    const auto& def = irDefs[ir];
    size = juce::jlimit (0.25f, 2.0f, size);
    const float bright = juce::jlimit (0.05f, 0.95f, tone);
    const double beat = 60.0 / juce::jlimit (40.0, 300.0, bpm);
    juce::Random rng (1234 + ir * 77);
    double seconds = def.kind == 1 ? juce::jmin (6.0, beat * 4.0 * (size < 0.75f ? 1.0 : 2.0) + 0.4) : juce::jmin (6.0, (double) def.t60 * size + 0.1);
    if (ir == 17) seconds = juce::jmin (6.0, 1.6 * size + 0.05);   // reverse swell
    juce::AudioBuffer<float> b (2, juce::jmax (64, (int) (seconds * sr)));
    b.clear();
    const auto name = juce::String (def.name);
    if (def.kind == 0)
    {
        const float t60 = def.t60 * size;
        // early reflections, then the diffuse tail
        const int er = name == "Bunker" ? 9 : name == "Plate" ? 0 : 6;
        for (int k = 0; k < er; ++k)
            burst (b, sr, 0.004 + rng.nextFloat() * (name == "Bunker" ? 0.07 : 0.035) * size, 0.5f * (1.0f - (float) k / (float) (er + 1)), 0.004f,
                   name == "Bunker" ? 300.0f + 500.0f * rng.nextFloat() : 0.0f, bright, rng.nextFloat() * 1.6f - 0.8f, rng);
        tail (b, sr, (int) ((name == "Plate" ? 0.001 : 0.012) * sr), t60, name == "Bunker" ? bright * 0.5f : name == "Plate" ? juce::jmin (0.95f, bright * 1.3f) : bright, rng,
              name == "Plate" ? 0.9f : 0.7f);
    }
    else if (def.kind == 1)
    {
        // rhythmic: hits on a grid across a bar or two, each fainter, with a short wash behind each
        const double step = beat * 0.25;
        const int steps = (int) ((seconds - 0.4) / step);
        float amp = 1.0f;
        for (int s = 0; s < steps; ++s)
        {
            bool hit = false;
            float pan = 0.0f, pitch = 0.0f, len = 0.05f * size;
            double at = s * step;
            switch (ir)
            {
                case 6:  hit = s % 2 == 0; break;                                                  // pulse 8ths
                case 7:  hit = true; amp *= 0.97f; break;                                          // pulse 16ths
                case 8:  hit = s % 3 == 0; pan = (s / 3) % 2 == 0 ? -0.7f : 0.7f; break;            // dotted
                case 9:  hit = true; at = s * beat / 3.0; if (at > seconds - 0.4) hit = false; pan = s % 2 ? 0.6f : -0.6f; break;   // triplets
                case 10: hit = s % 4 != 1; break;                                                  // gallop
                case 11: { static const bool g[16] { 1, 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0, 0, 0 }; hit = g[s % 16]; pan = rng.nextFloat() - 0.5f; break; }
                case 12: hit = s % 2 == 0 || s % 8 == 3; pitch = 400.0f + 900.0f * (float) ((s * 7) % 5) / 4.0f; len = 0.09f * size; break;   // machine clank
                case 13: hit = s < 12; at = s * step * 0.5; len = 0.025f; break;                    // stutter (32nds)
                default: break;
            }
            if (s == 0) hit = true;
            if (! hit) continue;
            burst (b, sr, at + 0.001, amp, len, pitch, bright, pan, rng);
            amp *= ir == 13 ? 0.88f : 0.82f + 0.06f * size;
        }
        tail (b, sr, 0, (float) (beat * 2.0 * size), bright * 0.7f, rng, 0.12f);
    }
    else
    {
        const float t60 = def.t60 * size;
        switch (ir)
        {
            case 14:   // metal shimmer: inharmonic partials ringing out over noise
            {
                for (int k = 0; k < 24; ++k)
                {
                    const float f = 600.0f + 6000.0f * std::pow (rng.nextFloat(), 1.5f), d = t60 * (0.3f + 0.7f * rng.nextFloat());
                    const float ph = rng.nextFloat() * 6.28f, a = 0.05f * (0.5f + rng.nextFloat()), pan = rng.nextFloat() * 1.6f - 0.8f;
                    for (int c = 0; c < 2; ++c)
                    {
                        auto* x = b.getWritePointer (c);
                        const float g = a * (c == 0 ? 1.0f - juce::jmax (0.0f, pan) : 1.0f + juce::jmin (0.0f, pan));
                        for (int i = 0; i < b.getNumSamples(); ++i)
                        {
                            const float t = (float) (i / sr);
                            x[i] += g * std::exp (-6.9f * t / d) * std::sin (ph + 6.2831853f * f * t) * juce::jmin (1.0f, t * 200.0f);
                        }
                    }
                }
                tail (b, sr, 0, t60 * 0.5f, bright, rng, 0.3f);
                break;
            }
            case 15:   // rust: noise through resonant combs
            {
                tail (b, sr, 0, t60, bright, rng, 0.6f);
                for (int c = 0; c < 2; ++c)
                {
                    auto* x = b.getWritePointer (c);
                    for (float ms : { 3.7f, 5.3f, 7.9f, 11.3f })
                    {
                        const int dly = juce::jmax (1, (int) ((ms + (float) c * 0.6f) * 0.001f * sr));
                        for (int i = dly; i < b.getNumSamples(); ++i) x[i] += 0.62f * x[i - dly];
                    }
                    for (int i = 0; i < b.getNumSamples(); ++i) x[i] *= 0.12f;
                }
                break;
            }
            case 16:   // grain cloud: little pitched grains, thinning out
            {
                const int grains = (int) (400 * size);
                for (int k = 0; k < grains; ++k)
                {
                    const float t = t60 * std::pow (rng.nextFloat(), 1.8f);
                    const float f = 300.0f * std::pow (2.0f, rng.nextFloat() * 5.0f), len = 0.01f + 0.05f * rng.nextFloat();
                    const float a = 0.35f * std::exp (-4.0f * t / t60), pan = rng.nextFloat() * 2.0f - 1.0f;
                    const int s0 = (int) (t * sr), m = (int) (len * sr);
                    for (int c = 0; c < 2; ++c)
                    {
                        auto* x = b.getWritePointer (c);
                        const float g = a * (c == 0 ? juce::jmin (1.0f, 1.0f - pan) : juce::jmin (1.0f, 1.0f + pan));
                        for (int i = 0; i < m && s0 + i < b.getNumSamples(); ++i)
                        {
                            const float w = 0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) m);
                            x[s0 + i] += g * w * std::sin (6.2831853f * f * (float) i / (float) sr);
                        }
                    }
                }
                break;
            }
            case 17:   // reverse swell: the tail backwards (rises, then stops)
                tail (b, sr, 0, (float) seconds * 0.8f, bright, rng);
                reverse = ! reverse;
                break;
            case 18:   // sub bloom: a dark, slow low end
                tail (b, sr, (int) (0.02 * sr), t60, 0.04f + 0.1f * bright, rng, 2.5f);
                break;
            case 19:   // glass air: bright, thin, airy
            {
                tail (b, sr, 0, t60, 0.95f, rng, 0.5f);
                Biquad hp; hp.setHighPass (sr, 2500.0 + 3000.0 * bright);
                for (int c = 0; c < 2; ++c) { auto* x = b.getWritePointer (c); for (int i = 0; i < b.getNumSamples(); ++i) x[i] = hp.process (x[i], c); }
                break;
            }
            case 20:   // engine room: a tail throbbing at the tempo
            {
                tail (b, sr, 0, t60, bright * 0.6f, rng, 0.9f);
                const double rate = 2.0 / beat;   // eighths
                for (int c = 0; c < 2; ++c)
                {
                    auto* x = b.getWritePointer (c);
                    for (int i = 0; i < b.getNumSamples(); ++i)
                        x[i] *= 0.35f + 0.65f * (float) std::pow (0.5 + 0.5 * std::cos (6.2831853 * rate * (double) i / sr), 3.0);
                }
                break;
            }
            case 21:   // debris: scattered impacts falling away
            {
                for (int k = 0; k < (int) (40 * size); ++k)
                {
                    const double at = t60 * std::pow (rng.nextFloat(), 1.4f);
                    burst (b, sr, at, 0.6f * std::exp (-3.0f * (float) at / t60) * (0.3f + rng.nextFloat()), 0.02f + 0.06f * rng.nextFloat(),
                           rng.nextFloat() < 0.5f ? 200.0f + 2500.0f * rng.nextFloat() : 0.0f, bright, rng.nextFloat() * 1.8f - 0.9f, rng);
                }
                tail (b, sr, 0, t60 * 0.6f, bright * 0.5f, rng, 0.15f);
                break;
            }
            default: tail (b, sr, 0, t60, bright, rng); break;
        }
    }
    if (reverse) for (int c = 0; c < 2; ++c) b.reverse (c, 0, b.getNumSamples());
    // a short fade at the end (no click when it stops)
    const int fade = juce::jmin (b.getNumSamples() / 4, (int) (0.02 * sr));
    for (int c = 0; c < 2; ++c) b.applyGainRamp (c, b.getNumSamples() - fade, fade, 1.0f, 0.0f);
    return b;
}

//==============================================================================
/** The convolution and what it should hold. The audio thread says what it wants; one worker thread for every
    Motion builds the IR and hands it to the convolution (which swaps it in without a click). */
struct MotionBlock::Shared
{
    juce::dsp::Convolution conv { juce::dsp::Convolution::NonUniform { 2048 } };
    std::atomic<int> ir { 0 };
    std::atomic<float> size { 1.0f }, tone { 0.5f }, bpm { 120.0f };
    std::atomic<bool> reverse { false };
    std::atomic<double> rate { 48000.0 };
    std::atomic<int> wanted { 0 }, built { -1 };    // a count: wanted moves on whenever the request changes
    std::atomic<bool> loaded { false };
    // a new one, left at the door for whoever plays the convolution to take in (it may only be touched from one thread)
    juce::SpinLock door; juce::AudioBuffer<float> fresh; double freshRate = 48000; bool waiting = false;
};

namespace
{
class IrWorker : private juce::Thread
{
public:
    IrWorker() : juce::Thread ("Motion IRs") {}
    ~IrWorker() override { stopThread (2000); }
    static IrWorker& get() { static IrWorker w; return w; }
    void add (std::weak_ptr<MotionBlock::Shared> s)
    {
        const juce::ScopedLock sl (lock);
        list.push_back (std::move (s));
        if (! isThreadRunning()) startThread (juce::Thread::Priority::low);
    }
    void poke() { notify(); }
private:
    void run() override
    {
        while (! threadShouldExit())
        {
            std::vector<std::shared_ptr<MotionBlock::Shared>> live;
            {
                const juce::ScopedLock sl (lock);
                list.erase (std::remove_if (list.begin(), list.end(), [] (auto& w) { return w.expired(); }), list.end());
                for (auto& w : list) if (auto s = w.lock()) live.push_back (s);
            }
            for (auto& s : live)
            {
                const int want = s->wanted.load();
                if (want == s->built.load()) continue;
                auto ir = MotionBlock::makeImpulse (s->ir.load(), s->size.load(), s->tone.load(), s->reverse.load(), (double) s->bpm.load(), s->rate.load());
                { const juce::SpinLock::ScopedLockType sl (s->door); std::swap (s->fresh, ir); s->freshRate = s->rate.load(); s->waiting = true; }
                s->built = want;
                s->loaded = true;
                if (threadShouldExit()) return;
            }
            live.clear();
            wait (40);
        }
    }
    juce::CriticalSection lock;
    std::vector<std::weak_ptr<MotionBlock::Shared>> list;
};
}

//==============================================================================
const juce::StringArray& MotionBlock::patternNames()
{
    static const juce::StringArray n = [] { juce::StringArray a; for (auto& p : motionPatterns) a.add (p.name); return a; }();
    return n;
}

const juce::StringArray& MotionBlock::orderNames()
{
    static const juce::StringArray n { "Gate > Filter > Echoes > Space", "Filter > Gate > Echoes > Space", "Echoes > Space > Gate > Filter",
                                       "Space > Gate > Filter > Echoes", "Gate > Echoes > Space > Filter", "Filter > Echoes > Space > Gate",
                                       "Echoes > Gate > Filter > Space", "Space > Echoes > Gate > Filter" };
    return n;
}

const juce::StringArray& MotionBlock::pageNames()
{
    static const juce::StringArray n { "Rhythm", "Filter", "Dirt", "Echoes", "Space", "Finish" };
    return n;
}

MotionBlock::MotionBlock()
    : Block (NodeType::Motion, [] {
        auto pat = P ("pattern", "Pattern", 0.0f, (float) patternNames().size() - 1.0f, 0.0f);
        pat.choices = patternNames();
        auto rate = P ("rate", "Step", 0.0f, 8.0f, 2.0f).rand (0.0f, 4.0f);
        rate.choices = { "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "1 bar" };
        juce::StringArray et;
        for (auto* t : echoTimes) et.add (t);
        std::vector<ParamSpec> all {
            pat, rate,
            P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%").rand (50.0f, 100.0f),
            P ("smooth", "Smooth", 0.0f, 100.0f, 15.0f, "%").rand (0.0f, 60.0f),
            P ("pan", "Pan", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 80.0f),
            P ("filter", "Filter Move", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 80.0f),
            P ("swing", "Swing", 0.0f, 60.0f, 0.0f, "%").rand (0.0f, 30.0f),
            P ("mix", "Mix", 0.0f, 100.0f, 100.0f, "%").fixed(),
            Choice ("page", "Page", pageNames(), 0).fixed(),
            P ("pump", "Pump", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 50.0f),
            Choice ("ftype", "Filter", { "Low-pass", "Band-pass", "High-pass", "Comb", "Low-pass 24", "Ladder", "Peak", "Vowel A", "Vowel E", "Vowel I", "Vowel O", "Vowel U", "Phaser" }, 0),
            P ("fbase", "Closed At", 40.0f, 4000.0f, 300.0f, "Hz").mid (300.0f).rand (100.0f, 1200.0f),
            P ("fres", "Resonance", 0.0f, 100.0f, 20.0f, "%").rand (0.0f, 70.0f),
            Choice ("fsrc", "Moved By", { "Pattern", "LFO", "Follower", "Its own steps" }, 0),
            Choice ("d1time", "Echo A", et, 5),
            P ("d1fb", "Feedback A", 0.0f, 95.0f, 35.0f, "%").rand (10.0f, 70.0f),
            P ("d1mix", "Echo A Level", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 50.0f),
            Choice ("d2time", "Echo B (ping-pong)", et, 6),
            P ("d2fb", "Feedback B", 0.0f, 95.0f, 40.0f, "%").rand (10.0f, 70.0f),
            P ("d2mix", "Echo B Level", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 50.0f),
            P ("dtone", "Echo Tone", 400.0f, 16000.0f, 5000.0f, "Hz").mid (3000.0f).rand (1500.0f, 9000.0f),
            P ("drhythm", "Echoes Follow", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 100.0f),
            Choice ("ir", "Space", irNames(), 2),
            P ("irsize", "Size", 25.0f, 200.0f, 100.0f, "%").rand (50.0f, 160.0f),
            P ("irpre", "Pre-delay", 0.0f, 250.0f, 0.0f, "ms").rand (0.0f, 60.0f),
            P ("irtone", "Space Tone", 0.0f, 100.0f, 55.0f, "%").rand (25.0f, 85.0f),
            Toggle ("irrev", "Reverse", false),
            P ("irmix", "Space Level", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 45.0f),
            Choice ("order", "Order", orderNames(), 0),
            P ("low", "Low", -12.0f, 12.0f, 0.0f, "dB").rand (-4.0f, 4.0f),
            P ("high", "High", -12.0f, 12.0f, 0.0f, "dB").rand (-4.0f, 4.0f),
            P ("glue", "Glue", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 50.0f),
            P ("width", "Width", 0.0f, 200.0f, 100.0f, "%").rand (70.0f, 150.0f),
            P ("out", "Output", -18.0f, 12.0f, 0.0f, "dB").fixed(),
            Toggle ("own", "Drawn steps", false).fixed(), Toggle ("ownpan", "Drawn pan", false).fixed(),
            P ("steps", "Steps", 1.0f, 16.0f, 16.0f).dec (0).fixed(),
            P ("len", "Length", 5.0f, 100.0f, 100.0f, "%").rand (40.0f, 100.0f),
            P ("shape", "Shape", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 70.0f),
            P ("chance", "Chance", 0.0f, 100.0f, 100.0f, "%").fixed(),
            Choice ("follow", "In step with", { "Its own", "Layer 1", "Layer 2", "Layer 3", "Layer 4", "Master" }, 0).fixed(),
            Choice ("dirt", "Dirt", Dirt::names(), 1),
            P ("dirtamt", "Drive", 0.0f, 100.0f, 0.0f, "%").rand (0.0f, 45.0f),
            P ("dirtfollow", "Hits with the steps", 0.0f, 100.0f, 70.0f, "%"),
            Choice ("dsync", "Echoes in", { "Notes", "Milliseconds" }, 0).fixed(),
            P ("d1ms", "Echo A", 10.0f, 2000.0f, 300.0f, "ms").mid (300.0f).fixed(),
            P ("d2ms", "Echo B (ping-pong)", 10.0f, 2000.0f, 450.0f, "ms").mid (300.0f).fixed(),
            Choice ("presync", "Pre-delay in", { "Milliseconds", "1/64", "1/32", "1/16", "1/8", "1/4" }, 0).fixed() };
        auto lane = [&all] (const char* id, const char* name, float def) { for (int i = 1; i <= 16; ++i) all.push_back (P (id + juce::String (i), "Step " + juce::String (i) + " " + name, 0.0f, 1.0f, def).dec (2).fixed()); };
        lane ("s", "level", 1.0f); lane ("sp", "pan", 0.5f); lane ("sc", "filter", 0.5f); lane ("sr", "repeats", 0.0f);
        jassert ((int) all.size() == numParams);
        return all;
    }()),
      shared (std::make_shared<Shared>())
{
    IrWorker::get().add (shared);
}

MotionBlock::~MotionBlock() = default;

juce::String MotionBlock::getDetail() const
{
    juce::String d = formatValue (pPattern, get (pPattern)) + "  " + formatValue (pRate, get (pRate));
    if (get (pIrMix) > 0.5f) d << "  " << irNames()[getChoice (pIr)];
    return d;
}

const float* MotionBlock::patternSteps() const noexcept
{
    return motionPatterns[juce::jlimit (0, (int) std::size (motionPatterns) - 1, getChoice (pPattern))].steps;
}

const juce::StringArray& MotionBlock::laneNames() { static const juce::StringArray n { "Level", "Pan", "Filter", "Repeat" }; return n; }

float MotionBlock::laneValue (Lane lane, int step) const noexcept
{
    step &= 15;
    switch (lane)
    {
        case Levels:  return get (pOwn) > 0.5f ? get (pS1 + step) : patternSteps()[step];
        case Pans:    return get (pOwnPan) > 0.5f ? get (pP1 + step) : 0.5f + 0.5f * ((step / 2) % 2 == 0 ? -1.0f : 1.0f) * laneValue (Levels, step);
        case Cutoffs: return get (pC1 + step);
        default:      return get (pR1 + step);
    }
}

void MotionBlock::setLane (Lane lane, int step, float v)
{
    step &= 15; v = juce::jlimit (0.0f, 1.0f, v);
    if (lane == Levels && get (pOwn) < 0.5f) { for (int i = 0; i < 16; ++i) set (pS1 + i, patternSteps()[i]); set (pOwn, 1.0f); }
    if (lane == Pans && get (pOwnPan) < 0.5f) { for (int i = 0; i < 16; ++i) set (pP1 + i, laneValue (Pans, i)); set (pOwnPan, 1.0f); }
    if (lane == Pans && getBase (pPan) < 1.0f) set (pPan, 80.0f);
    if (lane == Cutoffs && getChoice (pFSrc) != 3) { set (pFSrc, 3.0f); if (getBase (pFilter) < 1.0f) set (pFilter, 70.0f); }
    if (lane == Repeats) v = std::round (v * 5.0f) / 5.0f;
    set ((lane == Levels ? pS1 : lane == Pans ? pP1 : lane == Cutoffs ? pC1 : pR1) + step, v);
}

void MotionBlock::clearLane (Lane lane)
{
    if (lane == Levels) set (pOwn, 0.0f);
    if (lane == Pans) set (pOwnPan, 0.0f);
    if (lane == Cutoffs && getChoice (pFSrc) == 3) set (pFSrc, 0.0f);
    if (lane == Repeats) for (int i = 0; i < 16; ++i) set (pR1 + i, 0.0f);
}

void MotionBlock::onChoiceChanged (int p) { if (p == pPattern) set (pOwn, 0.0f); Block::onChoiceChanged (p); }

void MotionBlock::randomise (juce::Random& rng, float amount)
{
    Block::randomise (rng, amount);
    if (amount < 0.999f) return;
    // a known pattern, changed by hand here and there
    set (pOwn, 0.0f); set (pOwnPan, 0.0f); clearLane (Repeats);
    static const int counts[] { 16, 16, 16, 16, 12, 8, 14, 7, 6, 5, 11 };
    set (pSteps, (float) counts[rng.nextInt ((int) std::size (counts))]);
    if (rng.nextFloat() < 0.7f) for (int k = 2 + rng.nextInt (4); --k >= 0;) setLane (Levels, rng.nextInt (16), rng.nextFloat() < 0.4f ? 0.0f : 0.3f + 0.7f * rng.nextFloat());
    if (get (pOwn) > 0.5f) set (pS1, juce::jmax (0.7f, getBase (pS1)));
    if (getChoice (pFSrc) == 3) for (int i = 0; i < 16; ++i) set (pC1 + i, rng.nextFloat());
    if (rng.nextFloat() < 0.35f) for (int k = 1 + rng.nextInt (3); --k >= 0;) set (pR1 + rng.nextInt (16), (float) (1 + rng.nextInt (4)) / 5.0f);
    if (rng.nextFloat() < 0.6f) set (pDirtAmt, 0.0f);
}

juce::String MotionBlock::formatValue (int i, float v) const
{
    return Block::formatValue (i, v);
}

std::vector<int> MotionBlock::panelOrder() const
{
    const bool ms = getChoice (pDSync) == 1;
    switch (getChoice (pPage))
    {
        case 1:  return { pPage, pFilter, pFType, pFBase, pFRes, pFSrc };
        case 2:  return { pPage, pDirt, pDirtAmt, pDirtFollow };
        case 3:  return { pPage, pDSync, ms ? (int) pD1Ms : (int) pD1Time, pD1Fb, pD1Mix, ms ? (int) pD2Ms : (int) pD2Time, pD2Fb, pD2Mix, pDTone, pDRhythm };
        case 4:  { std::vector<int> o { pPage, pIr, pIrSize, pPreSync }; if (getChoice (pPreSync) == 0) o.push_back (pIrPre); for (int i : { pIrTone, pIrRev, pIrMix }) o.push_back (i); return o; }
        case 5:  return { pPage, pOrder, pLow, pHigh, pGlue, pWidth, pOut };
        default: break;
    }
    std::vector<int> o { pPage, pPattern, pRate, pSteps, pDepth, pLength, pShape, pSmooth, pSwing, pChance, pPan, pPump, pMix };
    if (layersAround) o.insert (o.begin() + 3, pFollow);
    return o;
}

void MotionBlock::prepareImpl (double sr, int maxBlock)
{
    phase = 0.0; level = 1.0f; panNow = 0.0f; ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0.0f;
    for (auto* v : { &lev, &panT, &pump, &mover, &rep, &begins }) v->assign ((size_t) juce::jmax (1, maxBlock), 0.0f);
    dry.setSize (2, juce::jmax (1, maxBlock));
    wet.setSize (2, juce::jmax (1, maxBlock));
    more.clear(); dirtL.reset(); dirtR.reset();
    for (auto& x : rec) x.assign ((size_t) (sr * 4.2), 0.0f);
    recAt = 0; segLen = 1; reps = 1; lastStep = -1;
    dlen = (int) (sr * 6.5) + 4;
    for (int c = 0; c < 2; ++c)
    {
        dl[c].assign ((size_t) dlen, 0.0f);
        dr[c].assign ((size_t) dlen, 0.0f);
        comb[c].assign (8192, 0.0f);
        preRing[c].assign (131072, 0.0f);
        dLp[0][c] = dLp[1][c] = 0.0f;
    }
    dw = cw = preW = 0;
    dTime[0] = dTime[1] = 0.0f;
    follower = glueEnv = glueNow = 0.0f; glueTo = 1.0f;
    lowShelf.reset(); highShelf.reset();
    eqWatch.invalidate();
    shared->conv.prepare ({ sr, (juce::uint32) turnSize, 2 });
    turnIn.setSize (2, turnSize); turnOut.setSize (2, turnSize); turnIn.clear(); turnOut.clear(); turnAt = 0;
    shared->rate = sr;
    shared->wanted = shared->wanted.load() + 1;   // at this rate: build again
    IrWorker::get().poke();
}

//------------------------------------------------------------------------------
void MotionBlock::gate (float* l, float* r, int n) noexcept
{
    const float depth = get (pDepth) * 0.01f, smooth = get (pSmooth) * 0.01f;
    const float glide = 1.0f - std::exp (-1.0f / (float) ((0.0015 + 0.03 * smooth) * sampleRate));
    const float pumpAmt = get (pPump) * 0.01f;
    for (int i = 0; i < n; ++i)
    {
        const float g = (1.0f - depth * (1.0f - lev[(size_t) i])) * (1.0f - 0.85f * pumpAmt * pump[(size_t) i]);
        panNow += (panT[(size_t) i] - panNow) * glide;
        const float gl = juce::jmin (1.0f, 1.0f - panNow), gr = juce::jmin (1.0f, 1.0f + panNow);
        l[i] *= g * gl;
        r[i] *= g * gr;
    }
}

void MotionBlock::repeat (float* l, float* r, int n) noexcept
{
    // a step that repeats plays its first part again and again: 2x, 3x, 4x, 6x, 8x
    const int room = (int) rec[0].size();
    for (int i = 0; i < n; ++i)
    {
        if (begins[(size_t) i] > 0.0f) { recAt = 0; reps = (int) rep[(size_t) i]; segLen = juce::jlimit (32, room, (int) (begins[(size_t) i] / (float) juce::jmax (1, reps))); }
        if (reps > 1)
        {
            if (recAt < segLen) { rec[0][(size_t) recAt] = l[i]; rec[1][(size_t) recAt] = r[i]; }
            else
            {
                const int k = recAt % segLen, edge = juce::jmin (64, segLen / 4);
                const float g = juce::jmin (1.0f, (float) k / (float) edge, (float) (segLen - 1 - k) / (float) edge);
                l[i] = rec[0][(size_t) k] * g; r[i] = rec[1][(size_t) k] * g;
            }
        }
        ++recAt;
    }
}

void MotionBlock::dirty (float* l, float* r, int n) noexcept
{
    const float amt = get (pDirtAmt) * 0.01f, follow = get (pDirtFollow) * 0.01f; const int type = getChoice (pDirt);
    if (amt < 0.001f) return;
    for (int i = 0; i < n; ++i)
    {
        const float d = amt * (1.0f - follow * (1.0f - lev[(size_t) i])), wet = juce::jmin (1.0f, d * 6.0f);
        l[i] += (0.8f * dirtL.process (type, l[i] * 1.5f, d, (float) sampleRate) - l[i]) * wet;
        r[i] += (0.8f * dirtR.process (type, r[i] * 1.5f, d, (float) sampleRate) - r[i]) * wet;
    }
}

void MotionBlock::filter (float* l, float* r, int n) noexcept
{
    const float filt = get (pFilter) * 0.01f;
    const int type = getChoice (pFType);
    if (filt < 0.001f && type == 0) return;
    const float base = get (pFBase), res = get (pFRes) * 0.01f;
    const float k = 2.0f - 1.9f * res;   // damping: 2 (none) .. 0.1 (ringing)
    if (type > 3)
    {
        const int kind = sharedFilter[juce::jlimit (0, (int) std::size (sharedFilter) - 1, type - 4)];
        const bool vowel = kind >= 13 && kind <= 17;      // (a voice moves less, and round 1 kHz)
        for (int s = 0; s < n; s += 16)
        {
            const float m = mover[(size_t) s] * filt + 1.0f - filt;
            more.run (kind, vowel ? 1000.0f * std::pow (2.0f, 1.6f * (m - 0.5f)) : base * std::pow (2.0f, 6.0f * m), res, sampleRate, l + s, r + s, juce::jmin (16, n - s));
        }
        return;
    }
    const int combLen = (int) comb[0].size();
    float fc = 1000.0f, a1 = 0, a2 = 0, a3 = 0;
    for (int i = 0; i < n; ++i)
    {
        // the cutoff: closed at `base`, opened by the mover across six octaves (looked at every eighth sample: it glides)
        if ((i & 7) == 0)
        {
            fc = juce::jlimit (30.0f, (float) sampleRate * 0.45f, base * std::exp2 (mover[(size_t) i] * filt * 6.0f + (1.0f - filt) * 6.0f));
            if (type != 3) { const float gg = std::tan (juce::MathConstants<float>::pi * fc / (float) sampleRate); a1 = 1.0f / (1.0f + gg * (gg + k)); a2 = gg * a1; a3 = gg * a2; }
        }
        float* xs[2] { l + i, r + i };
        if (type == 3)
        {
            // comb: a delay of one period, fed back
            const float period = juce::jlimit (2.0f, (float) combLen - 2.0f, (float) sampleRate / fc);
            float rp = (float) cw - period;
            if (rp < 0) rp += (float) combLen;
            const int i0 = (int) rp;
            const float fr = rp - (float) i0;
            for (int c = 0; c < 2; ++c)
            {
                auto& buf = comb[c];
                const float y = buf[(size_t) i0] + fr * (buf[(size_t) ((i0 + 1) % combLen)] - buf[(size_t) i0]);
                const float x = *xs[c];
                buf[(size_t) cw] = x + (0.5f + 0.48f * res) * y;
                *xs[c] = 0.6f * (x + y);
            }
            cw = (cw + 1) % combLen;
            continue;
        }
        for (int c = 0; c < 2; ++c)
        {
            const float x = *xs[c];
            const float v3 = x - ic2[c], v1 = a1 * ic1[c] + a2 * v3, v2 = ic2[c] + a2 * ic1[c] + a3 * v3;
            ic1[c] = 2.0f * v1 - ic1[c]; ic2[c] = 2.0f * v2 - ic2[c];
            *xs[c] = type == 0 ? v2 : type == 1 ? v1 * (1.0f + res) : x - k * v1 - v2;
        }
    }
}

void MotionBlock::echoes (float* l, float* r, int n) noexcept
{
    const float m1 = get (pD1Mix) * 0.01f, m2 = get (pD2Mix) * 0.01f;
    if (m1 < 0.001f && m2 < 0.001f) { dw = (dw + n) % dlen; return; }
    const double spb = 60.0 / tempo() * sampleRate;
    const bool ms = getChoice (pDSync) == 1;
    const double t1 = ms ? get (pD1Ms) * 0.001 * sampleRate : echoBeats[juce::jlimit (0, 11, getChoice (pD1Time))] * spb, t2 = ms ? get (pD2Ms) * 0.001 * sampleRate : echoBeats[juce::jlimit (0, 11, getChoice (pD2Time))] * spb;
    const float want[2] { (float) juce::jlimit (16.0, (double) dlen - 4.0, t1),
                          (float) juce::jlimit (16.0, (double) dlen - 4.0, t2) };
    const float fb[2] { get (pD1Fb) * 0.01f, get (pD2Fb) * 0.01f }, mx[2] { m1, m2 };
    const float tl = 1.0f - std::exp (-6.2831853f * get (pDTone) / (float) sampleRate);
    const float follow = get (pDRhythm) * 0.01f;
    const float glide = 1.0f - std::exp (-1.0f / (0.08f * (float) sampleRate));
    for (int d = 0; d < 2; ++d) if (dTime[d] <= 0.0f) dTime[d] = want[d];
    std::vector<float>* lines[2][2] { { &dl[0], &dl[1] }, { &dr[0], &dr[1] } };
    for (int i = 0; i < n; ++i)
    {
        const float send = 1.0f - follow * (1.0f - lev[(size_t) i]);
        const float inL = l[i] * send, inR = r[i] * send;
        float outL = 0.0f, outR = 0.0f;
        for (int d = 0; d < 2; ++d)
        {
            if (mx[d] < 0.001f) continue;
            dTime[d] += (want[d] - dTime[d]) * glide;
            float rp = (float) dw - dTime[d];
            if (rp < 0) rp += (float) dlen;
            const int i0 = (int) rp, i1 = (i0 + 1) % dlen;
            const float fr = rp - (float) i0;
            auto& L = *lines[d][0];
            auto& R = *lines[d][1];
            float yl = L[(size_t) i0] + fr * (L[(size_t) i1] - L[(size_t) i0]);
            float yr = R[(size_t) i0] + fr * (R[(size_t) i1] - R[(size_t) i0]);
            dLp[d][0] += tl * (yl - dLp[d][0]);
            dLp[d][1] += tl * (yr - dLp[d][1]);
            yl = dLp[d][0]; yr = dLp[d][1];
            if (d == 0) { L[(size_t) dw] = inL + fb[d] * yl; R[(size_t) dw] = inR + fb[d] * yr; }
            else        { L[(size_t) dw] = 0.5f * (inL + inR) + fb[d] * yr; R[(size_t) dw] = fb[d] * yl; }   // ping-pong
            outL += mx[d] * yl;
            outR += mx[d] * yr;
        }
        l[i] += outL;
        r[i] += outR;
        dw = (dw + 1) % dlen;
    }
}

void MotionBlock::space (juce::AudioBuffer<float>& b, int n) noexcept
{
    const float mix = get (pIrMix) * 0.01f;
    // what the convolution should hold (a change: the worker builds it)
    const int ir = getChoice (pIr);
    const float size = get (pIrSize) * 0.01f, tone = get (pIrTone) * 0.01f;
    const bool rev = get (pIrRev) > 0.5f;
    const float bpm = isRhythmicIr (ir) || ir == 20 ? (float) tempo() : 120.0f;
    auto& s = *shared;
    if (s.ir.load() != ir || std::abs (s.size.load() - size) > 0.01f || std::abs (s.tone.load() - tone) > 0.01f || s.reverse.load() != rev
        || std::abs (s.bpm.load() - bpm) > 0.5f)
    {
        s.ir = ir; s.size = size; s.tone = tone; s.reverse = rev; s.bpm = bpm;
        s.wanted = s.wanted.load() + 1;
    }
    if (mix < 0.001f || ! s.loaded.load()) return;
    // the wet: the convolution of what reaches Space, 256 samples at a time however small the pieces come (Synsmith's are
    // 64 or fewer, and each would cost as much as all of them); the 5 ms that takes comes off the pre-delay
    for (int i = 0; i < n;)
    {
        const int m = juce::jmin (n - i, turnSize - turnAt);
        for (int c = 0; c < 2; ++c) { wet.copyFrom (c, i, turnOut, c, turnAt, m); turnIn.copyFrom (c, turnAt, b, c, i, m); }
        i += m; if ((turnAt += m) < turnSize) continue;
        turnAt = 0; for (int c = 0; c < 2; ++c) turnOut.copyFrom (c, 0, turnIn, c, 0, turnSize);
        if (const juce::SpinLock::ScopedTryLockType sl (s.door); sl.isLocked() && s.waiting)
        {
            s.waiting = false;
            s.conv.loadImpulseResponse (std::move (s.fresh), s.freshRate, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::yes);
        }
        juce::dsp::AudioBlock<float> blk (turnOut.getArrayOfWritePointers(), 2, (size_t) turnSize);
        s.conv.process (juce::dsp::ProcessContextReplacing<float> (blk));
    }
    // the pre-delay: a ring after the convolution (moving it never rebuilds the IR)
    const int mask = (int) preRing[0].size() - 1;
    const int pre = juce::jlimit (0, mask - 1, -turnSize + (int) (getChoice (pPreSync) == 0 ? get (pIrPre) * 0.001 * sampleRate : 60.0 / tempo() * sampleRate / (double) (32 >> getChoice (pPreSync))));
    const float g = mix * 1.4f;
    for (int c = 0; c < 2; ++c)
    {
        auto* x = b.getWritePointer (c);
        const auto* w = wet.getReadPointer (c);
        auto& ring = preRing[c];
        for (int i = 0; i < n; ++i)
        {
            const int wp = (preW + i) & mask;
            ring[(size_t) wp] = w[i];
            x[i] += g * ring[(size_t) ((wp - pre) & mask)];
        }
    }
    preW = (preW + n) & mask;
}

void MotionBlock::finish (float* l, float* r, int n) noexcept
{
    const float lo = get (pLow), hi = get (pHigh), glue = get (pGlue) * 0.01f, width = get (pWidth) * 0.01f, out = dbToGain (get (pOut));
    if (eqWatch.changed ({ lo, hi }))
    {
        lowShelf.setLowShelf (sampleRate, 180.0, lo);
        highShelf.setHighShelf (sampleRate, 4500.0, hi);
    }
    const bool eq = std::abs (lo) > 0.05f || std::abs (hi) > 0.05f;
    const float thr = -8.0f - 22.0f * glue, ratio = 1.0f + 5.0f * glue;
    const float makeup = dbToGain (-thr * (1.0f - 1.0f / ratio) * 0.45f * glue);
    const float att = 1.0f - std::exp (-1.0f / (0.005f * (float) sampleRate)), rel = 1.0f - std::exp (-1.0f / (0.12f * (float) sampleRate));
    for (int i = 0; i < n; ++i)
    {
        float xl = l[i], xr = r[i];
        if (eq) { xl = highShelf.process (lowShelf.process (xl, 0), 0); xr = highShelf.process (lowShelf.process (xr, 1), 1); }
        if (glue > 0.001f)
        {
            const float lv = juce::jmax (std::abs (xl), std::abs (xr));
            glueEnv += (lv > glueEnv ? att : rel) * (lv - glueEnv);
            if ((i & 7) == 0) { const float db = gainToDb (glueEnv); glueTo = dbToGain (db > thr ? (thr + (db - thr) / ratio) - db : 0.0f) * makeup; if (glueNow <= 0.0f) glueNow = glueTo; }
            glueNow += (glueTo - glueNow) * 0.2f;
            xl *= glueNow; xr *= glueNow;
        }
        if (std::abs (width - 1.0f) > 0.005f)
        {
            const float m = 0.5f * (xl + xr), s = 0.5f * (xl - xr) * width;
            xl = m + s; xr = m - s;
        }
        l[i] = xl * out;
        r[i] = xr * out;
    }
}

void MotionBlock::processImpl (juce::AudioBuffer<float>& b, int n) noexcept
{
    if (n > (int) lev.size()) n = (int) lev.size();
    // whose steps: its own, or a layer's or the master's rhythm (in Synsmith)
    const RigBuses::Pattern* other = nullptr;
    if (const int f = getChoice (pFollow); f > 0 && RigBuses::current != nullptr && RigBuses::current->patterns[(size_t) (f - 1)].set) other = &RigBuses::current->patterns[(size_t) (f - 1)];
    float levels[16]; for (int k = 0; k < 16; ++k) levels[k] = other != nullptr ? other->level[k] : laneValue (Levels, k);
    const int steps = other != nullptr ? juce::jlimit (1, 16, other->steps) : stepCount();
    const double sb = other != nullptr ? rhythmBeats (other->rate) : rateBeats[juce::jlimit (0, 8, getChoice (pRate))];
    const float chance = other != nullptr ? other->chance : get (pChance) * 0.01f, len = get (pLength) * 0.01f, shape = get (pShape) * 0.01f;
    const bool ownPan = get (pOwnPan) > 0.5f, plain = chance > 0.995f;
    const double bpm = tempo();
    const double stepsPerSample = 1.0 / (sb * 60.0 / bpm * sampleRate);
    const float panAmt = get (pPan) * 0.01f, swing = other != nullptr ? other->swing : get (pSwing) * 0.01f, smooth = get (pSmooth) * 0.01f;
    const float glide = 1.0f - std::exp (-1.0f / (float) ((0.0015 + 0.03 * smooth) * sampleRate));
    const int fsrc = getChoice (pFSrc);
    const bool pumps = get (pPump) > 0.001f;
    float dg, wg;
    {
        const float m = juce::jlimit (0.0f, 1.0f, get (pMix) * 0.01f);
        dg = m <= 0.5f ? 1.0f : 2.0f * (1.0f - m);
        wg = m <= 0.5f ? 2.0f * m : 1.0f;
    }
    // the pattern, sample by sample: locked to the song while it plays, free-running otherwise
    double pos = RigIo::ppq >= 0.0 ? (RigIo::ppq + (double) RigIo::offset * bpm / 60.0 / sampleRate) / sb : phase;
    const float follow = 1.0f - std::exp (-1.0f / (0.02f * (float) sampleRate));
    const auto* inL = b.getReadPointer (0);
    const auto* inR = b.getReadPointer (1);
    for (int i = 0; i < n; ++i, pos += stepsPerSample)
    {
        auto step = (juce::int64) std::floor (pos);
        double frac = pos - (double) step;
        if (swing > 0.001f)
        {
            // swing: every second step starts late, and the one before it is as much longer
            const double late = swing * 0.5;
            if ((step & 1) == 0) frac /= 1.0 + late;
            else if (frac < late) { step -= 1; frac = (frac + 1.0) / (1.0 + late); }
            else frac = (frac - late) / (1.0 - late);
        }
        const int at = (int) (((step % steps) + steps) % steps);
        float target = levels[at];
        if (! plain)
        {
            // the quieter a step the sooner it is left out, and the same ones each time the song passes
            auto h = (juce::uint32) step * 2654435761u + 977u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
            if ((float) (h & 0xffff) / 65535.0f > chance + (1.0f - chance) * 0.5f * target * target * target) target = 0.0f;
        }
        begins[(size_t) i] = 0.0f;
        if (step != lastStep) { lastStep = step; rep[(size_t) i] = (float) repeatsOf (get (pR1 + at)); begins[(size_t) i] = (float) (1.0 / stepsPerSample); }
        const float gateLen = juce::jmax (0.02f, (0.92f - 0.5f * smooth) * len);
        if (shape > 0.001f) { const float u = juce::jlimit (0.0f, 1.0f, 1.0f - (float) frac / gateLen); target *= 1.0f - shape + shape * u * u; }
        const float want = frac < gateLen ? target : len > 0.995f ? target * (float) juce::jmax (0.0, 1.0 - (frac - gateLen) / (1.0 - gateLen + 1.0e-6)) : 0.0f;
        level += (want - level) * glide;
        lev[(size_t) i] = level;
        panT[(size_t) i] = panAmt * (ownPan ? get (pP1 + at) * 2.0f - 1.0f : ((at / 2) % 2 == 0 ? -1.0f : 1.0f) * target);
        pump[(size_t) i] = pumps && target > 0.5f ? std::exp (-4.0f * (float) frac) : 0.0f;
        follower += follow * (juce::jmax (std::abs (inL[i]), std::abs (inR[i])) - follower);
        if (fsrc == 3) cutNow += (get (pC1 + at) - cutNow) * glide;
        mover[(size_t) i] = fsrc == 0 ? level
                          : fsrc == 3 ? cutNow
                          : fsrc == 1 ? 0.5f + 0.5f * (float) std::sin (6.283185307 * pos / 4.0)    // a cycle every four steps
                          : juce::jlimit (0.0f, 1.0f, follower * 2.5f);
    }
    if (RigIo::ppq < 0.0) phase = std::fmod (pos, 720720.0);     // (a whole number of any pattern, 1 to 16 steps)
    playPos = std::fmod (pos, (double) steps);

    for (int c = 0; c < 2; ++c) dry.copyFrom (c, 0, b, c, 0, n);
    auto* l = b.getWritePointer (0);
    auto* r = b.getWritePointer (1);
    repeat (l, r, n);
    dirty (l, r, n);
    for (int mod : orders[juce::jlimit (0, (int) std::size (orders) - 1, getChoice (pOrder))])
    {
        switch (mod)
        {
            case G: gate (l, r, n); break;
            case F: filter (l, r, n); break;
            case E: echoes (l, r, n); break;
            default: space (b, n); break;
        }
    }
    finish (l, r, n);
    const auto* dl0 = dry.getReadPointer (0);
    const auto* dr0 = dry.getReadPointer (1);
    for (int i = 0; i < n; ++i)
    {
        l[i] = dl0[i] * dg + l[i] * wg;
        r[i] = dr0[i] * dg + r[i] * wg;
    }
}
} // namespace rig
