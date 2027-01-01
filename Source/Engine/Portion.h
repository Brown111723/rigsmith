#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

namespace rig
{
/** The part of a sound an effect works on: a range of it from low to high, and the hits or what rings after them. The rest
    goes round the effect untouched, and the two add up to the sound again. Audio thread, but for prepare(). */
class Portion
{
public:
    static constexpr float lowest = 20.0f, highest = 20000.0f;
    /** mostLate: a power of two over the most an effect can be late. */
    void prepare (double rate, int maxBlock, int mostLate = 8192)
    {
        sr = rate; rest.setSize (2, juce::jmax (1, maxBlock), false, true, true); whole.setSize (2, juce::jmax (1, maxBlock), false, true, true);
        late.setSize (2, mostLate, false, true, true); reset();
    }
    void reset() noexcept { for (auto& f : filters) for (auto& c : f) c = {}; late.clear(); lateAt = 0; fast = slow = gate = 0; hold = 0; amount = 0; loNow = hiNow = 0; }
    /** Whether there is anything to do (or to fade out of). */
    bool busy (float lo, float hi, int part) const noexcept { return amount > 0.0f || lo > lowest * 1.02f || hi < highest * 0.98f || part != 0; }

    /** Leaves in b what the effect gets, and keeps the rest. part: 0 all of it, 1 the hits, 2 what rings. */
    void split (juce::AudioBuffer<float>& b, int n, float lo, float hi, int part) noexcept
    {
        const bool want = lo > lowest * 1.02f || hi < highest * 0.98f || part != 0;
        // (the handles glide: no zip, and never past each other)
        lo = juce::jlimit (lowest, highest, lo); hi = juce::jlimit (lo * 1.1f, highest * 1.1f, hi);
        if (loNow <= 0) { loNow = lo; hiNow = hi; } const float glide = 1.0f - std::exp (-(float) n / (0.02f * (float) sr)); loNow += (lo - loNow) * glide; hiNow += (hi - hiNow) * glide;
        const bool low = loNow > lowest * 1.01f, high = hiNow < highest * 0.99f; const Shape a = shape (loNow), z = shape (hiNow);
        const float fastUp = coef (0.0003f), fastDown = coef (0.012f), slowUp = coef (0.012f), slowDown = coef (0.12f), open = coef (0.0004f), close = coef (part == 1 ? 0.035f : 0.045f), ease = coef (0.015f);
        float env = 0, h = gate; auto* dl = b.getWritePointer (0); auto* dr = b.getWritePointer (1); auto* rl = rest.getWritePointer (0); auto* rr = rest.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            amount += ((want ? 1.0f : 0.0f) - amount) * ease;
            if (part != 0)
            {
                // a hit: louder, all at once, than it has lately been
                env = juce::jmax (std::abs (dl[i]), std::abs (dr[i])); fast += (env - fast) * (env > fast ? fastUp : fastDown); slow += (fast - slow) * (fast > slow ? slowUp : slowDown);
                if (fast > slow * 1.6f + 0.0008f) hold = (int) (0.02 * sr); else if (hold > 0) --hold;
                h += ((hold > 0 ? 1.0f : 0.0f) - h) * (hold > 0 ? open : close);
            }
            const float keep = part == 0 ? 1.0f : part == 1 ? h : 1.0f - h;
            for (int c = 0; c < 2; ++c)
            {
                float& x = c == 0 ? dl[i] : dr[i]; float in = x, out = 0;
                if (low) { float below, above; cross (filters[0][(size_t) c], a, in, below, above); in = above; if (high) below = around (filters[2][(size_t) c], z, below); out += below; }
                if (high) { float below, above; cross (filters[1][(size_t) c], z, in, below, above); in = below; out += above; }
                out += in * (1.0f - keep); in *= keep;
                x = in + out * (1.0f - amount); (c == 0 ? rl[i] : rr[i]) = out * amount;
            }
        }
        gate = h; if (! want && amount < 1.0e-4f) { amount = 0; loNow = 0; }
    }
    /** Puts the rest back, as late as the effect is. only: the rest isn't heard (to listen to the range alone). */
    void join (juce::AudioBuffer<float>& b, int n, int latency, bool only) noexcept
    {
        latency = juce::jlimit (0, late.getNumSamples() - 1, latency); const int mask = late.getNumSamples() - 1;
        for (int c = 0; c < 2; ++c)
        {
            auto* d = b.getWritePointer (c); auto* r = rest.getWritePointer (c); auto* q = late.getWritePointer (c); int at = lateAt;
            for (int i = 0; i < n; ++i) { q[at & mask] = r[i]; const float x = q[(at - latency) & mask]; if (! only) d[i] += x; ++at; }
        }
        lateAt = (lateAt + n) & mask;
    }
    juce::AudioBuffer<float> whole;       // the sound as it came, for a bypass to fade to
private:
    /** Linkwitz-Riley, 24 dB an octave: the two sides add up flat. */
    struct Shape { float g = 0, a = 0, b = 0, c = 0; };
    struct State { float s1 = 0, s2 = 0, t1 = 0, t2 = 0, u1 = 0, u2 = 0; };
    Shape shape (float hz) const noexcept { Shape q; q.g = std::tan (juce::MathConstants<float>::pi * juce::jlimit (10.0f, (float) sr * 0.47f, hz) / (float) sr); q.a = 1.0f / (1.0f + q.g * (q.g + root2)); q.b = q.g * q.a; q.c = q.g * q.b; return q; }
    static void svf (const Shape& q, float& i1, float& i2, float x, float& lp, float& bp) noexcept { const float v3 = x - i2, v1 = q.a * i1 + q.b * v3, v2 = i2 + q.b * i1 + q.c * v3; i1 = 2 * v1 - i1; i2 = 2 * v2 - i2; lp = v2; bp = v1; }
    static void cross (State& s, const Shape& q, float x, float& below, float& above) noexcept
    {
        float lp, bp; svf (q, s.s1, s.s2, x, lp, bp); const float hp = x - root2 * bp - lp; float l2, b2, h2, hb;
        svf (q, s.t1, s.t2, lp, l2, b2); below = l2; svf (q, s.u1, s.u2, hp, h2, hb); above = hp - root2 * hb - h2;
    }
    /** What the two sides of a crossover add up to: it lines the lows up with the rest. */
    static float around (State& s, const Shape& q, float x) noexcept { float lp, bp; svf (q, s.s1, s.s2, x, lp, bp); return x - 2.0f * root2 * bp; }
    float coef (float seconds) const noexcept { return 1.0f - std::exp (-1.0f / (seconds * (float) sr)); }
    static constexpr float root2 = 1.41421356f;
    double sr = 48000; std::array<std::array<State, 2>, 3> filters {}; juce::AudioBuffer<float> rest, late; int lateAt = 0, hold = 0;
    float fast = 0, slow = 0, gate = 0, amount = 0, loNow = 0, hiNow = 0;
};

/** Sets an effect's range from words, for Claude: "range" = "200-4000", "above 2 kHz", "below 300", "off"; "works_on" = "all", "hits", "sustain".
    False when the key is neither. */
template <typename Effect>
bool setRangeBy (Effect& x, const juce::String& key, const juce::String& value)
{
    const auto k = key.trim().toLowerCase().removeCharacters (" _"), v = value.trim().toLowerCase();
    if (k == "workson") { x.rangePart = v.startsWith ("hit") || v.startsWith ("att") ? 1 : v.startsWith ("sus") || v.startsWith ("ring") ? 2 : 0; return true; }
    if (k != "range" && k != "frequencyrange") return false;
    std::vector<float> n; juce::String d; const auto text = v + " ";
    for (int i = 0; i < text.length(); ++i)
    {
        const auto c = text[i]; if (juce::CharacterFunctions::isDigit (c) || (c == '.' && d.isNotEmpty())) { d << juce::String::charToString (c); continue; }
        if (d.isNotEmpty()) { const auto rest = text.substring (i).trimStart(); n.push_back (d.getFloatValue() * (rest.startsWith ("k") ? 1000.0f : 1.0f)); d.clear(); }
    }
    if (n.empty()) { x.rangeOn = false; return true; }
    float lo = 20.0f, hi = 20000.0f; if (n.size() > 1) { lo = juce::jmin (n[0], n[1]); hi = juce::jmax (n[0], n[1]); } else if (v.contains ("below") || v.contains ("under") || v.contains ("<")) hi = n[0]; else lo = n[0];
    x.rangeLo = juce::jlimit (20.0f, 18000.0f, lo); x.rangeHi = juce::jlimit (x.rangeLo.load() * 1.1f, 20000.0f, hi); x.rangeOn = true; return true;
}
} // namespace rig
