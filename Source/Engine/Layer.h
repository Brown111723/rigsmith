#pragma once

#include "Synth.h"
#include "Model.h"
#include "Rhythm.h"
#include "Dirt.h"

namespace rig
{
/** One layer of a Synsmith sound: one oscillator - a wavetable, or a modelled object (Model.h) - and everything
    that belongs to it, in three groups that are the three things a sound has:

      timbre     the wave (position, bend, fold, harmonics, unison...) or the object (size, material, strike...)
      amplitude  its loudness: an ADSR, punch, a pulse in time, width and place
      frequency  the filter with its own ADSR, tuning, drift, and the range of frequencies the layer keeps

    and a rhythm (Rhythm.h) that chops it or plays its keys again on every step. It can be driven by another layer:
    phase modulation for a wave, the thing that sets it ringing for a model. */
class LayerBlock : public NoteBlock
{
public:
    LayerBlock();
    juce::String getName() const override { return "Layer"; }
    juce::String getDetail() const override { return isModel() ? ModelVoice::kindNames()[getChoice (pKind)] : waveName(); }
    Visual getVisual() const override { return Visual::Wavetable; }
    std::vector<int> cardParams() const override { return { pPos, pFCut, pAAtk, pARel }; }

    enum
    {
        pSource,                                                             // Wave / Model
        pPos, pBendW, pFold, pHarm, pUni, pDet, pSpread, pNoise,             // the wave
        pPathA, pPathB, pPathC, pPathD, pPathTime, pPathMode,                // the path a note takes across it
        pKind, pMorph, pSize, pMat, pStiff, pRing, pBody, pForce, pRough, pChaos,   // the object
        pExciter, pPlace, pEarL, pEarR,
        pAAtk, pADec, pASus, pARel, pAVel, pPan, pWidth, pPunch, pCurve,                       // loudness
        pFType, pFCut, pFRes, pFDrive, pDirt, pFEnv, pFKey, pEAtk, pEDec, pESus, pERel,               // the filter
        pTune, pDrift, pLow, pHigh,
        pModBy, pModAmt,
        pVVoices, pVMode, pVGlide, pVBend, pVLevel,
        pRhythm, numLayerParams = pRhythm + RhythmIds::count
    };
    bool isModel() const noexcept { return getChoice (pSource) == 1; }

    /** The wave: "Category/Name" from the banks, "Basic shapes/Name", a file's path, a drawing ("draw:...") or a cut ("cut:..."). */
    bool loadWave (const juce::String& ref, juce::String& error);
    juce::String waveRef() const { return waveIs; }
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
        float rnd() noexcept { seed = seed * 1664525u + 1013904223u; return (float) (int) seed * (1.0f / 2147483648.0f); }
    };
    std::array<LVoice, maxVoices> lv;
    std::atomic<const Wavetable*> table { nullptr };
    std::vector<std::shared_ptr<const Wavetable>> keep;
    juce::String waveIs;
    ModelVoice::Settings ms;
    const float* drive = nullptr;     // the layer that modulates this one, this chunk
    int driveLen = 0;
    juce::uint32 notes = 1;
    // the rhythm
    RhythmPlayer rhythm;
    RigBuses::Playing playing;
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
