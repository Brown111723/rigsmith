#pragma once

#include "Synth.h"
#include "Model.h"

namespace rig
{
/** One layer of a Synsmith sound: one oscillator - a wavetable, or a modelled object (Model.h) - and everything
    that belongs to it, in three groups that are the three things a sound has:

      timbre     the wave (position, bend, fold, harmonics, unison...) or the object (size, material, strike...)
      amplitude  its loudness: an ADSR, punch, a pulse in time, width and place
      frequency  the filter with its own ADSR, tuning, drift, and the range of frequencies the layer keeps

    then a cloud of grains made from its own sound (which can be frozen). It can be driven by another layer:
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
        pAAtk, pADec, pASus, pARel, pAVel, pPan, pWidth, pPunch, pCurve, pPulse, pPulseRate,   // loudness
        pFType, pFCut, pFRes, pFDrive, pFEnv, pFKey, pEAtk, pEDec, pESus, pERel,               // the filter
        pTune, pDrift, pLow, pHigh,
        pCloud, pCSize, pCScatter, pCPitch, pFreeze,
        pModBy, pModAmt,
        pVVoices, pVMode, pVGlide, pVBend, pVLevel,
        numLayerParams
    };
    bool isModel() const noexcept { return getChoice (pSource) == 1; }

    /** The wave: "Category/Name" from the banks, "Basic shapes/Name", a file's path, or a drawing ("draw:..."). */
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

    ModelVoice::Settings modelSettings() const noexcept;
    /** Where a note is on its path after t seconds (0..1 across the table). */
    float pathAt (double seconds) const noexcept;

    // for the display: the newest note
    std::atomic<float> liveTime { -1.0f }, liveRelease { -1.0f }, livePos { 0.0f }, liveCut { 0.0f }, liveOut { 0.0f };
    /** The pad's share of this layer (Play page): multiplies its level. */
    std::atomic<float> blend { 1.0f };
    /** Which layer it is (0..3), set by the engine: where it leaves its sound for the others. */
    std::atomic<int> slot { 0 };
    /** For previews: no pulse (it depends on the song's position). */
    std::atomic<float> bpmIfFree { 120.0f };

    juce::ValueTree toState() const override;
    void fromState (const juce::ValueTree&) override;
    using Block::formatValue;
    juce::String formatValue (int i, float v) const override;
    void randomise (juce::Random&, float amount) override;
    static const juce::StringArray& pulseRates();
    static double pulseBeats (int choice) noexcept;

protected:
    void prepareImpl (double sr, int maxBlockSize) override;
    void startVoice (Voice&, bool fresh) noexcept override;
    void renderVoice (Voice&, int index, float* l, float* r, int n) noexcept override;
    void beginChunk() noexcept override;
    void output (juce::AudioBuffer<float>&, int n) noexcept override;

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
    // after the voices
    std::vector<float> cloudL, cloudR;
    int cloudAt = 0, frozenAt = 0; bool wasFrozen = false;
    struct Grain { bool on = false; double at = 0, step = 1; int age = 0, len = 1; float gl = 0, gr = 0; };
    std::array<Grain, 40> grains;
    double untilGrain = 0;
    float alive = 0, wetNow = 0;
    int quiet = 1 << 30;
    juce::Random dice;
    keys::Svf hp[2][2], lp[2][2];
    float gainL = 0, gainR = 0;
    double pulsePos = 0; float pulseNow = 1;
    void doCloud (float* l, float* r, int n) noexcept;
    void doRange (float* l, float* r, int n) noexcept;
};
} // namespace rig
