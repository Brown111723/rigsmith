#include "Own.h"
#include <juce_dsp/juce_dsp.h>
#include <complex>
#include <map>

namespace rig
{
juce::String OwnObject::write() const
{
    juce::String s (name.removeCharacters ("|;=~")); s << "~" << juce::String (hz, 3) << "~" << juce::String (ring, 3) << "~" << main << "~"; for (int i = 0; i < count; ++i) s << (i ? " " : "") << juce::String (ratio[(size_t) i], 5) << ":" << juce::String (level[(size_t) i], 4) << ":" << juce::String (lasts[(size_t) i], 4); return s;
}
const OwnObject* OwnObject::find (const juce::String& text)
{
    static juce::CriticalSection lock; static std::map<juce::String, std::unique_ptr<OwnObject>> all; const juce::ScopedLock sl (lock); if (const auto it = all.find (text); it != all.end()) return it->second.get();
    const auto p = juce::StringArray::fromTokens (text, "~", ""); if (p.size() < 5) return nullptr; auto o = std::make_unique<OwnObject>(); o->name = p[0]; o->hz = juce::jlimit (15.0f, 12000.0f, p[1].getFloatValue()); o->ring = juce::jlimit (0.02f, 60.0f, p[2].getFloatValue());
    for (auto& t : juce::StringArray::fromTokens (p[4], " ", ""))
    {
        const auto v = juce::StringArray::fromTokens (t, ":", ""); if (v.size() < 3 || o->count >= maxTones) continue; const float r = v[0].getFloatValue(); if (! (r > 0.01f && r < 400) || (o->count > 0 && r <= o->ratio[(size_t) o->count - 1])) continue; const auto i = (size_t) o->count++;
        o->ratio[i] = r; o->level[i] = juce::jlimit (0.0f, 4.0f, v[1].getFloatValue()); o->lasts[i] = juce::jlimit (0.01f, 20.0f, v[2].getFloatValue()); o->logRatio[i] = std::log (r);
        // in tune: whole numbers above the note, and its fifths and octaves below it
        static const float below[] { 0.25f, 0.5f, 0.75f, 1.0f, 1.5f }; float best = std::round (r); if (r < 1.75f) { best = 1; for (float b : below) if (std::abs (std::log (r / b)) < std::abs (std::log (r / best))) best = b; } o->tuned[i] = std::log (juce::jmax (0.25f, best));
    }
    if (o->count < 1) return nullptr; o->main = juce::jlimit (0, o->count - 1, p[3].getIntValue()); return (all[text] = std::move (o)).get();
}

juce::String OwnObject::noteText() const
{
    const float m = 69.0f + 12.0f * std::log2 (juce::jmax (10.0f, hz) / 440.0f), off = m - std::round (m); return juce::MidiMessage::getMidiNoteName ((int) std::round (m), true, true, 4) + (std::abs (off) < 0.06f ? "" : std::abs (off) < 0.25f ? off > 0 ? ", a little sharp" : ", a little flat" : off > 0 ? ", sharp" : ", flat");
}

OwnObject OwnObject::listen (const float* x, int n, double rate, const juce::String& name)
{
    OwnObject o; o.name = name; if (n < 2048) return o;
    // the hit: the loudest moment, and back to where it began
    int top = 0; for (int i = 0; i < n; ++i) if (std::abs (x[i]) > std::abs (x[top])) top = i; const float peak = std::abs (x[top]); if (peak < 1.0e-4f) return o;
    int on = top; for (int i = top, quiet = 0; i > 0 && top - i < (int) (0.25 * rate); --i) { if (std::abs (x[i]) > 0.1f * peak) { on = i; quiet = 0; } else if (++quiet > (int) (0.004 * rate)) break; }
    const int from = juce::jmin (n - 1024, on + (int) (0.006 * rate)), len = juce::jmin (n - from, (int) (5.0 * rate)); if (len < 1024) return o;
    // its tones: peaks of one long look, the start weighted most, as the loudest part of a thing that dies away
    int order = 17; while (order > 14 && (1 << order) > len * 8) --order; const int N = 1 << order, look = juce::jmin (len, (int) (1.2 * rate), N); juce::dsp::FFT fft (order); std::vector<float> d ((size_t) N * 2, 0.0f);
    for (int i = 0; i < look; ++i) d[(size_t) i] = x[from + i] * (0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (float) i / (float) look)) * juce::jmin (1.0f, (float) i / (0.001f * (float) rate)); fft.performFrequencyOnlyForwardTransform (d.data());
    const int bins = N / 2; const double per = rate / N; const float wide = (float) (rate / look / per); const int lo = juce::jmax (4, (int) (28.0 / per)), hi = juce::jmin (bins - 4, (int) (juce::jmin (15000.0, rate * 0.45) / per));
    std::vector<double> sum ((size_t) bins + 1, 0.0); for (int i = 0; i < bins; ++i) sum[(size_t) i + 1] = sum[(size_t) i] + d[(size_t) i]; struct Peak { float hz, mag; }; std::vector<Peak> peaks; float most = 0; for (int i = lo; i < hi; ++i) most = juce::jmax (most, d[(size_t) i]);
    const int near = juce::jmax (2, (int) wide);
    for (int i = lo; i < hi; ++i)
    {
        const float m = d[(size_t) i]; if (m < most * 0.0012f) continue; bool is = true; for (int k = 1; k <= near && is; ++k) is = m >= d[(size_t) juce::jmax (0, i - k)] && m > d[(size_t) juce::jmin (bins - 1, i + k)]; if (! is) continue;
        // it has to stand out from what is round it, or it is only noise
        const int w = juce::jmax (near * 12, (int) (40.0 / per)), a = juce::jmax (0, i - w), b = juce::jmin (bins, i + w); const double round = (sum[(size_t) b] - sum[(size_t) a]) / (b - a); if (m < round * 2.6) continue;
        const float y0 = d[(size_t) i - 1], y2 = d[(size_t) i + 1], den = y0 - 2 * m + y2; peaks.push_back ({ (float) ((i + (std::abs (den) > 1.0e-12f ? 0.5f * (y0 - y2) / den : 0.0f)) * per), m });
    }
    std::sort (peaks.begin(), peaks.end(), [] (auto& a, auto& b) { return a.mag > b.mag; });
    struct Tone { float hz, level, lasts; }; std::vector<Tone> tones;
    for (auto& p : peaks)
    {
        if ((int) tones.size() >= maxTones) break; if (std::any_of (tones.begin(), tones.end(), [&p] (auto& t) { return std::abs (t.hz - p.hz) < juce::jmax (2.5f, 0.008f * p.hz); })) continue;
        // how it dies away: followed by itself, in short looks
        const int win = juce::jlimit (512, juce::jmax (513, len / 2), (int) (rate * juce::jlimit (0.03, 0.12, 8.0 / p.hz))), hop = win / 2; const double w = juce::MathConstants<double>::twoPi * p.hz / rate; std::vector<std::pair<double, double>> line; double first = -200, low = 200; double base = -200;
        for (int at = 0; at + win <= len; at += hop)
        {
            double c = 0, s = 0; const std::complex<double> step = std::polar (1.0, w); std::complex<double> z (1, 0); for (int i = 0; i < win; ++i) { const double v = x[from + at + i] * (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / win)); c += v * z.real(); s += v * z.imag(); z *= step; }
            const double db = 20 * std::log10 (juce::jmax (1.0e-9, 4 * std::sqrt (c * c + s * s) / win)), t = (at + win * 0.5) / rate; if (line.empty()) first = db; else first = juce::jmax (first, db); if (line.size() < 2) base = db; if (db < first - 42 || db < -100) break; low = juce::jmin (low, db); line.push_back ({ t, db });
        }
        if (line.empty()) continue; double slope = -60.0 / 0.05, start = base; if (line.size() > 1)
        {
            double mt = 0, md = 0, sw = 0; for (auto& [t, db] : line) { const double g = 1 / (1 + (first - db) * 0.05); mt += g * t; md += g * db; sw += g; } mt /= sw; md /= sw; double a = 0, b = 0; for (auto& [t, db] : line) { const double g = 1 / (1 + (first - db) * 0.05); a += g * (t - mt) * (db - md); b += g * (t - mt) * (t - mt); } slope = a / juce::jmax (1.0e-9, b); start = md - slope * mt;
        }
        tones.push_back ({ p.hz, (float) juce::Decibels::decibelsToGain (juce::jlimit (-90.0, 6.0, start), -100.0), (float) juce::jlimit (0.03, 40.0, slope < -1.0 ? -60.0 / slope : 40.0) });
    }
    if (tones.empty()) return o; float loud = 0; for (auto& t : tones) loud = juce::jmax (loud, t.level); tones.erase (std::remove_if (tones.begin(), tones.end(), [loud] (auto& t) { return t.level < loud * 0.0015f; }), tones.end());
    std::sort (tones.begin(), tones.end(), [] (auto& a, auto& b) { return a.hz < b.hz; });
    // the note it seems to be: loud, long, and low rather than high
    int m = 0; float best = -1; for (size_t i = 0; i < tones.size(); ++i) { const auto& t = tones[i]; const float s = t.level * std::sqrt (juce::jmin (4.0f, t.lasts)) * (t.hz < 45 ? 0.3f : 1.0f) / std::sqrt (1.0f + t.hz / 500.0f); if (s > best) { best = s; m = (int) i; } }
    o.hz = tones[(size_t) m].hz; o.ring = tones[(size_t) m].lasts; o.main = m; for (auto& t : tones) { const auto i = (size_t) o.count++; o.ratio[i] = t.hz / o.hz; o.level[i] = t.level / loud; o.lasts[i] = t.lasts / o.ring; }
    return o;
}

static juce::File folder() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Synsmith").getChildFile ("Objects"); }
juce::StringArray OwnObject::kept() { juce::StringArray n; for (auto& f : folder().findChildFiles (juce::File::findFiles, false, "*.txt")) n.add (f.getFileNameWithoutExtension()); n.sort (true); return n; }
juce::String OwnObject::ofKept (const juce::String& name) { return folder().getChildFile (juce::File::createLegalFileName (name) + ".txt").loadFileAsString().trim(); }
bool OwnObject::keep (const OwnObject& o) { const auto n = juce::File::createLegalFileName (o.name).trim(); if (n.isEmpty() || o.count < 1) return false; folder().createDirectory(); return folder().getChildFile (n + ".txt").replaceWithText (o.write()); }
void OwnObject::forget (const juce::String& name) { folder().getChildFile (juce::File::createLegalFileName (name) + ".txt").deleteFile(); }
} // namespace rig
