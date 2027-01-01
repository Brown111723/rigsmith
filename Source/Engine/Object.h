#pragma once

#include "Model.h"
#include "Nodes.h"

namespace rig
{
/** Resonator: a modelled object (Model.h) set ringing by what goes through it - a guitar playing a steel plate, a snare
    shaking a chain. Or by another track: Track A or Track B. Up to three of them, tuned to a chord. */
class ObjectBlock : public Block
{
public:
    ObjectBlock();
    enum { pKind, pMorph, pSize, pMat, pStiff, pRing, pBody, pRough, pChaos, pPlace, pNote, pChord, pBy, pMix, pLevel };
    juce::String getName() const override { return "Resonator"; }
    juce::String getDetail() const override;
    juce::String formatValue (int, float) const override;
    using Block::formatValue;
    Visual getVisual() const override { return Visual::Response; }
    float responseDb (double hz) const override;
    /** "Steel sheet", "A gong". */
    juce::String objectName() const;
    float restsAfter() const noexcept override { return getChoice (pBy) > 0 ? -1.0f : 2.0f; }

protected:
    void prepareImpl (double, int) override;
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override;

private:
    ModelVoice::Settings settings() const noexcept;
    std::array<ModelVoice, 3> voices;
    std::array<bool, 3> on {};
    std::vector<float> in, wl, wr, past; int pastAt = 0;
    int kindNow = -1, quiet = 0;
    float heard = 0, rung = 0, gain = 1, hp = 0;
};
} // namespace rig
