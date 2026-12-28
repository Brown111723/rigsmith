#pragma once

#include "Layer.h"
#include "Master.h"

/** How the family's instruments find each other, and what they tell each other about a sound, so that one can make another
    that belongs with it. Message thread. */
namespace rig::kin
{
/** An instrument that others can match. It is on the list from its making to its end; only instruments in the same
    program see each other. */
class Member
{
public:
    Member();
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
private:
    juce::String track; juce::CriticalSection lock;
};
std::vector<Member*> all();             // oldest first
Member* find (int id);

/** A sound as a "SOUND" tree: children with a "part" - "layer" (a LayerBlock's state), "section" (a MasterBlock's), "space"
    (a reverb or delay) - the speeds of what moves in it ("speeds": "48/0 16/3", seconds / sync), and perhaps "cut", its
    wave, if it isn't only made of layers. Text and numbers: it can be kept. */
juce::ValueTree describe (const std::vector<LayerBlock*>& layers, const MasterBlock* section = nullptr, const std::vector<Block*>& effects = {});
std::vector<juce::ValueTree> partsOf (const juce::ValueTree& sound, const char* part);

/** Some moments of a sound (at a sample rate, over the note f0) as the strengths of its harmonics; the silence before a slow
    start and after a quick end left out. */
std::vector<std::vector<float>> moments (const std::vector<float>& l, const std::vector<float>& r, double sampleRate, double f0, int howMany = 24, int harmonics = 128);
/** The same of a SOUND's layers, before its effects, with nothing chopping them, over its lowest layer's note. */
std::vector<std::vector<float>> moments (const juce::ValueTree& sound, int howMany = 24, int harmonics = 128);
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
