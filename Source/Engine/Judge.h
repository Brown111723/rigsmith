#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <atomic>
#include <functional>
#include <vector>

/** How the dice choose. They make many, listen to each (on other threads, never aloud), leave out what is squashed, hissy,
    dull or all alike, lean towards what the player has liked before, and offer the best few. */
namespace rig::judge
{
/** What a sound is asked to do: what is a fault in one is the point of another. */
enum class Job { Any, Beat, Held, Low, Hit };

/** What there is to hear in a few seconds of it. */
struct Traits
{
    enum { Loud, Crest, Jumps, Moves, Sub, Low, Middle, Upper, Air, Wander, Side, count };
    /** Loud: its loudest tenth of a second, dB. Crest: peak over average, dB (punch). Jumps: hits a second. Moves: how far its
        level strays, dB. Sub (to 90 Hz), Low (300), Middle (1.5k), Upper (5k), Air (16k): each one's share, dB. Wander: how far its
        brightness strays, octaves. Side: width, dB. */
    std::array<float, count> v {};
    bool ok = false;           // there was something to hear, and nothing broken in it
    static Traits of (const float* l, const float* r, int n, double rate);
    juce::String text() const;
    static Traits read (const juce::String&);
};
/** How unlike two are (about 1: plainly different). */
float apart (const Traits&, const Traits&);
/** 0..100 or so, before any taste comes into it. */
float score (const Traits&, Job);

/** What the player has said yes and no to, kept between sessions and shared by the family. It starts from a hundred
    rolls that were rated by ear while this was made. */
class Taste
{
public:
    static Taste& get();
    void add (const Traits&, Job, bool liked, const juce::String& name);
    /** -12..12: how much this is like what was liked, less how much like what wasn't. Any thread. */
    float lean (const Traits&, Job) const;
    int count() const;                         // the player's own
    void forget();                             // back to where it starts
    static juce::File& home();
private:
    Taste();
    struct Note { Traits t; Job job = Job::Any; float weight = 1; juce::String name; };
    void save() const;
    mutable juce::CriticalSection lock;
    std::vector<Note> given, own;
};

/** One of the many. */
struct Entry { juce::ValueTree state; Traits traits; float score = 0; juce::String name; float against = 0; };      // against: what its maker knows is wrong with it (points off)
/** The best few, each unlike the ones before it; never one much worse than the best for the sake of being different. */
std::vector<Entry> choose (std::vector<Entry>, int howMany);

/** Makes them. A maker is made on each thread (with rig::backstage set, so nothing it builds shows up anywhere), then asked for
    one after another. */
class Contest
{
public:
    using Maker = std::function<bool (int index, Entry&)>;
    /** Stops at howMany, or when the time is up and there are a few. */
    Contest (std::function<Maker()> makeMaker, Job, int howMany = 40, double seconds = 6.0);
    ~Contest();                                // (waits for the ones being made)
    bool finished() const;
    int made() const { return done.load(); }
    int wanted() const { return target; }
    /** 0..1: whichever is nearer, the number or the time. */
    float progress() const;
    std::vector<Entry> best (int howMany) const;
    /** How many threads (0: one fewer than the computer has, eight at most). */
    static int& threads() { static int n = 0; return n; }
private:
    struct Worker;
    std::function<Maker()> makeMaker; Job job; int target; double limit, began;
    std::atomic<int> next { 0 }, done { 0 }; std::atomic<bool> stop { false };
    mutable juce::CriticalSection lock; std::vector<Entry> entries;
    std::vector<std::unique_ptr<Worker>> workers;
};
} // namespace rig::judge
