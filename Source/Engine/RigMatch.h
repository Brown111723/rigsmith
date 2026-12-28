#pragma once

#include "Engine.h"
#include "Kin.h"

namespace rig::match
{
/** Some seconds of a rig: what went in (mono), and what came out. */
struct Take { std::vector<float> in, l, r; double rate = 48000.0; };
/** A copy of the rig plays this, or a few plucked notes, away from the audio (plug-ins left out). Message thread; it takes a moment. */
Take play (Engine&, const std::vector<float>& in = {}, double sampleRate = 48000.0);

/** A guitar tone as a SOUND the other instruments can match: its wave, cut from what was played lately (or, with nothing played
    yet, from a pluck), its dirts, its room, how loud it is from low to high. */
juce::ValueTree tone (Engine&, const std::vector<float>& played, double sampleRate);

/** Makes the rig belong with another sound, as one undo step. The amp stays the player's. Around it: a drive with the other's dirt, a
    resonator made of what the other is made of, its room, its speed, and an EQ that leaves it space. Locked blocks stay.
    amount: 0 only a hint of it, 1 a distant cousin, with another amp too. ref: where it can be heard (kin::Heard::ref), for Track A if
    nobody is there. what: what was done, a line each. */
bool make (Engine&, const juce::ValueTree& sound, const juce::String& name, juce::Random&, float amount, const juce::String& ref = {}, juce::StringArray* what = nullptr);
} // namespace rig::match
