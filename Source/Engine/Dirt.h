#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

namespace rig
{
/** Eight ways to break a sound. On a layer they work on each note by itself (a chord stays a chord, however hard it is
    driven), which no effect after the notes are mixed can do. */
struct Dirt
{
    enum Type { Warm = 0, Tube, Fold, Fuzz, Crush, Octave, Shred, Scream, numTypes };
    static const juce::StringArray& names() { static const juce::StringArray n { "Warm", "Tube", "Fold", "Fuzz", "Crush", "Octave", "Shred", "Scream" }; return n; }
    static const char* about (int t)
    {
        static const char* a[] { "Soft and round", "Leans to one side: thick low mids", "Folds the peaks back: hollow, metallic", "Square and spluttering as it dies", "Fewer samples, fewer bits", "The octave above, torn out of it", "Scrambles the numbers themselves", "A resonance pushed until it howls" };
        return a[juce::jlimit (0, (int) numTypes - 1, t)];
    }
    float hold = 0, count = 0, prev = 0, dcX = 0, dcY = 0, z1 = 0, z2 = 0;
    void reset() noexcept { *this = {}; }
    float process (int type, float x, float d, float sr) noexcept
    {
        // twice over, half way between samples: half the aliasing for a multiply
        const float a = shape (type, 0.5f * (x + prev), d, sr), b = shape (type, x, d, sr);
        prev = x;
        float y = 0.5f * (a + b);
        const float dc = y - dcX + 0.9985f * dcY; dcX = y; dcY = dc;
        return dc;
    }

private:
    static float th (float x) noexcept { return std::tanh (x); }
    float shape (int type, float x, float d, float sr) noexcept
    {
        switch (type)
        {
            case Warm: { const float g = 1.0f + 7.0f * d; return th (x * g) / th (juce::jmin (g, 2.2f)); }
            case Tube: { const float g = 1.0f + 16.0f * d * d + 2.0f * d, o = 0.45f * d; const float y = th (x * g + o) - th (o); return (y + 0.18f * d * y * y) * 0.85f; }
            case Fold: { const float g = 1.0f + 8.0f * d; return std::sin (x * g * 1.5f) * 0.8f; }
            case Fuzz: { const float g = 2.0f + 90.0f * d * d, dead = 0.05f * d; const float y = std::abs (x) < dead ? 0.0f : x - (x > 0 ? dead : -dead); return th (y * g) * 0.62f; }
            case Crush:
            {
                count += (1.0f / (1.0f + 45.0f * d * d)) * 0.5f * (48000.0f / sr) * 2.0f;
                if (count >= 1.0f) { count -= std::floor (count); const float q = std::exp2 (12.0f - 9.5f * d); hold = std::round (th (x * (1.0f + d)) * q) / q; }
                return hold;
            }
            case Octave: { const float g = 1.0f + 9.0f * d; const float y = std::abs (x) * 2.0f; return th ((x * (1.0f - d) + (y - 0.35f) * d) * g) * 0.7f; }
            case Shred:
            {
                const int q = (int) (th (x * (1.0f + 2.0f * d)) * 2047.0f), m = q ^ ((q << 1) & (int) (2047.0f * d)) ^ ((q >> 2) & (int) (900.0f * d));
                return (x * (1.0f - d) + (float) juce::jlimit (-2600, 2600, m) / 2600.0f * d) * 0.8f;
            }
            default:
            {
                const float f = juce::jmin (0.4f, 2.0f * std::sin (3.14159f * 1150.0f / (2.0f * sr)));
                z1 += f * z2; const float h = x - z1 - 0.24f * z2; z2 += f * h;
                return th ((x * (0.6f + d) + z2 * 3.6f * d) * (1.0f + 11.0f * d * d)) * 0.68f;
            }
        }
    }
};
} // namespace rig
