#pragma once

#include "Nodes.h"
#include <juce_dsp/juce_dsp.h>

namespace rig
{
/** Hold: press it and the chord that is ringing goes on for ever, while you play over it. What was there is kept as the
    strengths of its tones and how each one turns, and played on from that; it can drift, darken, and become other things.
    Pressed by its switch, a foot pedal, a key or the song itself (it remembers the presses of a recording). */
class HoldBlock : public Block
{
public:
    HoldBlock();
    enum { pOn, pInto, pMix, pSwell, pLet, pDrift, pDark, pFoot, pHow };
    enum Into { String, Choir, Machine, Air };
    juce::String getName() const override { return "Hold"; }
    juce::String getDetail() const override { return getChoiceNames (pInto)[getChoice (pInto)]; }
    juce::String formatValue (int, float) const override;
    using Block::formatValue;
    Visual getVisual() const override { return Visual::Spectrum; }
    std::vector<int> cardParams() const override { return { pMix, pSwell, pDrift, pDark }; }
    float restsAfter() const noexcept override { return -1.0f; }   // (it always keeps an ear open)
    void randomise (juce::Random&, float amount) override;
    juce::ValueTree toState() const override;
    void fromState (const juce::ValueTree&) override;

    /** The switch: down now, by whatever presses it. */
    bool isHolding() const noexcept { return holding.load (std::memory_order_relaxed) || getBase (pOn) > 0.5f; }
    void press() noexcept { set (pOn, getBase (pOn) > 0.5f ? 0.0f : 1.0f); }
    /** Every Hold in a rig: how many there are. Pressed together: all down, or all up if any is down. */
    static int pressAll (Node& root);
    /** What it remembers of a recording: when it went down and up (beats). */
    int remembered() const noexcept { return numMoves.load(); }
    void forgetMoves() { const juce::SpinLock::ScopedLockType sl (moveLock); numMoves = 0; }

protected:
    void prepareImpl (double, int) override;
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override;

private:
    using C = std::complex<float>;
    /** One kept chord: three layers (as it was, an octave down, octaves up), a strength, a turn and a place for every tone. */
    struct Voice
    {
        std::vector<C> now[3], nowR[3], turn[3]; std::vector<float> mag[3], magR[3], later, laterR;
        std::vector<float> outL, outR;             // overlap-add, a ring
        int at = 0, left = 0, stage = 0; float env = 0, loud = 1, walk = 0; bool up = false, live = false; juce::Random rng;
    };
    void listen (Voice&) noexcept;                 // takes what is ringing
    bool analyse (Voice&) noexcept;                // one step of working it out; true when it is done
    void spread (Voice&, int layer, int num, int den) noexcept;
    void next (Voice&) noexcept;                   // the next stretch of it
    void shapeTone() noexcept;
    bool pressed (int n) noexcept;

    std::unique_ptr<juce::dsp::FFT> fft; int order = 14, N = 16384, H = 4096;
    std::vector<float> ring[2], window, tone, pitch, rough; int mask = 0; juce::int64 written = 0, onset = 0, capAt = 0; bool waiting = false; int waited = 0;
    std::vector<C> a0, b0, work, work2;
    std::array<Voice, 2> voices; int voice = 0; bool was = false, pedal = false, pedalOn = false, playedOn = false; float fast = 0, slow = 0, recent = 0; double beat = 0;
    float toneDark = -1; int toneInto = -1; float lp[2] {}, hp[2] {};
    std::atomic<bool> holding { false };
    struct Move { double beat; bool down; }; static constexpr int maxMoves = 1024; std::array<Move, maxMoves> moves {}; std::atomic<int> numMoves { 0 }; mutable juce::SpinLock moveLock; double lastBeat = -1;
};
} // namespace rig
