#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <memory>

/** What lets one instrument of the family hear another while they play. Every instrument leaves its sound on wires (one for
    all of it, more if it has parts: a kit's kick, snare...); anything in the same program can put an ear to one. No locks and
    no waiting: a listener that is processed before what it hears is one block behind it. */
namespace rig::kin
{
/** One mono sound, live. A fixed pool that outlives every instrument, so an ear can never hear freed memory. */
struct Wire
{
    static constexpr int size = 1 << 15, pool = 192;
    std::unique_ptr<float[]> ring;
    std::atomic<juce::uint64> written { 0 };
    std::atomic<juce::uint32> owner { 0 };     // 0: free; a new number for every claim
    std::atomic<int> ears { 0 };
    /** Message thread. -1 when there are none left. */
    static int claim();
    static void release (int index);
    static Wire* get (int index) noexcept;
    void write (const float* l, const float* r, int n, float gain = 1.0f) noexcept;
};

/** Listens to one part of one instrument. What it hears is a name that is saved ("<id>|<track>|<part>"): the instrument with
    that id on a track of that name, else that id, else that track. */
class Ear
{
public:
    ~Ear() { drop(); }
    /** Message thread. */
    void listenTo (const juce::String& ref);
    juce::String hears() const { return ref; }
    /** Message thread, now and then: finds it again (tracks come, go and get renamed). me: never itself. */
    void look (const void* me);
    bool set() const noexcept { return wanted.load (std::memory_order_relaxed); }
    /** It is there, whether or not it is making a sound. */
    bool found() const noexcept { return wire.load (std::memory_order_relaxed) >= 0; }
    /** Audio thread, once a callback, before the reads: how many samples they will be in all. */
    void begin (int total) noexcept;
    /** Audio thread: the next n samples (silence when there is nothing). */
    void read (float* dest, int n) noexcept;
    /** The loudest it has been since anyone looked, for a meter. */
    std::atomic<float> peak { 0.0f };

private:
    void drop();
    juce::String ref;
    std::atomic<bool> wanted { false };
    std::atomic<int> wire { -1 };
    std::atomic<juce::uint32> whose { 0 };
    Wire* live = nullptr; juce::uint64 at = 0, end = 0; juce::uint32 reading = 0;
    float fade = 0;
};
} // namespace rig::kin
