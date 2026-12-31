#include "Judge.h"
#include "Backstage.h"
#include <juce_dsp/juce_dsp.h>

namespace rig::judge
{
using T = Traits;
static float db (double power) { return (float) (10.0 * std::log10 (power + 1.0e-12)); }

Traits Traits::of (const float* l, const float* r, int n, double rate)
{
    Traits t; if (n < (int) (rate * 0.2)) return t;
    double all = 0, diff = 0, sum = 0; float peak = 0;
    for (int i = 0; i < n; ++i)
    {
        if (! std::isfinite (l[i]) || ! std::isfinite (r[i])) return t;
        peak = juce::jmax (peak, std::abs (l[i]), std::abs (r[i])); const double m = 0.5 * (l[i] + r[i]), s = 0.5 * (l[i] - r[i]); all += m * m; diff += s * s; sum += m * m;
    }
    if (peak < 1.0e-3f) return t;
    all /= n; diff /= n; sum /= n;
    // its level every hundredth of a second (over twice that)
    const int hop = (int) (rate * 0.01); std::vector<float> e; for (int at = 0; at + 2 * hop <= n; at += hop) { double p = 0; for (int i = 0; i < 2 * hop; ++i) { const double m = 0.5 * (l[at + i] + r[at + i]); p += m * m; } e.push_back (db (p / (2 * hop))); }
    float top = -200; for (float x : e) top = juce::jmax (top, x);
    int jumps = 0; double mean = 0, sq = 0; int heard = 0; for (size_t i = 0; i < e.size(); ++i) if (e[i] > top - 40) { if (i > 0 && e[i] - e[i - 1] > 5) ++jumps; mean += e[i]; ++heard; }
    mean /= juce::jmax (1, heard); for (float x : e) if (x > top - 40) sq += (x - mean) * (x - mean);
    double best = 0; for (int at = 0; at + 10 * hop <= n; at += 5 * hop) { double p = 0; for (int i = 0; i < 10 * hop; ++i) { const double m = 0.5 * (l[at + i] + r[at + i]); p += m * m; } best = juce::jmax (best, p / (10 * hop)); }
    t.v[Loud] = db (best); t.v[Crest] = 20.0f * std::log10 (peak) - db (all); t.v[Jumps] = (float) (jumps * rate / n); t.v[Moves] = (float) std::sqrt (sq / juce::jmax (1, heard)); t.v[Side] = db (diff / (sum + 1.0e-12));
    // its spectrum
    const int order = rate > 30000 ? 12 : 11, N = 1 << order; juce::dsp::FFT fft (order); std::vector<float> buf ((size_t) N * 2), win ((size_t) N); for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (6.2831853f * (float) i / N);
    std::vector<double> power ((size_t) N / 2, 0.0); std::vector<std::pair<double, double>> middles; double most = 0;
    for (int at = 0; at + N <= n; at += N / 2)
    {
        for (int i = 0; i < N; ++i) buf[(size_t) i] = 0.5f * (l[at + i] + r[at + i]) * win[(size_t) i]; std::fill (buf.begin() + N, buf.end(), 0.0f); fft.performFrequencyOnlyForwardTransform (buf.data(), true);
        double p = 0, c = 0; for (int i = 1; i < N / 2; ++i) { const double q = (double) buf[(size_t) i] * buf[(size_t) i]; power[(size_t) i] += q; p += q; c += q * i * rate / N; } middles.push_back ({ p, p > 0 ? std::log2 (c / p + 20.0) : 0 }); most = juce::jmax (most, p);
    }
    auto band = [&] (double lo, double hi) { double s = 0, w = 1.0e-20; for (int i = 1; i < N / 2; ++i) { const double f = i * rate / N; w += power[(size_t) i]; if (f >= lo && f < hi) s += power[(size_t) i]; } return db (s / w + 1.0e-9); };
    t.v[Sub] = band (20, 90); t.v[Low] = band (90, 300); t.v[Middle] = band (300, 1500); t.v[Upper] = band (1500, 5000); t.v[Air] = band (5000, 16000);
    double m = 0, s2 = 0; int k = 0; for (auto& [p, c] : middles) if (p > most * 1.0e-3) { m += c; ++k; } m /= juce::jmax (1, k); for (auto& [p, c] : middles) if (p > most * 1.0e-3) s2 += (c - m) * (c - m); t.v[Wander] = (float) std::sqrt (s2 / juce::jmax (1, k));
    t.ok = true; return t;
}

juce::String Traits::text() const { juce::StringArray s; for (float x : v) s.add (juce::String (x, 2)); return s.joinIntoString (" "); }
Traits Traits::read (const juce::String& s) { Traits t; const auto w = juce::StringArray::fromTokens (s, " ", ""); if (w.size() < count) return t; for (int i = 0; i < count; ++i) t.v[(size_t) i] = w[i].getFloatValue(); t.ok = true; return t; }

float apart (const Traits& a, const Traits& b)
{
    // a plain difference in each, in its own units
    static const float unit[T::count] { 100, 4, 3, 3.5f, 5, 6, 7, 8, 9, 0.5f, 7 }; float d = 0;
    for (int i = 0; i < T::count; ++i) { const float x = juce::jlimit (-2.5f, 2.5f, (a.v[(size_t) i] - b.v[(size_t) i]) / unit[i]); d += x * x; }
    return std::sqrt (d / 5.0f);
}

/** 0 inside lo..hi, going up by one every step outside it (to a limit: one fault isn't everything). */
static float outside (float x, float lo, float hi, float step) { return juce::jmin (3.5f, x < lo ? (lo - x) / step : x > hi ? (x - hi) / step : 0.0f); }

float score (const Traits& t, Job job)
{
    if (! t.ok) return 0;
    const bool held = job == Job::Held, beat = job == Job::Beat, low = job == Job::Low;
    float s = 80;
    // squashed: the peaks no higher than the rest of it (what was liked least)
    s -= 9.0f * outside (t.v[T::Crest], held ? 8.0f : beat ? 13.0f : low ? 9.0f : 11.0f, 24.0f, 2.0f);
    // hiss, and nothing up there at all
    s -= 7.0f * outside (t.v[T::Air], low ? -50.0f : -42.0f, held ? -20.0f : -22.0f, 3.0f) * (t.v[T::Air] > -30 ? 1.0f : 0.45f);
    s -= 4.0f * outside (t.v[T::Upper], low ? -40.0f : -30.0f, -7.0f, 4.0f);
    // harsh: a held sound with its weight where the ear is sorest
    if (held) s -= 5.0f * outside (t.v[T::Upper], -90.0f, -12.0f, 2.0f);
    // all rumble, or no weight
    s -= 5.0f * outside (t.v[T::Sub], held ? -40.0f : -14.0f, held ? -2.0f : -0.8f, held ? 6.0f : 0.8f + (t.v[T::Sub] < -5 ? 4.0f : 0.0f));
    s -= 4.0f * outside (juce::jmax (t.v[T::Low], t.v[T::Middle]), low ? -14.0f : -11.0f, 0.0f, 3.0f);
    // it should go somewhere
    if (beat) { s -= 6.0f * outside (t.v[T::Jumps], 0.7f, 5.2f, 0.9f); s -= 3.0f * outside (t.v[T::Moves], 5.0f, 14.0f, 2.0f); s += juce::jmin (5.0f, 5.0f * t.v[T::Wander]); }
    else s += juce::jmin (6.0f, 8.0f * t.v[T::Wander]) + (held ? juce::jmin (4.0f, t.v[T::Moves]) : 0.0f);
    if (held) s -= 4.0f * outside (t.v[T::Jumps], 0.0f, 1.5f, 1.0f);
    // width, but with a middle
    s -= 3.0f * outside (t.v[T::Side], low ? -40.0f : -20.0f, -2.0f, 5.0f);
    s -= 6.0f * outside (t.v[T::Loud], -24.0f, -5.0f, 3.0f);
    return juce::jlimit (0.0f, 100.0f, s);
}

//==============================================================================
juce::File& Taste::home() { static juce::File f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Synsmith").getChildFile ("Taste.txt"); return f; }
Taste& Taste::get() { static Taste t; return t; }
Taste::Taste()
{
    static const struct { float weight; const char* t; Job job = Job::Beat; } rated[] {
#include "JudgeRated.inc"
    };
    for (auto& x : rated) { Note n; n.t = Traits::read (x.t); n.job = x.job; n.weight = x.weight; given.push_back (n); }
    juce::StringArray lines; lines.addLines (home().loadFileAsString());
    for (auto& l : lines) { const auto w = juce::StringArray::fromTokens (l, "\t", ""); if (w.size() < 4) continue; Note n; n.t = Traits::read (w[2]); n.job = (Job) juce::jlimit (0, 4, w[1].getIntValue()); n.weight = juce::jlimit (-1.0f, 1.0f, w[0].getFloatValue()); n.name = w[3]; if (n.t.ok) own.push_back (n); }
}
void Taste::save() const { juce::String s; for (auto& n : own) s << juce::String (n.weight, 1) << "\t" << (int) n.job << "\t" << n.t.text() << "\t" << n.name.replaceCharacters ("\t\r\n", "   ") << "\n"; home().getParentDirectory().createDirectory(); home().replaceWithText (s); }
void Taste::add (const Traits& t, Job j, bool liked, const juce::String& name)
{
    if (! t.ok) return;
    const juce::ScopedLock sl (lock); Note n; n.t = t; n.job = j; n.weight = liked ? 1.0f : -1.0f; n.name = name;
    // (said again about the same sound: the last word counts)
    own.erase (std::remove_if (own.begin(), own.end(), [&] (const Note& o) { return apart (o.t, t) < 0.02f; }), own.end());
    own.push_back (n); if (own.size() > 300) own.erase (own.begin()); save();
}
int Taste::count() const { const juce::ScopedLock sl (lock); return (int) own.size(); }
void Taste::forget() { const juce::ScopedLock sl (lock); own.clear(); home().deleteFile(); }
float Taste::lean (const Traits& t, Job j) const
{
    if (! t.ok) return 0; const juce::ScopedLock sl (lock); double up = 0, w = 0.35;
    auto count = [&] (const std::vector<Note>& v, double much) { for (auto& n : v) { const float d = apart (n.t, t); const double k = std::exp (-0.5 * d * d / 0.4) * much * (n.job == j || j == Job::Any ? 1.0 : 0.35); up += k * n.weight; w += k; } };
    // (the hundred it came with are a start: what the player says here counts for more)
    count (given, 0.4); count (own, 3.0);
    return (float) (12.0 * up / w);
}

std::vector<Entry> choose (std::vector<Entry> v, int howMany)
{
    std::vector<Entry> out; float top = -1.0e9f; for (auto& e : v) top = juce::jmax (top, e.score);
    // (under this one is only taken when nothing over it is left)
    const float floor = top - 10.0f;
    while ((int) out.size() < howMany && ! v.empty())
    {
        size_t best = 0; float most = -1.0e9f;
        for (size_t i = 0; i < v.size(); ++i) { float near = 2.0f; for (auto& o : out) near = juce::jmin (near, apart (o.traits, v[i].traits)); const float x = (v[i].score < floor ? -500.0f : 0.0f) + v[i].score + (out.empty() ? 0.0f : 9.0f * juce::jmin (1.2f, near)); if (x > most) { most = x; best = i; } }
        out.push_back (std::move (v[best])); v.erase (v.begin() + (juce::int64) best);
    }
    return out;
}

//==============================================================================
struct Contest::Worker : juce::Thread
{
    explicit Worker (Contest& o) : Thread ("Dice"), c (o) { startThread (Priority::low); }
    ~Worker() override { stopThread (20000); }
    void run() override
    {
        const juce::ScopedValueSetter<bool> hidden (backstage, true); const juce::ScopedNoDenormals quick;
        auto make = c.makeMaker();
        while (! threadShouldExit() && ! c.stop.load() && make != nullptr)
        {
            // (one more, unless it is late and there is something to choose from)
            const double t = juce::Time::getMillisecondCounterHiRes() - c.began; if ((t > c.limit && c.done.load() >= 12) || (t > 2 * c.limit && c.done.load() >= 4)) break;
            const int i = c.next++; if (i >= c.target) break;
            Entry e; const bool good = make (i, e);
            if (good && e.traits.ok) { e.score = score (e.traits, c.job) + Taste::get().lean (e.traits, c.job) - e.against; const juce::ScopedLock sl (c.lock); c.entries.push_back (std::move (e)); }
            ++c.done;
        }
    }
    Contest& c;
};
Contest::Contest (std::function<Maker()> m, Job j, int howMany, double seconds) : makeMaker (std::move (m)), job (j), target (howMany), limit (seconds * 1000), began (juce::Time::getMillisecondCounterHiRes())
{
    Taste::get();
    const int n = threads() > 0 ? threads() : juce::jlimit (1, 8, juce::SystemStats::getNumCpus() - 1);
    for (int i = 0; i < n; ++i) workers.push_back (std::make_unique<Worker> (*this));
}
Contest::~Contest() { stop = true; workers.clear(); }
bool Contest::finished() const { for (auto& w : workers) if (w->isThreadRunning()) return false; return true; }
float Contest::progress() const { return finished() ? 1.0f : juce::jlimit (0.0f, 0.99f, juce::jmax ((float) done.load() / (float) target, (float) ((juce::Time::getMillisecondCounterHiRes() - began) / limit))); }
std::vector<Entry> Contest::best (int howMany) const { std::vector<Entry> v; { const juce::ScopedLock sl (lock); v = entries; } return choose (std::move (v), howMany); }
} // namespace rig::judge
