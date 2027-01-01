#include "Ghost.h"
#include "Kin.h"
#include <juce_events/juce_events.h>

namespace rig
{
namespace
{
/** Every Ghost there is, so that each finds its track as tracks come and go. */
struct Seances : juce::Timer, juce::DeletedAtShutdown
{
    ~Seances() override { stopTimer(); here() = nullptr; }
    static Seances*& here() { static Seances* s = nullptr; return s; }
    static juce::CriticalSection& lock() { static juce::CriticalSection c; return c; }
    static std::vector<GhostBlock*>& all() { static std::vector<GhostBlock*> v; return v; }
    static void add (GhostBlock* g) { const juce::ScopedLock sl (lock()); all().push_back (g); if (here() == nullptr && juce::MessageManager::getInstanceWithoutCreating() != nullptr) { here() = new Seances(); here()->startTimer (400); } }
    static void remove (GhostBlock* g) { const juce::ScopedLock sl (lock()); auto& v = all(); v.erase (std::remove (v.begin(), v.end(), g), v.end()); }
    void timerCallback() override { const juce::ScopedLock sl (lock()); for (auto* g : all()) g->look(); }
};
}

GhostBlock::GhostBlock() : Block (NodeType::Ghost, {
        P ("mix", "Possession", 0.0f, 100.0f, 75.0f, "%").rand (55.0f, 100.0f),
        P ("detail", "Detail", 4.0f, (float) maxBands, 24.0f, "bands").dec (0).rand (10.0f, 32.0f),
        P ("hang", "Hang on", 0.01f, 8.0f, 0.12f, "s").mid (0.4f).dec (2).rand (0.04f, 1.5f),
        P ("shift", "Shift", -24.0f, 24.0f, 0.0f, "st").dec (0),
        Choice ("silent", "When it is silent", { "Fades away", "Stays itself", "Keeps the last" }, 0),
        P ("level", "Level", -24.0f, 24.0f, 0.0f, "dB").fixed() })
{ Seances::add (this); }
GhostBlock::~GhostBlock() { Seances::remove (this); }

juce::String GhostBlock::getDetail() const { const auto h = ear.hears(); return h.isEmpty() ? juce::String ("Choose a track") : "by " + kin::earName (h); }
juce::String GhostBlock::formatValue (int i, float v) const { if (i == pHang && v < 0.995f) return juce::String (juce::roundToInt (v * 1000)) + " ms"; return Block::formatValue (i, v); }
juce::ValueTree GhostBlock::toState() const { auto v = Block::toState(); if (ear.hears().isNotEmpty()) v.setProperty ("haunted", ear.hears(), nullptr); return v; }
void GhostBlock::fromState (const juce::ValueTree& v) { Block::fromState (v); ear.listenTo (v["haunted"].toString()); }

float GhostBlock::responseDb (double hz) const
{
    const int n = shownBands.load(); if (n < 2) return 0.0f; const float at = juce::jlimit (0.0f, (float) n - 1.001f, (float) (std::log (juce::jmax (20.0, hz) / 90.0) / std::log (100.0)) * (float) (n - 1)); const int k = (int) at; const float f = at - (float) k;
    return juce::jlimit (-30.0f, 18.0f, gainToDb (shown[(size_t) k].load() * (1 - f) + shown[(size_t) k + 1].load() * f));
}

void GhostBlock::Bank::set (int n, float shift, double rate) noexcept
{
    const float ratio = std::pow (100.0f, 1.0f / (float) (n - 1)), q = 1.15f / (std::sqrt (ratio) - 1.0f / std::sqrt (ratio)), turn = std::exp2 (shift / 12.0f);
    for (int k = 0; k < n; ++k) { const float hz = juce::jlimit (30.0f, (float) rate * 0.45f, centre (k, n) * turn); g.v[k] = std::tan (juce::MathConstants<float>::pi * hz / (float) rate); this->k.v[k] = 1.0f / q; a.v[k] = 1.0f / (1.0f + g.v[k] * (g.v[k] + this->k.v[k])); }
}
void GhostBlock::Pass::run (const Bank& b, int n, float x, float* out) noexcept
{
    n = (n + 3) & ~3;   // (whole lanes: the ones past the end are silent)
    for (int i = 0; i < n; ++i)
    {
        const float v3 = x - s2.v[i], v1 = b.a.v[i] * (s1.v[i] + b.g.v[i] * v3), v2 = s2.v[i] + b.g.v[i] * v1; s1.v[i] = 2 * v1 - s1.v[i]; s2.v[i] = 2 * v2 - s2.v[i]; const float y = v1 * b.k.v[i];
        const float w3 = y - t2.v[i], w1 = b.a.v[i] * (t1.v[i] + b.g.v[i] * w3), w2 = t2.v[i] + b.g.v[i] * w1; t1.v[i] = 2 * w1 - t1.v[i]; t2.v[i] = 2 * w2 - t2.v[i]; out[i] = w1 * b.k.v[i];
    }
}

void GhostBlock::prepareImpl (double, int block)
{
    other.assign ((size_t) juce::jmax (1, block), 0.0f); passIts = passL = passR = {}; envIts = envMine = {}; for (auto& v : gain.v) v = 1; bands = 0; shifted = -999; loudest = amount = wetIs = dryIs = 0; even = 1; mine = its = {};
}

void GhostBlock::processImpl (juce::AudioBuffer<float>& b, int n) noexcept
{
    const bool there = ear.set() && ear.found(); const float want = there ? get (pMix) * 0.01f : 0.0f; if (ear.set()) { ear.begin (n); ear.read (other.data(), n); } else std::fill (other.begin(), other.begin() + n, 0.0f);
    if (want <= 0 && amount < 1.0e-4f) { amount = 0; shownBands.store (0); return; }
    const float sr = (float) sampleRate; const int count = juce::jlimit (4, maxBands, juce::roundToInt (get (pDetail)));
    if (const float s = get (pShift); count != bands || s != shifted) { if (count != bands) { mine = its = {}; passIts = passL = passR = {}; envIts = envMine = {}; } bands = count; shifted = s; mine.set (bands, 0, sampleRate); its.set (bands, -s, sampleRate); }
    const float up = 1.0f - std::exp (-1.0f / (0.004f * sr)), down = 1.0f - std::exp (-1.0f / (juce::jmax (0.008f, get (pHang) * 0.5f) * sr)), mineUp = 1.0f - std::exp (-1.0f / (0.012f * sr)), mineDown = 1.0f - std::exp (-1.0f / (0.07f * sr));
    const float ease = 1.0f - std::exp (-1.0f / (0.02f * sr)), glide = 1.0f - std::exp (-16.0f / (0.004f * sr)), level = dbToGain (get (pLevel)); const int silent = getChoice (pSilent);
    auto* l = b.getWritePointer (0); auto* r = b.getWritePointer (1); alignas (16) float o[maxBands], x[maxBands], y[maxBands]; Lanes to = gain, step; const int lanes = (bands + 3) & ~3;
    for (int at = 0; at < n; at += 16)
    {
        const int m = juce::jmin (16, n - at);
        // what the other is, band by band, against the loudest it has lately been
        double sumIts = 0, sumMine = 0; for (int k = 0; k < bands; ++k) { sumIts += envIts.v[k] * envIts.v[k]; sumMine += envMine.v[k] * envMine.v[k]; }
        const float eIts = (float) std::sqrt (sumIts / bands), eMine = (float) std::sqrt (sumMine / bands); loudest = juce::jmax (eIts, loudest * (1.0f - 16.0f / (5.0f * sr)), 1.0e-5f); const float here = juce::jlimit (0.0f, 1.0f, eIts / loudest), speaks = juce::jlimit (0.0f, 1.0f, (here - 0.02f) / 0.08f);
        for (int k = 0; k < bands; ++k)
        {
            const float shape = (envIts.v[k] / (eIts + 1.0e-7f)) / std::pow (envMine.v[k] / (eMine + 1.0e-7f) + 0.06f, 0.75f); float g = juce::jlimit (0.0f, 9.0f, shape) * even;
            if (silent == Fades) g *= juce::jmin (1.0f, here * 1.5f); else if (silent == Stays) { if (speaks < 0.5f) g = to.v[k]; } else if (speaks < 0.5f) g = to.v[k];
            to.v[k] = g;
        }
        for (int k = 0; k < lanes; ++k) step.v[k] = (to.v[k] - gain.v[k]) * glide / (float) m;
        const float now = silent == Stays ? want * speaks : want;
        for (int i = at; i < at + m; ++i)
        {
            passIts.run (its, bands, other[(size_t) i], o); passL.run (mine, bands, l[i], x); passR.run (mine, bands, r[i], y); float wl = 0, wr = 0;
            for (int k = 0; k < lanes; ++k)
            {
                const float a = std::abs (o[k]), c = std::abs (x[k]) + std::abs (y[k]); envIts.v[k] += (a - envIts.v[k]) * (a > envIts.v[k] ? up : down); envMine.v[k] += (c - envMine.v[k]) * (c > envMine.v[k] ? mineUp : mineDown); gain.v[k] += step.v[k];
            }
            for (int k = 0; k < bands; ++k) { wl += x[k] * gain.v[k]; wr += y[k] * gain.v[k]; }
            amount += (now - amount) * ease; wetIs += (wl * wl + wr * wr - wetIs) * 0.00002f; dryIs += (l[i] * l[i] + r[i] * r[i] - dryIs) * 0.00002f;
            l[i] = (l[i] * (1.0f - amount) + wl * amount * level); r[i] = (r[i] * (1.0f - amount) + wr * amount * level);
        }
        // as loud as it came, over time, while the other speaks
        if (speaks > 0.5f && here > 0.25f && wetIs > 1.0e-9f) { const float fix = juce::jlimit (0.25f, 6.0f, even * std::sqrt (dryIs / wetIs) * (silent == Fades ? 0.9f : 1.0f)); even += (fix - even) * (1.0f - std::exp (-16.0f / (0.6f * sr))); }
    }
    for (int k = 0; k < bands; ++k) shown[(size_t) k].store (1.0f + (gain.v[k] - 1.0f) * amount, std::memory_order_relaxed); shownBands.store (bands, std::memory_order_relaxed);
}
} // namespace rig
