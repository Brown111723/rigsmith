#pragma once

#include "Dsp.h"
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace rig
{
/** Makes a sound wide and thick without a reverb: four copies of its middle, each a few thousandths of a second late and
    drifting on its own, added to one side and taken away from the other. What was added is all side, so played in mono it
    cancels to nothing and the sound is exactly what it was. The bottom is left alone. */
class Widener
{
public:
    void prepare (double rate) { sr = rate; for (int k = 16; ; k *= 2) if (k > (int) (rate * 0.09) + 8) { line.assign ((size_t) k, 0.0f); break; } reset(); }
    void reset() noexcept { std::fill (line.begin(), line.end(), 0.0f); at = 0; hp1 = hp2 = 0; amountNow = -1; }
    /** amount, size, move: 0..1. below: nothing under this (Hz) is moved. */
    void process (float* l, float* r, int n, float amount, float size, float move, float below) noexcept
    {
        const int mask = (int) line.size() - 1; if (mask < 64) return;
        if (amountNow < 0) amountNow = amount;
        static const float ms[4] { 6.1f, 10.7f, 16.9f, 24.3f }, hz[4] { 0.113f, 0.187f, 0.149f, 0.231f };
        const float cut = 1.0f - std::exp (-6.2831853f * juce::jlimit (20.0f, 1000.0f, below) / (float) sr), stretch = 0.25f + 1.6f * size, sway = 0.45f * move * move + 0.05f * move;
        float from[4], step[4];
        for (int k = 0; k < 4; ++k)
        {
            // (a line through the block: slow enough that nothing else is needed)
            auto where = [&] (double p) { return (float) (sr * 0.001) * (ms[k] * stretch + sway * (1.0f + (float) std::sin (6.283185307179586 * p))) + 1.0f; };
            from[k] = where (phase[(size_t) k]); phase[(size_t) k] += hz[k] * n / sr; phase[(size_t) k] -= std::floor (phase[(size_t) k]);
            step[k] = (where (phase[(size_t) k]) - from[k]) / (float) n; if (last[(size_t) k] > 0.0f) { const float to = where (phase[(size_t) k]), glide = juce::jmin (1.0f, (float) n / (0.05f * (float) sr)); from[k] = last[(size_t) k]; step[k] = (to - from[k]) * glide / (float) n; }
            last[(size_t) k] = from[k] + step[k] * (float) n;
        }
        const float ease = 1.0f - std::exp (-1.0f / (0.01f * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (l[i] + r[i]); hp1 += cut * (m - hp1); const float h = m - hp1; hp2 += cut * (h - hp2);
            line[(size_t) at] = h - hp2;
            float w = 0; for (int k = 0; k < 4; ++k)
            {
                const float d = from[k] + step[k] * (float) i; const int a = (int) d; const float f = d - (float) a;
                const float x = line[(size_t) ((at - a) & mask)], y = line[(size_t) ((at - a - 1) & mask)]; w += (k & 1 ? -1.0f : 1.0f) * (x + (y - x) * f);
            }
            amountNow += (amount - amountNow) * ease; w *= 0.62f * amountNow;
            l[i] += w; r[i] -= w; at = (at + 1) & mask;
        }
    }
private:
    double sr = 48000; std::vector<float> line; int at = 0; float hp1 = 0, hp2 = 0, amountNow = -1;
    std::array<double, 4> phase { 0.0, 0.31, 0.57, 0.83 }; std::array<float, 4> last {};
};

/** Unison for a sound that is already made (an object ringing, a recording): more of it, each a little out of tune and to
    one side. Each copy is read from a short memory a hair too fast or too slow, in two overlapping turns. */
class Crowd
{
public:
    void prepare (double rate) { sr = rate; int k = 64; while (k < (int) (rate * 0.05) + 8) k *= 2; for (auto& x : line) x.assign ((size_t) k, 0.0f); reset(); }
    void reset() noexcept { for (auto& x : line) std::fill (x.begin(), x.end(), 0.0f); at = 0; low[0] = low[1] = 0; for (size_t k = 0; k < turn.size(); ++k) turn[k] = 0.137 * (double) k; }
    /** voices: 2..8 in all; cents: how far the outermost are out; spread 0..1. */
    void process (float* l, float* r, int n, int voices, float cents, float spread) noexcept
    {
        const int mask = (int) line[0].size() - 1, more = juce::jlimit (1, 7, voices - 1); if (mask < 63) return;
        const float room = 0.028f * (float) sr, cut = 1.0f - std::exp (-6.2831853f * 110.0f / (float) sr), norm = 1.0f / std::sqrt (1.0f + 0.72f * (float) more);
        float gl[7], gr[7]; double inc[7]; bool up[7];
        for (int k = 0; k < more; ++k)
        {
            const float place = ((k & 1) ? -1.0f : 1.0f) * (float) (k / 2 + 1) / (float) ((more + 1) / 2), c = cents * place * (0.93f + 0.07f * (float) (k % 3));
            up[k] = c > 0; inc[k] = std::abs (std::exp2 (c / 1200.0) - 1.0) / room; const float pan = place * spread * ((k & 2) ? -1.0f : 1.0f);
            gl[k] = 0.85f * std::sqrt (1.0f - pan); gr[k] = 0.85f * std::sqrt (1.0f + pan);
        }
        for (int i = 0; i < n; ++i)
        {
            // (the bottom is one voice: several of it only wobble)
            low[0] += cut * (l[i] - low[0]); low[1] += cut * (r[i] - low[1]); line[0][(size_t) at] = l[i] - low[0]; line[1][(size_t) at] = r[i] - low[1];
            float a = line[0][(size_t) at], b = line[1][(size_t) at];
            for (int k = 0; k < more; ++k)
            {
                auto& t = turn[(size_t) k]; t += inc[k]; if (t >= 1.0) t -= 1.0;
                for (int h = 0; h < 2; ++h)
                {
                    float x = (float) t + 0.5f * (float) h; if (x >= 1.0f) x -= 1.0f;
                    const float d = 48.0f + (up[k] ? 1.0f - x : x) * room, y = 1.0f - 2.0f * std::abs (x - 0.5f), g = y * y * (3.0f - 2.0f * y); const int j = (int) d; const float f = d - (float) j;
                    const size_t p = (size_t) ((at - j) & mask), q = (size_t) ((at - j - 1) & mask);
                    a += g * gl[k] * (line[0][p] + (line[0][q] - line[0][p]) * f); b += g * gr[k] * (line[1][p] + (line[1][q] - line[1][p]) * f);
                }
            }
            l[i] = low[0] + a * norm; r[i] = low[1] + b * norm; at = (at + 1) & mask;
        }
    }
private:
    double sr = 48000; std::vector<float> line[2]; int at = 0; float low[2] {}; std::array<double, 7> turn {};
};
} // namespace rig
