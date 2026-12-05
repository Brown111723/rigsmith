// Fits the Tube Amp's circuit to NAM captures of the real amp.
//
//   RigsmithTests x --fit <job file> [generations]
//
// The job file: a first line "model=<Tube Amp model>", then one capture per line,
// "<path to .nam>|gain=4;bass=5;mid=5;treble=5;presence=5;master=7" (the Tube Amp's knobs as the
// real amp's were set). Probes (sines at several levels and pitches, strums loud and soft) are
// played through every capture once; then an evolution strategy (sep-CMA-ES) moves the circuit's
// parts until the Tube Amp's harmonics, compression and spectrum match across all of them.
// Prints the fitted circuit as C++ for TubeAmpFits.inc.

#include "Engine/Engine.h"
#include "NAM/dsp.h"
#include "NAM/get_dsp.h"
#include <thread>
#include <future>

std::vector<float> makeStrum (double sr, double seconds, bool bass);

namespace rig
{

namespace
{
constexpr double fsr = 48000.0;
constexpr double ampVolts = 1.5;   // the Tube Amp: 1.0 at its input is 1.5 V

struct Probe
{
    std::vector<float> volts;                       // the whole stream, at the guitar
    struct Tone { int start, len; double hz; };     // where each sine's steady part is
    std::vector<Tone> tones;
    struct Span { int start, len; };                // the strums
    std::vector<Span> strums;
};

Probe makeProbe()
{
    Probe p;
    auto silence = [&p] (double s) { p.volts.resize (p.volts.size() + (size_t) (s * fsr), 0.0f); };
    silence (0.1);
    for (double hz : { 110.0, 440.0 })
        for (double a : { 0.015, 0.05, 0.15, 0.5, 1.2 })
        {
            const int len = (int) (fsr * 0.22);
            const int start = (int) p.volts.size();
            for (int i = 0; i < len; ++i)
            {
                const double env = juce::jmin (1.0, i / (fsr * 0.01));
                p.volts.push_back ((float) (a * env * std::sin (juce::MathConstants<double>::twoPi * hz * i / fsr)));
            }
            p.tones.push_back ({ start + len - 4800, 4800, hz });
            silence (0.04);
        }
    for (double peak : { 0.12, 0.6 })
    {
        auto s = ::makeStrum (fsr, 1.4, false);
        float pk = 0; for (auto v : s) pk = juce::jmax (pk, std::abs (v));
        const int start = (int) p.volts.size();
        for (auto v : s) p.volts.push_back ((float) (v / pk * peak));
        p.strums.push_back ({ start + (int) (fsr * 0.1), (int) s.size() - (int) (fsr * 0.1) });
        silence (0.1);
    }
    return p;
}

/** The features of one output: each tone's first six harmonics, each strum's third-octave spectrum (dB). */
std::vector<double> features (const Probe& p, const std::vector<float>& y)
{
    std::vector<double> f;
    for (auto& t : p.tones)
    {
        double h1 = -200;
        for (int k = 1; k <= 6; ++k)
        {
            double re = 0, im = 0;
            for (int i = 0; i < t.len; ++i)
            {
                const double ph = juce::MathConstants<double>::twoPi * t.hz * k * i / fsr;
                const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / t.len);
                re += w * y[(size_t) (t.start + i)] * std::cos (ph); im += w * y[(size_t) (t.start + i)] * std::sin (ph);
            }
            double db = 20.0 * std::log10 (std::sqrt (re * re + im * im) / t.len * 4.0 + 1.0e-9);
            if (k == 1) h1 = db; else db = juce::jmax (db, h1 - 60.0);   // below that it's noise
            f.push_back (db);
        }
    }
    // third-octave bands, 63 Hz to 10 kHz, by a simple averaged DFT on 4096-sample frames
    for (auto& s : p.strums)
    {
        const int n = 4096;
        juce::dsp::FFT fft (12);
        std::vector<double> power (n / 2, 0.0);
        std::vector<float> buf (2 * n);
        int frames = 0;
        for (int pos = s.start; pos + n <= s.start + s.len; pos += n / 2, ++frames)
        {
            for (int i = 0; i < n; ++i) buf[(size_t) i] = y[(size_t) (pos + i)] * (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / n));
            std::fill (buf.begin() + n, buf.end(), 0.0f);
            fft.performFrequencyOnlyForwardTransform (buf.data());
            for (int b = 0; b < n / 2; ++b) power[(size_t) b] += (double) buf[(size_t) b] * buf[(size_t) b];
        }
        for (double fc = 63.0; fc <= 10100.0; fc *= std::pow (2.0, 1.0 / 3.0))
        {
            const int lo = (int) (fc / std::pow (2.0, 1.0 / 6.0) / fsr * n), hi = juce::jmax (lo + 1, (int) (fc * std::pow (2.0, 1.0 / 6.0) / fsr * n));
            double e = 0; for (int b = lo; b < hi; ++b) e += power[(size_t) b];
            f.push_back (10.0 * std::log10 (e / juce::jmax (1, frames) + 1.0e-12));
        }
    }
    return f;
}

struct Capture
{
    juce::String path, knobs;
    std::vector<double> target;
};

std::vector<float> renderNam (const juce::String& path, const Probe& p, double& inDbu)
{
    nam::dspData cfg;
    auto dsp = nam::get_dsp (std::filesystem::path (path.toStdString()), cfg);
    if (dsp == nullptr) return {};
    const int nIn = juce::jmax (1, dsp->NumInputChannels()), nOut = juce::jmax (1, dsp->NumOutputChannels());
    dsp->Reset (fsr, 512);
    inDbu = dsp->HasInputLevel() ? dsp->GetInputLevel() : 12.0;   // calibrated, or a typical interface
    const double fullScaleVolts = 0.775 * std::sqrt (2.0) * std::pow (10.0, inDbu / 20.0);
    std::vector<float> out (p.volts.size()), in (512);
    std::vector<std::vector<float>> extra ((size_t) nOut, std::vector<float> (512));
    std::vector<float*> ip ((size_t) nIn), op ((size_t) nOut);
    for (size_t pos = 0; pos < p.volts.size(); pos += 512)
    {
        const int k = (int) juce::jmin ((size_t) 512, p.volts.size() - pos);
        for (int i = 0; i < k; ++i) in[(size_t) i] = (float) (p.volts[pos + (size_t) i] / fullScaleVolts);
        for (auto& x : ip) x = in.data();
        op[0] = out.data() + pos;
        for (size_t c = 1; c < op.size(); ++c) op[c] = extra[c].data();
        dsp->process (ip.data(), op.data(), k);
    }
    return out;
}

void applyKnobs (TubeAmpBlock& a, const juce::String& knobs)
{
    for (auto& kv : juce::StringArray::fromTokens (knobs, ";", ""))
    {
        const auto id = kv.upToFirstOccurrenceOf ("=", false, false).trim();
        const int i = a.indexOf (id.toRawUTF8());
        if (i >= 0) a.set (i, (float) kv.fromFirstOccurrenceOf ("=", false, false).getDoubleValue());
    }
}

std::vector<float> renderTube (int model, const TubeCircuit& c, const juce::String& knobs, const Probe& p)
{
    TubeAmpBlock a;
    a.set (TubeAmpBlock::pModel, (float) model); a.onChoiceChanged (TubeAmpBlock::pModel);
    a.setCircuit (c);
    a.set (TubeAmpBlock::pMatchIn, 0.0f);
    applyKnobs (a, knobs);
    a.prepare (fsr, 256);
    juce::AudioBuffer<float> buf (2, 256);
    std::vector<float> out (p.volts.size());
    for (size_t pos = 0; pos < p.volts.size(); pos += 256)
    {
        const int k = (int) juce::jmin ((size_t) 256, p.volts.size() - pos);
        for (int i = 0; i < k; ++i) { const float v = (float) (p.volts[pos + (size_t) i] / ampVolts); buf.setSample (0, i, v); buf.setSample (1, i, v); }
        a.process (buf, k);
        for (int i = 0; i < k; ++i) out[pos + (size_t) i] = buf.getSample (0, i);
    }
    // the converters' and oversampler's delay doesn't matter: the features don't look at time
    return out;
}

/** How far apart two feature sets are, after the best level offset between them (dB, robust). */
double distance (const std::vector<double>& a, const std::vector<double>& b, int numToneFeatures)
{
    // the offset: the median difference over the loud strum's bands and the tones' fundamentals
    std::vector<double> d;
    for (size_t i = 0; i < a.size(); ++i)
        if ((int) i >= numToneFeatures || i % 6 == 0) d.push_back (a[i] - b[i]);
    std::nth_element (d.begin(), d.begin() + (long) d.size() / 2, d.end());
    const double off = d[d.size() / 2];
    double sum = 0, wsum = 0;
    for (size_t i = 0; i < a.size(); ++i)
    {
        const bool tone = (int) i < numToneFeatures;
        const double w = tone ? (i % 6 == 0 ? 1.5 : 1.0) : 1.0;
        const double e = std::abs (a[i] - b[i] - off);
        sum += w * (e < 6.0 ? e * e : 12.0 * e - 36.0);   // Huber: a few wild bands don't dominate
        wsum += w;
    }
    return std::sqrt (sum / wsum);
}

//==============================================================================
/** The circuit's parts the fit may move, as offsets from the model (0: as drawn). */
struct Dim { const char* name; double lo, hi; };
const std::vector<Dim>& dims()
{
    static const std::vector<Dim> d {
        { "inputDb", -12, 12 }, { "rk", -1.5, 1.5 }, { "ck", -3, 2 }, { "rk1", -1.5, 1.5 }, { "miller", -1.5, 1.5 },
        { "C1", -1.5, 1.5 }, { "C2", -1.5, 1.5 }, { "C3", -1.5, 1.5 }, { "R4", -1.5, 1.5 }, { "bright", -2, 2 },
        { "piGain", -1, 0.8 }, { "nfb", -2, 1.2 }, { "taper", -2.5, 2.5 }, { "spkRes", -0.8, 0.8 }, { "spkOhm", -1.5, 1.5 },
        { "spkLe", -2.5, 2.5 }, { "vLow", -9, 9 }, { "vMid", -9, 9 }, { "vMidHz", -2, 2.5 }, { "vHigh", -9, 15 },
        { "bias", -25, 25 }, { "bplus", -0.25, 0.15 }, { "otHigh", -1, 1 }, { "rp", -0.6, 0.6 }, { "rs", -2, 2 }, { "gridK", -4, 2 } };
    return d;
}

TubeCircuit applyFit (TubeCircuit c, const std::vector<double>& x)
{
    auto p2 = [] (double v) { return std::pow (2.0, v); };
    c.inputDb += x[0];
    int firstTri = -1;
    for (int k = 0; k < (int) c.pre.size(); ++k)
    {
        auto& e = c.pre[(size_t) k];
        if (e.kind == AmpElement::Triode)
        {
            if (firstTri < 0) { firstTri = k; e.rk *= p2 (x[3]); }
            e.rk *= p2 (x[1]);
            e.ck *= p2 (x[2]);
            e.rp *= p2 (x[23]);
            e.rs *= p2 (x[24]);
            e.lpHz = (e.lpHz > 0 ? e.lpHz : 12000.0) * p2 (x[4]);
        }
        if (e.kind == AmpElement::GainPot && ! e.fixedNet) e.brightC = (e.brightC > 0 ? e.brightC : 100e-12) * p2 (x[9]);
    }
    c.stack.C1 *= p2 (x[5]); c.stack.C2 *= p2 (x[6]); c.stack.C3 *= p2 (x[7]); c.stack.R4 *= p2 (x[8]);
    c.piGain *= p2 (x[10]);
    c.nfb *= p2 (x[11]);
    c.taperK = juce::jmax (1.0, c.taperK + x[12]);
    c.spkRes *= p2 (x[13]); c.spkResOhm *= p2 (x[14]); c.spkLe *= p2 (x[15]);
    c.voiceLowDb += x[16]; c.voiceMidDb += x[17]; c.voiceMidHz *= p2 (x[18]); c.voiceHighDb += x[19];
    c.biasPct = juce::jlimit (30.0, 100.0, c.biasPct + x[20]);
    c.bNoLoad *= p2 (x[21]);
    c.otHigh *= p2 (x[22]);
    c.gridK *= p2 (x[25]);
    return c;
}

juce::String describe (const TubeCircuit& c)
{
    juce::String s;
    s << "    {   // fitted to captures\n        auto& c = m[(size_t) i].c;\n        c.pre = {";
    for (auto& e : c.pre)
    {
        switch (e.kind)
        {
            case AmpElement::Triode:   s << " tri (" << e.rp << ", " << e.rk << ", " << e.ck << ", " << e.bFrac << ", " << e.lpHz << ", " << e.rs << ", " << e.cc << ", " << e.rg << "),"; break;
            case AmpElement::Follower: s << " follower (" << e.rk << ", " << e.bFrac << ", " << e.rs << "),"; break;
            case AmpElement::GainPot:
                if (e.fixedNet) s << " net (" << e.rSeries << ", " << e.rLoad << ", " << e.brightC * 1e12 << "),";
                else s << " pot (" << e.brightC * 1e12 << "),";
                break;
            case AmpElement::Divider:  s << " divider (" << e.ratio << "),"; break;
            case AmpElement::Stack:    s << " toneStack(),"; break;
        }
    }
    s = s.dropLastCharacters (1) + " };\n";
    s << "        c.stack = { " << c.stack.R1 << ", " << c.stack.R2 << ", " << c.stack.R3 << ", " << c.stack.R4 << ", " << c.stack.C1 << ", " << c.stack.C2 << ", " << c.stack.C3 << " };\n";
    s << "        c.piGain = " << c.piGain << "; c.nfb = " << c.nfb << "; c.taperK = " << c.taperK << "; c.inputDb = " << c.inputDb << ";\n";
    s << "        c.spkRes = " << c.spkRes << "; c.spkResOhm = " << c.spkResOhm << "; c.spkLe = " << c.spkLe << "; c.otHigh = " << c.otHigh << ";\n";
    s << "        c.biasPct = " << c.biasPct << "; c.bNoLoad = " << c.bNoLoad << "; c.gridK = " << c.gridK << ";\n";
    s << "        c.voiceLowDb = " << c.voiceLowDb << "; c.voiceMidHz = " << c.voiceMidHz << "; c.voiceMidDb = " << c.voiceMidDb << "; c.voiceHighDb = " << c.voiceHighDb << ";\n    }\n";
    return s;
}
} // namespace

int runFit (const juce::File& job, int generations)
{
    const auto lines = juce::StringArray::fromLines (job.loadFileAsString());
    juce::String modelName;
    std::vector<Capture> caps;
    for (auto& l : lines)
    {
        if (l.startsWith ("model=")) { modelName = l.fromFirstOccurrenceOf ("=", false, false).trim(); continue; }
        if (l.trim().isEmpty() || l.startsWith ("#")) continue;
        caps.push_back ({ l.upToFirstOccurrenceOf ("|", false, false), l.fromFirstOccurrenceOf ("|", false, false), {} });
    }
    int model = -1;
    for (int i = 0; i < (int) TubeAmpBlock::models().size(); ++i) if (TubeAmpBlock::models()[(size_t) i].name == modelName) model = i;
    if (model < 0 || caps.empty()) { std::printf ("job needs model= one of the Tube Amp's and captures\n"); return 1; }
    const auto probe = makeProbe();
    const int toneFeatures = (int) probe.tones.size() * 6;
    std::printf ("%s: %d captures, %.1f s of probes each\n", modelName.toRawUTF8(), (int) caps.size(), probe.volts.size() / fsr);
    for (auto& c : caps)
    {
        double dbu = 0;
        const auto y = renderNam (c.path, probe, dbu);
        if (y.empty()) { std::printf ("can't load %s\n", c.path.toRawUTF8()); return 1; }
        c.target = features (probe, y);
        std::printf ("  %s  (input %.1f dBu)\n", juce::File (c.path).getFileName().toRawUTF8(), dbu);
    }
    const auto base = TubeAmpBlock::models()[(size_t) model].c;
    const auto& D = dims();
    const int n = (int) D.size();

    auto score = [&] (const std::vector<double>& x, std::vector<double>* each = nullptr)
    {
        const auto c = applyFit (base, x);
        std::vector<std::future<double>> jobs;
        for (auto& cap : caps)
            jobs.push_back (std::async (std::launch::async, [&, c] { return distance (features (probe, renderTube (model, c, cap.knobs, probe)), cap.target, toneFeatures); }));
        double sum = 0;
        for (auto& j : jobs) { const double d = j.get(); sum += d * d; if (each) each->push_back (d); }
        // a gentle pull back to the drawn circuit (the parts are real; stay near them unless the sound asks)
        double reg = 0;
        for (int i = 0; i < n; ++i) { const double s = x[(size_t) i] / (D[(size_t) i].hi - D[(size_t) i].lo); reg += s * s; }
        return std::sqrt (sum / (double) caps.size()) + 0.6 * reg;
    };

    if (generations < 0)
    {
        // diagnosis: the drawn circuit against each capture, feature by feature
        const auto c = applyFit (base, std::vector<double> ((size_t) n, 0.0));
        for (auto& cap : caps)
        {
            const auto f = features (probe, renderTube (model, c, cap.knobs, probe));
            std::printf ("\n%s\n tones (amp | H1..H6 tube / capture, dB):\n", juce::File (cap.path).getFileName().toRawUTF8());
            const double amps[] { 0.015, 0.05, 0.15, 0.5, 1.2 };
            for (int t = 0; t < (int) probe.tones.size(); ++t)
            {
                std::printf ("  %4.0f Hz %5.3f V |", probe.tones[(size_t) t].hz, amps[t % 5]);
                for (int k = 0; k < 6; ++k) std::printf (" %6.1f/%6.1f", f[(size_t) (t * 6 + k)], cap.target[(size_t) (t * 6 + k)]);
                std::printf ("\n");
            }
            std::printf (" strum bands (tube - capture, dB): soft / loud\n  ");
            const int nb = ((int) f.size() - toneFeatures) / 2;
            for (int b = 0; b < nb; ++b) std::printf ("%5.1f ", f[(size_t) (toneFeatures + b)] - cap.target[(size_t) (toneFeatures + b)]);
            std::printf ("\n  ");
            for (int b = 0; b < nb; ++b) std::printf ("%5.1f ", f[(size_t) (toneFeatures + nb + b)] - cap.target[(size_t) (toneFeatures + nb + b)]);
            std::printf ("\n loud strum, tube:\n  ");
            for (int b = 0; b < nb; ++b) std::printf ("%5.1f ", f[(size_t) (toneFeatures + nb + b)]);
            std::printf ("\n loud strum, capture:\n  ");
            for (int b = 0; b < nb; ++b) std::printf ("%5.1f ", cap.target[(size_t) (toneFeatures + nb + b)]);
            std::printf ("\n");
        }
        return 0;
    }

    std::vector<double> mean ((size_t) n, 0.0), sigma ((size_t) n);
    for (int i = 0; i < n; ++i) sigma[(size_t) i] = 0.25 * (D[(size_t) i].hi - D[(size_t) i].lo);
    std::vector<double> before;
    const double s0 = score (mean, &before);
    std::printf ("as drawn: %.2f dB (", s0);
    for (auto d : before) std::printf (" %.1f", d);
    std::printf (" )\n");

    // sep-CMA-ES (diagonal covariance)
    const int lambda = 10, mu = 5;
    std::vector<double> w ((size_t) mu);
    double wsum = 0; for (int i = 0; i < mu; ++i) { w[(size_t) i] = std::log (mu + 0.5) - std::log (i + 1.0); wsum += w[(size_t) i]; }
    double w2 = 0; for (auto& v : w) { v /= wsum; w2 += v * v; }
    const double mueff = 1.0 / w2;
    const double cs = (mueff + 2) / (n + mueff + 5), ds = 1 + cs + 2 * juce::jmax (0.0, std::sqrt ((mueff - 1) / (n + 1)) - 1);
    const double cc = 4.0 / (n + 4), c1 = 2.0 / ((n + 1.3) * (n + 1.3) + mueff) * (n + 2) / 3.0;
    const double cmu = juce::jmin (1 - c1, 2 * (mueff - 2 + 1 / mueff) / ((n + 2) * (n + 2) + mueff) * (n + 2) / 3.0);
    const double chiN = std::sqrt ((double) n) * (1 - 1.0 / (4 * n) + 1.0 / (21.0 * n * n));
    std::vector<double> pc ((size_t) n, 0.0), ps ((size_t) n, 0.0), diag ((size_t) n, 1.0);
    double step = 1.0, best = s0;
    std::vector<double> bestX = mean;
    juce::Random rnd (1234);
    for (int g = 0; g < generations; ++g)
    {
        std::vector<std::pair<double, std::vector<double>>> pop;
        std::vector<std::vector<double>> zs;
        for (int k = 0; k < lambda; ++k)
        {
            std::vector<double> z ((size_t) n), x ((size_t) n);
            for (int i = 0; i < n; ++i)
            {
                // a normal deviate
                double u1 = juce::jmax (1.0e-12, (double) rnd.nextDouble()), u2 = rnd.nextDouble();
                z[(size_t) i] = std::sqrt (-2.0 * std::log (u1)) * std::cos (juce::MathConstants<double>::twoPi * u2);
                x[(size_t) i] = juce::jlimit (D[(size_t) i].lo, D[(size_t) i].hi, mean[(size_t) i] + step * sigma[(size_t) i] * std::sqrt (diag[(size_t) i]) * z[(size_t) i]);
            }
            pop.push_back ({ score (x), x });
            zs.push_back (z);
        }
        std::vector<int> order ((size_t) lambda);
        for (int k = 0; k < lambda; ++k) order[(size_t) k] = k;
        std::sort (order.begin(), order.end(), [&] (int a, int b) { return pop[(size_t) a].first < pop[(size_t) b].first; });
        if (pop[(size_t) order[0]].first < best) { best = pop[(size_t) order[0]].first; bestX = pop[(size_t) order[0]].second; }
        std::vector<double> old = mean, zw ((size_t) n, 0.0);
        for (int i = 0; i < n; ++i)
        {
            double m = 0;
            for (int k = 0; k < mu; ++k) m += w[(size_t) k] * pop[(size_t) order[(size_t) k]].second[(size_t) i];
            mean[(size_t) i] = m;
            for (int k = 0; k < mu; ++k) zw[(size_t) i] += w[(size_t) k] * zs[(size_t) order[(size_t) k]][(size_t) i];
        }
        double psn = 0;
        for (int i = 0; i < n; ++i)
        {
            ps[(size_t) i] = (1 - cs) * ps[(size_t) i] + std::sqrt (cs * (2 - cs) * mueff) * zw[(size_t) i];
            psn += ps[(size_t) i] * ps[(size_t) i];
        }
        psn = std::sqrt (psn);
        const bool hsig = psn / std::sqrt (1 - std::pow (1 - cs, 2.0 * (g + 1))) < (1.4 + 2.0 / (n + 1)) * chiN;
        for (int i = 0; i < n; ++i)
        {
            const double y = (mean[(size_t) i] - old[(size_t) i]) / (step * sigma[(size_t) i]);
            pc[(size_t) i] = (1 - cc) * pc[(size_t) i] + (hsig ? std::sqrt (cc * (2 - cc) * mueff) * y : 0.0);
            double rankMu = 0;
            for (int k = 0; k < mu; ++k)
            {
                const double yk = (pop[(size_t) order[(size_t) k]].second[(size_t) i] - old[(size_t) i]) / (step * sigma[(size_t) i]);
                rankMu += w[(size_t) k] * yk * yk;
            }
            diag[(size_t) i] = juce::jlimit (1.0e-4, 4.0, (1 - c1 - cmu) * diag[(size_t) i] + c1 * pc[(size_t) i] * pc[(size_t) i] + cmu * rankMu);
        }
        step *= std::exp ((cs / ds) * (psn / chiN - 1));
        step = juce::jlimit (0.02, 2.0, step);
        std::printf ("gen %2d: best %.2f dB, this %.2f, step %.2f\n", g, best, pop[(size_t) order[0]].first, step);
        std::fflush (stdout);
    }
    std::vector<double> after;
    const double s1 = score (bestX, &after);
    std::printf ("fitted: %.2f dB (", s1);
    for (auto d : after) std::printf (" %.1f", d);
    std::printf (" )\n");
    for (int i = 0; i < n; ++i) std::printf ("  %-8s %+.2f\n", D[(size_t) i].name, bestX[(size_t) i]);
    std::printf ("---- C++ (model %d, %s)\n%s----\n", model, modelName.toRawUTF8(), describe (applyFit (base, bestX)).toRawUTF8());
    return 0;
}

} // namespace rig
