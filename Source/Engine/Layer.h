#pragma once

#include "Synth.h"
#include "Model.h"
#include "Rhythm.h"
#include "Dirt.h"
#include "Recording.h"
#include "Wide.h"

namespace rig
{
/** One layer of a Synsmith sound: one oscillator - a wavetable, a modelled object (Model.h) or a recording (Recording.h) - and everything
    that belongs to it, in three groups that are the three things a sound has:

      timbre     the wave (position, bend, fold, harmonics, unison...) or the object (size, material, strike...)
                 or the recording (how it is played: whole, looped, stretched, in grains, in slices)
      amplitude  its loudness: an ADSR, punch, a pulse in time, width and place
      frequency  the filter with its own ADSR, tuning, drift, and the range of frequencies the layer keeps

    and a rhythm (Rhythm.h) that chops it or plays its keys again on every step. It can be driven by another layer:
    phase modulation for a wave, the thing that sets it ringing for a model. */
class LayerBlock : public NoteBlock
{
public:
    LayerBlock();
    juce::String getName() const override { return "Layer"; }
    juce::String getDetail() const override { return isModel() ? own() != nullptr ? own()->name : ModelVoice::kindNames()[getChoice (pKind)] : isSample() ? sampleName() : waveName(); }
    Visual getVisual() const override { return Visual::Wavetable; }
    std::vector<int> cardParams() const override { return { pPos, pFCut, pAAtk, pARel }; }

    enum
    {
        pSource,                                                             // Wave / Model / Sample
        pPos, pBendW, pFold, pHarm, pUni, pDet, pSpread, pNoise,             // the wave
        pPathA, pPathB, pPathC, pPathD, pPathTime, pPathMode,                // the path a note takes across it
        pKind, pMorph, pSize, pMat, pStiff, pRing, pBody, pForce, pRough, pChaos,   // the object
        pExciter, pPlace, pEarL, pEarR,
        pAAtk, pADec, pASus, pARel, pAVel, pPan, pWidth, pPunch, pCurve,                       // loudness
        pFType, pFCut, pFRes, pFDrive, pDirt, pFEnv, pFKey, pEAtk, pEDec, pESus, pERel,               // the filter
        pTune, pDrift, pLow, pHigh,
        pModBy, pModAmt,
        pVVoices, pVMode, pVGlide, pVBend, pVLevel,
        pRhythm,
        // the recording (after the rhythm, so everything before keeps its number)
        pSMode = pRhythm + RhythmIds::count, pSStart, pSEnd, pSPos, pSGrain, pSScatter, pSDensity, pSSpeed, pSRev, pSWave, pSKeys,
        pOctDown, pOctUp,                                                    // the same an octave below, and above
        numLayerParams
    };
    enum SampleMode { Whole, Looped, Stretched, Grains, Slices };
    bool isModel() const noexcept { return getChoice (pSource) == 1; }
    bool isSample() const noexcept { return getChoice (pSource) == 2; }

    /** The recording: a file's path. When it can't be found the layer keeps its name (and stays silent). */
    bool loadSample (const juce::String& path, juce::String& error);
    /** Loads one, and plays it the way its kind asks for: a hit whole, a loop stretched to the song (without the tail after its
        last bar), a note looped. */
    bool useSample (const juce::String& path, juce::String& error);
    juce::String samplePath() const { return sampleIs; }
    juce::String sampleName() const;
    const Recording* recording() const noexcept { return tape.load(); }
    /** The part of it that plays, 0..1. */
    std::pair<float, float> region() const noexcept { const float a = get (pSStart) * 0.01f, b = get (pSEnd) * 0.01f; return { juce::jmin (a, b), juce::jmax (juce::jmin (a, b) + 0.002f, juce::jmax (a, b)) }; }

    /** The wave: "Category/Name" from the banks, "Basic shapes/Name", a file's path, a drawing ("draw:...") or a cut ("cut:..."). */
    bool loadWave (const juce::String& ref, juce::String& error);
    juce::String waveRef() const { return waveIs; }
    /** An object of your own (Own.h) in place of the kind, as its line of text; "" for the built-in ones again. */
    bool loadOwn (const juce::String& line) { const auto* o = line.isEmpty() ? nullptr : OwnObject::find (line); ownIs = o != nullptr ? line : juce::String(); ownNow.store (o); touched(); return o != nullptr || line.isEmpty(); }
    juce::String ownRef() const { return ownIs; }
    const OwnObject* own() const noexcept { return ownNow.load (std::memory_order_relaxed); }
    /** Loads it and sets the knobs to how it was: struck, as big as it is, ringing as long. */
    bool useOwn (const juce::String& line);
    juce::String waveName() const;
    const Wavetable* wave() const noexcept { return table.load(); }
    /** Every wave there is, by category, in the browser's order. */
    struct WaveInfo { juce::String category, name, ref; };
    static const std::vector<WaveInfo>& waves();
    static std::shared_ptr<const Wavetable> findWave (const juce::String& ref, juce::String& error);
    /** A hand-drawn cycle (any number of points, -1..1) as a reference. */
    static juce::String drawnRef (const std::vector<float>& cycle);
    /** A wave made out of another sound, as a reference that carries it whole: some moments of the sound, each the
        strength of its harmonics (any scale). The harmonics' phases are the same in every frame, so moving through the
        moments is smooth. */
    static juce::String cutRef (const juce::String& name, const std::vector<std::vector<float>>& moments);

    ModelVoice::Settings modelSettings() const noexcept;
    /** Where a note is on its path after t seconds (0..1 across the table). */
    float pathAt (double seconds) const noexcept;

    // for the display: the newest note
    std::atomic<float> liveTime { -1.0f }, liveRelease { -1.0f }, livePos { 0.0f }, liveCut { 0.0f }, liveOut { 0.0f };
    /** The pad's share of this layer (Play page): multiplies its level. */
    std::atomic<float> blend { 1.0f };
    /** Which layer it is (0..3), set by the engine: where it leaves its sound for the others. */
    std::atomic<int> slot { 0 };
    std::atomic<int> liveStep { -1 };       // the rhythm's, for the display
    std::atomic<float> bpmIfFree { 120.0f };

    juce::ValueTree toState() const override;
    void fromState (const juce::ValueTree&) override;
    using Block::formatValue;
    juce::String formatValue (int i, float v) const override;
    void randomise (juce::Random&, float amount) override;

protected:
    void prepareImpl (double sr, int maxBlockSize) override;
    void startVoice (Voice&, bool fresh) noexcept override;
    void renderVoice (Voice&, int index, float* l, float* r, int n) noexcept override;
    void beginChunk() noexcept override;
    void output (juce::AudioBuffer<float>&, int n) noexcept override;
    void keyDown (int note, float vel) noexcept override;
    void keyUp (int note) noexcept override;
    void allUp() noexcept override { numKeys = numStruck = 0; }
    void stretch (int from, int n) noexcept override;
    int voiceMode() const noexcept override { return playing.mode >= 0 ? playing.mode : getChoice (pVMode); }
    float glideMs() const noexcept override { return playing.glide > 0.5f ? playing.glide : get (pVGlide); }
    float driveNow() const noexcept override { return getChoice (pDirt) == 0 ? get (pFDrive) * 0.01f : 0.0f; }
    float cutoffLean (int i) const noexcept override { return analog * analog * 0.5f * lv[(size_t) i].lean + analog * 0.12f * lv[(size_t) i].pitchDrift; }
    float timeLean (int i) const noexcept override { return 1.0f + analog * 0.22f * lv[(size_t) i].lean2; }

private:
    struct LVoice
    {
        std::array<double, 8> ph {};
        std::array<float, 8> wander {}, wanderTo {};
        float pitchDrift = 0, pitchTo = 0, cutDrift = 0;
        int driftLeft = 0;
        double t = 0;
        float releasedAt = -1.0f;
        juce::uint32 seed = 1;
        float lean = 0, lean2 = 0;        // how this voice differs from the others, always
        Dirt dirt[2];
        ModelVoice model;
        float n1 = 0;
        // a recording: where it has got to, in its samples, and the grains sounding
        struct Grain { double pos = 0; float inc = 1; int age = 0, len = 0; float l = 1, r = 1; };
        std::array<Grain, 40> grains;
        double at = 0, until = 0, wavePh = 0;
        int from = 0, to = 0, last = -1;          // the slice; the grain before (Stretched)
        float fade = 1; bool over = false, back = false;
        float rnd() noexcept { seed = seed * 1664525u + 1013904223u; return (float) (int) seed * (1.0f / 2147483648.0f); }
    };
    std::array<LVoice, maxVoices> lv;
    std::array<LVoice, maxVoices * 2> octave;        // the notes an octave below, then above
    std::array<bool, maxVoices * 2> octaveOn {};
    float octaveLevel (bool up) const noexcept;
    void renderSource (LVoice&, int octaves, double note, float* l, float* r, int n) noexcept;
    Crowd crowd; bool crowded = false;
    std::atomic<const Wavetable*> table { nullptr };
    std::vector<std::shared_ptr<const Wavetable>> keep;
    juce::String waveIs;
    juce::String ownIs; std::atomic<const OwnObject*> ownNow { nullptr };
    std::atomic<const Recording*> tape { nullptr };
    std::vector<std::shared_ptr<const Recording>> tapes;
    juce::String sampleIs;
    void startTape (LVoice&, int note) noexcept;
    void renderTape (LVoice&, double note, double hz, int octaves, float* l, float* r, int n) noexcept;
    ModelVoice::Settings ms;
    const float* drive = nullptr;     // the layer that modulates this one, this chunk
    int driveLen = 0;
    juce::uint32 notes = 1;
    // the rhythm
    RhythmPlayer rhythm;
    RigBuses::Playing playing; float hand = 0;
    float analog = 0, stepPitch = 0;
    struct Key { int note; float vel; };
    std::array<Key, 24> keys {}; int numKeys = 0;             // held down now
    std::array<int, 24> struck {}; int numStruck = 0;         // what the last step played
    bool wasStriking = false;
    void letGo() noexcept;
    void strikeStep (const RhythmPlayer::Now&) noexcept;
    // after the voices
    keys::Svf hp[2][2], lp[2][2];
    float gainL = 0, gainR = 0;
    void doRange (float* l, float* r, int n) noexcept;
};
} // namespace rig
