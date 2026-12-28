#include "Wire.h"
#include "Kin.h"

namespace rig::kin
{
static std::array<Wire, Wire::pool>& wires() { static auto* w = new std::array<Wire, Wire::pool>(); return *w; }   // (never deleted)

int Wire::claim()
{
    static std::atomic<juce::uint32> number { 0 };
    static juce::CriticalSection c; const juce::ScopedLock sl (c);
    for (int i = 0; i < pool; ++i)
    {
        auto& w = wires()[(size_t) i];
        if (w.owner.load() != 0) continue;
        if (w.ring == nullptr) w.ring = std::make_unique<float[]> ((size_t) size);
        w.owner.store (++number, std::memory_order_release);
        return i;
    }
    return -1;
}
void Wire::release (int i) { if (auto* w = get (i)) w->owner.store (0, std::memory_order_release); }
Wire* Wire::get (int i) noexcept { return juce::isPositiveAndBelow (i, pool) ? &wires()[(size_t) i] : nullptr; }

void Wire::write (const float* l, const float* r, int n, float gain) noexcept
{
    const auto w = written.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i) ring[(size_t) ((w + (juce::uint64) i) & (size - 1))] = 0.5f * gain * (l[i] + r[i]);
    written.store (w + (juce::uint64) n, std::memory_order_release);
}

void Ear::drop() { if (auto* w = Wire::get (wire.exchange (-1))) w->ears.fetch_sub (1); }

void Ear::listenTo (const juce::String& r) { ref = r; wanted.store (r.isNotEmpty()); if (r.isEmpty()) drop(); }

void Ear::look (const void* me)
{
    if (ref.isEmpty()) return;
    int part = 0; auto* m = heardAs (ref, me, part);
    const int now = m != nullptr ? m->wire (part) : -1;
    auto* w = Wire::get (now);
    const auto who = w != nullptr ? w->owner.load() : 0u;
    if (now == wire.load() && who == whose.load()) return;
    drop();
    if (w != nullptr) w->ears.fetch_add (1);
    whose.store (who); wire.store (now);
}

void Ear::begin (int total) noexcept
{
    auto* w = Wire::get (wire.load (std::memory_order_acquire));
    const auto who = whose.load (std::memory_order_relaxed);
    if (w == nullptr || w->owner.load (std::memory_order_acquire) != who) { live = nullptr; reading = 0; fade = 0; return; }
    live = w; end = w->written.load (std::memory_order_acquire);
    // the newest block: this one, if it has played already, else the last one; from then on, straight on from there
    const auto n = (juce::uint64) total;
    if (reading != who || at > end || end - at > 4 * n + 4096) { reading = who; at = end >= n ? end - n : end; fade = 0; }
}

void Ear::read (float* d, int n) noexcept
{
    float pk = 0;
    for (int i = 0; i < n; ++i)
    {
        // (it hasn't played this far: hold on where we are, and come back in softly)
        if (live == nullptr || at >= end) { d[i] = 0; fade = 0; continue; }
        fade = juce::jmin (1.0f, fade + 0.01f);
        d[i] = fade * live->ring[(size_t) (at++ & (Wire::size - 1))];
        pk = juce::jmax (pk, std::abs (d[i]));
    }
    if (pk > peak.load (std::memory_order_relaxed)) peak.store (pk, std::memory_order_relaxed);
}
} // namespace rig::kin
