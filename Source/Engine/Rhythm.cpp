#include "Rhythm.h"

namespace rig
{
namespace { const double beatsOf[] { 4.0, 2.0, 1.5, 1.0, 0.75, 0.5, 1.0 / 3.0, 0.375, 0.25, 1.0 / 6.0, 0.125 }; }
const juce::StringArray& rhythmRates() { static const juce::StringArray r { "1/1", "1/2", "1/4.", "1/4", "1/8.", "1/8", "1/8T", "1/16.", "1/16", "1/16T", "1/32" }; return r; }
double rhythmBeats (int c) noexcept { return beatsOf[juce::jlimit (0, (int) std::size (beatsOf) - 1, c)]; }

void addRhythmSpecs (std::vector<ParamSpec>& s, bool master)
{
    auto pc = [] (const char* id, const char* n, float d, float a, float b) { return P (id, n, 0.0f, 100.0f, d, "%").rand (a, b); };
    s.push_back (Toggle ("rhythm", "Rhythm", false));
    s.push_back (Choice ("rfrom", "Pattern from", { "Its own", "Layer 1", "Layer 2", "Layer 3", "Layer 4", "Master" }, 0));
    s.push_back (Choice ("rmode", "Rhythm plays", { "Gate", "Strike" }, 0));
    s.push_back (Choice ("rrate", "Step", rhythmRates(), 8));
    s.push_back (P ("rsteps", "Steps", 1.0f, 16.0f, 16.0f).dec (0).rand (5.0f, 16.0f));
    s.push_back (pc ("rswing", "Swing", 0.0f, 0.0f, 45.0f));
    s.push_back (pc ("rdepth", "Depth", 100.0f, 70.0f, 100.0f));
    s.push_back (pc ("rlen", "Length", master ? 70.0f : 60.0f, 15.0f, 100.0f));
    s.push_back (pc ("rshape", "Shape", 30.0f, 0.0f, 100.0f));
    s.push_back (pc ("rchance", "Chance", 100.0f, 55.0f, 100.0f));
    s.push_back (Choice ("rstart", "Starts", { "With the song", "With the key" }, 0));
    static const float four[16] { 1, .3f, .55f, .3f, .85f, .3f, .55f, .4f, 1, .3f, .55f, .3f, .85f, .4f, .6f, .5f };
    for (int i = 0; i < 16; ++i) s.push_back (P ("rl" + juce::String (i + 1), "Step " + juce::String (i + 1), 0.0f, 1.0f, four[i]).dec (2));
    for (int i = 0; i < 16; ++i) s.push_back (P ("rp" + juce::String (i + 1), "Step " + juce::String (i + 1) + " pitch", -24.0f, 24.0f, 0.0f, "st").dec (0).fixed());
}

void RhythmPlayer::begin (const Block& b, int base, int slot, double sr, double freeBpm) noexcept
{
    using R = RhythmIds;
    auto g = [&] (int i) { return b.get (base + i); };
    RigBuses::Pattern own;
    own.rate = juce::roundToInt (g (R::Rate)); own.steps = juce::jlimit (1, 16, juce::roundToInt (g (R::Steps)));
    own.swing = g (R::Swing) * 0.01f; own.chance = g (R::Chance) * 0.01f; own.fromKey = g (R::Start) > 0.5f; own.set = true;
    for (int i = 0; i < 16; ++i) { own.level[i] = g (R::L1 + i); own.pitch[i] = g (R::P1 + i); }
    p = own; salt = slot;
    if (auto* bus = RigBuses::current)
    {
        bus->patterns[(size_t) juce::jlimit (0, 4, slot)] = own;
        if (const int from = juce::roundToInt (g (R::From)); from > 0 && from - 1 != slot && bus->patterns[(size_t) (from - 1)].set) { p = bus->patterns[(size_t) (from - 1)]; salt = from - 1; }
    }
    on = g (R::On) > 0.5f; strike = g (R::Mode) > 0.5f;
    depth = g (R::Depth) * 0.01f; length = juce::jmax (0.03f, g (R::Length) * 0.01f); shape = g (R::Shape) * 0.01f; fromKey = p.fromKey;
    const double bpm = RigIo::bpm > 0.0 ? RigIo::bpm : freeBpm, beats = rhythmBeats (p.rate);
    inc = bpm / 60.0 / sr / beats;
    smooth = 1.0f - std::exp (-1.0f / (0.0015f * (float) sr));
    if (! fromKey && RigIo::ppq >= 0.0)
    {
        const double want = (RigIo::ppq + RigIo::offset * bpm / 60.0 / sr) / beats;
        // the same place, give or take rounding, unless the song jumped
        if (std::abs (want - pos) > 1.0e-6) { if (std::abs (want - pos) > 0.5) last = (juce::int64) at (want).step - (at (want).x < 0.3f ? 1 : 0); pos = want; }
    }
}

RhythmPlayer::Now RhythmPlayer::at (double q) const noexcept
{
    Now n;
    const double pair = std::floor (q * 0.5), f = q - 2.0 * pair, first = 1.0 + 0.6 * p.swing;
    const bool second = f >= first;
    n.step = (juce::int64) pair * 2 + (second ? 1 : 0);
    n.x = (float) (second ? (f - first) / (2.0 - first) : f / first);
    n.index = (int) (((n.step % p.steps) + p.steps) % p.steps);
    n.level = p.level[n.index]; n.pitch = juce::roundToInt (p.pitch[n.index]);
    if (p.chance < 0.995f)
    {
        // the quieter a step, the sooner it is left out; the same every time the song passes
        auto h = (juce::uint32) n.step * 2654435761u + (juce::uint32) salt * 40503u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
        if ((float) (h & 0xffff) / 65535.0f > p.chance + (1.0f - p.chance) * n.level * n.level * n.level) n.level = 0;
    }
    return n;
}

int RhythmPlayer::until (int most) const noexcept
{
    const double pair = std::floor (pos * 0.5), f = pos - 2.0 * pair, first = 1.0 + 0.6 * p.swing;
    const bool second = f >= first;
    const double begins = second ? first : 0.0, span = second ? 2.0 - first : first;
    double left = begins + span - f;
    if (const double off = begins + span * length - f; length < 0.995f && off > inc * 0.01) left = juce::jmin (left, off);
    return juce::jlimit (1, juce::jmax (1, most), (int) std::ceil (left / juce::jmax (1.0e-12, inc) + 1.0e-6));
}

void RhythmPlayer::gate (float* l, float* r, int n) noexcept
{
    for (int s = 0; s < n; s += 16)
    {
        const auto w = at (pos + inc * s);
        float e = 0;
        if (w.x < length || length >= 0.995f) { const float u = juce::jlimit (0.0f, 1.0f, w.x / length); e = 1.0f - shape + shape * (1.0f - u) * (1.0f - u); }
        const float want = 1.0f - depth * (1.0f - w.level * e);
        for (int i = s; i < juce::jmin (n, s + 16); ++i) { gain += (want - gain) * smooth; l[i] *= gain; r[i] *= gain; }
    }
}
} // namespace rig
