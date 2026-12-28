#include "Object.h"
#include "Synth.h"
#include "Dsp.h"

namespace rig
{
namespace keys { juce::String noteName (int); }

ObjectBlock::ObjectBlock() : Block (NodeType::Object, {
        Choice ("kind", "Object", ModelVoice::kindNames(), 0),
        P ("morph", "Morph", 0.0f, 100.0f, 70.0f, "%"),
        P ("size", "Size", 0.0f, 100.0f, 55.0f).dec (0).rand (15.0f, 100.0f),
        P ("material", "Material", 0.0f, 100.0f, 86.0f).dec (0).rand (45.0f, 100.0f),
        P ("stiff", "Stiffness", 0.0f, 100.0f, 50.0f, "%").rand (20.0f, 80.0f),
        P ("ring", "Ring", 0.05f, 60.0f, 3.0f, "s").mid (4.0f).dec (2).rand (0.8f, 14.0f),
        P ("body", "Body", 0.0f, 100.0f, 20.0f, "%").rand (0.0f, 70.0f),
        P ("rough", "Roughness", 0.0f, 100.0f, 20.0f, "%").rand (0.0f, 70.0f),
        P ("chaos", "Rattle", 0.0f, 100.0f, 5.0f, "%").rand (0.0f, 50.0f),
        P ("place", "Place", 0.0f, 100.0f, 22.0f, "%").rand (5.0f, 50.0f),
        P ("note", "Note", 12.0f, 84.0f, 40.0f).dec (0).fixed(),
        Choice ("chord", "Tuned to", { "One note", "Octaves", "Fifth", "Minor chord", "Major chord", "Cluster" }, 0),
        Choice ("by", "Rung by", { "This sound", "Track A", "Track B" }, 0),
        P ("mix", "Mix", 0.0f, 100.0f, 35.0f, "%").rand (15.0f, 50.0f),
        P ("level", "Level", -24.0f, 24.0f, 0.0f, "dB").fixed() })
{}

juce::String ObjectBlock::objectName() const
{
    const auto e = ModelVoice::ends (getChoice (pKind));
    const auto& m = ModelVoice::materialNames();
    const juce::String what = get (pMorph) < 50.0f ? e.first : e.second, of = m[juce::jlimit (0, m.size() - 1, juce::roundToInt (get (pMat) * 0.01f * (float) (m.size() - 1)))];
    return of + " " + what.toLowerCase();
}
juce::String ObjectBlock::getDetail() const { const int by = getChoice (pBy); return objectName() + (by > 0 ? juce::String (by == 1 ? ", rung by Track A" : ", rung by Track B") : juce::String()); }

juce::String ObjectBlock::formatValue (int i, float v) const
{
    if (i == pNote) return keys::noteName (juce::roundToInt (v));
    if (i == pMorph) { const auto e = ModelVoice::ends (getChoice (pKind)); if (v < 4.0f) return e.first; if (v > 96.0f) return e.second; }
    if (i == pMat) { const auto& m = ModelVoice::materialNames(); return m[juce::jlimit (0, m.size() - 1, juce::roundToInt (v * 0.01f * (float) (m.size() - 1)))]; }
    return Block::formatValue (i, v);
}

ModelVoice::Settings ObjectBlock::settings() const noexcept
{
    ModelVoice::Settings s;
    s.kind = getChoice (pKind); s.exciter = ModelVoice::Layer;
    s.morph = get (pMorph) * 0.01f; s.size = get (pSize) * 0.01f; s.material = get (pMat) * 0.01f; s.stiff = get (pStiff) * 0.01f; s.ring = get (pRing);
    s.body = get (pBody) * 0.01f; s.rough = get (pRough) * 0.01f; s.chaos = get (pChaos) * 0.01f; s.place = 0.02f + get (pPlace) * 0.0096f; s.force = 0.7f;
    return s;
}

float ObjectBlock::responseDb (double hz) const
{
    float r[ModelVoice::maxModes]; const auto s = settings();
    const int n = ModelVoice::modeRatios (s, r, 32);
    const double f0 = 440.0 * std::exp2 ((get (pNote) - 69.0) / 12.0);
    float top = 0;
    for (int i = 0; i < n; ++i)
    {
        const double d = std::log2 (hz / (f0 * r[i])) * 26.0;
        top = juce::jmax (top, (float) (std::exp (-d * d) * std::exp (-0.045 * i * (1.6 - s.material))));
    }
    return -18.0f + 26.0f * top;
}

void ObjectBlock::prepareImpl (double sr, int block)
{
    for (auto& v : voices) v.prepare (sr);
    on.fill (false); in.assign ((size_t) block, 0.0f); wl = in; wr = in; past.assign ((size_t) juce::nextPowerOfTwo ((int) (sr / 8.0)), 0.0f); pastAt = 0;
    kindNow = -1; heard = rung = hp = 0; gain = 1; quiet = 0;
}

void ObjectBlock::processImpl (juce::AudioBuffer<float>& b, int n) noexcept
{
    auto* l = b.getWritePointer (0); auto* r = b.getWritePointer (1);
    const float inPk = juce::jmax (b.getMagnitude (0, 0, n), b.getMagnitude (1, 0, n));
    const int by = getChoice (pBy);
    const float* other = nullptr;
    if (by > 0 && RigBuses::current != nullptr && (int) RigBuses::current->heard[(size_t) (by - 1)].size() >= n) other = RigBuses::current->heard[(size_t) (by - 1)].data();
    const float hpA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 60.0f / (float) sampleRate);
    float pk = 0;
    for (int i = 0; i < n; ++i)
    {
        const float x = by == 0 ? 0.5f * (l[i] + r[i]) : other != nullptr ? other[i] : 0.0f;
        hp += hpA * (x - hp); in[(size_t) i] = (x - hp) * 1.2f; pk = juce::jmax (pk, std::abs (in[(size_t) i]));
    }
    auto s = settings();
    // where a string is played, or a pipe is blown into, leaves out the harmonics that stand still there
    if (s.kind == ModelVoice::Wire || s.kind == ModelVoice::Pipe)
    {
        const float d = juce::jlimit (1.0f, (float) past.size() - 4.0f, (0.02f + 0.48f * s.place) * (float) sampleRate / (440.0f * std::exp2 ((get (pNote) - 69.0f) / 12.0f)));
        const int whole = (int) d, mask = (int) past.size() - 1; const float f = d - (float) whole;
        for (int i = 0; i < n; ++i)
        {
            const float x = in[(size_t) i]; past[(size_t) (pastAt & mask)] = x;
            const float a = past[(size_t) ((pastAt - whole) & mask)], c = past[(size_t) ((pastAt - whole - 1) & mask)]; ++pastAt;
            in[(size_t) i] = 0.75f * (x - 0.85f * (a + (c - a) * f));
        }
        pastAt &= mask;
    }
    // another kind of thing: start it afresh
    if (s.kind != kindNow) { kindNow = s.kind; for (auto& v : voices) v.reset(); on.fill (false); }
    static const int chords[6][3] { { 0, -99, -99 }, { 0, 12, -12 }, { 0, 7, 12 }, { 0, 3, 7 }, { 0, 4, 7 }, { 0, 1, 6 } };
    const int c = juce::jlimit (0, 5, getChoice (pChord));
    std::fill (wl.begin(), wl.begin() + n, 0.0f); std::fill (wr.begin(), wr.begin() + n, 0.0f);
    // nothing going in and nothing ringing: rest
    quiet = pk > 1.0e-5f || rung > 1.0e-5f ? 0 : quiet + n;
    if (quiet < (int) sampleRate)
        for (size_t k = 0; k < 3; ++k)
        {
            if (chords[c][k] == -99) { if (on[k]) { voices[k].reset(); on[k] = false; } continue; }
            const double hz = 440.0 * std::exp2 ((get (pNote) + (float) chords[c][k] - 69.0f) / 12.0f);
            if (! on[k]) { voices[k].start (hz, 0.8f, true, 17u + (juce::uint32) k * 91u); on[k] = true; }
            for (int i = 0; i < n; i += 32) voices[k].render (s, hz, in.data() + i, wl.data() + i, wr.data() + i, juce::jmin (32, n - i));
        }
    // things ring as loud as they please: brought, slowly, to about as loud as what rings them
    float wk = 0; for (int i = 0; i < n; ++i) wk = juce::jmax (wk, std::abs (wl[(size_t) i]), std::abs (wr[(size_t) i]));
    const float up = 1.0f - std::exp (-(float) n / (0.03f * (float) sampleRate)), down = 1.0f - std::exp (-(float) n / (0.6f * (float) sampleRate));
    heard += (pk - heard) * (pk > heard ? up : down); rung += (wk - rung) * (wk > rung ? up : down);
    if (heard > 0.003f && rung > 1.0e-5f && pk > heard * 0.3f)
    {
        const float to = juce::jlimit (0.02f, 40.0f, heard / rung);
        gain += (to - gain) * (1.0f - std::exp (-(float) n / ((to < gain ? 0.08f : 0.9f) * (float) sampleRate)));
    }
    const float mix = get (pMix) * 0.01f, wet = gain * dbToGain (get (pLevel)) * std::sin (mix * juce::MathConstants<float>::halfPi), dry = std::cos (mix * juce::MathConstants<float>::halfPi);
    for (int i = 0; i < n; ++i)
    {
        l[i] = l[i] * dry + dsp::fastTanh (wl[(size_t) i] * wet * 0.8f) * 1.25f;
        r[i] = r[i] * dry + dsp::fastTanh (wr[(size_t) i] * wet * 0.8f) * 1.25f;
    }
    updateMeters (inPk, juce::jmax (b.getMagnitude (0, 0, n), b.getMagnitude (1, 0, n)), 0.0f);
}
} // namespace rig
