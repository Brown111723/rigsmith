#pragma once

#include "Layer.h"

namespace rig
{
/** One note of one layer, worked out away from the audio: what the pictures are drawn from, and how the dice keep a
    new sound as loud as the old one. */
struct Preview
{
    std::vector<float> l, r;
    double rate = 24000.0;
    /** state: a LayerBlock's. The key goes down at 0 and up at `held` seconds. A layer driven by another one hears a
        plain buzz on the same note instead. */
    static Preview render (const juce::ValueTree& state, int note, double held, double total, double rate = 24000.0);
    /** The loudest 300 ms, in dB. */
    float loudness() const;
};
} // namespace rig
