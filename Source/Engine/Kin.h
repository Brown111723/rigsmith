#pragma once

#include "Layer.h"
#include "Master.h"
#include "Wire.h"
#include <functional>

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

    /** Its part in a family of sounds that grew from one (roles(), below): chosen, or "" and roleOf() guesses. */
    juce::String role() const; void setRole (const juce::String&);
    /** What its sound suggests. */
    virtual juce::String kinGuess() const { return {}; }
    virtual bool kinCanBe (const juce::String& /*role*/) const { return false; }
    /** Becomes a sound for a role, made out of another (a SOUND). amount: 0 close, 1 a distant cousin. */
    virtual bool kinGrow (const juce::ValueTree& /*from*/, const juce::String& /*itsName*/, const juce::String& /*role*/, float /*amount*/) { return false; }
    /** Left as it is when a family is made. */
    std::atomic<bool> familyLock { false };
    /** Both, to go in and out with its state. */
    juce::String family() const { return role() + "|" + (familyLock.load() ? "1" : "0"); }
    void setFamily (const juce::String& s) { setRole (s.upToFirstOccurrenceOf ("|", false, false)); familyLock = s.endsWith ("|1"); }
protected:
    /** Audio thread: what it plays, part by part. Costs nothing while nobody is listening. */
    void publish (int part, const float* l, const float* r, int n, float gain = 1.0f) noexcept
    { if (auto* w = Wire::get (wire (part)); w != nullptr && w->ears.load (std::memory_order_relaxed) > 0) w->write (l, r, n, gain); }
    bool heard (int part) const noexcept { auto* w = Wire::get (wire (part)); return w != nullptr && w->ears.load (std::memory_order_relaxed) > 0; }
private:
    juce::StringArray parts; std::vector<int> wires;
    juce::String track, own, part; juce::CriticalSection lock;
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

/** A whole song's sounds: "Pad", "Bass", "Machine", "Drums". */
const juce::StringArray& roles();
/** Its role: what was chosen, else what its track is called, else what it sounds like. */
juce::String roleOf (const Member&);
/** Who plays a role, other than one (null: nobody here). */
Member* inRole (const juce::String& role, const Member* notThis);
/** What the program they are all in can do for them; nothing, in somebody else's. Message thread. */
struct Stage
{
    /** Adds a track for a role, with its instrument on it: it is there when this returns. */
    std::function<Member* (const juce::String& role)> add;
    /** Around a change to several of them: one step to undo. */
    std::function<void (const juce::String& what)> begin; std::function<void()> end;
};
Stage& stage();
/** A family: gives these roles (empty: all but its own, and none that is locked) a sound made out of this one, adding the tracks
    that are missing if the program can. distance: 0 close, 1 distant cousins. Returns what it made ("Bass: Bass from Dark pad"). */
class Growing
{
public:
    Growing (Member& from, const juce::StringArray& roles, float distance);
    ~Growing();
    /** One of them; false when that was the last. */
    bool step();
    juce::StringArray todo, made; juce::String problem;
private:
    juce::ValueTree sound; juce::String name; int fromId; float distance; bool all, open = false; juce::StringArray nobody;
};
/** All of it at once. */
juce::StringArray grow (Member& from, const juce::StringArray& roles, float distance, juce::String* problem = nullptr);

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
