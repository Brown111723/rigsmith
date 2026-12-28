#pragma once

#include "Layer.h"
#include "Master.h"
#include "Wire.h"

/** How the family's instruments find each other, and what they tell each other about a sound, so that one can make another
    that belongs with it. Message thread. */
namespace rig::kin
{
/** An instrument that others can match. It is on the list from its making to its end; only instruments in the same
    program see each other. */
class Member
{
public:
    /** parts: what others can hear of it by itself, the first being all of it. */
    explicit Member (juce::StringArray parts = { "Everything" });
    virtual ~Member();
    Member (const Member&) = delete; Member& operator= (const Member&) = delete;
    const int kinId;
    /** "Dark pad: Viva Emptiness": its track, and its sound. */
    virtual juce::String kinName() const = 0;
    /** What it is made of (below); invalid if it is silent. */
    virtual juce::ValueTree kinSound() = 0;
    /** The track's name, when the host says. */
    void setTrack (const juce::String&);
    juce::String getTrack() const;

    /** What others can listen to, and how they write it down (Ear). */
    const juce::StringArray& kinParts() const { return parts; }
    juce::String kinRef (int part = 0) const;
    int wire (int part) const { return juce::isPositiveAndBelow (part, (int) wires.size()) ? wires[(size_t) part] : -1; }
    /** Its own number in saved projects: goes in and out with its state. */
    juce::String uid() const;
    void setUid (const juce::String&);
    /** Something that only plays (a track with a recording or another maker's instrument): it can be heard, not matched. */
    virtual bool kinPlaysOnly() const { return false; }
protected:
    /** Audio thread: what it plays, part by part. Costs nothing while nobody is listening. */
    void publish (int part, const float* l, const float* r, int n, float gain = 1.0f) noexcept
    { if (auto* w = Wire::get (wire (part)); w != nullptr && w->ears.load (std::memory_order_relaxed) > 0) w->write (l, r, n, gain); }
    bool heard (int part) const noexcept { auto* w = Wire::get (wire (part)); return w != nullptr && w->ears.load (std::memory_order_relaxed) > 0; }
private:
    juce::StringArray parts; std::vector<int> wires;
    juce::String track, own; juce::CriticalSection lock;
};
std::vector<Member*> all();             // oldest first
Member* find (int id);
/** Who an Ear's words mean, and which of its parts (null: not here now). */
Member* heardAs (const juce::String& ref, const void* notThis, int& part);
/** "Drums - Kick", "Lead guitar"; the same whether or not it is here now. */
juce::String earName (const juce::String& ref);
/** Everything that can be heard, as (words, name), but for one. */
struct Heard { juce::String ref, name; int id = 0, part = 0; };
std::vector<Heard> audible (const void* notThis);

/** A sound as a "SOUND" tree: children with a "part" - "layer" (a LayerBlock's state), "section" (a MasterBlock's), "space"
    (a reverb or delay) - the speeds of what moves in it ("speeds": "48/0 16/3", seconds / sync), and perhaps "cut", its
    wave, if it isn't only made of layers, and "dirts", the Dirt types it is broken with ("1 3"). Text and numbers: it can be kept. */
juce::ValueTree describe (const std::vector<LayerBlock*>& layers, const MasterBlock* section = nullptr, const std::vector<Block*>& effects = {});
std::vector<juce::ValueTree> partsOf (const juce::ValueTree& sound, const char* part);

/** Some moments of a sound (at a sample rate, over the note f0) as the strengths of its harmonics; the silence before a slow
    start and after a quick end left out. */
std::vector<std::vector<float>> moments (const std::vector<float>& l, const std::vector<float>& r, double sampleRate, double f0, int howMany = 24, int harmonics = 128);
/** The same of a SOUND's layers, before its effects, with nothing chopping them, over its lowest layer's note. */
std::vector<std::vector<float>> moments (const juce::ValueTree& sound, int howMany = 24, int harmonics = 128);
/** How loud a sound is, octave by octave from 62 Hz to 8 kHz (dB). A SOUND may carry its own ("bands"). */
constexpr int numBands = 8;
using Bands = std::array<float, numBands>;
Bands bandsOf (const std::vector<float>& l, const std::vector<float>& r, double sampleRate);
juce::String bandsText (const Bands&);
Bands bands (const juce::ValueTree& sound);
/** A SOUND as a wave a layer can load ("" if there is nothing to hear). */
juce::String cut (const juce::ValueTree& sound, const juce::String& name);
/** "Dark pad: Bass from Viva Emptiness" is a bass. */
juce::String plainName (const juce::String&);

/** Sounds kept to match later, for every instrument and project. */
juce::StringArray kept();
juce::ValueTree ofKept (const juce::String& name);
bool keep (const juce::ValueTree& sound, const juce::String& name);
void forget (const juce::String& name);
} // namespace rig::kin
