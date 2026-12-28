#include "Modulation.h"
#include "Layer.h"
#include "Master.h"

namespace rig
{
namespace
{
    const juce::StringArray lfoSyncNames { "Free", "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/4 T", "1/8 T", "1/16 T", "1/4 D", "1/8 D" };
    const double lfoSyncBeats[] { 0.0, 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0, 1.5, 0.75 };
    const juce::StringArray seqSyncNames { "Free", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32", "1/8 T", "1/16 T" };
    const double seqSyncBeats[] { 0.0, 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0 };

    juce::Colour colourFor (ModKind k, int n)
    {
        switch (k)
        {
            case ModKind::Lfo:   return n == 1 ? juce::Colour (0xff6fd6c6) : n == 2 ? juce::Colour (0xff5fb4f0) : juce::Colour (0xff8ea7ff);
            case ModKind::Env:   return n == 1 ? juce::Colour (0xfff2a33a) : n == 2 ? juce::Colour (0xfff07f4f) : juce::Colour (0xffe86a8c);
            case ModKind::Seq:   return juce::Colour (0xffc9a6ff);
            case ModKind::Level: return juce::Colour (0xff3dbe7a);
            case ModKind::Pitch: return juce::Colour (0xffe8d25c);
            case ModKind::Path:  return n == 1 ? juce::Colour (0xffc79bf2) : n == 2 ? juce::Colour (0xff6fd3b5) : juce::Colour (0xffe59ad0);
            case ModKind::Chaos: return juce::Colour (0xffd9d36a);
            case ModKind::Velocity: return juce::Colour (0xffb8c4d2);
            case ModKind::Wheel: return juce::Colour (0xff9fb7e0);
            case ModKind::Pressure: return juce::Colour (0xffa8d0c0);
            case ModKind::Key: return juce::Colour (0xffd0b8a8);
            case ModKind::Random: return juce::Colour (0xffc8a8c8);
            case ModKind::Track: return n == 1 ? juce::Colour (0xffff8f6b) : juce::Colour (0xff7fd0ff);
        }
        return juce::Colours::grey;
    }

    float msCoef (float ms, double sr, int n)
    {
        // one-pole coefficient for a tick of n samples
        return ms <= 0.01f ? 0.0f : (float) std::exp (-(double) n / (0.001 * ms * sr));
    }
}

//==============================================================================
Modulator::Modulator (ModKind k, int n, std::vector<ParamSpec> specs)
    : Block (NodeType::Modulator, std::move (specs)), kind (k), number (n), colour (colourFor (k, n))
{
    for (int i = 0; i < historySize; ++i) hist[i].store (0.0f);
}

juce::String Modulator::getName() const
{
    switch (kind)
    {
        case ModKind::Lfo:   return "LFO " + juce::String (number);
        case ModKind::Env:   return "ENV " + juce::String (number);
        case ModKind::Seq:   return "SEQ";
        case ModKind::Level: return "LEVEL";
        case ModKind::Pitch: return "PITCH";
        case ModKind::Path:  return "Path " + juce::String (number);
        case ModKind::Chaos: return "Chaos";
        case ModKind::Velocity: return "Velocity";
        case ModKind::Wheel: return "Mod wheel";
        case ModKind::Pressure: return "Pressure";
        case ModKind::Key: return "Key";
        case ModKind::Random: return "Random";
        case ModKind::Track: return number == 1 ? "Track A" : "Track B";
    }
    return "MOD";
}

juce::String Modulator::describe() const
{
    switch (kind)
    {
        case ModKind::Lfo:   return "Low-frequency oscillator: a steady wobble, free or in time";
        case ModKind::Env:   return "Envelope: rises and falls every time you pick a note";
        case ModKind::Seq:   return "Step sequencer: up to 16 steps, in time";
        case ModKind::Level: return "Input level: follows how hard you play";
        case ModKind::Pitch: return "Input pitch: follows the note you play, low to high";
        case ModKind::Path: return "A movement you draw, from a tenth of a second to ten minutes long";
        case ModKind::Chaos: return "Wanders for ever and never repeats";
        case ModKind::Velocity: return "How hard the last key was hit";
        case ModKind::Wheel: return "The mod wheel";
        case ModKind::Pressure: return "How hard you press the key down";
        case ModKind::Key: return "How high on the keyboard";
        case ModKind::Random: return "Somewhere new with every note";
        case ModKind::Track: return "Another track, live: its kick can duck this, its playing can open a filter";
    }
    return {};
}

juce::String Modulator::getDetail() const { return describe(); }

void Modulator::publish (float v, const ModContext& c) noexcept
{
    out.store (v, std::memory_order_relaxed);
    histAcc += c.numSamples;
    const double every = c.sampleRate * 0.01;
    if (histAcc >= every)
    {
        histAcc = std::fmod (histAcc, every);
        const int w = histWrite.load (std::memory_order_relaxed);
        hist[w].store (v, std::memory_order_relaxed);
        histWrite.store ((w + 1) % historySize, std::memory_order_release);
    }
}

void Modulator::readHistory (std::vector<float>& dest) const
{
    dest.resize ((size_t) historySize);
    const int w = histWrite.load (std::memory_order_acquire);
    for (int i = 0; i < historySize; ++i)
        dest[(size_t) i] = hist[(w + i) % historySize].load (std::memory_order_relaxed);
}

//==============================================================================
LfoMod::LfoMod (int n)
    : Modulator (ModKind::Lfo, n, {
        Choice ("shape", "Shape", { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "S&H", "Drift" }, n == 1 ? 0 : n == 2 ? 1 : 4),
        Choice ("sync", "Sync", lfoSyncNames, n == 3 ? 6 : 0),
        P ("rate", "Rate", 0.02f, 20.0f, n == 1 ? 1.0f : n == 2 ? 0.25f : 4.0f, "Hz").mid (1.5f).dec (2).rand (0.1f, 6.0f),
        P ("phase", "Phase", 0.0f, 360.0f, 0.0f, "deg").dec (0),
        P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%"),
        Choice ("polarity", "Polarity", { "Bipolar", "Unipolar" }),
        Choice ("retrig", "Restart", { "Free run", "On pick" }),
        P ("smooth", "Smooth", 0.0f, 100.0f, 0.0f, "%") })
{
    id = "mod:" + juce::String (n - 1);
}

double LfoMod::syncBeats (int c) { return juce::isPositiveAndBelow (c, (int) std::size (lfoSyncBeats)) ? lfoSyncBeats[c] : 0.0; }

juce::String LfoMod::formatValue (int i, float v) const
{
    if (i == pRate && getChoice (pSync) > 0) return lfoSyncNames[getChoice (pSync)];
    return Block::formatValue (i, v);
}

float LfoMod::shapeAt (double p) const noexcept
{
    p -= std::floor (p);
    switch (getChoice (pShape))
    {
        case 0: return (float) std::sin (juce::MathConstants<double>::twoPi * p);
        case 1: return (float) (p < 0.25 ? 4.0 * p : p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0);
        case 2: return (float) (2.0 * p - 1.0);
        case 3: return (float) (1.0 - 2.0 * p);
        case 4: return p < 0.5 ? 1.0f : -1.0f;
        default: break;
    }
    return 0.0f;
}

float LfoMod::lfoShape (double p) const
{
    const int s = getChoice (pShape);
    if (s == 5) { const int k = (int) std::floor (p * 4.0); static const float steps[] { 0.6f, -0.4f, 0.9f, -0.8f }; return steps[k & 3]; }
    if (s == 6) return 0.7f * (float) std::sin (juce::MathConstants<double>::twoPi * p) * (float) std::cos (juce::MathConstants<double>::pi * p * 1.7);
    return shapeAt (p + get (pPhase) / 360.0f);
}

void LfoMod::tick (const ModContext& c) noexcept
{
    const double beats = syncBeats (getChoice (pSync));
    const double hz = beats > 0.0 ? c.bpm / 60.0 / beats : (double) get (pRate);
    const double dt = c.numSamples / c.sampleRate;

    const double before = phase;
    const bool restarted = c.pick && getChoice (pRetrig) == 1;
    if (restarted) phase = 0.0;
    if (beats > 0.0 && c.ppq >= 0.0 && getChoice (pRetrig) == 0)
        phase = std::fmod (c.ppq / beats, 1.0);   // locked to the host's bar
    else
        phase += hz * dt;
    phase -= std::floor (phase);
    const bool wrapped = restarted || phase < before;
    const double p = phase + get (pPhase) / 360.0;

    float v;
    const int shape = getChoice (pShape);
    if (shape == 5 || shape == 6)
    {
        if (wrapped || lastCycle < 0)
        {
            prevHeld = held;
            held = rng.nextFloat() * 2.0f - 1.0f;
        }
        lastCycle = 0;
        if (shape == 5) v = held;
        else
        {
            const float t = (float) (p - std::floor (p));
            const float s = 0.5f - 0.5f * std::cos (t * juce::MathConstants<float>::pi);
            v = prevHeld + (held - prevHeld) * s;
        }
    }
    else v = shapeAt (p);

    const float smoothMs = get (pSmooth) * 0.01f * 60.0f;
    const float k = msCoef (smoothMs, c.sampleRate, c.numSamples);
    smoothed = v + (smoothed - v) * k;
    v = smoothed;

    if (! isBipolar()) v = 0.5f * (v + 1.0f);
    livePos.store ((float) phase);
    publish (v * get (pDepth) * 0.01f, c);
}

//==============================================================================
EnvMod::EnvMod (int n)
    : Modulator (ModKind::Env, n, {
        P ("threshold", "Threshold", -70.0f, 0.0f, -42.0f, "dB").fixed(),
        P ("attack", "Attack", 0.0f, 2000.0f, n == 2 ? 300.0f : 5.0f, "ms").mid (60.0f),
        P ("decay", "Decay", 5.0f, 5000.0f, n == 3 ? 1500.0f : 300.0f, "ms").mid (400.0f),
        P ("sustain", "Sustain", 0.0f, 100.0f, n == 2 ? 100.0f : 20.0f, "%"),
        P ("release", "Release", 5.0f, 5000.0f, 250.0f, "ms").mid (400.0f),
        P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%"),
        Toggle ("invert", "Invert", false) })
{
    id = "mod:" + juce::String (2 + n);
}

void EnvMod::tick (const ModContext& c) noexcept
{
    const float thr = get (pThreshold);
    const bool above = c.levelDb > thr;
    const bool below = c.levelDb < thr - 4.0f;
    const double dt = c.numSamples / c.sampleRate;

    if (c.notes ? c.pick : ((c.pick && above) || (above && ! gate))) { stage = Attack; gate = true; }
    else if (gate && (c.notes ? ! c.gate : below)) { gate = false; if (stage != Idle) stage = Release; }

    const float sus = get (pSustain) * 0.01f;
    switch (stage)
    {
        case Attack:
        {
            const float a = get (pAttack) * 0.001f;
            level = a <= 0.0005f ? 1.0f : level + (float) (dt / a);
            if (level >= 1.0f) { level = 1.0f; stage = Decay; }
            break;
        }
        case Decay:
        {
            const float k = msCoef (get (pDecay) * 0.25f, c.sampleRate, c.numSamples);
            level = sus + (level - sus) * k;
            if (std::abs (level - sus) < 0.002f) { level = sus; stage = Sustain; }
            break;
        }
        case Sustain: level = sus; break;
        case Release:
        {
            const float k = msCoef (get (pRelease) * 0.25f, c.sampleRate, c.numSamples);
            level *= k;
            if (level < 0.001f) { level = 0.0f; stage = Idle; }
            break;
        }
        default: level = 0.0f; break;
    }
    liveStage.store (stage);
    livePos.store (level);
    const float v = get (pInvert) > 0.5f ? 1.0f - level : level;
    publish (v * get (pDepth) * 0.01f, c);
}

//==============================================================================
static std::vector<ParamSpec> seqSpecs()
{
    std::vector<ParamSpec> s {
        P ("steps", "Steps", 1.0f, 16.0f, 8.0f).dec (0).fixed(),
        Choice ("sync", "Sync", seqSyncNames, 4),
        P ("rate", "Rate", 0.1f, 30.0f, 4.0f, "Hz").mid (4.0f).dec (2),
        P ("glide", "Glide", 0.0f, 100.0f, 0.0f, "%"),
        P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%"),
        Choice ("polarity", "Polarity", { "Unipolar", "Bipolar" }),
        Choice ("retrig", "Restart", { "Free run", "On pick" }) };
    static const float pattern[] { 1.0f, 0.25f, 0.6f, 0.15f, 0.85f, 0.35f, 0.7f, 0.0f, 1.0f, 0.5f, 0.75f, 0.25f, 0.9f, 0.4f, 0.65f, 0.1f };
    for (int i = 0; i < SeqMod::maxSteps; ++i)
        s.push_back (P ("s" + juce::String (i + 1), "Step " + juce::String (i + 1), 0.0f, 1.0f, pattern[i]).dec (2));
    return s;
}

SeqMod::SeqMod (int n) : Modulator (ModKind::Seq, n, seqSpecs())
{
    id = "mod:6";
}

double SeqMod::stepBeats (int c) { return juce::isPositiveAndBelow (c, (int) std::size (seqSyncBeats)) ? seqSyncBeats[c] : 0.0; }

juce::String SeqMod::formatValue (int i, float v) const
{
    if (i == pRate && getChoice (pSync) > 0) return seqSyncNames[getChoice (pSync)];
    if (i >= pStep1) return juce::String (juce::roundToInt (v * 100.0f)) + "%";
    return Block::formatValue (i, v);
}

void SeqMod::tick (const ModContext& c) noexcept
{
    const double beats = stepBeats (getChoice (pSync));
    const double stepsPerSec = beats > 0.0 ? c.bpm / 60.0 / beats : (double) get (pRate);
    const int steps = numSteps();
    if (c.pick && getChoice (pRetrig) == 1) pos = 0.0;
    if (beats > 0.0 && c.ppq >= 0.0 && getChoice (pRetrig) == 0) pos = c.ppq / beats;
    else pos += stepsPerSec * c.numSamples / c.sampleRate;
    if (pos >= 4096.0 * steps) pos = std::fmod (pos, (double) steps);

    const int step = (int) std::floor (pos) % steps;
    float v = get (pStep1 + step);
    if (isBipolar()) v = v * 2.0f - 1.0f;
    const float glideMs = get (pGlide) * 0.01f * (float) (1000.0 / juce::jmax (0.1, stepsPerSec)) * 0.5f;
    smoothed = v + (smoothed - v) * msCoef (glideMs, c.sampleRate, c.numSamples);
    liveStage.store (step);
    livePos.store ((float) (pos - std::floor (pos)));
    publish (smoothed * get (pDepth) * 0.01f, c);
}

//==============================================================================
LevelMod::LevelMod (int n)
    : Modulator (ModKind::Level, n, {
        P ("attack", "Attack", 0.1f, 200.0f, 5.0f, "ms").mid (10.0f).dec (1),
        P ("release", "Release", 5.0f, 2000.0f, 150.0f, "ms").mid (150.0f),
        P ("floor", "Floor", -70.0f, -10.0f, -48.0f, "dB").fixed(),
        P ("ceiling", "Ceiling", -40.0f, 0.0f, -8.0f, "dB").fixed(),
        P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%"),
        Toggle ("invert", "Invert", false) })
{
    id = "mod:7";
}

void LevelMod::tick (const ModContext& c) noexcept
{
    const float att = msCoef (get (pAttack), c.sampleRate, 1);
    const float rel = msCoef (get (pRelease), c.sampleRate, 1);
    for (int i = 0; i < c.numSamples; ++i)
    {
        const float x = std::abs (c.input[i]);
        env = x + (env - x) * (x > env ? att : rel);
    }
    const float db = gainToDb (env);
    liveDb.store (db);
    const float lo = get (pFloor), hi = juce::jmax (lo + 1.0f, get (pCeiling));
    float v = juce::jlimit (0.0f, 1.0f, (db - lo) / (hi - lo));
    if (get (pInvert) > 0.5f) v = 1.0f - v;
    livePos.store (v);
    publish (v * get (pDepth) * 0.01f, c);
}

//==============================================================================
PitchMod::PitchMod (int n)
    : Modulator (ModKind::Pitch, n, {
        P ("low", "Low Note", 40.0f, 1000.0f, 82.4f, "Hz").mid (160.0f).fixed(),
        P ("high", "High Note", 100.0f, 2000.0f, 1318.5f, "Hz").mid (600.0f).fixed(),
        P ("glide", "Glide", 0.0f, 1000.0f, 40.0f, "ms").mid (80.0f),
        P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%"),
        Choice ("nonote", "Between notes", { "Hold", "Fall to 0" }) })
{
    id = "mod:8";
}

void PitchMod::tick (const ModContext& c) noexcept
{
    const float lo = get (pLow), hi = juce::jmax (lo * 1.05f, get (pHigh));
    if (c.pitchHz > 20.0f)
        target = juce::jlimit (0.0f, 1.0f, std::log (c.pitchHz / lo) / std::log (hi / lo));
    else if (getChoice (pNoNote) == 1 && c.levelDb < -55.0f)
        target = 0.0f;
    liveHz.store (c.pitchHz);
    smoothed = target + (smoothed - target) * msCoef (get (pGlide), c.sampleRate, c.numSamples);
    livePos.store (smoothed);
    publish (smoothed * get (pDepth) * 0.01f, c);
}

//==============================================================================
namespace
{
const juce::StringArray pathSyncNames { "Free", "1 beat", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars", "32 bars", "64 bars" };
const double pathSyncBeats[] { 0.0, 1.0, 4.0, 8.0, 16.0, 32.0, 64.0, 128.0, 256.0 };
std::vector<ParamSpec> pathSpecs (int n)
{
    std::vector<ParamSpec> s {
        P ("time", "Length", 0.1f, 600.0f, n == 1 ? 48.0f : n == 2 ? 16.0f : 4.0f, "s").mid (20.0f).dec (1).rand (3.0f, 90.0f),
        Choice ("sync", "Bars", pathSyncNames, 0),
        Choice ("mode", "Then", { "Loop", "Once", "There and back" }, 0),
        Choice ("trigger", "Starts", { "Runs free", "Each note" }, 0),
        P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%") };
    static const float shape[3][PathMod::points] {
        { 0.3f, 0.42f, 0.55f, 0.5f, 0.44f, 0.6f, 0.78f, 0.74f, 0.64f, 0.4f, 0.2f, 0.26f, 0.36f, 0.55f, 0.68f, 0.5f, 0.3f },
        { 0.5f, 0.35f, 0.2f, 0.3f, 0.5f, 0.55f, 0.52f, 0.65f, 0.85f, 0.8f, 0.6f, 0.4f, 0.3f, 0.35f, 0.5f, 0.55f, 0.5f },
        { 0.0f, 0.3f, 0.6f, 0.85f, 1.0f, 0.95f, 0.85f, 0.7f, 0.6f, 0.5f, 0.4f, 0.32f, 0.25f, 0.18f, 0.1f, 0.05f, 0.0f } };
    for (int i = 0; i < PathMod::points; ++i) s.push_back (P ("y" + juce::String (i + 1), "Point " + juce::String (i + 1), 0.0f, 1.0f, shape[juce::jlimit (0, 2, n - 1)][i]).dec (2));
    return s;
}
}

PathMod::PathMod (int n) : Modulator (ModKind::Path, n, pathSpecs (n)) { id = "mod:" + juce::String (ModMatrix::firstPath + n - 1); }
double PathMod::syncBeats (int c) noexcept { return pathSyncBeats[juce::jlimit (0, (int) std::size (pathSyncBeats) - 1, c)]; }
juce::String PathMod::formatValue (int i, float v) const
{
    if (i == pTime) return v >= 100.0f ? juce::String ((int) v / 60) + " min " + juce::String ((int) v % 60) + " s" : juce::String (v, v < 10.0f ? 1 : 0) + " s";
    return Block::formatValue (i, v);
}

float PathMod::at (double x) const noexcept
{
    const double f = juce::jlimit (0.0, 1.0, x) * (points - 1);
    const int k = juce::jmin ((int) f, points - 2);
    const float t = (float) (f - k);
    const bool loops = getChoice (pMode) == 0;
    auto y = [&] (int i) { if (loops) i = i < 0 ? i + points - 1 : i > points - 1 ? i - points + 1 : i; return get (pPoint1 + juce::jlimit (0, points - 1, i)); };
    const float a = y (k - 1), b = y (k), c = y (k + 1), d = y (k + 2);
    const float v = b + 0.5f * t * (c - a + t * (2.0f * a - 5.0f * b + 4.0f * c - d + t * (3.0f * (b - c) + d - a)));
    return juce::jlimit (0.0f, 1.0f, v) * 2.0f - 1.0f;
}

void PathMod::tick (const ModContext& c) noexcept
{
    const double beats = syncBeats (getChoice (pSync));
    const double len = beats > 0.0 ? beats * 60.0 / c.bpm : (double) get (pTime);
    if (c.pick && getChoice (pTrigger) == 1) pos = 0;
    if (beats > 0.0 && c.ppq >= 0.0 && getChoice (pTrigger) == 0) pos = c.ppq / beats;
    else pos += c.numSamples / c.sampleRate / juce::jmax (0.05, len);
    const int m = getChoice (pMode);
    double x = pos;
    if (m == 0) x -= std::floor (x);
    else if (m == 1) x = juce::jmin (1.0, x);
    else { x = std::fmod (x, 2.0); if (x > 1.0) x = 2.0 - x; }
    if (pos > 1.0e6) pos = std::fmod (pos, 2.0);
    livePos.store ((float) x);
    publish (at (x) * get (pDepth) * 0.01f, c);
}

ChaosMod::ChaosMod (int n) : Modulator (ModKind::Chaos, n, {
        P ("speed", "Speed", 0.01f, 10.0f, 0.4f, "x").mid (0.7f).dec (2).rand (0.05f, 3.0f),
        P ("wild", "Wildness", 0.0f, 100.0f, 50.0f, "%"),
        P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%") })
{ id = "mod:" + juce::String (ModMatrix::chaosSource); }

void ChaosMod::tick (const ModContext& c) noexcept
{
    // Lorenz, in steps small enough to stay on the butterfly
    double left = juce::jmin (0.2, get (pSpeed) * c.numSamples / c.sampleRate * 1.6);
    const double rho = 24.5 + 20.0 * get (pWild) * 0.01;
    while (left > 0)
    {
        const double h = juce::jmin (0.006, left);
        const double dx = 10.0 * (y - x), dy = x * (rho - z) - y, dz = x * y - 8.0 / 3.0 * z;
        x += h * dx; y += h * dy; z += h * dz;
        left -= h;
    }
    if (! std::isfinite (x + y + z) || std::abs (x) > 200.0) { x = 0.1; y = 0; z = 20; }
    out1 = (float) juce::jlimit (-1.0, 1.0, x / 20.0);
    livePos.store (out1);
    publish (out1 * get (pDepth) * 0.01f, c);
}

PlayingMod::PlayingMod (ModKind k, int index) : Modulator (k, 1, {
        P ("smooth", "Smooth", 0.0f, 2000.0f, k == ModKind::Velocity || k == ModKind::Random ? 5.0f : 30.0f, "ms").mid (120.0f),
        P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%") })
{ id = "mod:" + juce::String (index); }

void PlayingMod::tick (const ModContext& c) noexcept
{
    switch (getKind())
    {
        case ModKind::Velocity: held = c.velocity; break;
        case ModKind::Wheel: held = c.wheel; break;
        case ModKind::Pressure: held = c.pressure; break;
        case ModKind::Key: held = c.key * 2.0f - 1.0f; break;
        default: if (c.pick) held = rng.nextFloat() * 2.0f - 1.0f; break;
    }
    now = held + (now - held) * msCoef (get (pSmooth), c.sampleRate, c.numSamples);
    livePos.store (now);
    publish (now * get (pDepth) * 0.01f, c);
}

//==============================================================================
TrackMod::TrackMod (int n) : Modulator (ModKind::Track, n, {
        Choice ("react", "Follows", { "How loud it is", "Its hits" }, 0),
        P ("attack", "Attack", 0.1f, 500.0f, 3.0f, "ms").mid (15.0f).dec (1),
        P ("release", "Release", 5.0f, 5000.0f, 180.0f, "ms").mid (250.0f),
        P ("floor", "Floor", -70.0f, -10.0f, -36.0f, "dB").fixed(),
        P ("ceiling", "Ceiling", -40.0f, 0.0f, -12.0f, "dB").fixed(),
        P ("depth", "Depth", 0.0f, 100.0f, 100.0f, "%"),
        Toggle ("invert", "Invert", false) })
{ id = "mod:" + juce::String (ModMatrix::firstTrack + n - 1); }

void TrackMod::tick (const ModContext& c) noexcept
{
    const float* in = c.heard[getNumber() - 1];
    const float sr = (float) c.sampleRate;
    const float att = msCoef (get (pAttack), c.sampleRate, 1), rel = msCoef (get (pRelease), c.sampleRate, 1);
    const float fa = std::exp (-1.0f / (0.0005f * sr)), fr = std::exp (-1.0f / (0.03f * sr)), sa = std::exp (-1.0f / (0.05f * sr)), sl = std::exp (-1.0f / (0.2f * sr));
    const float lo = get (pFloor), hi = juce::jmax (lo + 1.0f, get (pCeiling));
    const bool hits = getChoice (pReact) == 1;
    for (int i = 0; i < c.numSamples; ++i)
    {
        const float x = in != nullptr ? std::abs (in[i]) : 0.0f;
        env = x + (env - x) * (x > env ? att : rel);
        fast = x + (fast - x) * (x > fast ? fa : fr);
        slow = x + (slow - x) * (x > slow ? sa : sl);
        if (wait > 0) --wait;
        else if (fast > dbToGain (lo) && fast > slow * 1.8f) { rising = true; wait = (int) (0.06f * sr); }
        if (hits)
        {
            // up at the attack's speed, then straight down again at the release's
            if (rising) { hit = 1.02f + (hit - 1.02f) * att; if (hit >= 1.0f) { hit = 1.0f; rising = false; } }
            else hit *= rel;
        }
    }
    const float db = gainToDb (env);
    liveDb.store (gainToDb (fast));
    float v = hits ? hit : juce::jlimit (0.0f, 1.0f, (db - lo) / (hi - lo));
    if (! ear.set()) v = 0.0f;
    else if (get (pInvert) > 0.5f) v = 1.0f - v;
    livePos.store (v);
    publish (v * get (pDepth) * 0.01f, c);
}
const std::vector<int>& ModMatrix::rigSources() { static const std::vector<int> v { 0, 1, 2, 3, 4, 5, 6, 7, 8, firstTrack, firstTrack + 1 }; return v; }

//==============================================================================
namespace
{
std::vector<ParamSpec> playSpecs()
{
    std::vector<ParamSpec> s {
        P ("padx", "Pad left and right", 0.0f, 1.0f, 0.5f).dec (2), P ("pady", "Pad up and down", 0.0f, 1.0f, 0.5f).dec (2),
        Choice ("follow", "Pad", { "By hand", "Follow a path" }, 0),
        P ("padtime", "Path time", 0.5f, 600.0f, 32.0f, "s").mid (24.0f).dec (0),
        Choice ("padmode", "Then", { "Loop", "There and back" }, 0),
        P ("padcount", "Points", 0.0f, (float) PlayBlock::maxPath, 0.0f).dec (0) };
    static const char* names[] { "Bright", "Bite", "Attack", "Tail", "Dirt", "Width", "Space", "Motion" };
    for (auto* n : names) s.push_back (P (juce::String (n).toLowerCase(), n, -100.0f, 100.0f, 0.0f).dec (0).rand (-60.0f, 60.0f));
    for (int i = 0; i < PlayBlock::maxPath; ++i) s.push_back (P ("px" + juce::String (i + 1), "Path x", 0.0f, 1.0f, 0.5f).dec (3).fixed());
    for (int i = 0; i < PlayBlock::maxPath; ++i) s.push_back (P ("py" + juce::String (i + 1), "Path y", 0.0f, 1.0f, 0.5f).dec (3).fixed());
    return s;
}
}

PlayBlock::PlayBlock() : Block (NodeType::Modulator, playSpecs()) { id = "play"; }

const char* PlayBlock::macroTip (int m)
{
    static const char* t[] { "Every layer's filter opens or closes", "Resonance, and a sharper strike", "Slower or snappier starts", "Longer or shorter endings, and how long things ring",
                             "Drive, folding, roughness and every distortion after them", "Wider or narrower", "Every reverb and delay", "How far everything that moves, moves" };
    return t[juce::jlimit (0, 7, m)];
}

juce::String PlayBlock::formatValue (int i, float v) const
{
    if (i >= pMacro1 && i < pMacro1 + numMacros) return (v > 0.5f ? "+" : "") + juce::String (juce::roundToInt (v));
    if (i == pTime) return v >= 100.0f ? juce::String ((int) v / 60) + " min " + juce::String ((int) v % 60) + " s" : juce::String (juce::roundToInt (v)) + " s";
    return Block::formatValue (i, v);
}

juce::Point<float> PlayBlock::pathPoint (double x) const noexcept
{
    const int n = juce::jlimit (0, maxPath, juce::roundToInt (getBase (pCount)));
    if (n < 2) return { get (pX), get (pY) };
    const bool loops = getChoice (pMode) == 0;
    const double f = juce::jlimit (0.0, 1.0, x) * (loops ? n : n - 1);
    const int k = juce::jmin ((int) f, loops ? n - 1 : n - 2);
    const float t = (float) (f - k);
    auto p = [&] (int i) { i = loops ? (i % n + n) % n : juce::jlimit (0, n - 1, i); return juce::Point<float> (getBase (pPathX1 + i), getBase (pPathY1 + i)); };
    const auto a = p (k - 1), b = p (k), c = p (k + 1), d = p (k + 2);
    auto cr = [t] (float q, float w, float e, float r) { return juce::jlimit (0.0f, 1.0f, w + 0.5f * t * (e - q + t * (2.0f * q - 5.0f * w + 4.0f * e - r + t * (3.0f * (w - e) + r - q)))); };
    return { cr (a.x, b.x, c.x, d.x), cr (a.y, b.y, c.y, d.y) };
}

void PlayBlock::tick (double seconds) noexcept
{
    float x = get (pX), y = get (pY);
    if (getChoice (pFollow) == 1 && getBase (pCount) > 1.5f)
    {
        pos += seconds / juce::jmax (0.5f, get (pTime));
        double q = std::fmod (pos, 2.0);
        if (getChoice (pMode) == 0) q = std::fmod (q, 1.0); else if (q > 1.0) q = 2.0 - q;
        const auto p = pathPoint (q);
        livePath.store ((float) q);
        // anything modulating the pad leans it off the path
        x = juce::jlimit (0.0f, 1.0f, p.x + get (pX) - getBase (pX));
        y = juce::jlimit (0.0f, 1.0f, p.y + get (pY) - getBase (pY));
    }
    liveX.store (x); liveY.store (y);
}

std::array<float, 4> PlayBlock::shares (float x, float y, int n) noexcept
{
    const float w[4] { (1 - x) * (1 - y), x * (1 - y), (1 - x) * y, x * y };
    std::array<float, 4> out {};
    n = juce::jlimit (1, 4, n);
    for (int c = 0; c < 4; ++c) out[(size_t) (c % n)] += w[c];
    float peak = 0.0f;
    for (int i = 0; i < n; ++i) { out[(size_t) i] = std::sqrt (out[(size_t) i]); peak = juce::jmax (peak, out[(size_t) i]); }
    if (peak > 0.0f) for (int i = 0; i < n; ++i) out[(size_t) i] /= peak;
    return out;
}

//==============================================================================
ModMatrix::ModMatrix()
{
    for (int i = 1; i <= 3; ++i) sources.push_back (std::make_unique<LfoMod> (i));
    for (int i = 1; i <= 3; ++i) sources.push_back (std::make_unique<EnvMod> (i));
    sources.push_back (std::make_unique<SeqMod> (1));
    sources.push_back (std::make_unique<LevelMod> (1));
    sources.push_back (std::make_unique<PitchMod> (1));
    for (int i = 1; i <= 3; ++i) sources.push_back (std::make_unique<PathMod> (i));
    sources.push_back (std::make_unique<ChaosMod> (1));
    int k = (int) sources.size();
    for (auto kind : { ModKind::Velocity, ModKind::Wheel, ModKind::Pressure, ModKind::Key, ModKind::Random }) sources.push_back (std::make_unique<PlayingMod> (kind, k++));
    for (int i = 1; i <= numTracks; ++i) sources.push_back (std::make_unique<TrackMod> (i));
    jassert ((int) sources.size() == numSources);
}

int ModMatrix::indexOf (const Modulator* m) const noexcept
{
    for (size_t i = 0; i < sources.size(); ++i)
        if (sources[i].get() == m) return (int) i;
    return -1;
}

Modulator* ModMatrix::sourceFromTarget (const juce::String& t) const noexcept
{
    if (! t.startsWith ("mod:")) return nullptr;
    const int i = t.substring (4).getIntValue();
    return juce::isPositiveAndBelow (i, numSources) ? sources[(size_t) i].get() : nullptr;
}

void ModMatrix::prepare (double sr, int maxBlock)
{
    sampleRate = sr;
    tuner.prepare (sr);
    for (auto& s : sources) { s->prepare (sr, maxBlock); s->restart(); }
    play.prepare (sr, maxBlock);
    heldKeys = 0; down.fill (false);
    fastEnv = slowEnv = 0.0f;
}

void ModMatrix::routesChanged() noexcept
{
    for (size_t i = 0; i < routes.size() && i < (size_t) maxRoutes; ++i)
        liveAmounts[i].store (routes[i].amount);
    hasRoutes.store (! routes.empty());
}

void ModMatrix::setAmount (int i, float a) noexcept
{
    if (! juce::isPositiveAndBelow (i, (int) routes.size()) || i >= maxRoutes) return;
    a = juce::jlimit (-1.0f, 1.0f, a);
    routes[(size_t) i].amount = a;
    liveAmounts[(size_t) i].store (a);
}

static Block* findBlock (Node& n, const juce::String& id) noexcept
{
    if (n.id == id) return dynamic_cast<Block*> (&n);
    if (auto* c = dynamic_cast<Chain*> (&n))
    {
        for (auto& child : c->nodes)
            if (auto* b = findBlock (*child, id)) return b;
    }
    else if (auto* s = dynamic_cast<Split*> (&n))
    {
        for (auto& br : s->branches)
            if (auto* b = findBlock (*br->chain, id)) return b;
    }
    return nullptr;
}

int ModMatrix::slotFor (Block* b, int param) noexcept
{
    for (int s = 0; s < numSlots; ++s)
        if (slots[(size_t) s].block == b && slots[(size_t) s].param == param) return s;
    if (numSlots >= maxSlots) return -1;
    slots[(size_t) numSlots] = { b, param, 0.0f };
    return numSlots++;
}

template <typename F> static void eachBlock (Node& n, F&& f) noexcept
{
    if (auto* c = dynamic_cast<Chain*> (&n)) for (auto& child : c->nodes) eachBlock (*child, f);
    else if (auto* s = dynamic_cast<Split*> (&n)) for (auto& br : s->branches) eachBlock (*br->chain, f);
    else if (auto* b = dynamic_cast<Block*> (&n)) f (*b);
}

void ModMatrix::resolve (Node& root) noexcept
{
    numSlots = numResolved = numHits = 0;
    for (size_t ri = 0; ri < routes.size(); ++ri)
    {
        auto& r = routes[ri];
        if (numResolved >= maxRoutes || ! juce::isPositiveAndBelow (r.source, numSources)) continue;
        Block* b = r.target.startsWith ("mod:") ? sourceFromTarget (r.target) : r.target == "play" ? &play : findBlock (root, r.target);
        if (b == nullptr || ! juce::isPositiveAndBelow (r.param, b->numParams())) continue;
        const int slot = slotFor (b, r.param);
        if (slot < 0) continue;
        resolvedIndex[(size_t) numResolved] = (int) ri;
        resolvedSources[(size_t) numResolved] = sources[(size_t) r.source].get();
        routeSlot[(size_t) numResolved] = slot;
        ++numResolved;
    }
    if (! notesDrive.load (std::memory_order_relaxed)) return;
    // the layers, in order, and what each macro reaches
    numLayers = 0; masterSection = nullptr;
    using L = LayerBlock; using M = PlayBlock;
    struct Reach { int macro, param; float depth; };
    static constexpr Reach reach[] {
        { M::Bright, L::pFCut, 0.42f }, { M::Bright, L::pHarm, 0.12f }, { M::Bright, L::pForce, 0.25f },
        { M::Bite, L::pFRes, 0.55f }, { M::Bite, L::pRough, 0.35f },
        { M::Attack, L::pAAtk, 0.5f }, { M::Attack, L::pEAtk, 0.35f },
        { M::Tail, L::pARel, 0.4f }, { M::Tail, L::pRing, 0.35f }, { M::Tail, L::pEDec, 0.2f },
        { M::Dirt, L::pFDrive, 0.6f }, { M::Dirt, L::pFold, 0.35f }, { M::Dirt, L::pChaos, 0.25f },
        { M::Width, L::pWidth, 0.5f }, { M::Width, L::pSpread, 0.4f }, { M::Width, L::pDet, 0.2f } };
    eachBlock (root, [this] (Block& b) noexcept
    {
        auto hit = [&] (int macro, int param, float depth) { if (param < 0 || numHits >= maxSlots) return; const int s = slotFor (&b, param); if (s >= 0) hits[(size_t) numHits++] = { s, macro, depth }; };
        if (auto* l = dynamic_cast<LayerBlock*> (&b))
        {
            if (numLayers < 4) { l->slot.store (numLayers, std::memory_order_relaxed); layers[(size_t) numLayers++] = l; }
            for (auto& r : reach) hit (r.macro, r.param, r.depth);
            return;
        }
        if (auto* m = dynamic_cast<MasterBlock*> (&b)) { masterSection = m; return; }
        const auto cat = b.getCategory();
        if (cat == Category::Reverb || cat == Category::Delay) hit (M::Space, b.spaceKnob(), 0.45f);
        else if (cat == Category::Drive) hit (M::Dirt, b.dirtKnob(), 0.4f);
    });
}

void ModMatrix::process (const float* in, int n, double ppq, const juce::MidiBuffer* midi, int offset, const std::array<const float*, 2>& heard) noexcept
{
    const bool notes = notesDrive.load (std::memory_order_relaxed);
    bool noteOn = false;
    if (notes && midi != nullptr)
        for (auto it = midi->findNextSamplePosition (offset); it != midi->cend(); ++it)
        {
            const auto meta = *it;
            if (meta.samplePosition >= offset + n) break;
            const auto m = meta.getMessage();
            if (m.isNoteOn())
            {
                noteOn = true; velNow = m.getFloatVelocity(); keyNow = juce::jlimit (0.0f, 1.0f, (float) (m.getNoteNumber() - 24) / 72.0f);
                if (! down[(size_t) m.getNoteNumber()]) { down[(size_t) m.getNoteNumber()] = true; ++heldKeys; }
            }
            else if (m.isNoteOff()) { if (down[(size_t) m.getNoteNumber()]) { down[(size_t) m.getNoteNumber()] = false; --heldKeys; } }
            else if (m.isController() && m.getControllerNumber() == 1) wheelNow = (float) m.getControllerValue() / 127.0f;
            else if (m.isController() && (m.getControllerNumber() == 120 || m.getControllerNumber() == 123)) { down.fill (false); heldKeys = 0; }
            else if (m.isChannelPressure()) pressNow = (float) m.getChannelPressureValue() / 127.0f;
            else if (m.isAftertouch()) pressNow = (float) m.getAfterTouchValue() / 127.0f;
        }
    // picking: a fast envelope jumping well above a slow one
    bool pick = false;
    const float fa = std::exp (-1.0f / (0.0005f * (float) sampleRate)), fr = std::exp (-1.0f / (0.02f * (float) sampleRate));
    const float sa = std::exp (-1.0f / (0.04f * (float) sampleRate)), sr = std::exp (-1.0f / (0.25f * (float) sampleRate));
    for (int i = 0; i < n; ++i)
    {
        const float x = std::abs (in[i]);
        fastEnv = x + (fastEnv - x) * (x > fastEnv ? fa : fr);
        slowEnv = x + (slowEnv - x) * (x > slowEnv ? sa : sr);
        if (refractory > 0) --refractory;
        else if (fastEnv > 0.003f && fastEnv > slowEnv * 1.9f)
        {
            pick = true;
            refractory = (int) (0.07 * sampleRate);
        }
    }
    if (pick) pickedFlash.store (true);

    // the pitch tracker only listens when something uses it
    if (watching.load (std::memory_order_relaxed)) tuner.push (in, n);
    else
        for (int r = 0; r < numResolved; ++r)
            if (resolvedSources[(size_t) r]->getKind() == ModKind::Pitch) { tuner.push (in, n); break; }

    ModContext c;
    c.sampleRate = sampleRate;
    c.numSamples = n;
    c.input = in; c.heard[0] = heard[0]; c.heard[1] = heard[1];
    const double host = hostBpm.load (std::memory_order_relaxed);
    c.bpm = host > 0.0 ? host : (double) bpm.load (std::memory_order_relaxed);
    c.ppq = ppq;
    c.pick = pick;
    c.levelDb = gainToDb (fastEnv);
    c.pitchHz = pitchHz.load (std::memory_order_relaxed);
    c.notes = notes; c.gate = heldKeys > 0; c.velocity = velNow; c.wheel = wheelNow; c.pressure = pressNow; c.key = keyNow;
    if (notes) c.pick = noteOn;
    if (noteOn) pickedFlash.store (true);
    for (auto& s : sources) s->tick (c);

    for (int s = 0; s < numSlots; ++s) slots[(size_t) s].sum = 0.0f;
    // the Motion macro: how far everything that moves, moves
    const float motion = notes ? juce::jmax (0.0f, 1.0f + play.get (PlayBlock::pMacro1 + PlayBlock::Motion) * 0.01f) : 1.0f;
    for (int r = 0; r < numResolved; ++r)
        slots[(size_t) routeSlot[(size_t) r]].sum += motion * liveAmounts[(size_t) resolvedIndex[(size_t) r]].load (std::memory_order_relaxed)
                                                     * resolvedSources[(size_t) r]->value();
    if (notes)
    {
        // the Play page first (it may be modulated itself), then what its macros move
        for (int s = 0; s < numSlots; ++s) if (slots[(size_t) s].block == &play) play.modulate (slots[(size_t) s].param, slots[(size_t) s].sum);
        play.tick (n / sampleRate);
        for (int h = 0; h < numHits; ++h) slots[(size_t) hits[(size_t) h].slot].sum += hits[(size_t) h].depth * 0.01f * play.get (PlayBlock::pMacro1 + hits[(size_t) h].macro);
        const auto sh = PlayBlock::shares (play.liveX.load(), play.liveY.load(), numLayers);
        for (int i = 0; i < numLayers; ++i)
        {
            layers[(size_t) i]->blend.store (numLayers < 2 ? 1.0f : sh[(size_t) i], std::memory_order_relaxed);
            layers[(size_t) i]->bpmIfFree.store (bpm.load (std::memory_order_relaxed), std::memory_order_relaxed);
        }
        if (masterSection != nullptr) masterSection->bpmIfFree.store (bpm.load (std::memory_order_relaxed), std::memory_order_relaxed);
    }
    for (int s = 0; s < numSlots; ++s)
        if (slots[(size_t) s].block != &play)
            slots[(size_t) s].block->modulate (slots[(size_t) s].param, slots[(size_t) s].sum);
}

void ModMatrix::analysePitch()
{
    const auto r = tuner.analyse();
    pitchHz.store (r.valid ? r.frequency : 0.0f);
}

std::vector<const ModRoute*> ModMatrix::routesTo (const juce::String& target, int param) const
{
    std::vector<const ModRoute*> out;
    for (auto& r : routes)
        if (r.target == target && r.param == param) out.push_back (&r);
    return out;
}

juce::Range<float> ModMatrix::reach (const juce::String& target, int param) const
{
    float lo = 0, hi = 0;
    for (auto* r : routesTo (target, param))
    {
        const bool bi = source (r->source).isBipolar();
        const float a = r->amount;
        if (bi) { lo -= std::abs (a); hi += std::abs (a); }
        else if (a >= 0) hi += a;
        else lo += a;
    }
    return { lo, hi };
}

juce::ValueTree ModMatrix::toState() const
{
    juce::ValueTree v ("Modulation");
    v.setProperty ("bpm", bpm.load(), nullptr);
    for (int i = 0; i < numSources; ++i)
    {
        auto s = sources[(size_t) i]->toState();
        s.setProperty ("index", i, nullptr);
        v.appendChild (s, nullptr);
    }
    if (notesDrive.load()) { auto p = play.toState(); p.setProperty ("play", 1, nullptr); v.appendChild (p, nullptr); }
    for (auto& r : routes)
    {
        juce::ValueTree rt ("Route");
        rt.setProperty ("source", r.source, nullptr);
        rt.setProperty ("target", r.target, nullptr);
        rt.setProperty ("param", r.param, nullptr);
        rt.setProperty ("amount", r.amount, nullptr);
        v.appendChild (rt, nullptr);
    }
    return v;
}

void ModMatrix::resetToDefaults()
{
    for (auto& s : sources)
        for (int p = 0; p < s->numParams(); ++p) s->set (p, s->getSpecs()[(size_t) p].def);
    for (int p = 0; p < play.numParams(); ++p) play.set (p, play.getSpecs()[(size_t) p].def);
    bpm = 120.0f;
}

void ModMatrix::fromState (const juce::ValueTree& v)
{
    routes.clear();
    for (auto& s : sources)
        for (int p = 0; p < s->numParams(); ++p) s->unmodulate (p);
    for (int p = 0; p < play.numParams(); ++p) play.unmodulate (p);
    resetToDefaults();
    struct Done { ModMatrix& m; ~Done() { m.routesChanged(); } } done { *this };
    if (! v.hasType ("Modulation")) return;
    bpm = (float) v.getProperty ("bpm", 120.0f);
    for (auto c : v)
    {
        if (c.hasType ("Route"))
        {
            ModRoute r;
            r.source = (int) c["source"];
            r.target = c["target"].toString();
            r.param = (int) c["param"];
            r.amount = juce::jlimit (-1.0f, 1.0f, (float) c.getProperty ("amount", 0.5f));
            if (juce::isPositiveAndBelow (r.source, numSources) && r.target.isNotEmpty() && (int) routes.size() < maxRoutes)
                routes.push_back (r);
        }
        else if (c.hasProperty ("play")) { auto copy = c.createCopy(); copy.setProperty ("id", "play", nullptr); play.fromState (copy); }
        else if (c.hasProperty ("index"))
        {
            const int i = (int) c["index"];
            if (juce::isPositiveAndBelow (i, numSources))
            {
                auto copy = c.createCopy();
                copy.setProperty ("id", sources[(size_t) i]->id, nullptr);
                sources[(size_t) i]->fromState (copy);
            }
        }
    }
}

} // namespace rig
