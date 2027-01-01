#pragma once

#include "Portion.h"
#include "Common.h"

namespace rig
{
namespace kin { class Ear; }
enum class NodeType
{
    Chain, Split, Nam, Ir, Gate, Eq, Gain, Comp, Plugin,
    // built-in effects (v0.2)
    Limiter, Expander, Transient, Swell,
    Overdrive, Fuzz, Boost, Crusher,
    Wah, Chorus, Flanger, Phaser, Tremolo, Vibe, Rotary,
    Delay, Reverb, Pitch,
    // v0.4
    Tuner,
    // v0.11: a modulation source (lives in the MOD section, not in the rig)
    Modulator,
    // v0.12
    Distortion,
    // v0.13: a cabinet + microphone without an IR, and the bass preamps / drives
    Cab, BassDrive,
    // v0.14: a built-in tube amp; acoustic guitar and vocal tools
    Amp, AcousticBody, AcousticPre, VoiceStrip, DeEsser, PitchCorrect, Harmonizer,
    // v0.16: Synsmith's sound sources (they play MIDI notes)
    Synth, Sampler,
    // v0.20: meters and scopes (pass the sound through untouched)
    Analyzer,
    // v0.23: the component-level tube amp
    TubeAmp,
    // v0.25: sends and returns, anywhere in the rig
    Send, Return,
    // v0.26: scoring sound design (Synsmith): the crushed parallel copy, and rhythmic motion
    Punish, Motion,
    // v0.34: a Synsmith layer (one wavetable or modelled oscillator and everything it needs)
    Layer,
    // v0.40: a modelled object that rings to what goes through it
    Object,
    // v0.35: Synsmith's master section, and the grain cloud as an effect
    Master, Cloud,
    // v0.43: wide and thick without a reverb
    Dimension,
    // v0.44: a chord held for ever, and one sound shaped by another
    Hold, Ghost,
    // v0.30: Synsmith's synthesis engines (FM, additive, physical models...) in one block
    Engine
};

juce::String nodeTypeToString (NodeType);
/** The built-in effects, grouped as in the + menu and the library. */
const std::vector<std::pair<juce::String, std::vector<NodeType>>>& builtInGroups();
/** Synsmith's sound sources (Synth, Sampler): only offered when the engine plays notes. */
const std::vector<NodeType>& sourceTypes();
juce::String builtInMenuName (NodeType);    // "Delay (digital / tape / ping-pong / dual)"
juce::String builtInShortName (NodeType);   // "Delay"
juce::String builtInBlurb (NodeType);       // one line on what it does
NodeType nodeTypeFromString (const juce::String&);

/** Families used for colour coding, library grouping and the add menu. */
enum class Category { Dynamics = 0, Drive, Amp, Cab, Eq, Filter, Modulation, Delay, Reverb, Pitch, Utility, Routing, Other, Source };
juce::String categoryName (Category);
juce::Colour categoryColour (Category);
Category categoryForBuiltIn (NodeType);
/** Best guess from a plug-in's declared category and its name. */
Category categoriseDescription (const juce::PluginDescription&);

//==============================================================================
/** Pre/post taps of the selected block, read by the UI's spectrum display. */
class AnalyzerTap
{
public:
    static constexpr int size = 16384;
    void push (bool post, const juce::AudioBuffer<float>& b, int n) noexcept;
    int read (bool post, float* dest, int max);    // newest samples, message thread
    void reset() { pre.fifo.reset(); post.fifo.reset(); }

private:
    struct Stream
    {
        juce::AbstractFifo fifo { size };
        std::vector<float> data = std::vector<float> ((size_t) size, 0.0f);
    };
    Stream pre, post;
};

//==============================================================================
/** The guitar as it came into the rig, for the stretch of audio being processed right now
    (a gate later in the chain can be keyed from it). Set by the engine on the audio thread. */
struct RigKey
{
    static inline thread_local const float* data = nullptr;
    static inline thread_local int length = 0;
};

/** The rig's send / return buses: a Send copies its signal to a bus, a Return anywhere else in the rig
    (another path of a split, another amp's power section...) picks it up. Set up by the Engine around
    each chunk; audio thread only. A Return played before its Send (earlier in the rig) hears the
    previous chunk's audio. */
struct RigBuses
{
    static constexpr int numBuses = 4;
    struct Bus { juce::AudioBuffer<float> audio; int len = 0; juce::uint64 cycle = 0; };
    std::array<Bus, numBuses> bus;
    std::array<std::vector<float>, 2> heard;    // Track A and Track B: other tracks, live (the engine fills them each chunk)
    std::array<std::vector<float>, 4> layers;   // Synsmith's layers, for the ones they modulate (a layer earlier in the split: this chunk; later: the last one)
    /** Synsmith's rhythms, where they can follow each other (the layers', then the master's), and what the master page says
        about playing: it holds for every layer. */
    struct Pattern { bool set = false, fromKey = false; int rate = 8, steps = 16; float swing = 0, chance = 1; float level[16] {}, pitch[16] {}; };
    std::array<Pattern, 5> patterns {};
    struct Playing { int mode = -1; float glide = 0, analog = 0, tune = 0; int unison = 1; float detune = 0, down = 0, up = 0; } playing;     // (what the master adds to every layer)
    float hand = 0;                             // a bend from somebody's hands (semitones): every layer follows it
    juce::uint64 cycle = 1;
    void prepare (int maxBlock) { for (auto& b : bus) { b.audio.setSize (2, maxBlock, false, true, false); b.audio.clear(); b.len = 0; b.cycle = 0; } for (auto& l : layers) l.assign ((size_t) maxBlock, 0.0f); for (auto& h : heard) h.assign ((size_t) maxBlock, 0.0f); }
    static inline thread_local RigBuses* current = nullptr;
};

/** The audio interface's own channels during this callback, for split paths that take their own
    input (a second guitar, a bass, a mic) or send to their own output (a DAW's extra outs).
    Set by the Engine around each chunk; audio thread only. */
struct RigIo
{
    static constexpr int maxChannels = 8;
    static inline thread_local const float* const* inputs = nullptr;   // every input channel, untouched
    static inline thread_local int numInputs = 0;
    static inline thread_local float* const* outputs = nullptr;        // the extra outputs: [0] is "Out 3", [1] "Out 4"...
    static inline thread_local int numOutputs = 0;
    static inline thread_local int offset = 0;                         // where the current chunk starts
    static inline thread_local double bpm = 0.0;                       // the host's tempo, else the rig's own (0: unknown)
    static inline thread_local double ppq = -1.0;                      // the host's position at the chunk's start (beats; -1: stopped)
    static inline thread_local bool recording = false;                 // what plays here is being recorded (a Hold writes down its presses)
};

/** Foot pedals and switches, as controller values, for effects with something to press. An instrument's own MIDI is heard
    anyway (RigMidi); a host that knows better (Tracksmith: a pedal is for the guitar's track too) leaves them here. */
struct RigFeet
{
    static inline std::array<std::atomic<int>, 128> value {};
    static void moved (int cc, int v) noexcept { if (cc >= 0 && cc < 128) value[(size_t) cc].store (v, std::memory_order_relaxed); }
    /** A switch rather than a wheel, a volume or a sweep. */
    static bool isSwitch (int cc) noexcept { return (cc >= 64 && cc <= 69) || (cc >= 80 && cc <= 95) || (cc >= 102 && cc <= 119); }
};

/** A split path's input: 0 the signal arriving at the split; 1..8 one input channel (mono);
    9..12 a stereo pair (1+2, 3+4, 5+6, 7+8). */
juce::StringArray pathInputNames();
/** A split path's output: 0 back into the rig; 1..3 only to Out 3/4, 5/6, 7/8; 4..6 both. */
juce::StringArray pathOutputNames();

//==============================================================================
/** Anything that processes a stereo buffer in place. Owned by a Chain or Split.
    Structure is only mutated on the message thread while holding the engine lock;
    parameters are atomics so the UI, scenes and MIDI can touch them freely. */
class Node
{
public:
    explicit Node (NodeType t) : type (t) {}
    virtual ~Node() = default;

    NodeType getType() const noexcept { return type; }
    virtual Category getCategory() const { return categoryForBuiltIn (type); }

    virtual juce::String getName() const = 0;
    virtual juce::String getDetail() const { return {}; }

    void prepare (double sampleRate, int maxBlockSize);
    void process (juce::AudioBuffer<float>& buffer, int numSamples) noexcept;

    virtual int getLatency() const noexcept { return 0; }

    virtual juce::ValueTree toState() const;
    virtual void fromState (const juce::ValueTree&);

    /** Set by the engine, not the user: e.g. a cab IR after an amp model that already
        includes a cab. Processed like bypass, but kept apart from it so scenes don't change. */
    std::atomic<bool> autoSkipped { false };
    juce::String id = juce::Uuid().toString();
    std::atomic<bool> bypassed { false };

    /** Gain compensation, like normalising each block: while you play it measures
        loudness in vs out, then holds one fixed make-up gain. It re-learns only after
        the block's settings change (or on request), so it never pumps with dynamics. */
    std::atomic<bool> autoGain { false };
    std::atomic<float> autoGainDb { 0.0f };          // the held compensation
    std::atomic<float> autoGainProgress { 1.0f };    // 0..1 while learning
    std::atomic<bool> relearn { false };             // ask the audio thread to measure again
    void requestRelearn() noexcept { autoGainProgress.store (0.0f); relearn.store (true); }

    /** Bumped whenever the block's sound is edited; drives gain-compensation re-learning. */
    std::atomic<juce::uint32> editCount { 0 };
    void touched() noexcept { editCount.fetch_add (1, std::memory_order_relaxed); }
    /** Call after restoring state: the stored compensation already matches these settings. */
    void syncEdits() noexcept { learnedEdit.store (editCount.load()); }

    /** Locked blocks are kept when the rig is randomised. */
    std::atomic<bool> locked { false };

    /** Dry / wet for any block, 0..100 % (the panel's Mix where the block has no mix of its own). */
    std::atomic<float> mixPct { 100.0f };

    /** The part of the sound it works on (Portion.h); the rest goes past it untouched. rangePart: 0 all, 1 the hits, 2 what rings. */
    std::atomic<bool> rangeOn { false };
    std::atomic<float> rangeLo { 200.0f }, rangeHi { 6000.0f };
    std::atomic<int> rangePart { 0 };
    std::atomic<bool> rangeOnly { false };      // only its part is heard, while the panel asks (never saved)
    /** "320 Hz - 6.5 kHz, hits"; empty when it works on everything. */
    juce::String rangeText() const;

    /** How long it can go on by itself after the last sound went in (seconds): silent that long, in and out, it rests, and costs
        next to nothing until something comes. Negative: it never rests. */
    virtual float restsAfter() const noexcept { return -1.0f; }
    bool isResting() const noexcept { return resting.load (std::memory_order_relaxed); }

    /** The preset last applied to it (factory or yours), shown on its panel; empty: edited / none. */
    juce::String presetName;
    bool panelFolded = false;   // its effect panel is folded (the UI remembers it while the rig lives)

    /** Level trims around the block (the handles on the panel's IN / OUT meters), in dB. */
    std::atomic<float> inTrimDb { 0.0f }, outTrimDb { 0.0f };
    /** Peak levels in and out of the block since the UI last took them (linear). */
    std::atomic<float> peakIn { 0.0f }, peakOut { 0.0f };
    /** The level leaving the block right now (linear peak, falling back over ~0.3 s): the signal
        line on its card. Written by the audio thread, only read by the UI. */
    std::atomic<float> flow { 0.0f };

    std::atomic<AnalyzerTap*> tap { nullptr };

    double getSampleRate() const noexcept { return sampleRate; }

protected:
    virtual void prepareImpl (double sampleRate, int maxBlockSize) = 0;
    virtual void processImpl (juce::AudioBuffer<float>& buffer, int numSamples) noexcept = 0;
    /** Right after processImpl (a modelled block's colouring). */
    virtual void afterProcess (juce::AudioBuffer<float>&, int) noexcept {}

    double sampleRate = 48000.0;
    int maxBlock = 512;

private:
    const NodeType type;
    juce::AudioBuffer<float> dry;
    Portion portion; int silentFor = 0; std::atomic<bool> resting { false };
    juce::SmoothedValue<float> wetGain, compGain, inTrim, outTrim, mixGain;
    std::atomic<juce::uint32> learnedEdit { 0 };
    double accIn = 0, accOut = 0;
    int accSamples = 0;
    bool learningNow = false;
};

//==============================================================================
/** Series list of nodes. */
class Chain : public Node
{
public:
    Chain() : Node (NodeType::Chain) {}

    juce::String getName() const override { return "Chain"; }
    int getLatency() const noexcept override;

    juce::ValueTree toState() const override;

    std::vector<std::unique_ptr<Node>> nodes;

protected:
    void prepareImpl (double sr, int block) override;
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override;
};

//==============================================================================
/** Parameter description for built-in blocks; the inspector builds its controls from these. */
struct ParamSpec
{
    juce::String id, name;
    float min = 0, max = 1, def = 0;
    juce::String unit;
    bool toggle = false;
    bool hasCentre = false;
    float centre = 0;          // value shown at mid-knob (log-ish feel for Hz / ms)
    int decimals = 1;
    juce::StringArray choices; // non-empty: a selector (value = index)

    // randomiser hints: a musical range, or never randomised (levels, outputs)
    bool hasRand = false, noRand = false;
    float randMin = 0, randMax = 1;

    ParamSpec& mid (float c)   { hasCentre = true; centre = c; return *this; }
    ParamSpec& dec (int d)     { decimals = d; return *this; }
    ParamSpec& rand (float lo, float hi) { hasRand = true; randMin = lo; randMax = hi; return *this; }
    ParamSpec& fixed()         { noRand = true; return *this; }

    bool isChoice() const noexcept { return ! choices.isEmpty(); }
    bool isDb() const noexcept { return unit == "dB"; }

    /** Knob position 0..1 <-> value, using the same skew as the inspector's knobs. */
    float toProportion (float v) const noexcept;
    float fromProportion (float p) const noexcept;
};

inline ParamSpec P (const juce::String& id, const juce::String& name, float mn, float mx, float def, const juce::String& unit = {})
{
    ParamSpec s;
    s.id = id; s.name = name; s.min = mn; s.max = mx; s.def = def; s.unit = unit;
    s.decimals = unit == "Hz" || unit == "ms" || unit == "%" ? 0 : 1;
    return s;
}

inline ParamSpec Toggle (const juce::String& id, const juce::String& name, bool def)
{
    auto s = P (id, name, 0.0f, 1.0f, def ? 1.0f : 0.0f);
    s.toggle = true;
    return s;
}

inline ParamSpec Choice (const juce::String& id, const juce::String& name, const juce::StringArray& options, int def = 0)
{
    auto s = P (id, name, 0.0f, (float) juce::jmax (0, options.size() - 1), (float) def);
    s.choices = options;
    s.decimals = 0;
    return s;
}

//==============================================================================
/** The sound of a modelled unit beyond its knob settings: its bandwidth and its grit. */
struct FxCharacter
{
    float darkHz = 0.0f;   // a low-pass on the output (BBD chips, old circuits), 0 = none
    float drive = 0.0f;    // 0..1 gentle saturation (tube stages, hot preamps)
};

/** A famous unit a built-in block can be: the knob settings it starts from, the knobs it
    actually has (and what it calls them), and its character. Model 0 of every list is
    "Studio": the block with every control, uncoloured. */
struct FxModel
{
    juce::String name, maker, year, blurb;
    juce::String aka;   // the unit that inspired it: for finding it by, never shown
    std::vector<std::pair<juce::String, float>> stock;              // knob settings it starts with
    juce::StringArray hide;                                         // parameters the real unit doesn't have
    std::vector<std::pair<juce::String, juce::String>> labels;      // what the real unit calls them
    FxCharacter c;
    juce::String title() const { return maker.isEmpty() ? name : maker + " " + name; }
};

/** The models of a block type (empty: not modelled this way). In FxModels.cpp. */
const std::vector<FxModel>& fxModelsFor (NodeType);

/** Level calibration (Calibration.cpp, measured by RigsmithTests --calibrate): the trim that makes
    a block at its stock settings come out at a sensible level against bypass with a real guitar
    signal - drives a few dB up, modulation and dynamics about level. model 0 is "Studio". */
float fxTrimDb (NodeType, int model);
float pedalTrimDb (NodeType, int model, int voice);

//==============================================================================
/** How a block's display draws what its knobs are doing. */
enum class Visual { None, Spectrum, Response, Dynamics, Shaper, Lfo, Delay, Reverb, Envelope, Tuner, Gate, Modulator, Cab, Wavetable, Sample, Analyzer, Steps };

/** Note lengths an echo can have, shortest first, and what each is in beats. */
const juce::StringArray& echoNotes();
double echoNoteBeats (int note) noexcept;
/** The note nearest a time at a tempo. */
int nearestEchoNote (double ms, double bpm = 120.0) noexcept;

struct DelayTap { float timeSec, gain; float side; };   // side: -1 left, 0 centre, 1 right

class Block : public Node
{
public:
    Block (NodeType t, std::vector<ParamSpec> specs);

    const std::vector<ParamSpec>& getSpecs() const noexcept { return specs; }
    int numParams() const noexcept { return (int) specs.size(); }
    /** The value the sound uses: the knob, moved by any modulation routed to it. */
    float get (int i) const noexcept { return effective[(size_t) i].load (std::memory_order_relaxed); }
    float get (const char* pid) const noexcept { return get (indexOf (pid)); }
    int getChoice (int i) const noexcept { return juce::roundToInt (get (i)); }
    /** Where the knob is (what's saved, shown and randomised), whatever modulation is doing. */
    float getBase (int i) const noexcept { return values[(size_t) i].load (std::memory_order_relaxed); }
    void set (int i, float v) noexcept
    {
        const float c = juce::jlimit (specs[(size_t) i].min, specs[(size_t) i].max, v);
        if (values[(size_t) i].exchange (c) != c) touched();
        if (! modulated[(size_t) i].load (std::memory_order_relaxed)) effective[(size_t) i].store (c, std::memory_order_relaxed);
    }

    /** Audio thread: the knob moved by `offset` (in knob travel, -1..1) for now. */
    void modulate (int i, float offset) noexcept;
    /** Back to the knob (a route was removed). */
    void unmodulate (int i) noexcept;
    bool isModulated (int i) const noexcept { return modulated[(size_t) i].load (std::memory_order_relaxed); }
    int indexOf (const juce::String& pid) const;
    /** What it is, more exactly than its type: its model ("EMT 140 Plate", "Ibanez Tube Screamer"), or for the
        Studio model its type or mode ("Plate", "Tape"). Read from these values where given (a preset's), else its own. */
    juce::String modelLabel (const std::vector<std::pair<juce::String, float>>* values = nullptr) const;
    /** The effect panel's title: "Reverb - Plate", "Overdrive - Ibanez Tube Screamer", "Compressor". */
    juce::String panelTitle() const;
    juce::String formatValue (int i) const;
    /** The knob the Space / Dirt macros move: mix, or drive (-1: none). Found once. */
    int spaceKnob() const noexcept { return keyKnobs[0]; }
    int dirtKnob() const noexcept { return keyKnobs[1]; }
    virtual juce::String formatValue (int i, float v) const;
    /** Which parameters the panel shows as knobs, in order (empty: all of them, as declared). */
    virtual std::vector<int> panelOrder() const { return fxModels != nullptr ? modelPanel ({}) : std::vector<int>(); }
    /** Big blocks (Synsmith's Synth) lay their controls out in titled groups: (title, parameters). */
    virtual std::vector<std::pair<juce::String, std::vector<int>>> panelGroups() const { return {}; }
    /** The knobs its card shows (empty: the panel's first few). */
    virtual std::vector<int> cardParams() const { return {}; }
    /** What a knob is called right now (a pedal model may call Drive "Sustain" or "Distortion"). */
    virtual juce::String getParamName (int i) const;
    /** A choice's options right now (a model's own switch positions). */
    virtual juce::StringArray getChoiceNames (int i) const { return specs[(size_t) i].choices; }
    /** Other names a choice is known by (a model's inspiration), for finding it by words; never shown. */
    virtual juce::StringArray getChoiceAliases (int i) const
    {
        juce::StringArray a;
        if (i == modelParam && fxModels != nullptr) for (auto& m : *fxModels) a.add (m.aka);
        return a;
    }
    /** Headings to show in a long selector's list: (first choice index, heading). */
    virtual std::vector<std::pair<int, juce::String>> getChoiceSections (int) const { return {}; }
    /** Message thread: a choice was picked on the panel (a wah model sets its sweep, say). */
    virtual void onChoiceChanged (int param);

    //--- famous-unit models (FxModels.cpp): a "Model" choice added to the block's own params ---
    bool hasModels() const noexcept { return fxModels != nullptr; }
    int getModelParam() const noexcept { return modelParam; }
    /** The current model (null: not modelled, or model 0 "Studio"). */
    const FxModel* currentModel() const noexcept;
    /** "Boss CE-2", or empty. */
    juce::String getModelTitle() const;
    juce::String getModelBlurb() const;
    /** The model's knob settings (picking a model on the panel does this). */
    void applyModelStock();
    /** A panel order with the model selector first and the unit's missing knobs left out. */
    std::vector<int> modelPanel (std::vector<int> order) const;

    juce::ValueTree toState() const override;
    void fromState (const juce::ValueTree&) override;
    float restsAfter() const noexcept override;
    /** What it listens to, for an effect that hears another track (Ghost): the panel has a menu for it. */
    virtual kin::Ear* hears() noexcept { return nullptr; }

    /** amount 1 = a fresh musical setting, small amounts = a subtle mutation of the current one. */
    virtual void randomise (juce::Random&, float amount);

    //--- Visuals (message thread; computed from current parameter values) -----
    virtual Visual getVisual() const { return Visual::Spectrum; }
    virtual float responseDb (double /*hz*/) const { return 0.0f; }
    virtual float transferDb (float inDb) const { return inDb; }
    virtual float shape (float x) const { return x; }
    virtual float lfoShape (double /*phase01*/) const { return 0.0f; }
    virtual double lfoPhase() const { return livePhase.load(); }
    virtual float lfoRate() const { return 1.0f; }
    virtual float lfoDepth() const { return 1.0f; }
    virtual void getTaps (std::vector<DelayTap>&) const {}
    virtual void getDecay (float& predelayMs, float& rt60, float& damping, float& size) const
    {
        predelayMs = 0; rt60 = 1; damping = 0.5f; size = 0.5f;
    }
    /** Optional moving marker for Response visuals (e.g. a wah's current frequency). */
    virtual float liveFrequency() const { return 0.0f; }

    /** Level-calibrated (see fxTrimDb). Blocks from rigs saved before 0.13 keep the level they were
        saved with until a model or preset is picked on them. */
    std::atomic<bool> calibrated { true };

    // live meters written by the audio thread
    std::atomic<float> meterIn { -100.0f }, meterOut { -100.0f }, meterGr { 0.0f };
    std::atomic<double> livePhase { 0.0 };

protected:
    void updateMeters (float inPeak, float outPeak, float grDb) noexcept;

    std::vector<ParamSpec> specs;
    std::unique_ptr<std::atomic<float>[]> values, effective;
    std::unique_ptr<std::atomic<bool>[]> modulated;
    int keyKnobs[2] { -1, -1 };
    const std::vector<FxModel>* fxModels = nullptr;
    int modelParam = -1;
    // the model's colour, on the audio thread
    void afterProcess (juce::AudioBuffer<float>&, int) noexcept override;
    Biquad charLp;
    int charModel = -1;
    double charRate = 0.0;
    FxCharacter charNow;
    float charTrim = 1.0f;
    bool charCal = true;
};

//==============================================================================
enum class SplitMode { Split = 0, Parallel, Crossover, Stereo, Compare };
juce::String splitModeName (SplitMode);

/** Sends one signal down several Chains and mixes them back together.
    Branches can contain further Splits, so arbitrary trees are possible. */
class Split : public Node
{
public:
    struct Branch
    {
        Branch();
        std::unique_ptr<Chain> chain;
        std::atomic<float> level { 1.0f };   // 0..1 (shown as %)
        std::atomic<float> pan { 0.0f };     // -1..1
        std::atomic<bool> mute { false }, phase { false }, solo { false };   // solo: only the paths that have it are heard
        std::atomic<int> input { 0 }, output { 0 };   // see pathInputNames / pathOutputNames

        // audio-thread state
        juce::AudioBuffer<float> buffer;
        juce::SmoothedValue<float> gainL, gainR;
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> delay { 1 };
        juce::dsp::LinkwitzRileyFilter<float> xA, xB;
        int compensation = 0;
        double power = 0;                              // Compare: this path's loudness (mean square, slow)
        std::atomic<float> matchDb { 0.0f };           // Compare: the trim that matches it to path A

        void prepare (double sr, int maxBlock);
    };

    Split();

    juce::String getName() const override { return "Split"; }
    juce::String getDetail() const override;
    int getLatency() const noexcept override;

    juce::ValueTree toState() const override;
    void fromState (const juce::ValueTree&) override;

    std::unique_ptr<Branch> makeBranch() const;

    /** In Split mode the levels always sum to 100%: moving one rebalances the rest. */
    void setLevel (int branch, float level, bool linked);
    void setMode (SplitMode m);
    SplitMode getMode() const noexcept { return (SplitMode) mode.load(); }

    std::vector<std::unique_ptr<Branch>> branches;
    std::atomic<int> mode { (int) SplitMode::Split };
    std::atomic<float> xoverLow { 250.0f }, xoverHigh { 2500.0f };
    std::atomic<bool> autoGainSum { true };

    //--- Compare (A/B): every path runs, one is heard, all at the same loudness ---
    std::atomic<int> listen { 0 };
    std::atomic<bool> matchLevels { true };
    /** A blind test: the paths are heard as X, Y... in a shuffled order until revealed. */
    std::atomic<bool> blind { false };
    std::array<int, 8> blindOrder {};
    void startBlind();
    /** Which path a blind letter is (the path itself when not blind). */
    int pathOfLetter (int letter) const noexcept { return blind.load() ? blindOrder[(size_t) juce::jlimit (0, 7, letter)] : letter; }

protected:
    void prepareImpl (double sr, int block) override;
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override;

private:
    juce::AudioBuffer<float> input, mix;
};

//==============================================================================
void visitNodes (Node& root, const std::function<void (Node&)>& fn);

} // namespace rig
