#include "Recording.h"
#include <juce_dsp/juce_dsp.h>
#include <complex>
#include <map>
#include <mutex>

namespace rig
{
namespace
{
bool readFile (const juce::File& f, juce::AudioBuffer<float>& data, double& rate, juce::String& error)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr) { error = "Couldn't read " + f.getFileName(); return false; }
    rate = r->sampleRate > 0 ? r->sampleRate : 48000.0;
    const int len = (int) juce::jmin ((juce::int64) (rate * Recording::longest), r->lengthInSamples);
    if (len < 64) { error = f.getFileName() + " is empty"; return false; }
    data.setSize (2, len); data.clear();
    if (! r->read (&data, 0, len, 0, true, true)) { error = "Couldn't read " + f.getFileName(); return false; }
    if (r->numChannels < 2) data.copyFrom (1, 0, data, 0, 0, len);
    for (int c = 0; c < 2; ++c) { auto* x = data.getWritePointer (c); for (int i = 0; i < len; ++i) if (! std::isfinite (x[i])) x[i] = 0; }
    return true;
}

/** YIN on one stretch: the period's frequency, and how badly it repeats (0 perfectly). */
std::pair<float, float> pitchAt (const std::vector<float>& x, int at, double rate)
{
    constexpr int W = 700; const int most = (int) (rate / 34.0), least = juce::jmax (4, (int) (rate / 1200.0));
    if (at + W + most >= (int) x.size()) return { 0.0f, 1.0f };
    std::vector<float> d ((size_t) most + 1, 0.0f);
    for (int t = 1; t <= most; ++t) { float s = 0; for (int i = 0; i < W; ++i) { const float q = x[(size_t) (at + i)] - x[(size_t) (at + i + t)]; s += q * q; } d[(size_t) t] = s; }
    double run = 0; std::vector<float> n ((size_t) most + 1, 1.0f);
    for (int t = 1; t <= most; ++t) { run += d[(size_t) t]; n[(size_t) t] = run > 1.0e-12 ? (float) (d[(size_t) t] * t / run) : 1.0f; }
    int best = -1; float low = 1.0f;
    for (int t = least; t < most; ++t) if (n[(size_t) t] < 0.16f) { while (t + 1 < most && n[(size_t) t + 1] < n[(size_t) t]) ++t; best = t; break; }
    if (best < 0) for (int t = least; t < most; ++t) if (n[(size_t) t] < low) { low = n[(size_t) t]; best = t; }
    if (best < 1 || best >= most) return { 0.0f, 1.0f };
    const float a = n[(size_t) best - 1], b = n[(size_t) best], c = n[(size_t) best + 1], k = a - 2 * b + c, off = std::abs (k) > 1.0e-9f ? 0.5f * (a - c) / k : 0.0f;
    return { (float) (rate / (best + juce::jlimit (-1.0f, 1.0f, off))), b };
}

juce::StringArray wordsOf (const juce::String& name) { auto t = juce::StringArray::fromTokens (name, " _-.()[],", ""); t.removeEmptyStrings(); return t; }
double tempoInName (const juce::String& name, bool loose)
{
    const auto w = wordsOf (name);
    for (int i = 0; i < w.size(); ++i)
    {
        const auto t = w[i].toLowerCase();
        if (t.endsWith ("bpm") && t.length() > 3) if (const double v = t.dropLastCharacters (3).getDoubleValue(); v >= 40 && v <= 260) return v;
        if (t == "bpm") for (int k : { i - 1, i + 1 }) if (juce::isPositiveAndBelow (k, w.size())) if (const double v = w[k].getDoubleValue(); v >= 40 && v <= 260) return v;
    }
    if (loose) for (auto& t : wordsOf (name.upToFirstOccurrenceOf ("(", false, false))) if (t.containsOnly ("0123456789") && t.length() <= 3) if (const double v = t.getDoubleValue(); v >= 60 && v <= 200) return v;
    return 0.0;
}
/** The key in a name ("Amin", "F#", "C#m", "Eb3"): 0..11, or -1. */
int keyInName (const juce::String& name, bool loose)
{
    static const juce::String letters ("C D EF G A B");
    for (auto& t : wordsOf (name))
    {
        const auto c = t[0]; if (c < 'A' || c > 'G') continue;
        int pc = letters.indexOfChar (c); auto rest = t.substring (1);
        if (rest.startsWithChar ('#') || (rest.startsWithChar ('s') && rest.length() < 3)) { ++pc; rest = rest.substring (1); } else if (rest.startsWithChar ('b')) { --pc; rest = rest.substring (1); } else if (rest.isEmpty() && ! loose) continue;
        const auto r = rest.toLowerCase();
        if (r.isEmpty() || r == "m" || r == "min" || r == "maj" || r == "minor" || r == "major" || (r.length() == 1 && r.containsOnly ("012345678"))) return (pc + 12) % 12;
    }
    return -1;
}
}

const juce::StringArray& RecordingFacts::kindNames() { static const juce::StringArray n { "Hits", "Loops", "Pulses", "Tones", "Noise" }; return n; }

juce::String RecordingFacts::about() const
{
    juce::StringArray s;
    if (root >= 0) s.add (keys::noteName (juce::roundToInt (root)));
    if (bpm > 0) { s.add (juce::String (bpm, std::abs (bpm - std::round (bpm)) < 0.05 ? 0 : 1) + " BPM"); if (beats > 0) s.add (juce::String (beats) + (beats == 1 ? " beat" : " beats")); }
    else s.add (juce::String (seconds, seconds < 10 ? 1 : 0) + " s");
    return s.joinIntoString (", ");
}

RecordingFacts Recording::listen (const juce::AudioBuffer<float>& data, double rate, const juce::String& name)
{
    RecordingFacts f; const int n = data.getNumSamples(); f.seconds = n / rate; f.slices = { 0 };
    std::vector<float> x ((size_t) n); { const float* l = data.getReadPointer (0); const float* r = data.getReadPointer (1); for (int i = 0; i < n; ++i) x[(size_t) i] = 0.5f * (l[i] + r[i]); }
    float peak = 1.0e-6f; for (int i = 0; i < n; ++i) peak = juce::jmax (peak, std::abs (data.getSample (0, i)), std::abs (data.getSample (1, i)));
    for (int c = 0; c < 96; ++c) { const int a = (int) ((juce::int64) n * c / 96), b = juce::jmax (a + 1, (int) ((juce::int64) n * (c + 1) / 96)); f.peaks.push_back (juce::jmax (data.getMagnitude (0, a, b - a), data.getMagnitude (1, a, b - a)) / peak); }
    if (peak < 1.0e-5f) { f.kind = RecordingFacts::Noise; return f; }

    // its spectrum, moment by moment: how much new there is in each, and where its middle is
    constexpr int order = 10, N = 1 << order; const int hop = juce::jmax (64, (int) (rate * 0.0058));
    juce::dsp::FFT fft (order); std::vector<float> win ((size_t) N), buf ((size_t) N * 2), was ((size_t) N / 2, 0.0f), flux, power;
    for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (6.2831853f * (float) i / N);
    double centre = 0, weight = 0;
    for (int at = -N / 2; at < n - N / 2; at += hop)
    {
        std::fill (buf.begin(), buf.end(), 0.0f); double e = 0;
        for (int i = 0; i < N; ++i) if (const int q = at + i; q >= 0 && q < n) { buf[(size_t) i] = x[(size_t) q] / peak * win[(size_t) i]; e += buf[(size_t) i] * buf[(size_t) i]; }
        fft.performFrequencyOnlyForwardTransform (buf.data(), true);
        float up = 0; for (int i = 2; i < N / 2; ++i) { const float m = std::log1p (buf[(size_t) i] * 4.0f); up += juce::jmax (0.0f, m - was[(size_t) i]); was[(size_t) i] = m; const double p = buf[(size_t) i] * buf[(size_t) i]; centre += p * std::log2 (i * rate / N); weight += p; }
        flux.push_back (up / (N / 2)); power.push_back ((float) (e / N));
    }
    if (weight > 0) f.bright = (float) std::exp2 (centre / weight);
    const int frames = (int) flux.size(); float most = 1.0e-9f; for (float v : flux) most = juce::jmax (most, v);
    std::vector<double> hits;               // seconds
    for (int i = 0; i < frames; ++i)
    {
        const int a = juce::jmax (0, i - 9), b = juce::jmin (frames - 1, i + 9); float mean = 0; bool top = true;
        for (int k = a; k <= b; ++k) { mean += flux[(size_t) k] / (float) (b - a + 1); if (std::abs (k - i) <= 5 && flux[(size_t) k] > flux[(size_t) i]) top = false; }
        if (! top || flux[(size_t) i] < mean * 1.7f || flux[(size_t) i] < most * 0.13f) continue;
        if (const double t = (double) i * hop / rate; hits.empty() || t - hits.back() > 0.055) hits.push_back (t);
    }
    // each slice from the quietest moment just before its hit
    for (double t : hits)
    {
        const int at = juce::jlimit (0, n - 1, (int) (t * rate)), from = juce::jmax (0, at - (int) (0.012 * rate)); int best = at; float low = 1.0e9f;
        for (int i = from; i <= at; i += 4) { float s = 0; for (int k = 0; k < 24 && i + k < n; ++k) s += std::abs (x[(size_t) (i + k)]); if (s <= low) { low = s; best = i; } }
        if (best - f.slices.back() > (int) (0.05 * rate)) f.slices.push_back (best);
    }

    // its note, from the loud moments, on a slower copy
    const int step = juce::jmax (1, (int) (rate / 11000.0)); std::vector<float> slow; slow.reserve ((size_t) (n / step)); { float lp = 0; const float k = 1.0f - std::exp (-6.283f * 1800.0f / (float) rate); for (int i = 0; i + step <= n; i += step) { float s = 0; for (int j = 0; j < step; ++j) { lp += k * (x[(size_t) (i + j)] - lp); s += lp; } slow.push_back (s / (float) step); } }
    float loud = 0; for (float p : power) loud = juce::jmax (loud, p);
    std::vector<float> notes; int asked = 0;
    for (int k = 0; k < 28; ++k)
    {
        const int fr = (int) ((k + 0.4) / 28.0 * frames); if (power[(size_t) juce::jlimit (0, frames - 1, fr)] < loud * 0.02f) continue;
        ++asked; const auto [hz, bad] = pitchAt (slow, (int) ((juce::int64) fr * hop / step), rate / step);
        if (hz > 0 && bad < 0.24f) notes.push_back (69.0f + 12.0f * std::log2 (hz / 440.0f));
    }
    bool sure = false;
    if (! notes.empty())
    {
        // the one most of them agree on
        float best = -1; int with = 0; for (float a : notes) { int c = 0; float sum = 0; for (float b : notes) if (std::abs (a - b) < 0.6f) { ++c; sum += b; } if (c > with) { with = c; best = sum / (float) c; } }
        if (with * 10 >= asked * 4 && (with > 1 || asked < 3)) { f.root = best; sure = true; }
    }

    // does it repeat in time?
    const auto lower = name.toLowerCase(); auto says = [&lower] (std::initializer_list<const char*> any) { for (auto* a : any) if (lower.contains (a)) return true; return false; };
    const bool saysLoop = says ({ "loop", "bpm", "groove", "beat", "pulse" }), saysHit = ! saysLoop && says ({ "hit", "impact", "one shot", "oneshot", "one-shot", "boom", "slam" });
    const bool many = (int) hits.size() >= 5 && f.seconds >= 0.9 && f.seconds < 59.0; const double named = many || saysLoop ? tempoInName (name, true) : 0.0;
    // (the last thing that really happens: not a click in the tail)
    double final = 0; for (double t : hits) if (flux[(size_t) juce::jlimit (0, frames - 1, (int) (t * rate / hop + 0.5))] > most * 0.25f) final = t;
    if (named > 0) f.bpm = named;
    else if ((many || saysLoop) && f.seconds >= 0.9 && hits.size() >= 3)
    {
        // how well what happens in it sits on a tempo's sixteenths, and how much each bar is like the last
        float mean = 0; for (float v : flux) mean += v / (float) frames; std::vector<float> d; double own = 1.0e-9; for (float v : flux) { d.push_back (v - mean); own += (v - mean) * (v - mean); }
        auto again = [&] (double t) { const double at = t * rate / hop; const int k = (int) at; const double fr = at - k; if (k + 2 >= frames * 8 / 10) return -1.0; double s = 0; for (int i = 0; i + k + 1 < frames; ++i) s += d[(size_t) i] * (d[(size_t) (i + k)] * (1 - fr) + d[(size_t) (i + k + 1)] * fr); return s / own * frames / (frames - k); };
        auto score = [&] (double q, bool whole)
        {
            // (wherever its first beat is: an mp3 begins a little late)
            std::complex<double> fine, wide; double w = 1.0e-9; for (double t : hits) { const double g = flux[(size_t) juce::jlimit (0, frames - 1, (int) (t * rate / hop + 0.5))]; fine += std::polar (g, 6.283185307 * t * q / 15.0); wide += std::polar (g, 6.283185307 * t * q / 60.0); w += g; }
            const double sum = std::abs (fine) + 0.4 * std::abs (wide);
            double rep = 0; int n = 0; for (int beats : { 1, 2, 4, 8 }) if (const double r = again (beats * 60.0 / q); r > -0.99) { rep += r; ++n; }
            return sum / w + 0.8 * (n > 0 ? rep / n : 0.0) - 0.35 * std::abs (std::log2 (q / 112.0)) + (whole ? 0.45 : 0.0);
        };
        double best = -10; bool exact = false;
        for (double q = 68; q <= 170; q += 0.1) if (const double v = score (q, false); v > best) { best = v; f.bpm = q; }
        for (int b : { 4, 8, 16, 32, 64 }) if (const double q = 60.0 * b / f.seconds; q >= 66 && q <= 182 && final * q / 60.0 > b - 3.85) if (const double v = score (q, true); v > best) { best = v; f.bpm = q; exact = true; }
        if (best < (saysLoop ? 0.45 : 0.85) || (! saysLoop && final < f.seconds * 0.4)) f.bpm = 0; else if (! exact && std::abs (f.bpm - std::round (f.bpm)) < 0.35) f.bpm = std::round (f.bpm);
    }
    if (f.bpm > 0)
    {
        const double in = f.seconds * f.bpm / 60.0; const int near = juce::roundToInt (in);
        if (near > 0 && (named > 0 || hits.empty() || final * f.bpm / 60.0 > near - 3.85) && std::abs (in - near) < 0.03 + 0.004 * near && near % 2 == 0) { f.beats = near; const double q = 60.0 * near / f.seconds; if (std::abs (q - std::round (q)) > 0.06 || named <= 0) f.bpm = std::abs (q - std::round (q)) < 0.06 ? std::round (q) : q; }
        else
        {
            // it rings on after its last bar: that isn't part of the loop
            const double last = hits.empty() ? 0.0 : final * f.bpm / 60.0; f.beats = juce::jmax (4, juce::jmin ((int) std::ceil ((last - 0.15) / 4.0) * 4, (int) (in / 4.0) * 4));
            if (f.slices.size() > 1 && f.slices[1] > 0.008 * rate && f.slices[1] < 0.12 * rate) f.begin = f.slices[1] / rate;
            if (f.beats < in) f.loop = f.beats * 60.0 / f.bpm; else { f.beats = juce::jmax (1, (int) in); f.loop = juce::jmin (f.seconds, f.beats * 60.0 / f.bpm); }
        }
    }

    // how often it jumps, and for how long it is loud: a note that swells and fades is neither a loop nor a hit
    int jumps = 0; double loudFor = 0;
    { const int w = juce::jmax (2, (int) (0.05 * rate / hop)); std::vector<float> e; for (int i = 0; i + w <= frames; i += w / 2) { float s = 0; for (int k = 0; k < w; ++k) s += power[(size_t) (i + k)]; e.push_back (10.0f * std::log10 (s / (float) w + 1.0e-10f)); } float t = -200; for (float v : e) t = juce::jmax (t, v); int a = -1, b = -1; for (int i = 0; i < (int) e.size(); ++i) { if (i > 0 && e[(size_t) i] > t - 40 && e[(size_t) i] - e[(size_t) i - 1] > 4) ++jumps; if (e[(size_t) i] > t - 20) { if (a < 0) a = i; b = i; } } loudFor = (b - a) * (w / 2) * hop / rate; }
    if (named <= 0 && ! saysLoop && sure && f.seconds > 4.0 && jumps < 0.3 * f.seconds) { f.bpm = 0; f.beats = 0; f.loop = f.begin = 0; }
    double all = 0, late = 0; for (int i = 0; i < frames; ++i) { all += power[(size_t) i]; if (i > frames * 6 / 10) late += power[(size_t) i]; }
    const bool dies = late < all * 0.1 && ! (sure && ! saysHit && loudFor > 5.2);
    if (f.bpm > 0 && ! (saysHit && dies && ! many)) f.kind = says ({ "pulse" }) || (sure && ! says ({ "drum", "kick", "perc", "snare", "tom", "hat" })) ? RecordingFacts::Pulse : RecordingFacts::Loop;
    else if (saysHit || f.seconds < 0.9 || dies) { f.kind = RecordingFacts::Hit; f.bpm = 0; f.beats = 0; f.loop = f.begin = 0; }
    else f.kind = many && saysLoop ? RecordingFacts::Loop : sure ? RecordingFacts::Tone : RecordingFacts::Noise;

    if (const int pc = keyInName (name, named > 0); pc >= 0)
    {
        const float near = f.root >= 0 ? f.root : 50.0f; float d = (float) pc - std::fmod (near, 12.0f); if (d > 6) d -= 12; if (d < -6) d += 12;
        if (f.root < 0 || std::abs (d) > 0.6f) f.root = std::round (near + d);
    }
    return f;
}

//==============================================================================
static std::shared_ptr<const Wavetable> waveOf (const std::vector<float>& x, const RecordingFacts& f, double rate)
{
    // twenty-four moments; the strength of each harmonic of its note (or, with no note, of a low one that catches everything)
    constexpr int order = 12, N = 1 << order, moments = 24, harmonics = 160; const int n = (int) x.size();
    const double hz = 440.0 * std::exp2 (((f.root >= 0 ? (double) f.root : 45.0) - 69.0) / 12.0);
    juce::dsp::FFT fft (order); std::vector<float> buf ((size_t) N * 2), sine (2048); for (int i = 0; i < 2048; ++i) sine[(size_t) i] = std::sin (6.2831853f * (float) i / 2048.0f);
    std::vector<std::vector<float>> out;
    for (int m = 0; m < moments; ++m)
    {
        const int at = (int) ((juce::int64) juce::jmax (0, n - N / 2) * m / moments); std::fill (buf.begin(), buf.end(), 0.0f);
        for (int i = 0; i < N && at + i < n; ++i) buf[(size_t) i] = x[(size_t) (at + i)] * (0.5f - 0.5f * std::cos (6.2831853f * (float) i / N));
        fft.performFrequencyOnlyForwardTransform (buf.data(), true);
        std::vector<float> a ((size_t) harmonics, 0.0f); float top = 1.0e-9f;
        for (int h = 1; h <= harmonics; ++h)
        {
            const double bin = hz * h / rate * N; if (bin > N / 2 - 2) break; const int w = juce::jmax (1, (int) (hz / rate * N * 0.3));
            float v = 0; for (int k = juce::jmax (1, (int) bin - w); k <= juce::jmin (N / 2 - 1, (int) bin + w + 1); ++k) v = juce::jmax (v, buf[(size_t) k]);
            a[(size_t) h - 1] = v; top = juce::jmax (top, v);
        }
        std::vector<float> frame (2048, 0.0f);
        for (int h = 1; h <= harmonics; ++h) { const float v = a[(size_t) h - 1] / top; if (v < 0.0008f) continue; const int ph = h < 4 ? 0 : (int) ((juce::int64) h * h * 1024 / harmonics) & 2047; for (int i = 0; i < 2048; ++i) frame[(size_t) i] += v * sine[(size_t) ((i * h + ph) & 2047)]; }
        out.push_back (std::move (frame));
    }
    return Wavetable::fromFrames ("Recording", out);
}

std::shared_ptr<const Recording> Recording::find (const juce::String& path, juce::String& error)
{
    static std::mutex m; static std::map<juce::String, std::weak_ptr<const Recording>> kept; static std::vector<std::shared_ptr<const Recording>> lately;
    const std::lock_guard<std::mutex> l (m);
    auto recent = [&] (std::shared_ptr<const Recording> r) { std::erase (lately, r); lately.push_back (r); if (lately.size() > 8) lately.erase (lately.begin()); return r; };
    if (const auto it = kept.find (path); it != kept.end()) if (auto r = it->second.lock()) return recent (r);
    juce::File file;
    if (juce::File::isAbsolutePath (path)) file = juce::File (path);
    if (! file.existsAsFile())
    {
        // (a path from another machine still ends in its name)
        const auto other = SoundFolder::get().whereIs (path.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false));
        if (other.isEmpty()) { error = "Can't find " + path.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false); return nullptr; }
        file = juce::File (other);
    }
    auto r = std::make_shared<Recording>();
    if (! readFile (file, r->data, r->rate, error)) return nullptr;
    r->name = file.getFileNameWithoutExtension(); r->path = path; r->facts = listen (r->data, r->rate, r->name);
    const int n = r->data.getNumSamples(), win = juce::jmin (n, (int) (r->rate * 0.2)), hop = juce::jmax (1, win / 3); double best = 0;
    for (int a = 0; a + win <= n; a += hop) { double s = 0; for (int c = 0; c < 2; ++c) { const auto* x = r->data.getReadPointer (c, a); for (int i = 0; i < win; ++i) s += 0.5 * x[i] * x[i]; } best = juce::jmax (best, s / win); }
    // as loud as a wave is, unless that would make a spike of it
    const float peak = juce::jmax (1.0e-6f, r->data.getMagnitude (0, n)); r->data.applyGain (juce::jmin (0.25f / (float) std::sqrt (best + 1.0e-12), 1.25f / peak));
    r->mono.resize ((size_t) n); for (int i = 0; i < n; ++i) r->mono[(size_t) i] = 0.5f * (r->data.getSample (0, i) + r->data.getSample (1, i));
    r->wave = waveOf (r->mono, r->facts, r->rate);
    const float p2 = juce::jmax (1.0e-6f, r->data.getMagnitude (0, n));
    for (int c = 0; c < 400; ++c) { const int a = (int) ((juce::int64) n * c / 400), b = juce::jmax (a + 1, (int) ((juce::int64) n * (c + 1) / 400)); float hi = 0, lo = 0; for (int i = a; i < b && i < n; ++i) { hi = juce::jmax (hi, r->mono[(size_t) i]); lo = juce::jmin (lo, r->mono[(size_t) i]); } r->top.push_back (hi / p2); r->bottom.push_back (lo / p2); }
    kept[path] = r;
    return recent (r);
}

//==============================================================================
// (made when first asked for, and gone before the plug-in is: a thread must not outlive the code it runs)
static std::mutex folderMaking; static SoundFolder* theFolder = nullptr;
SoundFolder& SoundFolder::get() { const std::lock_guard<std::mutex> l (folderMaking); if (theFolder == nullptr) theFolder = new SoundFolder(); return *theFolder; }
SoundFolder::~SoundFolder() { stopThread (8000); theFolder = nullptr; }
juce::File& SoundFolder::home() { static juce::File f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Synsmith").getChildFile ("My sounds.json"); return f; }
SoundFolder::SoundFolder() : juce::Thread ("Listening to your sounds") { load(); }

juce::File SoundFolder::folder() const { const juce::ScopedLock l (lock); return where; }
std::vector<SoundFolder::Entry> SoundFolder::all() const { const juce::ScopedLock l (lock); return entries; }
juce::String SoundFolder::whereIs (const juce::String& n) const { const juce::ScopedLock l (lock); for (auto& e : entries) if (juce::File (e.path).getFileName().equalsIgnoreCase (n)) return e.path; return {}; }

void SoundFolder::choose (const juce::File& f)
{
    stopThread (8000);
    { const juce::ScopedLock l (lock); if (where != f) { where = f; std::erase_if (entries, [&f] (const Entry& e) { return ! juce::File (e.path).isAChildOf (f); }); found = (int) entries.size(); } }
    ++version; save(); rescan();
}
void SoundFolder::rescan() { if (! isThreadRunning() && folder() != juce::File()) { done = 0; startThread (juce::Thread::Priority::background); } }

void SoundFolder::run()
{
    const auto root = folder(); if (! root.isDirectory()) return;      // (a drive that isn't plugged in: keep what is known)
    juce::Array<juce::File> files;
    for (const auto& e : juce::RangedDirectoryIterator (root, true, "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3", juce::File::findFiles)) { if (threadShouldExit()) return; if (! e.getFile().getFileName().startsWith ("._")) files.add (e.getFile()); if (files.size() >= 8000) break; }
    std::map<juce::String, Entry> known; { const juce::ScopedLock l (lock); for (auto& e : entries) known[e.path] = e; }
    std::vector<Entry> now; std::vector<juce::File> fresh;
    for (auto& f : files) { const auto it = known.find (f.getFullPathName()); if (it != known.end() && it->second.changed == f.getLastModificationTime().toMilliseconds() && it->second.bytes == f.getSize()) now.push_back (it->second); else fresh.push_back (f); }
    { const juce::ScopedLock l (lock); entries = now; found = (int) entries.size(); } ++version;
    int k = 0;
    for (auto& f : fresh)
    {
        if (threadShouldExit()) break;
        juce::AudioBuffer<float> data; double rate = 48000; juce::String err;
        if (readFile (f, data, rate, err)) { Entry e; e.path = f.getFullPathName(); e.name = f.getFileNameWithoutExtension(); e.changed = f.getLastModificationTime().toMilliseconds(); e.bytes = f.getSize(); e.facts = Recording::listen (data, rate, e.name); e.facts.slices.clear(); const juce::ScopedLock l (lock); entries.push_back (std::move (e)); found = (int) entries.size(); }
        done = (float) ++k / (float) fresh.size(); if (k % 10 == 0) ++version;
        if (k % 100 == 0) save();
    }
    { const juce::ScopedLock l (lock); std::sort (entries.begin(), entries.end(), [] (const Entry& a, const Entry& b) { return a.name.compareNatural (b.name) < 0; }); }
    done = 1.0f; ++version; save();
}

void SoundFolder::save() const
{
    juce::Array<juce::var> list; juce::String at;
    {
        const juce::ScopedLock l (lock); at = where.getFullPathName();
        for (auto& e : entries)
        {
            auto* o = new juce::DynamicObject(); juce::MemoryBlock p; for (float v : e.facts.peaks) { const auto b = (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (v * 255.0f)); p.append (&b, 1); }
            o->setProperty ("path", e.path); o->setProperty ("changed", e.changed); o->setProperty ("bytes", e.bytes); o->setProperty ("kind", (int) e.facts.kind); o->setProperty ("root", e.facts.root); o->setProperty ("bpm", e.facts.bpm); o->setProperty ("loop", e.facts.loop); o->setProperty ("begin", e.facts.begin); o->setProperty ("beats", e.facts.beats); o->setProperty ("seconds", e.facts.seconds); o->setProperty ("bright", e.facts.bright); o->setProperty ("peaks", p.toBase64Encoding());
            list.add (juce::var (o));
        }
    }
    auto* o = new juce::DynamicObject(); o->setProperty ("v", 2); o->setProperty ("folder", at); o->setProperty ("sounds", list); const juce::var all (o);
    home().getParentDirectory().createDirectory(); home().replaceWithText (juce::JSON::toString (all, true));
}
void SoundFolder::load()
{
    const auto v = juce::JSON::parse (home().loadFileAsString()); const juce::ScopedLock l (lock);
    if (const auto f = v["folder"].toString(); juce::File::isAbsolutePath (f)) where = juce::File (f);
    if (auto* a = v["sounds"].getArray()) for (auto& s : *a)
    {
        Entry e; e.path = s["path"].toString(); if (! juce::File::isAbsolutePath (e.path)) continue; e.name = juce::File (e.path).getFileNameWithoutExtension(); e.changed = (juce::int64) s["changed"]; e.bytes = (juce::int64) s["bytes"];
        e.facts.kind = (RecordingFacts::Kind) juce::jlimit (0, RecordingFacts::numKinds - 1, (int) s["kind"]); e.facts.root = (float) (double) s["root"]; e.facts.bpm = s["bpm"]; e.facts.loop = s["loop"]; e.facts.begin = s["begin"]; e.facts.beats = s["beats"]; e.facts.seconds = s["seconds"]; e.facts.bright = (float) (double) s["bright"];
        juce::MemoryBlock p; p.fromBase64Encoding (s["peaks"].toString()); for (size_t i = 0; i < p.getSize(); ++i) e.facts.peaks.push_back ((float) (juce::uint8) p[i] / 255.0f);
        entries.push_back (std::move (e));
    }
    found = (int) entries.size();
    // (sorted by an older pair of ears: listened to again, in the background)
    if ((int) v["v"] < 2 && ! entries.empty()) { for (auto& e : entries) e.changed = 0; rescan(); }
}
} // namespace rig
