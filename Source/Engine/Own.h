#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

namespace rig
{
/** One of your own objects: a real thing that was hit, as the tones it rang with - each one's pitch against the main note, how
    loud it was and how long it lasted. ModelVoice plays it as it plays the built-in ones, so it can be any size, bowed, blown,
    or driven by a guitar. It is a line of text, kept in the layer and (by name) on the shelf. */
struct OwnObject
{
    static constexpr int maxTones = 48;
    juce::String name; float hz = 200, ring = 2;             // the main note, and how long it rings (seconds to -60 dB)
    int count = 0, main = 0; std::array<float, maxTones> ratio {}, level {}, lasts {};   // lasts: against the main note's
    std::array<float, maxTones> logRatio {}, tuned {};       // (as the model wants them: logs, and logs of the nearest in-tune ratio)

    juce::String write() const;
    /** From such a line: the same one every time it is asked for, and never freed (they are small). Null if it doesn't read. */
    static const OwnObject* find (const juce::String& text);
    /** Listens to a hit: what rings in it. count is 0 when nothing does. */
    static OwnObject listen (const float* x, int n, double rate, const juce::String& name);
    /** "F#2, a little flat". */
    juce::String noteText() const;
    int note() const { return juce::roundToInt (69.0f + 12.0f * std::log2 (juce::jmax (10.0f, hz) / 440.0f)); }

    /** The shelf of them, for every project. */
    static juce::StringArray kept();
    static juce::String ofKept (const juce::String& name);   // its line
    static bool keep (const OwnObject&);
    static void forget (const juce::String& name);
};
} // namespace rig
