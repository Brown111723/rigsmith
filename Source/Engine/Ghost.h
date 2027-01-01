#pragma once

#include "Nodes.h"
#include "Wire.h"

namespace rig
{
/** Ghost: another track speaks through this one. The other's strength, band by band, as it plays, becomes this one's: a voice
    in a guitar, a kit's rhythm in a pad. What it listens to is its own choice, saved with it. */
class GhostBlock : public Block
{
public:
    GhostBlock();
    ~GhostBlock() override;
    enum { pMix, pDetail, pHang, pShift, pSilent, pLevel };
    enum Silent { Fades, Stays, Keeps };
    juce::String getName() const override { return "Ghost"; }
    juce::String getDetail() const override;
    juce::String formatValue (int, float) const override;
    using Block::formatValue;
    Visual getVisual() const override { return Visual::Response; }
    float responseDb (double hz) const override;
    kin::Ear* hears() noexcept override { return &ear; }
    /** Message thread: finds its track again (by itself, now and then). */
    void look (const void* me = nullptr) { ear.look (me); }
    juce::ValueTree toState() const override;
    void fromState (const juce::ValueTree&) override;
    static constexpr int maxBands = 32;

protected:
    void prepareImpl (double, int) override;
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override;

private:
    struct Lanes { alignas (16) float v[maxBands] {}; };
    struct Bank { Lanes g, a, k; void set (int bands, float shift, double rate) noexcept; };
    /** A band-pass twice over, for every band at once. */
    struct Pass { Lanes s1, s2, t1, t2; void run (const Bank&, int bands, float x, float* out) noexcept; };
    static float centre (int band, int bands) noexcept { return 90.0f * std::pow (100.0f, (float) band / (float) (bands - 1)); }
    kin::Ear ear; std::vector<float> other;
    Bank mine, its; Pass passIts, passL, passR; Lanes envIts, envMine, gain; int bands = 0; float shifted = -999, loudest = 0, amount = 0, even = 1, wetIs = 0, dryIs = 0;
    std::array<std::atomic<float>, maxBands> shown {}; std::atomic<int> shownBands { 0 };
};
} // namespace rig
