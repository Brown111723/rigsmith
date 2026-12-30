#pragma once

#include "Synth.h"
#include <juce_events/juce_events.h>

namespace rig
{
/** What a recording is, found by listening to it (and by reading its name): what a sample layer needs to play it in tune
    and in time, and what a folder of them is sorted by. */
struct RecordingFacts
{
    enum Kind { Hit, Loop, Pulse, Tone, Noise, numKinds };       // Pulse: a loop with a note of its own
    static const juce::StringArray& kindNames();                 // "Hits", "Loops"...
    Kind kind = Hit;
    float root = -1.0f;            // the note it plays (60 = C3); -1: none to speak of
    double bpm = 0.0; int beats = 0;
    double loop = 0.0;             // seconds, when it rings on after its last bar (0: all of it is the loop)
    double begin = 0.0;            // seconds of nothing before its first beat
    double seconds = 0.0;
    float bright = 1000.0f;        // the middle of its spectrum, Hz
    std::vector<int> slices;       // where each hit in it begins, in samples (always at least the start)
    std::vector<float> peaks;      // 96 columns, 0..1, for a picture
    /** The key that plays it as it is: a tone's own note, so it is in tune with everything; anything else in the middle of the
        keyboard, on the key of the same name (a boom at 25 Hz is not four octaves up on C3). */
    float home() const noexcept { if (root < 0) return 60.0f; return kind == Tone ? root : root + 12.0f * std::round ((57.0f - root) / 12.0f); }
    /** "E1, 90 BPM, 4 beats" */
    juce::String about() const;
};

/** A recording a layer plays: the audio, levelled, and a wave made out of it. */
struct Recording
{
    juce::String name, path;
    juce::AudioBuffer<float> data;          // stereo
    std::vector<float> mono;                // for finding where two moments join
    double rate = 48000.0;
    RecordingFacts facts;
    std::shared_ptr<const Wavetable> wave;  // its own moments, as a wave to play at any note
    std::vector<float> top, bottom;         // 400 columns of the waveform, -1..1

    static constexpr double longest = 60.0; // seconds kept
    /** From a file (kept while anything uses it, so asking again is quick). Not on the audio thread. */
    static std::shared_ptr<const Recording> find (const juce::String& path, juce::String& error);
    static RecordingFacts listen (const juce::AudioBuffer<float>&, double rate, const juce::String& name);
};

/** The user's own sounds: a folder, everything in it listened to once and sorted. One for every plug-in in the app; kept
    between sessions. The files stay where they are. */
class SoundFolder : private juce::Thread, private juce::DeletedAtShutdown
{
public:
    static SoundFolder& get();
    struct Entry { juce::String path, name; juce::int64 changed = 0, bytes = 0; RecordingFacts facts; };

    juce::File folder() const;
    void choose (const juce::File&);
    /** Looks for what is new, changed or gone (in the background). */
    void rescan();
    /** Everything found so far (a copy). */
    std::vector<Entry> all() const;
    int count() const { return found.load(); }
    bool busy() const { return isThreadRunning(); }
    /** How far through it is, 0..1. */
    float progress() const { return done.load(); }
    /** Goes up whenever the list changes. */
    int turn() const { return version.load(); }
    /** A file by its name alone, for a project from before the folder moved. */
    juce::String whereIs (const juce::String& fileName) const;
    /** Where the list is kept (tests put it somewhere else). */
    static juce::File& home();
    bool wait (int ms) { return waitForThreadToExit (ms); }
    ~SoundFolder() override;

private:
    SoundFolder();
    void run() override;
    void load();
    void save() const;
    mutable juce::CriticalSection lock;
    juce::File where;
    std::vector<Entry> entries;
    std::atomic<int> found { 0 }, version { 0 };
    std::atomic<float> done { 0.0f };
};
} // namespace rig
