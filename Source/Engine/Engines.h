#pragma once

#include "Synth.h"

namespace rig
{
//==============================================================================
/** Synsmith's synthesis engines in one block: pick an engine and its eight knobs become that engine's controls.
    Everything after the engine - filter, the two envelopes, voices, glide, level - is shared, so switching
    engines keeps the patch's feel and its place in the chain (its layer's effects, its key range).

    Engines: Virtual Analog, FM (4 operators, 8 algorithms), Phase Distortion, Additive, Wavefolder (West Coast,
    with a low-pass gate), String (waveguide / Karplus-Strong, plucked or bowed), Modal (struck bars, bells,
    plates, skins), Tube (blown waveguide), Formant (voices and choirs), Noise / Resonator, Ring / AM,
    Linear Arithmetic (a sampled attack on a synthesised sustain), Wave Terrain, Scanned, Vector. */
class EngineBlock : public NoteBlock
{
public:
    EngineBlock();
    juce::String getName() const override { return "Synth Engine"; }
    juce::String getDetail() const override { return engineNames()[getChoice (pEngine)]; }
    Visual getVisual() const override { return Visual::Spectrum; }
    std::vector<int> cardParams() const override { return { pE1, pE2, pCut, pARel }; }

    enum
    {
        pEngine, pE1, pE2, pE3, pE4, pE5, pE6, pE7, pE8, pTune, pFine, pUnison, pDetune, pWidth, pEnvMorph,
        pFType, pCut, pReso, pFDrive, pKey, pFEnv, pAAtk, pADec, pASus, pARel, pAVel, pMAtk, pMDec, pMSus, pMRel,
        pVoiceCount, pVMode, pGlideMs, pBendRange, pOutLevel
    };
    enum Engine { VirtualAnalog, FM, PhaseDistortion, Additive, Wavefolder, String, Modal, Tube, Formant, Noise,
                  Ring, LinearArithmetic, WaveTerrain, Scanned, Vector, numEngines };

    static const juce::StringArray& engineNames();
    /** What an engine is, in a line (for the menu and the panel). */
    static juce::String engineBlurb (int engine);
    /** The eight knobs' names for an engine. */
    static const std::array<const char*, 8>& engineLabels (int engine);
    /** Whether an engine stacks unison voices (the sampled and modelled ones don't). */
    static bool engineHasUnison (int engine);

    juce::String getParamName (int i) const override;
    std::vector<int> panelOrder() const override;
    void onChoiceChanged (int param) override;
    void randomise (juce::Random&, float amount) override;
    using Block::formatValue;
    juce::String formatValue (int i, float v) const override;

protected:
    void prepareImpl (double sr, int maxBlockSize) override;
    void startVoice (Voice&, bool fresh) noexcept override;
    void renderVoice (Voice&, int index, float* l, float* r, int n) noexcept override;
    void beginChunk() noexcept override;

private:
    struct EVoice
    {
        double ph[8] {};            // oscillator phases (unison voices, operators, partial groups)
        float z[32] {};             // filter / operator / resonator state
        float out[4] {};            // last operator outputs (FM feedback)
        float drift = 0.0f, driftTarget = 0.0f;
        double t = 0.0;             // seconds since the note began
        bool excite = false;        // modelled engines: strike on the next sample
        std::vector<float> line;    // waveguides
        int at = 0;
        float lp = 0.0f, lp2 = 0.0f, ap = 0.0f, dc = 0.0f;
        // modal
        float my1[24] {}, my2[24] {}, mc[24] {}, mr[24] {}, mg[24] {};
        int modes = 0;
        // scanned: masses and their speeds
        float pos[32] {}, vel[32] {};
        // additive: rotating phasors
        float re[48] {}, im[48] {}, cr[48] {}, ci[48] {};
        int partials = 0;
        double attackPos = 0.0;     // linear arithmetic: where the attack sample is
        juce::uint32 seed = 1;
        float noise() noexcept { seed = seed * 1664525u + 1013904223u; return (float) (int) seed * (1.0f / 2147483648.0f); }
    };
    std::array<EVoice, maxVoices> ev;
    int engineNow = 0;
    float e[8] {};
    float tuneNow = 0, uniNow = 1, detNow = 0, widthNow = 0.5f, envMorphNow = 0;

    struct Attack { juce::String name; std::vector<float> data; double rate = 48000.0; int root = 60; };
    static const std::vector<std::shared_ptr<const Attack>>& attacks();
    const Attack* attackNow = nullptr;

    double freqOf (const Voice&) const noexcept;
    void renderOsc (Voice&, EVoice&, double f, float* l, float* r, int n) noexcept;
};

} // namespace rig
