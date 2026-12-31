#pragma once

#include "Wide.h"
#include "Synth.h"
#include "Rhythm.h"
#include "Dirt.h"

namespace rig
{
/** Synsmith's master section, after the layers are mixed and before the effects: dirt, a filter with its own ADSR, tape,
    glue and a rhythm for the whole sound, each with its own switch; and how every layer is played (glide, one voice or
    many, analog, tune). The filter hears one mixed sound, so its envelope starts again with every key. */
class MasterBlock : public Block
{
public:
    MasterBlock();
    enum
    {
        pDirtOn, pDirtType, pDrive, pTone, pDirtMix, pDirtOut,
        pFilterOn, pFType, pFCut, pFRes, pFEnv, pFKey, pEAtk, pEDec, pESus, pERel,
        pTapeOn, pWarble, pFlutter, pAge, pHiss, pDrops, pStop,
        pGlueOn, pSqueeze, pWeight, pMono, pWidth, pOut,
        pPlayOn, pVMode, pGlide, pAnalog, pTune,
        pRhythm,
        pThickOn = pRhythm + RhythmIds::count, pUnison, pDetune, pOctDown, pOctUp,        // added to every layer
        pWideOn, pDim, pDimSize,                                                      // (with Width and Mono, which are among Glue's numbers)
        numMasterParams
    };
    juce::String getName() const override { return "Master"; }
    juce::String getDetail() const override { return {}; }
    std::vector<std::pair<juce::String, std::vector<int>>> panelGroups() const override;
    using Block::formatValue;
    juce::String formatValue (int, float) const override;
    std::atomic<float> liveCut { 0 }, liveSqueeze { 0 }, liveWow { 0 }, bpmIfFree { 120.0f };
    std::atomic<int> liveStep { -1 };
    void fromState (const juce::ValueTree&) override;

protected:
    void prepareImpl (double, int) override;
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override;

private:
    RhythmPlayer rhythm; Widener wide; bool dimmed = false;
    keys::FilterState filter; keys::Env env;
    int keysDown = 0; std::array<bool, 128> down {}; float note = 60, noteNow = 60;
    Dirt dirt[2]; float toneL = 0, toneR = 0;
    // tape
    std::vector<float> tape[2]; int at = 0; double delay = 0, speed = 1, wowPh = 0, flutPh = 0, wander = 0, wanderTo = 0; int wanderLeft = 0;
    float ageLp[2] {}, ageHp[2] {}, drop = 1, dropTo = 1, hissLp = 0, level = 0, stopGain = 1; int dropLeft = 0; double backFade = 0, oldDelay = 0;
    // glue
    float sq = 0, lowL = 0, lowR = 0, sideLp = 0, sideLp2 = 0, wl = 0, wr = 0;
    juce::Random rng;
};

/** Scatters what it hears into grains; can hold a moment. */
class CloudBlock : public Block
{
public:
    CloudBlock();
    enum { pMix, pSize, pScatter, pPitch, pFreeze };
    juce::String getName() const override { return "Cloud"; }
    juce::String getDetail() const override { return get (pFreeze) > 0.5f ? "Frozen" : ""; }

protected:
    void prepareImpl (double, int) override;
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override;

private:
    std::vector<float> bufL, bufR;
    int at = 0, frozenAt = 0, quiet = 1 << 30; bool wasFrozen = false;
    struct Grain { bool on = false; double at = 0, step = 1; int age = 0, len = 1; float gl = 0, gr = 0; };
    std::array<Grain, 40> grains;
    double untilGrain = 0; float wetNow = 0;
    juce::Random dice;
};
} // namespace rig
