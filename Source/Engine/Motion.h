#pragma once

#include "Nodes.h"
#include "Dsp.h"
#include <juce_dsp/juce_dsp.h>

namespace rig
{
/** Motion: a rhythm machine for a sound, after Heavyocity's VAST. Five modules, in an order you choose:
      Rhythm  a 16-step pattern synced to the song: gates the volume, pans, pumps;
      Filter  low / band / high-pass or comb, moved by the pattern, an LFO or the sound's own level;
      Echoes  two tempo-synced delays (one ping-pong), whose sends can follow the pattern;
      Space   convolution with impulse responses made here: rooms and halls, rhythmic IRs locked to the tempo
              (pulses, dotted and triplet echoes, gallops, machine clanks) and textures (metal shimmer, rust,
              grain clouds, reverse swells, debris), shaped by size, pre-delay, tone and reverse;
      Finish  EQ, glue compression, width and output.
    Its first eight knobs are the original Motion's (old rigs sound the same: every new module starts off). */
class MotionBlock : public Block
{
public:
    MotionBlock();
    ~MotionBlock() override;
    juce::String getName() const override { return "Motion"; }
    juce::String getDetail() const override;
    std::vector<int> panelOrder() const override;
    std::vector<int> cardParams() const override { return { pPattern, pRate, pDepth, pIrMix }; }
    juce::String formatValue (int, float) const override;
    Visual getVisual() const override { return Visual::Steps; }
    /** For the picture: the pattern's sixteen levels, and where it is now (in steps, 0..16). */
    const float* patternSteps() const noexcept;
    double playPosition() const noexcept { return playPos.load(); }

    enum
    {
        pPattern, pRate, pDepth, pSmooth, pPan, pFilter, pSwing, pMix,
        pPage, pPump,
        pFType, pFBase, pFRes, pFSrc,
        pD1Time, pD1Fb, pD1Mix, pD2Time, pD2Fb, pD2Mix, pDTone, pDRhythm,
        pIr, pIrSize, pIrPre, pIrTone, pIrRev, pIrMix,
        pOrder, pLow, pHigh, pGlue, pWidth, pOut,
        numParams
    };
    static const juce::StringArray& patternNames();
    static const juce::StringArray& irNames();
    static const juce::StringArray& orderNames();
    static const juce::StringArray& pageNames();
    /** An impulse response as Space makes it (exposed for tests and pictures). */
    static juce::AudioBuffer<float> makeImpulse (int ir, float size, float tone, bool reverse, double bpm, double sampleRate);
    static bool isRhythmicIr (int ir);

    struct Shared;   // the convolution and the IR it wants (the worker thread builds IRs)

protected:
    void prepareImpl (double, int) override;
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override;

private:
    void gate (float* l, float* r, int n) noexcept;
    void filter (float* l, float* r, int n) noexcept;
    void echoes (float* l, float* r, int n) noexcept;
    void space (juce::AudioBuffer<float>&, int n) noexcept;
    void finish (float* l, float* r, int n) noexcept;

    double phase = 0.0;      // in steps, when the song isn't playing
    float level = 1.0f, panNow = 0.0f, ic1[2] {}, ic2[2] {};
    // per sample, this block: the pattern's level, its pan target, the pump, the filter's mover
    std::vector<float> lev, panT, pump, mover;
    juce::AudioBuffer<float> dry, wet;
    // echoes
    std::vector<float> dl[2], dr[2];
    int dw = 0, dlen = 1;
    float dTime[2] {}, dLp[2][2] {};
    // comb filter
    std::vector<float> comb[2], preRing[2];
    int cw = 0, preW = 0;
    float follower = 0.0f;
    // finish
    Biquad lowShelf, highShelf;
    float glueEnv = 0.0f;
    ChangeWatch eqWatch;
    std::shared_ptr<Shared> shared;
    std::atomic<double> playPos { 0.0 };
};
} // namespace rig
