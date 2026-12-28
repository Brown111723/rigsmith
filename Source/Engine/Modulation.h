#pragma once

#include "Nodes.h"
#include "Tuner.h"
#include "Wire.h"

namespace rig
{
/** The kinds of modulation source. */
enum class ModKind { Lfo = 0, Env, Seq, Level, Pitch, Path, Chaos, Velocity, Wheel, Pressure, Key, Random, Track };

/** What every modulator sees on each control tick (at most 64 samples). */
struct ModContext
{
    double sampleRate = 48000.0;
    int numSamples = 0;
    const float* input = nullptr;   // the guitar as it enters the rig (mono)
    double bpm = 120.0;             // the host's tempo, else Rigsmith's own
    double ppq = -1.0;              // host position in beats at the start of this tick (< 0: not playing)
    bool pick = false;              // a note was picked during this tick
    float levelDb = -100.0f;        // fast input envelope at the end of the tick
    float pitchHz = 0.0f;           // last detected pitch (0 = none)
    // played from MIDI (Synsmith): what the keys are doing
    bool notes = false;             // notes drive this rig: note-ons are the picks, held keys the gate
    bool gate = false;
    const float* heard[2] {};       // Track A and Track B, live
    float velocity = 0.0f, wheel = 0.0f, pressure = 0.0f, key = 0.5f;
};

//==============================================================================
/** A modulation source. Its settings are ordinary block parameters, so they get knobs,
    MIDI learn and presets for free - and other modulators can modulate them
    (an envelope speeding up an LFO, an LFO sweeping a sequencer's glide...). */
class Modulator : public Block
{
public:
    Modulator (ModKind, int number, std::vector<ParamSpec>);

    ModKind getKind() const noexcept { return kind; }
    /** "LFO 1", "ENV 2", "SEQ", "LEVEL", "PITCH" */
    juce::String getName() const override;
    juce::String getDetail() const override;
    juce::String describe() const;       // one line on what it does
    juce::Colour getColour() const noexcept { return colour; }
    Category getCategory() const override { return Category::Modulation; }
    Visual getVisual() const override { return Visual::Modulator; }

    /** Bipolar sources swing -1..1 around the knob; unipolar ones push 0..1 one way. */
    virtual bool isBipolar() const noexcept { return false; }
    /** Audio thread: this tick's value. */
    virtual void tick (const ModContext&) noexcept = 0;
    virtual void restart() noexcept {}

    /** The current output (-1..1 bipolar, 0..1 unipolar, depth applied). */
    float value() const noexcept { return out.load (std::memory_order_relaxed); }

    /** The last few seconds of output for the analyzer, oldest first (one point every 10 ms). */
    static constexpr int historySize = 600;
    void readHistory (std::vector<float>& dest) const;

    /** For the editors: where it is now (LFO phase 0..1, sequencer step, envelope stage). */
    std::atomic<float> livePos { 0.0f };
    std::atomic<int> liveStage { 0 };

    int getNumber() const noexcept { return number; }

protected:
    void prepareImpl (double, int) override {}
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override {}
    void publish (float v, const ModContext&) noexcept;

private:
    const ModKind kind;
    const int number;
    juce::Colour colour;
    std::atomic<float> out { 0.0f };
    std::unique_ptr<std::atomic<float>[]> hist { new std::atomic<float>[historySize] };
    std::atomic<int> histWrite { 0 };
    double histAcc = 0;
};

//==============================================================================
class LfoMod : public Modulator
{
public:
    explicit LfoMod (int number);
    enum Params { pShape = 0, pSync, pRate, pPhase, pDepth, pPolarity, pRetrig, pSmooth };
    bool isBipolar() const noexcept override { return getChoice (pPolarity) == 0; }
    void tick (const ModContext&) noexcept override;
    void restart() noexcept override { phase = 0.0; }
    float lfoShape (double phase01) const override;     // -1..1, for drawing
    static double syncBeats (int choice);                // beats per cycle (0 = free)
    juce::String formatValue (int, float) const override;
    using Block::formatValue;

private:
    double phase = 0.0;
    float held = 0, prevHeld = 0, smoothed = 0;
    int lastCycle = -1;
    juce::Random rng;
    float shapeAt (double p) const noexcept;
};

class EnvMod : public Modulator
{
public:
    explicit EnvMod (int number);
    enum Params { pThreshold = 0, pAttack, pDecay, pSustain, pRelease, pDepth, pInvert };
    void tick (const ModContext&) noexcept override;
    void restart() noexcept override { level = 0; stage = 0; }
    enum Stage { Idle = 0, Attack, Decay, Sustain, Release };

private:
    float level = 0;
    int stage = Idle;
    bool gate = false;
};

class SeqMod : public Modulator
{
public:
    explicit SeqMod (int number);
    static constexpr int maxSteps = 16;
    enum Params { pSteps = 0, pSync, pRate, pGlide, pDepth, pPolarity, pRetrig, pStep1 };
    bool isBipolar() const noexcept override { return getChoice (pPolarity) == 1; }
    void tick (const ModContext&) noexcept override;
    void restart() noexcept override { pos = 0.0; }
    static double stepBeats (int choice);   // 0 = free
    int numSteps() const noexcept { return juce::jlimit (1, maxSteps, juce::roundToInt (get (pSteps))); }
    juce::String formatValue (int, float) const override;
    using Block::formatValue;

private:
    double pos = 0.0;
    float smoothed = 0;
};

class LevelMod : public Modulator
{
public:
    explicit LevelMod (int number);
    enum Params { pAttack = 0, pRelease, pFloor, pCeiling, pDepth, pInvert };
    void tick (const ModContext&) noexcept override;
    std::atomic<float> liveDb { -100.0f };

private:
    float env = 0;
};

class PitchMod : public Modulator
{
public:
    explicit PitchMod (int number);
    enum Params { pLow = 0, pHigh, pGlide, pDepth, pNoNote };
    void tick (const ModContext&) noexcept override;
    std::atomic<float> liveHz { 0.0f };

private:
    float smoothed = 0, target = 0;
};

//==============================================================================
/** A movement drawn by hand: 17 points over anything from a tenth of a second to ten minutes, or a number of
    bars; round and round, once, or there and back; running free or starting with each note. */
class PathMod : public Modulator
{
public:
    explicit PathMod (int number);
    static constexpr int points = 17;
    enum Params { pTime = 0, pSync, pMode, pTrigger, pDepth, pPoint1 };
    bool isBipolar() const noexcept override { return true; }
    void tick (const ModContext&) noexcept override;
    void restart() noexcept override { pos = 0; }
    /** -1..1 at x (0..1 along the path), smooth through the points. */
    float at (double x) const noexcept;
    static double syncBeats (int choice) noexcept;
    juce::String formatValue (int, float) const override;
    using Block::formatValue;

private:
    double pos = 0;
    int cycle = 0;
};

/** Never repeats: a strange attractor, slow or fast. */
class ChaosMod : public Modulator
{
public:
    explicit ChaosMod (int number);
    enum Params { pSpeed = 0, pWild, pDepth };
    bool isBipolar() const noexcept override { return true; }
    void tick (const ModContext&) noexcept override;

private:
    double x = 0.1, y = 0.0, z = 20.0;
    float out1 = 0;
};

/** What the hands are doing: velocity, mod wheel, pressure, which key, or a new random value for each note. */
class PlayingMod : public Modulator
{
public:
    PlayingMod (ModKind, int id);
    enum Params { pSmooth = 0, pDepth };
    bool isBipolar() const noexcept override { return getKind() == ModKind::Key || getKind() == ModKind::Random; }
    void tick (const ModContext&) noexcept override;

private:
    float now = 0, held = 0;
    juce::Random rng;
};

/** Another track, live: how loud it is, or a fall that starts again each time it hits. */
class TrackMod : public Modulator
{
public:
    explicit TrackMod (int number);
    enum Params { pReact = 0, pAttack, pRelease, pFloor, pCeiling, pDepth, pInvert };
    void tick (const ModContext&) noexcept override;
    void restart() noexcept override { env = fast = slow = hit = 0; }
    kin::Ear ear;       // (which track is the project's business, not the preset's: the engine keeps it)
    std::atomic<float> liveDb { -100.0f };

private:
    float env = 0, fast = 0, slow = 0, hit = 0;
    bool rising = false; int wait = 0;
};

//==============================================================================
/** The Play page: the pad that blends the layers (by hand, or following a drawn path), and eight macros that lean
    the whole sound one way or another without touching the knobs. All of it can be modulated like any block. */
class LayerBlock;
class MasterBlock;
class PlayBlock : public Block
{
public:
    PlayBlock();
    juce::String getName() const override { return "Play"; }
    juce::String getDetail() const override { return {}; }
    static constexpr int numMacros = 8, maxPath = 32;
    enum { pX = 0, pY, pFollow, pTime, pMode, pCount, pMacro1, pPathX1 = pMacro1 + numMacros, pPathY1 = pPathX1 + maxPath, numPlayParams = pPathY1 + maxPath };
    enum Macro { Bright, Bite, Attack, Tail, Dirt, Width, Space, Motion };
    static const char* macroTip (int);
    /** Where the drawn path is at x (0..1 along it). */
    juce::Point<float> pathPoint (double x) const noexcept;
    /** Where the puck is now, moved by the path and any modulation. */
    std::atomic<float> liveX { 0.5f }, liveY { 0.5f }, livePath { 0.0f };
    void tick (double seconds) noexcept;
    /** The layers' shares for a place on the pad (a corner each; fewer layers share the corners). */
    static std::array<float, 4> shares (float x, float y, int layers) noexcept;
    juce::String formatValue (int, float) const override;
    using Block::formatValue;

protected:
    void prepareImpl (double, int) override {}
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override {}

private:
    double pos = 0;
};

//==============================================================================
/** One knob moved by one source. amount: -1..1 of the knob's travel. */
struct ModRoute
{
    int source = 0;
    juce::String target;   // a block's id, or "mod:N" for another modulator
    int param = 0;
    float amount = 0.5f;
};

/** The modulation section: three LFOs, three envelopes, a step sequencer, the input level and
    the input pitch, routed to any block knob (or each other's knobs). Owned by the engine.
    Routes are edited on the message thread under the engine lock; the audio thread reads them
    under the same lock, so a block can never disappear under it. */
class ModMatrix
{
public:
    ModMatrix();

    static constexpr int numRigSources = 9;    // the guitar rig's: LFOs, envelopes, sequencer, level, pitch
    static constexpr int numSources = 20;      // and Synsmith's: three paths, chaos, velocity, wheel, pressure, key, random; and two other tracks
    static constexpr int firstPath = 9, chaosSource = 12, firstTrack = 18, numTracks = 2;
    /** The sources the guitar rig shows, in order. */
    static const std::vector<int>& rigSources();
    TrackMod& track (int i) const noexcept { return static_cast<TrackMod&> (*sources[(size_t) (firstTrack + i)]); }
    /** Does anything listen to another track? */
    bool hears() const noexcept { return track (0).ear.set() || track (1).ear.set(); }
    static constexpr int maxRoutes = 64, maxSlots = 320;
    /** The Play page's pad and macros; a route's target "play". */
    PlayBlock play;
    Modulator& source (int i) const noexcept { return *sources[(size_t) i]; }
    int indexOf (const Modulator*) const noexcept;
    static juce::String targetFor (int sourceIndex) { return "mod:" + juce::String (sourceIndex); }
    Modulator* sourceFromTarget (const juce::String&) const noexcept;

    std::vector<ModRoute> routes;   // edited under the engine lock (use the Engine's helpers)
    /** Change a route's depth while playing (no lock: the audio thread reads a copy). */
    void setAmount (int routeIndex, float amount) noexcept;

    void prepare (double sampleRate, int maxBlock);
    /** Audio thread, engine lock held: find this callback's targets. */
    void resolve (Node& root) noexcept;
    /** Audio thread: run the sources on this chunk of input and move the knobs. */
    void process (const float* input, int n, double ppqAtStart, const juce::MidiBuffer* midi = nullptr, int offset = 0, const std::array<const float*, 2>& heard = {}) noexcept;
    /** Should the engine tick the sources at all (routes, or the panel is watching)? */
    bool isActive() const noexcept { return hasRoutes.load() || watching.load() || notesDrive.load(); }
    /** Notes, not a guitar, drive the modulators (Synsmith). */
    std::atomic<bool> notesDrive { false };
    std::atomic<bool> watching { false };   // the MOD panel is open: keep the scopes moving
    std::atomic<bool> hasRoutes { false };
    void routesChanged() noexcept;         // call after editing routes (lock held)

    /** Message thread, ~30 times a second: the pitch tracker. */
    void analysePitch();
    std::atomic<float> pitchHz { 0.0f };

    /** Tempo: the host's when there is one, else this (saved with the preset). */
    std::atomic<float> bpm { 120.0f };
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool> pickedFlash { false };   // the UI's pick light

    juce::ValueTree toState() const;
    void fromState (const juce::ValueTree&);   // invalid tree: defaults
    void resetToDefaults();

    /** Routes into one knob, for drawing rings. */
    std::vector<const ModRoute*> routesTo (const juce::String& target, int param) const;
    /** How far (in knob travel) the sources could move a knob: lo..hi around 0. */
    juce::Range<float> reach (const juce::String& target, int param) const;

private:
    std::vector<std::unique_ptr<Modulator>> sources;
    double sampleRate = 48000.0;
    Tuner tuner;

    // pick detection
    float fastEnv = 0, slowEnv = 0;
    int refractory = 0;

    // resolved for this callback
    struct Slot { Block* block; int param; float sum; };
    std::array<Slot, maxSlots> slots {};
    int slotFor (Block*, int param) noexcept;
    // the macros' reach into the rig, and the layers the pad blends
    struct MacroHit { int slot, macro; float depth; };
    std::array<MacroHit, maxSlots> hits {};
    int numHits = 0, numLayers = 0;
    std::array<LayerBlock*, 4> layers {};
    MasterBlock* masterSection = nullptr;
    int heldKeys = 0;
    std::array<bool, 128> down {};
    float velNow = 0, wheelNow = 0, pressNow = 0, keyNow = 0.5f;
    std::array<int, maxRoutes> routeSlot {};
    int numSlots = 0, numResolved = 0;
    std::array<std::atomic<float>, maxRoutes> liveAmounts {};
    std::array<int, maxRoutes> resolvedIndex {};
    std::array<Modulator*, maxRoutes> resolvedSources {};
};

} // namespace rig
