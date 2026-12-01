#include "AnalyzerView.h"
#include "../Engine/Blocks.h"

namespace rig
{
using namespace theme;
using AB = AnalyzerBlock;

namespace
{
constexpr float minHz = 20.0f;
float dbOf (float lin) { return lin > 1.0e-9f ? 20.0f * std::log10 (lin) : -180.0f; }
float lufsOf (double meanSquare) { return meanSquare > 1.0e-15 ? (float) (-0.691 + 10.0 * std::log10 (meanSquare)) : -100.0f; }
juce::String dbText (float db, int dp = 1) { return db <= -99.0f ? juce::String ("-inf") : juce::String (db, dp); }
}

//==============================================================================
AnalyzerView::AnalyzerView (AnalyzerBlock& b) : block (b), colour (juce::Colour (0xff4fd1c5))
{
    setOpaque (false);
    addChildComponent (vuL);
    addChildComponent (vuR);
    corrHist.assign (240, 0.0f);
    balHist.assign (240, 0.0f);
    polarLevel.assign (48, 0.0f);
    startTimerHz (30);
}

AnalyzerView::~AnalyzerView() { stopTimer(); }

juce::Rectangle<float> AnalyzerView::plot() const
{
    return getLocalBounds().toFloat().reduced (10.0f, 8.0f).withTrimmedTop (18.0f).withTrimmedBottom (12.0f);
}

void AnalyzerView::resized()
{
    image = {};
    scope = {};
    wave.clear();
    auto p = plot().toNearestInt();
    auto l = p.removeFromLeft (p.getWidth() / 2).reduced (6, 0);
    vuL.setBounds (l.withSizeKeepingCentre (l.getWidth(), juce::jmin (l.getHeight(), l.getWidth() * 3 / 5)));
    auto r = p.reduced (6, 0);
    vuR.setBounds (r.withSizeKeepingCentre (r.getWidth(), juce::jmin (r.getHeight(), r.getWidth() * 3 / 5)));
}

void AnalyzerView::resetAll()
{
    specPeak.clear();
    rtaPeak.clear();
    corrMin = 1.0f;
    holdL = holdR = 0;
    clipsL = clipsR = 0;
    blocks100.clear();
    histM.clear();
    histS.clear();
    lufsI = -100;
    truePeak = 0;
    image = {};
    scope = {};
    waterfall.clear();
    wave.clear();
}

void AnalyzerView::mouseDown (const juce::MouseEvent&) { resetAll(); repaint(); }

float AnalyzerView::mixChannel (float l, float r) const
{
    switch (block.getChoice (AB::pChannel))
    {
        case 1: return l;
        case 2: return r;
        case 3: return 0.5f * (l + r);
        case 4: return 0.5f * (l - r);
        default: return 0.5f * (l + r);
    }
}

juce::Colour AnalyzerView::heat (float t, juce::Colour tint)
{
    t = juce::jlimit (0.0f, 1.0f, t);
    const juce::Colour stops[] = { juce::Colour (0xff0b0c10), juce::Colour (0xff24114a), tint.darker (0.35f), tint, juce::Colour (0xffffd36b), juce::Colours::white };
    const float pos = t * 5.0f;
    const int i = juce::jmin (4, (int) pos);
    return stops[i].interpolatedWith (stops[i + 1], pos - (float) i);
}

void AnalyzerView::ensureImage (juce::Image& img, juce::Rectangle<float> p)
{
    const int w = juce::jmax (8, (int) p.getWidth()), h = juce::jmax (8, (int) p.getHeight());
    if (! img.isValid() || img.getWidth() != w || img.getHeight() != h)
    {
        img = juce::Image (juce::Image::ARGB, w, h, true);
        juce::Graphics g (img);
        g.fillAll (heat (0.0f, colour));
    }
}

void AnalyzerView::scrollImage (juce::Image& img, int px)
{
    if (! img.isValid() || px <= 0) return;
    img.moveImageSection (0, 0, px, 0, img.getWidth() - px, img.getHeight());
}

float AnalyzerView::xForHz (juce::Rectangle<float> p, float hz) const
{
    const float maxHz = (float) juce::jmin (20000.0, block.getSampleRate() * 0.5);
    return p.getX() + p.getWidth() * std::log (juce::jmax (minHz, hz) / minHz) / std::log (maxHz / minHz);
}

/** The level of a band of the last FFT (power average, or the loudest bin). */
float AnalyzerView::bandDb (const std::vector<float>& db, float lo, float hi, bool average) const
{
    if (db.empty()) return -180.0f;
    const double binHz = block.getSampleRate() / (double) ((db.size() - 1) * 2);
    int a = juce::jlimit (1, (int) db.size() - 1, (int) std::floor (lo / binHz));
    int b = juce::jlimit (1, (int) db.size() - 1, (int) std::ceil (hi / binHz));
    if (b < a) std::swap (a, b);
    if (b == a)
    {
        // narrower than a bin: interpolate
        const double pos = juce::jlimit (1.0, (double) db.size() - 2, 0.5 * (lo + hi) / binHz);
        const int k = (int) pos;
        return db[(size_t) k] + (db[(size_t) k + 1] - db[(size_t) k]) * (float) (pos - k);
    }
    double sum = 0;
    float mx = -180.0f;
    for (int k = a; k <= b; ++k) { sum += std::pow (10.0, db[(size_t) k] / 10.0); mx = juce::jmax (mx, db[(size_t) k]); }
    return average ? (float) (10.0 * std::log10 (sum / (b - a + 1) + 1.0e-30)) : mx;
}

void AnalyzerView::fftOf (const std::vector<float>& x, int order, std::vector<float>& outDb, bool forCepstrum)
{
    const int n = 1 << order;
    if (fft == nullptr || fftOrder != order)
    {
        fft = std::make_unique<juce::dsp::FFT> (order);
        fftOrder = order;
        window.resize ((size_t) n);
        for (int i = 0; i < n; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) (n - 1));
    }
    fftBuf.assign ((size_t) n * 2, 0.0f);
    const int off = juce::jmax (0, (int) x.size() - n);
    for (int i = 0; i < n && off + i < (int) x.size(); ++i) fftBuf[(size_t) i] = x[(size_t) (off + i)] * window[(size_t) i];
    fft->performFrequencyOnlyForwardTransform (fftBuf.data(), true);
    outDb.resize ((size_t) n / 2 + 1);
    const float norm = 4.0f / (float) n;   // a full-scale sine reads 0 dB (Hann: sum = n / 2)
    for (int k = 0; k <= n / 2; ++k)
        outDb[(size_t) k] = forCepstrum ? fftBuf[(size_t) k] : dbOf (fftBuf[(size_t) k] * norm);
}

//==============================================================================
void AnalyzerView::timerCallback()
{
    if (! isShowing()) return;
    const int view = block.getChoice (AB::pView);
    if (view != shownView)
    {
        shownView = view;
        image = {};
        scope = {};
        wave.clear();
        waterfall.clear();
        specPeak.clear();
        vuL.setVisible (view == AB::Vu);
        vuR.setVisible (view == AB::Vu);
    }
    if (block.get (AB::pFreeze) > 0.5f) return;
    pull();
    analyse (view);
    repaint();
}

void AnalyzerView::pull()
{
    if (readPos < 0) readPos = juce::jmax ((juce::int64) 0, block.position() - 2048);
    readPos = block.read (readPos, newL, newR, 48000);
    const int n = (int) newL.size();
    const double sr = block.getSampleRate();
    const auto now = juce::Time::getMillisecondCounter();

    // meters: peak, hold, clips, RMS (300 ms), correlation, balance
    float pl = 0, pr = 0;
    double ll = 0, rr = 0, lr = 0;
    for (int i = 0; i < n; ++i)
    {
        const float l = newL[(size_t) i], r = newR[(size_t) i];
        pl = juce::jmax (pl, std::abs (l));
        pr = juce::jmax (pr, std::abs (r));
        if (std::abs (l) >= 0.999f) ++clipsL;
        if (std::abs (r) >= 0.999f) ++clipsR;
        ll += (double) l * l; rr += (double) r * r; lr += (double) l * r;
    }
    const float fall = std::pow (10.0f, -20.0f / 20.0f / 30.0f);   // 20 dB / s
    pkL = juce::jmax (pl, pkL * fall);
    pkR = juce::jmax (pr, pkR * fall);
    if (pl >= holdL || now - holdAtL > 1500) { holdL = pl; holdAtL = now; }
    if (pr >= holdR || now - holdAtR > 1500) { holdR = pr; holdAtR = now; }
    truePeak = juce::jmax (truePeak, pl, pr);
    if (n > 0)
    {
        const double a = std::exp (-(double) n / (0.3 * sr));   // 300 ms
        rmsAccL = rmsAccL * a + (ll / n) * (1.0 - a);
        rmsAccR = rmsAccR * a + (rr / n) * (1.0 - a);
        rmsL = (float) std::sqrt (rmsAccL);
        rmsR = (float) std::sqrt (rmsAccR);
        vuL.setLevel (rmsL * 1.4142f);
        vuR.setLevel (rmsR * 1.4142f);

        const float speed = block.get (AB::pSpeed);
        const float k = juce::jmap (speed, 0.95f, 0.55f);
        const float c = (ll > 1.0e-10 && rr > 1.0e-10) ? (float) (lr / std::sqrt (ll * rr)) : (ll + rr > 1.0e-10 ? 0.0f : corr);
        corr = corr * k + c * (1.0f - k);
        if (ll + rr > 1.0e-8) corrMin = juce::jmin (corrMin, corr);
        std::rotate (corrHist.begin(), corrHist.begin() + 1, corrHist.end());
        corrHist.back() = corr;
        balL = balL * k + (float) std::sqrt (ll / n) * (1.0f - k);
        balR = balR * k + (float) std::sqrt (rr / n) * (1.0f - k);
        std::rotate (balHist.begin(), balHist.begin() + 1, balHist.end());
        balHist.back() = (balL > 1.0e-5f && balR > 1.0e-5f) ? juce::jlimit (-12.0f, 12.0f, dbOf (balR / balL)) : 0.0f;
    }

    // loudness: K-weighting, 100 ms blocks
    if (kSr != sr)
    {
        kSr = sr;
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (juce::MathConstants<double>::pi * f0 / sr), Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            kShelf.b0 = (Vh + Vb * K / Q + K * K) / a0; kShelf.b1 = 2.0 * (K * K - Vh) / a0; kShelf.b2 = (Vh - Vb * K / Q + K * K) / a0;
            kShelf.a1 = 2.0 * (K * K - 1.0) / a0; kShelf.a2 = (1.0 - K / Q + K * K) / a0;
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (juce::MathConstants<double>::pi * f0 / sr), a0 = 1.0 + K / Q + K * K;
            kHigh.b0 = 1.0; kHigh.b1 = -2.0; kHigh.b2 = 1.0;
            kHigh.a1 = 2.0 * (K * K - 1.0) / a0; kHigh.a2 = (1.0 - K / Q + K * K) / a0;
        }
        blockLen = juce::jmax (1, (int) (sr * 0.1));
        blockEnergy = 0; blockCount = 0;
    }
    for (int i = 0; i < n; ++i)
    {
        const float l = kHigh.run (kShelf.run (newL[(size_t) i], 0), 0);
        const float r = kHigh.run (kShelf.run (newR[(size_t) i], 1), 1);
        blockEnergy += (double) l * l + (double) r * r;
        if (++blockCount >= blockLen)
        {
            blocks100.push_back (blockEnergy / blockCount);
            blockEnergy = 0; blockCount = 0;
            const int nb = (int) blocks100.size();
            auto meanOf = [&] (int count) { double s = 0; const int c = juce::jmin (count, nb); for (int k = nb - c; k < nb; ++k) s += blocks100[(size_t) k]; return c > 0 ? s / c : 0.0; };
            lufsM = lufsOf (meanOf (4));
            lufsS = lufsOf (meanOf (30));
            histM.push_back (lufsM);
            histS.push_back (lufsS);
            if (histM.size() > 3000) { histM.erase (histM.begin(), histM.begin() + 600); histS.erase (histS.begin(), histS.begin() + 600); }
            // integrated: 400 ms blocks (every 100 ms), gated at -70 LUFS and then 10 LU under their mean
            std::vector<double> gated;
            for (int k = 3; k < nb; ++k)
            {
                const double e = (blocks100[(size_t) k] + blocks100[(size_t) k - 1] + blocks100[(size_t) k - 2] + blocks100[(size_t) k - 3]) * 0.25;
                if (lufsOf (e) > -70.0f) gated.push_back (e);
            }
            if (! gated.empty())
            {
                double m = 0; for (auto e : gated) m += e; m /= (double) gated.size();
                const float rel = lufsOf (m) - 10.0f;
                double s = 0; int c = 0;
                for (auto e : gated) if (lufsOf (e) > rel) { s += e; ++c; }
                lufsI = c > 0 ? lufsOf (s / c) : -100.0f;
            }
            if (blocks100.size() > 36000) blocks100.erase (blocks100.begin(), blocks100.begin() + 6000);   // an hour
        }
    }

    // the waveform's columns
    if (shownView == AB::Waveform)
    {
        const auto p = plot();
        const int cols = juce::jmax (16, (int) p.getWidth());
        const double dur = juce::jmap ((double) block.get (AB::pSpeed), 30.0, 1.0);
        colNeeded = juce::jmax (1.0, dur * sr / cols);
        for (int i = 0; i < n; ++i)
        {
            const float x = mixChannel (newL[(size_t) i], newR[(size_t) i]);
            if (colSamples == 0) pendingCol = { x, x };
            pendingCol.lo = juce::jmin (pendingCol.lo, x);
            pendingCol.hi = juce::jmax (pendingCol.hi, x);
            if (++colSamples >= colNeeded)
            {
                wave.push_back (pendingCol);
                colSamples = 0;
                if ((int) wave.size() > cols) wave.erase (wave.begin(), wave.begin() + ((int) wave.size() - cols));
            }
        }
    }
}

void AnalyzerView::analyse (int view)
{
    const auto p = plot();
    const int order = 10 + block.getChoice (AB::pResolution);
    const float speed = block.get (AB::pSpeed);
    const float range = block.get (AB::pRange);
    const float tilt = block.get (AB::pTilt);
    const double sr = block.getSampleRate();
    const float maxHz = (float) juce::jmin (20000.0, sr * 0.5);

    auto monoLatest = [&] (int n)
    {
        block.latest (n, winL, winR);
        monoBuf.resize (winL.size());
        for (size_t i = 0; i < winL.size(); ++i) monoBuf[i] = mixChannel (winL[i], winR[i]);
    };
    auto tilted = [&] (float db, float hz) { return db + tilt * std::log2 (juce::jmax (minHz, hz) / 1000.0f); };

    switch (view)
    {
        case AB::Spectrum: case AB::Waterfall: case AB::Rta: case AB::Spectrogram:
        {
            monoLatest (1 << order);
            fftOf (monoBuf, order, specDb);
            if (view == AB::Rta)
            {
                // 31 third-octave bands, 20 Hz - 20 kHz
                rtaDb.resize (31);
                for (int b = 0; b < 31; ++b)
                {
                    const float fc = 1000.0f * std::pow (2.0f, (float) (b - 17) / 3.0f);
                    const float v = tilted (bandDb (specDb, fc * std::pow (2.0f, -1.0f / 6.0f), fc * std::pow (2.0f, 1.0f / 6.0f), false) + 3.0f, fc);
                    const float rel = juce::jmap (speed, 0.8f, 6.0f);
                    rtaDb[(size_t) b] = juce::jmax (v, (rtaDb.size() == 31 ? rtaDb[(size_t) b] : v) - rel);
                }
                if (rtaPeak.size() != 31) rtaPeak = rtaDb;
                for (int b = 0; b < 31; ++b) rtaPeak[(size_t) b] = juce::jmax (rtaPeak[(size_t) b] - 0.15f, rtaDb[(size_t) b]);
                break;
            }
            // a log-spaced curve (with fractional-octave smoothing)
            const int pts = juce::jmax (64, (int) p.getWidth() / 2);
            static const float octs[] = { 0.0f, 1.0f / 24.0f, 1.0f / 12.0f, 1.0f / 6.0f, 1.0f / 3.0f };
            const float oct = octs[juce::jlimit (0, 4, block.getChoice (AB::pSmoothing))];
            std::vector<float> curve ((size_t) pts);
            for (int i = 0; i < pts; ++i)
            {
                const float hz = minHz * std::pow (maxHz / minHz, (float) i / (float) (pts - 1));
                const float w = juce::jmax (oct, std::log2 (maxHz / minHz) / (float) pts);
                curve[(size_t) i] = tilted (bandDb (specDb, hz * std::pow (2.0f, -w * 0.5f), hz * std::pow (2.0f, w * 0.5f), oct > 0.0f), hz);
            }
            if (view == AB::Spectrum)
            {
                const float rel = juce::jmap (speed, 0.6f, 8.0f);
                if (specSmooth.size() != curve.size()) specSmooth = curve;
                for (size_t i = 0; i < curve.size(); ++i) specSmooth[i] = juce::jmax (curve[i], specSmooth[i] - rel);
                if (specPeak.size() != curve.size()) specPeak = specSmooth;
                for (size_t i = 0; i < curve.size(); ++i) specPeak[i] = juce::jmax (specPeak[i] - 0.05f, specSmooth[i]);
            }
            else if (view == AB::Waterfall)
            {
                std::vector<float> c (96);
                for (int i = 0; i < 96; ++i) c[(size_t) i] = curve[(size_t) (i * (pts - 1) / 95)];
                waterfall.insert (waterfall.begin(), c);
                const size_t depth = (size_t) juce::jmap (speed, 60.0f, 20.0f);
                if (waterfall.size() > depth) waterfall.resize (depth);
            }
            else
            {
                ensureImage (image, p);
                const int px = juce::jmax (1, juce::roundToInt (juce::jmap (speed, 1.0f, 6.0f)));
                scrollImage (image, px);
                const int h = image.getHeight();
                for (int y = 0; y < h; ++y)
                {
                    const float hz = minHz * std::pow (maxHz / minHz, 1.0f - (float) y / (float) (h - 1));
                    const float v = curve[(size_t) juce::jlimit (0, pts - 1, (int) ((1.0f - (float) y / (float) (h - 1)) * (float) (pts - 1)))];
                    juce::ignoreUnused (hz);
                    const auto c = heat ((v + range) / range, colour);
                    for (int x = image.getWidth() - px; x < image.getWidth(); ++x) image.setPixelAt (x, y, c);
                }
            }
            break;
        }
        case AB::MelSpectrogram: case AB::Chromagram: case AB::Cepstrogram:
        {
            monoLatest (1 << order);
            ensureImage (image, p);
            const int px = juce::jmax (1, juce::roundToInt (juce::jmap (speed, 1.0f, 6.0f)));
            scrollImage (image, px);
            const int h = image.getHeight();
            std::vector<float> column ((size_t) h, 0.0f);
            if (view == AB::MelSpectrogram)
            {
                fftOf (monoBuf, order, specDb);
                auto mel = [] (float hz) { return 2595.0f * std::log10 (1.0f + hz / 700.0f); };
                auto hzOf = [] (float m) { return 700.0f * (std::pow (10.0f, m / 2595.0f) - 1.0f); };
                const int bands = 96;
                const float m0 = mel (30.0f), m1 = mel (juce::jmin (16000.0f, maxHz));
                std::vector<float> bandV ((size_t) bands);
                for (int b = 0; b < bands; ++b)
                {
                    const float lo = hzOf (m0 + (m1 - m0) * (float) b / bands), hi = hzOf (m0 + (m1 - m0) * (float) (b + 1) / bands);
                    bandV[(size_t) b] = (tilted (bandDb (specDb, lo, hi, true), 0.5f * (lo + hi)) + range) / range;
                }
                for (int y = 0; y < h; ++y) column[(size_t) y] = bandV[(size_t) juce::jlimit (0, bands - 1, (int) ((1.0f - (float) y / (float) h) * bands))];
            }
            else if (view == AB::Chromagram)
            {
                fftOf (monoBuf, order, specDb);
                float chroma[12] {};
                const double binHz = sr / (double) (1 << order);
                for (int k = 1; k < (int) specDb.size(); ++k)
                {
                    const double hz = k * binHz;
                    if (hz < 55.0 || hz > 5000.0) continue;
                    const int pc = ((int) std::lround (12.0 * std::log2 (hz / 440.0)) + 69) % 12;
                    chroma[pc] += std::pow (10.0f, specDb[(size_t) k] / 10.0f);
                }
                float mx = 1.0e-12f;
                for (auto c : chroma) mx = juce::jmax (mx, c);
                const bool silent = dbOf (std::sqrt (mx)) < -70.0f;
                for (int y = 0; y < h; ++y)
                {
                    const int pc = juce::jlimit (0, 11, 11 - (int) ((float) y / (float) h * 12.0f));
                    column[(size_t) y] = silent ? 0.0f : std::pow (chroma[pc] / mx, 0.6f);
                }
            }
            else
            {
                // the real cepstrum: the spectrum of the log spectrum; a pitch shows as a peak at its period
                fftOf (monoBuf, order, specDb, true);   // magnitudes
                const int n = 1 << order;
                std::vector<float> logMag ((size_t) n * 2, 0.0f);
                for (int k = 0; k <= n / 2; ++k) logMag[(size_t) k] = std::log (specDb[(size_t) k] + 1.0e-6f);
                for (int k = n / 2 + 1; k < n; ++k) logMag[(size_t) k] = logMag[(size_t) (n - k)];
                fft->performFrequencyOnlyForwardTransform (logMag.data(), true);
                const int q0 = juce::jmax (2, (int) (sr / 1000.0)), q1 = juce::jmin (n / 2 - 1, (int) (sr / 50.0));   // 1 - 20 ms
                float mx = 1.0e-9f;
                for (int q = q0; q <= q1; ++q) mx = juce::jmax (mx, logMag[(size_t) q]);
                float energy = 0;
                for (auto v : monoBuf) energy = juce::jmax (energy, std::abs (v));
                for (int y = 0; y < h; ++y)
                {
                    const int q = q0 + (int) ((float) y / (float) (h - 1) * (float) (q1 - q0));   // short periods (high notes) at the top
                    column[(size_t) y] = energy < 0.001f ? 0.0f : std::pow (logMag[(size_t) q] / mx, 2.0f);
                }
            }
            for (int y = 0; y < h; ++y)
            {
                const auto c = heat (column[(size_t) y], colour);
                for (int x = image.getWidth() - px; x < image.getWidth(); ++x) image.setPixelAt (x, y, c);
            }
            break;
        }
        case AB::Stereogram:
        {
            block.latest (1 << order, winL, winR);
            fftOf (winL, order, specL);
            fftOf (winR, order, specR);
            ensureImage (scope, p);
            scope.multiplyAllAlphas (juce::jmap (speed, 0.93f, 0.6f));
            juce::Graphics g (scope);
            const float w = (float) scope.getWidth(), h = (float) scope.getHeight();
            const double binHz = sr / (double) (1 << order);
            for (int k = 1; k < (int) specL.size(); ++k)
            {
                const float hz = (float) (k * binHz);
                if (hz < minHz || hz > maxHz) continue;
                const float aL = std::pow (10.0f, specL[(size_t) k] / 20.0f), aR = std::pow (10.0f, specR[(size_t) k] / 20.0f);
                const float level = (dbOf (juce::jmax (aL, aR)) + range) / range;
                if (level <= 0.02f) continue;
                const float pan = (aR - aL) / juce::jmax (1.0e-9f, aL + aR);
                const float x = w * 0.5f * (1.0f + pan);
                const float y = h * (1.0f - std::log (hz / minHz) / std::log (maxHz / minHz));
                g.setColour (heat (0.35f + 0.65f * level, colour).withAlpha (juce::jlimit (0.1f, 0.9f, level)));
                g.fillEllipse (x - 1.5f, y - 1.5f, 3.0f, 3.0f);
            }
            break;
        }
        case AB::Goniometer: case AB::Vectorscope:
        {
            ensureImage (scope, p);
            scope.multiplyAllAlphas (juce::jmap (speed, 0.88f, 0.45f));
            juce::Graphics g (scope);
            const float zoom = block.get (AB::pZoom);
            const float cx = (float) scope.getWidth() * 0.5f;
            const bool polar = view == AB::Vectorscope;
            const float rad = polar ? juce::jmin (cx, (float) scope.getHeight()) * 0.92f : juce::jmin (cx, (float) scope.getHeight() * 0.5f) * 0.92f;
            const float cy = polar ? (float) scope.getHeight() - 4.0f : (float) scope.getHeight() * 0.5f;
            g.setColour (colour.brighter (0.4f).withAlpha (0.55f));
            const int n = (int) newL.size();
            const int step = juce::jmax (1, n / 2500);
            for (auto& v : polarLevel) v *= juce::jmap (speed, 0.97f, 0.8f);
            for (int i = 0; i < n; i += step)
            {
                const float l = newL[(size_t) i], r = newR[(size_t) i];
                float m = (l + r) * 0.70710678f, s = (l - r) * 0.70710678f;
                if (! polar)
                {
                    g.fillRect (cx - s * rad * zoom - 1.0f, cy - m * rad * zoom - 1.0f, 2.0f, 2.0f);
                    continue;
                }
                if (m < 0) { m = -m; s = -s; }
                const float amp = std::sqrt (m * m + s * s);
                if (amp < 1.0e-5f) continue;
                const float a = std::atan2 (-s, m);   // -pi/2 (left) .. pi/2 (right)
                const float rr = juce::jmin (1.0f, amp * zoom) * rad;
                g.fillRect (cx + rr * std::sin (a) - 1.0f, cy - rr * std::cos (a) - 1.0f, 2.0f, 2.0f);
                const int bin = juce::jlimit (0, (int) polarLevel.size() - 1, (int) ((a / juce::MathConstants<float>::pi + 0.5f) * (float) polarLevel.size()));
                polarLevel[(size_t) bin] = juce::jmax (polarLevel[(size_t) bin], juce::jmin (1.0f, amp * zoom));
            }
            break;
        }
        default: break;
    }
}

//==============================================================================
void AnalyzerView::drawReadout (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& label, const juce::String& value, juce::Colour c)
{
    g.setColour (dim);
    g.setFont (font (9.0f, true));
    g.drawText (label, r.removeFromLeft ((float) juce::GlyphArrangement::getStringWidthInt (font (9.0f, true), label) + 5.0f), juce::Justification::centredLeft);
    g.setColour (c);
    g.setFont (mono (11.5f));
    g.drawText (value, r, juce::Justification::centredLeft);
}

void AnalyzerView::drawFreqGrid (juce::Graphics& g, juce::Rectangle<float> p, float range, bool dbAxis)
{
    g.setFont (mono (8.5f));
    for (float hz : { 30.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f })
    {
        const float x = xForHz (p, hz);
        if (x > p.getRight() + 1.0f) continue;
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
        g.setColour (dim);
        g.drawText (hz >= 1000.0f ? juce::String ((int) (hz / 1000.0f)) + "k" : juce::String ((int) hz), juce::Rectangle<float> (30.0f, 11.0f).withCentre ({ x, p.getBottom() + 7.0f }), juce::Justification::centred);
    }
    if (! dbAxis) return;
    for (float db = 0.0f; db >= -range; db -= (range > 60.0f ? 12.0f : 6.0f))
    {
        const float y = p.getY() + p.getHeight() * (-db / range);
        g.setColour (juce::Colours::white.withAlpha (db == 0.0f ? 0.1f : 0.05f));
        g.drawHorizontalLine ((int) y, p.getX(), p.getRight());
        g.setColour (dim);
        g.drawText (juce::String ((int) db), juce::Rectangle<float> (p.getRight() - 28.0f, y - 10.0f, 26.0f, 10.0f), juce::Justification::centredRight);
    }
}

void AnalyzerView::drawImageView (juce::Graphics& g, const juce::Image& img, const juce::String& yTop, const juce::String& yBottom, const juce::StringArray& ticks)
{
    const auto p = plot();
    if (img.isValid()) g.drawImage (img, p, juce::RectanglePlacement::stretchToFit);
    g.setColour (border);
    g.drawRect (p, 1.0f);
    g.setFont (mono (8.5f));
    g.setColour (text.withAlpha (0.75f));
    g.drawText (yTop, p.reduced (4.0f, 2.0f), juce::Justification::topLeft);
    g.drawText (yBottom, p.reduced (4.0f, 2.0f), juce::Justification::bottomLeft);
    for (int i = 0; i < ticks.size(); ++i)
    {
        const float y = p.getY() + p.getHeight() * ((float) i + 0.5f) / (float) ticks.size();
        g.drawText (ticks[i], juce::Rectangle<float> (p.getRight() - 26.0f, y - 6.0f, 22.0f, 12.0f), juce::Justification::centredRight);
    }
}

void AnalyzerView::drawSpectrum (juce::Graphics& g)
{
    const auto p = plot();
    const float range = block.get (AB::pRange);
    drawFreqGrid (g, p, range, true);
    if (specSmooth.empty()) return;
    auto yFor = [&] (float db) { return p.getY() + p.getHeight() * juce::jlimit (0.0f, 1.0f, -db / range); };
    juce::Path line, fill;
    const int n = (int) specSmooth.size();
    for (int i = 0; i < n; ++i)
    {
        const juce::Point<float> pt (p.getX() + p.getWidth() * (float) i / (float) (n - 1), yFor (specSmooth[(size_t) i]));
        if (i == 0) { line.startNewSubPath (pt); fill.startNewSubPath (p.getX(), p.getBottom()); }
        line.lineTo (pt);
        fill.lineTo (pt);
    }
    fill.lineTo (p.getRight(), p.getBottom());
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.35f), 0, p.getY(), colour.withAlpha (0.03f), 0, p.getBottom(), false));
    g.fillPath (fill);
    g.setColour (colour.brighter (0.3f));
    g.strokePath (line, juce::PathStrokeType (1.5f));
    if (block.get (AB::pHold) > 0.5f && (int) specPeak.size() == n)
    {
        juce::Path pk;
        for (int i = 0; i < n; ++i)
        {
            const juce::Point<float> pt (p.getX() + p.getWidth() * (float) i / (float) (n - 1), yFor (specPeak[(size_t) i]));
            if (i == 0) pk.startNewSubPath (pt); else pk.lineTo (pt);
        }
        g.setColour (text.withAlpha (0.45f));
        g.strokePath (pk, juce::PathStrokeType (1.0f));
    }
    // the loudest frequency
    int top = 0;
    for (int i = 1; i < n; ++i) if (specSmooth[(size_t) i] > specSmooth[(size_t) top]) top = i;
    const float maxHz = (float) juce::jmin (20000.0, block.getSampleRate() * 0.5);
    const float hz = minHz * std::pow (maxHz / minHz, (float) top / (float) (n - 1));
    if (specSmooth[(size_t) top] > -range)
        drawReadout (g, getLocalBounds().toFloat().reduced (12.0f, 6.0f).withHeight (14.0f), "PEAK",
                     (hz >= 1000.0f ? juce::String (hz / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz") + "   " + juce::String (specSmooth[(size_t) top], 1) + " dB", text);
}

void AnalyzerView::drawRta (juce::Graphics& g)
{
    const auto p = plot();
    const float range = block.get (AB::pRange);
    drawFreqGrid (g, p, range, true);
    if (rtaDb.size() != 31) return;
    const float bw = p.getWidth() / 31.0f;
    auto yFor = [&] (float db) { return p.getY() + p.getHeight() * juce::jlimit (0.0f, 1.0f, -db / range); };
    for (int b = 0; b < 31; ++b)
    {
        auto bar = juce::Rectangle<float> (p.getX() + bw * (float) b + 1.5f, yFor (rtaDb[(size_t) b]), bw - 3.0f, 0.0f).withBottom (p.getBottom());
        // segmented, like the hardware
        const float seg = 4.0f;
        for (float y = p.getBottom() - seg; y >= bar.getY(); y -= seg)
        {
            const float t = 1.0f - (y - p.getY()) / p.getHeight();
            g.setColour (t > 0.92f ? juce::Colour (0xffff5a4e) : (t > 0.8f ? juce::Colour (0xffffc23d) : colour));
            g.fillRect (bar.getX(), y + 1.0f, bar.getWidth(), seg - 1.0f);
        }
        if (block.get (AB::pHold) > 0.5f && rtaPeak.size() == 31)
        {
            g.setColour (text);
            g.fillRect (bar.getX(), yFor (rtaPeak[(size_t) b]) - 1.0f, bar.getWidth(), 2.0f);
        }
    }
}

void AnalyzerView::drawWaterfall (juce::Graphics& g)
{
    const auto p = plot();
    const float range = block.get (AB::pRange);
    if (waterfall.empty()) return;
    const int depth = (int) waterfall.size();
    const float dx = p.getWidth() * 0.22f / (float) juce::jmax (1, depth), dy = p.getHeight() * 0.45f / (float) juce::jmax (1, depth);
    const float w = p.getWidth() * 0.78f, h = p.getHeight() * 0.55f;
    for (int d = depth - 1; d >= 0; --d)
    {
        const auto& c = waterfall[(size_t) d];
        const float ox = p.getX() + dx * (float) d, oy = p.getBottom() - dy * (float) d;
        juce::Path path;
        path.startNewSubPath (ox, oy);
        for (int i = 0; i < (int) c.size(); ++i)
            path.lineTo (ox + w * (float) i / (float) (c.size() - 1), oy - h * juce::jlimit (0.0f, 1.0f, (c[(size_t) i] + range) / range));
        path.lineTo (ox + w, oy);
        path.closeSubPath();
        const float age = (float) d / (float) depth;
        g.setColour (juce::Colour (0xff0e0f13).withAlpha (0.92f));
        g.fillPath (path);
        g.setColour (heat (0.9f - age * 0.6f, colour).withAlpha (1.0f - age * 0.75f));
        g.strokePath (path, juce::PathStrokeType (d == 0 ? 1.6f : 1.0f));
    }
    g.setFont (mono (8.5f));
    g.setColour (dim);
    for (float hz : { 50.0f, 100.0f, 500.0f, 1000.0f, 5000.0f, 10000.0f })
    {
        const float maxHz = (float) juce::jmin (20000.0, block.getSampleRate() * 0.5);
        const float x = p.getX() + w * std::log (hz / minHz) / std::log (maxHz / minHz);
        g.drawText (hz >= 1000.0f ? juce::String ((int) (hz / 1000.0f)) + "k" : juce::String ((int) hz), juce::Rectangle<float> (30.0f, 11.0f).withCentre ({ x, p.getBottom() + 7.0f }), juce::Justification::centred);
    }
    g.drawText ("time", juce::Rectangle<float> (p.getRight() - 60.0f, p.getY(), 56.0f, 12.0f), juce::Justification::centredRight);
}

void AnalyzerView::drawGoniometer (juce::Graphics& g)
{
    const auto p = plot();
    const float cx = p.getCentreX(), cy = p.getCentreY();
    const float rad = juce::jmin (p.getWidth() * 0.5f, p.getHeight() * 0.5f) * 0.92f;
    // the axes: M up, S across, L and R on the diagonals
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre ({ cx, cy }), 1.0f);
    g.drawLine (cx, cy - rad, cx, cy + rad);
    g.drawLine (cx - rad, cy, cx + rad, cy);
    g.drawLine (cx - rad * 0.707f, cy - rad * 0.707f, cx + rad * 0.707f, cy + rad * 0.707f);
    g.drawLine (cx + rad * 0.707f, cy - rad * 0.707f, cx - rad * 0.707f, cy + rad * 0.707f);
    g.setFont (font (9.5f, true));
    g.setColour (dim);
    g.drawText ("M", juce::Rectangle<float> (20.0f, 12.0f).withCentre ({ cx, cy - rad - 2.0f }), juce::Justification::centred);
    g.drawText ("L", juce::Rectangle<float> (20.0f, 12.0f).withCentre ({ cx - rad * 0.76f, cy - rad * 0.76f }), juce::Justification::centred);
    g.drawText ("R", juce::Rectangle<float> (20.0f, 12.0f).withCentre ({ cx + rad * 0.76f, cy - rad * 0.76f }), juce::Justification::centred);
    g.drawText ("+S", juce::Rectangle<float> (20.0f, 12.0f).withCentre ({ cx - rad - 8.0f, cy }), juce::Justification::centred);
    g.drawText ("-S", juce::Rectangle<float> (20.0f, 12.0f).withCentre ({ cx + rad + 8.0f, cy }), juce::Justification::centred);
    if (scope.isValid()) g.drawImageAt (scope, (int) p.getX(), (int) p.getY());
    drawReadout (g, getLocalBounds().toFloat().reduced (12.0f, 6.0f).withHeight (14.0f), "CORRELATION", juce::String (corr, 2),
                 corr < 0.0f ? juce::Colour (0xffff5a4e) : text);
}

void AnalyzerView::drawVectorscope (juce::Graphics& g)
{
    const auto p = plot();
    const float cx = p.getCentreX();
    const float rad = juce::jmin (p.getWidth() * 0.5f, p.getHeight()) * 0.92f;
    const float cy = p.getBottom() - 4.0f;
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    for (float f : { 0.25f, 0.5f, 0.75f, 1.0f })
    {
        juce::Path arc;
        arc.addCentredArc (cx, cy, rad * f, rad * f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
        g.strokePath (arc, juce::PathStrokeType (1.0f));
    }
    for (float a : { -90.0f, -45.0f, 0.0f, 45.0f, 90.0f })
    {
        const float r = juce::degreesToRadians (a);
        g.drawLine (cx, cy, cx + rad * std::sin (r), cy - rad * std::cos (r));
    }
    g.setFont (font (9.5f, true));
    g.setColour (dim);
    g.drawText ("L", juce::Rectangle<float> (20.0f, 12.0f).withCentre ({ cx - rad * 0.74f, cy - rad * 0.74f }), juce::Justification::centred);
    g.drawText ("C", juce::Rectangle<float> (20.0f, 12.0f).withCentre ({ cx, cy - rad - 6.0f }), juce::Justification::centred);
    g.drawText ("R", juce::Rectangle<float> (20.0f, 12.0f).withCentre ({ cx + rad * 0.74f, cy - rad * 0.74f }), juce::Justification::centred);
    if (scope.isValid()) g.drawImageAt (scope, (int) p.getX(), (int) p.getY());
    // polar level: the loudest in each direction
    juce::Path lvl;
    const int nb = (int) polarLevel.size();
    for (int i = 0; i < nb; ++i)
    {
        const float a = ((float) i + 0.5f) / (float) nb * juce::MathConstants<float>::pi - juce::MathConstants<float>::halfPi;
        const float r = rad * polarLevel[(size_t) i];
        const juce::Point<float> pt (cx + r * std::sin (a), cy - r * std::cos (a));
        if (i == 0) lvl.startNewSubPath (cx, cy), lvl.lineTo (pt); else lvl.lineTo (pt);
    }
    lvl.lineTo (cx, cy);
    g.setColour (juce::Colour (0xffffc23d).withAlpha (0.18f));
    g.fillPath (lvl);
    g.setColour (juce::Colour (0xffffc23d).withAlpha (0.8f));
    g.strokePath (lvl, juce::PathStrokeType (1.2f));
}

void AnalyzerView::drawCorrelation (juce::Graphics& g)
{
    const auto p = plot();
    auto meter = p.withHeight (34.0f).translated (0.0f, 6.0f);
    auto xFor = [&] (float c) { return meter.getX() + meter.getWidth() * (c + 1.0f) * 0.5f; };
    juce::ColourGradient grad (juce::Colour (0xffff5a4e), meter.getX(), 0, juce::Colour (0xff3ccf7d), meter.getRight(), 0, false);
    grad.addColour (0.5, juce::Colour (0xffffc23d));
    g.setGradientFill (grad);
    g.setOpacity (0.22f);
    g.fillRoundedRectangle (meter, 6.0f);
    g.setOpacity (1.0f);
    g.setColour (border);
    g.drawRoundedRectangle (meter, 6.0f, 1.0f);
    const float x = xFor (corr);
    g.setColour (corr < 0 ? juce::Colour (0xffff5a4e) : (corr < 0.3f ? juce::Colour (0xffffc23d) : juce::Colour (0xff3ccf7d)));
    g.fillRoundedRectangle (juce::Rectangle<float> (6.0f, meter.getHeight() + 6.0f).withCentre ({ x, meter.getCentreY() }), 3.0f);
    if (block.get (AB::pHold) > 0.5f && corrMin < 1.0f)
    {
        g.setColour (text.withAlpha (0.7f));
        g.fillRect (xFor (corrMin) - 1.0f, meter.getY(), 2.0f, meter.getHeight());
    }
    g.setFont (mono (9.0f));
    g.setColour (dim);
    for (float c : { -1.0f, -0.5f, 0.0f, 0.5f, 1.0f })
        g.drawText ((c > 0 ? "+" : "") + juce::String (c, 1), juce::Rectangle<float> (30.0f, 12.0f).withCentre ({ xFor (c), meter.getBottom() + 10.0f }), juce::Justification::centred);
    // history
    auto h = p.withTrimmedTop (64.0f);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawHorizontalLine ((int) h.getCentreY(), h.getX(), h.getRight());
    juce::Path line;
    for (int i = 0; i < (int) corrHist.size(); ++i)
    {
        const juce::Point<float> pt (h.getX() + h.getWidth() * (float) i / (float) (corrHist.size() - 1), h.getCentreY() - h.getHeight() * 0.5f * corrHist[(size_t) i]);
        if (i == 0) line.startNewSubPath (pt); else line.lineTo (pt);
    }
    g.setColour (colour);
    g.strokePath (line, juce::PathStrokeType (1.4f));
    auto top = getLocalBounds().toFloat().reduced (12.0f, 6.0f).withHeight (14.0f);
    drawReadout (g, top.removeFromLeft (top.getWidth() * 0.5f), "NOW", (corr >= 0 ? "+" : "") + juce::String (corr, 2), text);
    drawReadout (g, top, "LOWEST", corrMin < 1.0f ? juce::String (corrMin, 2) : juce::String ("-"), corrMin < 0 ? juce::Colour (0xffff5a4e) : muted);
}

void AnalyzerView::drawBalance (juce::Graphics& g)
{
    const auto p = plot();
    const float bal = balHist.empty() ? 0.0f : balHist.back();
    auto meter = p.withHeight (34.0f).translated (0.0f, 6.0f);
    auto xFor = [&] (float db) { return meter.getCentreX() + meter.getWidth() * 0.5f * juce::jlimit (-1.0f, 1.0f, db / 12.0f); };
    g.setColour (juce::Colour (0xff0c0d10));
    g.fillRoundedRectangle (meter, 6.0f);
    g.setColour (colour.withAlpha (0.8f));
    const float x = xFor (bal);
    g.fillRoundedRectangle (juce::Rectangle<float> (juce::jmin (x, meter.getCentreX()), meter.getY() + 6.0f, std::abs (x - meter.getCentreX()) + 2.0f, meter.getHeight() - 12.0f), 3.0f);
    g.setColour (text);
    g.fillRect (meter.getCentreX() - 0.5f, meter.getY(), 1.0f, meter.getHeight());
    g.setFont (mono (9.0f));
    g.setColour (dim);
    for (float db : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
        g.drawText (db == 0 ? juce::String ("C") : (db < 0 ? "L " + juce::String ((int) -db) : "R " + juce::String ((int) db)),
                    juce::Rectangle<float> (34.0f, 12.0f).withCentre ({ xFor (db), meter.getBottom() + 10.0f }), juce::Justification::centred);
    // the two sides' levels
    auto lv = p.withTrimmedTop (64.0f);
    auto half = lv.removeFromTop (juce::jmin (60.0f, lv.getHeight() * 0.4f));
    auto rowL = half.removeFromTop (half.getHeight() * 0.5f).reduced (0, 4.0f), rowR = half.reduced (0, 4.0f);
    auto bar = [&] (juce::Rectangle<float> r, float lin, const juce::String& name)
    {
        g.setColour (dim);
        g.setFont (font (10.0f, true));
        g.drawText (name, r.removeFromLeft (16.0f), juce::Justification::centredLeft);
        auto val = r.removeFromRight (60.0f);
        g.setColour (juce::Colour (0xff0c0d10));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (colour);
        g.fillRoundedRectangle (r.withWidth (r.getWidth() * juce::jlimit (0.0f, 1.0f, (dbOf (lin) + 60.0f) / 60.0f)), 3.0f);
        g.setColour (text);
        g.setFont (mono (10.5f));
        g.drawText (dbText (dbOf (lin)), val, juce::Justification::centredRight);
    };
    bar (rowL, balL, "L");
    bar (rowR, balR, "R");
    // history
    lv.removeFromTop (8.0f);
    juce::Path line;
    for (int i = 0; i < (int) balHist.size(); ++i)
    {
        const juce::Point<float> pt (lv.getCentreX() + lv.getWidth() * 0.5f * balHist[(size_t) i] / 12.0f, lv.getY() + lv.getHeight() * (float) i / (float) (balHist.size() - 1));
        if (i == 0) line.startNewSubPath (pt); else line.lineTo (pt);
    }
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawVerticalLine ((int) lv.getCentreX(), lv.getY(), lv.getBottom());
    g.setColour (colour.withAlpha (0.8f));
    g.strokePath (line, juce::PathStrokeType (1.3f));
    drawReadout (g, getLocalBounds().toFloat().reduced (12.0f, 6.0f).withHeight (14.0f), "BALANCE",
                 std::abs (bal) < 0.05f ? juce::String ("centred") : (bal < 0 ? "left " : "right ") + juce::String (std::abs (bal), 1) + " dB", text);
}

void AnalyzerView::drawWaveform (juce::Graphics& g)
{
    const auto p = plot();
    const float zoom = block.get (AB::pZoom);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawHorizontalLine ((int) p.getCentreY(), p.getX(), p.getRight());
    const int n = (int) wave.size();
    const float x0 = p.getRight() - (float) n;
    juce::Path env;
    for (int i = 0; i < n; ++i) { const float y = p.getCentreY() - p.getHeight() * 0.5f * juce::jlimit (-1.0f, 1.0f, wave[(size_t) i].hi * zoom); if (i == 0) env.startNewSubPath (x0, y); else env.lineTo (x0 + (float) i, y); }
    for (int i = n - 1; i >= 0; --i) env.lineTo (x0 + (float) i, p.getCentreY() - p.getHeight() * 0.5f * juce::jlimit (-1.0f, 1.0f, wave[(size_t) i].lo * zoom));
    env.closeSubPath();
    g.setColour (colour.withAlpha (0.75f));
    g.fillPath (env);
    g.setColour (colour.brighter (0.3f));
    g.strokePath (env, juce::PathStrokeType (0.8f));
    const double dur = juce::jmap ((double) block.get (AB::pSpeed), 30.0, 1.0);
    g.setFont (mono (8.5f));
    g.setColour (dim);
    g.drawText ("-" + juce::String (dur, dur < 10 ? 1 : 0) + " s", juce::Rectangle<float> (p.getX(), p.getBottom() + 1.0f, 60.0f, 11.0f), juce::Justification::centredLeft);
    g.drawText ("now", juce::Rectangle<float> (p.getRight() - 40.0f, p.getBottom() + 1.0f, 40.0f, 11.0f), juce::Justification::centredRight);
}

void AnalyzerView::drawOscilloscope (juce::Graphics& g)
{
    const auto p = plot();
    const double sr = block.getSampleRate();
    const float zoom = block.get (AB::pZoom);
    const double ms = juce::jmap ((double) block.get (AB::pSpeed), 100.0, 2.0);
    const int span = juce::jmax (16, (int) (sr * ms / 1000.0));
    block.latest (span * 2 + 16, winL, winR);
    if ((int) winL.size() < span * 2) return;
    // trigger: the last rising zero crossing that leaves a whole window after it
    int start = (int) winL.size() - span;
    for (int i = (int) winL.size() - span - 1; i > 1; --i)
    {
        const float a = mixChannel (winL[(size_t) i - 1], winR[(size_t) i - 1]), b = mixChannel (winL[(size_t) i], winR[(size_t) i]);
        if (a <= 0.0f && b > 0.0f) { start = i; break; }
    }
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    for (int k = 1; k < 10; ++k) g.drawVerticalLine ((int) (p.getX() + p.getWidth() * (float) k / 10.0f), p.getY(), p.getBottom());
    for (int k = 1; k < 4; ++k) g.drawHorizontalLine ((int) (p.getY() + p.getHeight() * (float) k / 4.0f), p.getX(), p.getRight());
    auto trace = [&] (int which, juce::Colour c)
    {
        juce::Path path;
        for (int i = 0; i < span; ++i)
        {
            const auto idx = (size_t) (start + i);
            const float v = which == 0 ? mixChannel (winL[idx], winR[idx]) : (which == 1 ? winL[idx] : winR[idx]);
            const juce::Point<float> pt (p.getX() + p.getWidth() * (float) i / (float) (span - 1), p.getCentreY() - p.getHeight() * 0.5f * juce::jlimit (-1.0f, 1.0f, v * zoom));
            if (i == 0) path.startNewSubPath (pt); else path.lineTo (pt);
        }
        g.setColour (c.withAlpha (0.25f));
        g.strokePath (path, juce::PathStrokeType (4.0f));
        g.setColour (c);
        g.strokePath (path, juce::PathStrokeType (1.4f));
    };
    trace (0, colour.brighter (0.3f));
    g.setFont (mono (8.5f));
    g.setColour (dim);
    g.drawText (juce::String (ms, ms < 10 ? 1 : 0) + " ms across", juce::Rectangle<float> (p.getRight() - 110.0f, p.getBottom() + 1.0f, 110.0f, 11.0f), juce::Justification::centredRight);
}

void AnalyzerView::drawLoudness (juce::Graphics& g)
{
    const auto p = plot().withTrimmedTop (14.0f);
    const float target = block.get (AB::pTarget);
    const float lo = -48.0f, hi = 0.0f;
    auto yFor = [&] (float l) { return p.getBottom() - p.getHeight() * juce::jlimit (0.0f, 1.0f, (l - lo) / (hi - lo)); };
    for (float l = -48.0f; l <= 0.0f; l += 6.0f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawHorizontalLine ((int) yFor (l), p.getX(), p.getRight());
        g.setColour (dim);
        g.setFont (mono (8.5f));
        g.drawText (juce::String ((int) l), juce::Rectangle<float> (p.getRight() - 26.0f, yFor (l) - 10.0f, 24.0f, 10.0f), juce::Justification::centredRight);
    }
    // the target, and a band of +-1 LU around it
    g.setColour (juce::Colour (0xff3ccf7d).withAlpha (0.10f));
    g.fillRect (juce::Rectangle<float> (p.getX(), yFor (target + 1.0f), p.getWidth(), yFor (target - 1.0f) - yFor (target + 1.0f)));
    g.setColour (juce::Colour (0xff3ccf7d).withAlpha (0.7f));
    const float dashes[] = { 5.0f, 4.0f };
    g.drawDashedLine ({ p.getX(), yFor (target), p.getRight(), yFor (target) }, dashes, 2, 1.0f);
    const int span = (int) juce::jmap (block.get (AB::pSpeed), 1200.0f, 100.0f);   // 100 ms steps: 2 min .. 10 s
    auto curve = [&] (const std::vector<float>& h, juce::Colour c, float thick)
    {
        const int n = (int) h.size();
        if (n < 2) return;
        juce::Path path;
        bool started = false;
        for (int i = juce::jmax (0, n - span); i < n; ++i)
        {
            const float x = p.getRight() - p.getWidth() * (float) (n - 1 - i) / (float) (span - 1);
            const float y = yFor (juce::jmax (lo, h[(size_t) i]));
            if (! started) { path.startNewSubPath (x, y); started = true; } else path.lineTo (x, y);
        }
        g.setColour (c);
        g.strokePath (path, juce::PathStrokeType (thick));
    };
    curve (histM, colour.withAlpha (0.55f), 1.0f);
    curve (histS, colour.brighter (0.3f), 2.0f);
    if (lufsI > -70.0f)
    {
        g.setColour (text.withAlpha (0.6f));
        g.drawHorizontalLine ((int) yFor (lufsI), p.getX(), p.getRight());
    }
    auto top = getLocalBounds().toFloat().reduced (12.0f, 6.0f).withHeight (14.0f);
    const float w = top.getWidth() / 4.0f;
    auto col = [&] (float l) { return l > target + 1.0f ? juce::Colour (0xffffc23d) : text; };
    drawReadout (g, top.removeFromLeft (w), "M", dbText (lufsM), col (lufsM));
    drawReadout (g, top.removeFromLeft (w), "S", dbText (lufsS), col (lufsS));
    drawReadout (g, top.removeFromLeft (w), "I", dbText (lufsI), col (lufsI));
    drawReadout (g, top, "PEAK", dbText (dbOf (truePeak)), truePeak >= 0.999f ? juce::Colour (0xffff5a4e) : text);
    g.setFont (mono (8.5f));
    g.setColour (dim);
    g.drawText ("target " + juce::String (target, 0) + " LUFS   (click to reset)", juce::Rectangle<float> (p.getX(), p.getBottom() + 1.0f, 240.0f, 11.0f), juce::Justification::centredLeft);
}

void AnalyzerView::drawBars (juce::Graphics& g, bool rms)
{
    const auto p = plot().withTrimmedTop (rms ? 0.0f : 18.0f);   // room for the clip lights
    const float range = block.get (AB::pRange);
    auto yFor = [&] (float db) { return p.getBottom() - p.getHeight() * juce::jlimit (0.0f, 1.0f, (db + range) / range); };
    const float bw = juce::jmin (70.0f, p.getWidth() * 0.22f);
    const float gap = 26.0f;
    const float x0 = p.getCentreX() - bw - gap * 0.5f;
    g.setFont (mono (8.5f));
    for (float db = 0.0f; db >= -range; db -= (range > 60.0f ? 12.0f : 6.0f))
    {
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawHorizontalLine ((int) yFor (db), x0 - 6.0f, x0 + bw * 2.0f + gap + 6.0f);
        g.setColour (dim);
        g.drawText (juce::String ((int) db), juce::Rectangle<float> (24.0f, 10.0f).withCentre ({ x0 + bw + gap * 0.5f, yFor (db) }), juce::Justification::centred);
    }
    auto bar = [&] (float x, float lvl, float hold, int clips, const juce::String& name)
    {
        auto b = juce::Rectangle<float> (x, p.getY(), bw, p.getHeight());
        g.setColour (juce::Colour (0xff0c0d10));
        g.fillRoundedRectangle (b, 4.0f);
        juce::ColourGradient grad (colour, 0, p.getBottom(), juce::Colour (0xffff5a4e), 0, p.getY(), false);
        grad.addColour (juce::jlimit (0.0, 1.0, (double) ((range - 12.0f) / range)), colour);
        grad.addColour (juce::jlimit (0.0, 1.0, (double) ((range - 4.0f) / range)), juce::Colour (0xffffc23d));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (b.withTop (yFor (dbOf (lvl))), 4.0f);
        if (block.get (AB::pHold) > 0.5f && hold > 1.0e-5f)
        {
            g.setColour (dbOf (hold) > -0.5f ? juce::Colour (0xffff5a4e) : text);
            g.fillRect (b.getX(), yFor (dbOf (hold)) - 1.0f, b.getWidth(), 2.0f);
        }
        g.setColour (dim);
        g.setFont (font (10.0f, true));
        g.drawText (name, juce::Rectangle<float> (b.getX(), p.getBottom() + 1.0f, b.getWidth(), 11.0f), juce::Justification::centred);
        if (! rms)
        {
            auto lamp = juce::Rectangle<float> (b.getWidth(), 12.0f).withPosition (b.getX(), p.getY() - 15.0f);
            g.setColour (clips > 0 ? juce::Colour (0xffff5a4e) : juce::Colour (0xff2a1a1a));
            g.fillRoundedRectangle (lamp, 3.0f);
            g.setColour (clips > 0 ? juce::Colours::white : dim);
            g.setFont (mono (8.5f));
            g.drawText (clips > 0 ? juce::String (clips) + " clip" + (clips > 1 ? "s" : "") : juce::String ("no clips"), lamp, juce::Justification::centred);
        }
    };
    bar (x0, rms ? rmsL : pkL, rms ? rmsL : holdL, clipsL, "L");
    bar (x0 + bw + gap, rms ? rmsR : pkR, rms ? rmsR : holdR, clipsR, "R");
    auto top = getLocalBounds().toFloat().reduced (12.0f, 6.0f).withHeight (14.0f);
    if (rms)
    {
        drawReadout (g, top.removeFromLeft (top.getWidth() * 0.5f), "RMS L", dbText (dbOf (rmsL)), text);
        drawReadout (g, top, "RMS R", dbText (dbOf (rmsR)), text);
    }
    else
    {
        drawReadout (g, top.removeFromLeft (top.getWidth() * 0.5f), "PEAK L", dbText (dbOf (holdL)), holdL >= 0.999f ? juce::Colour (0xffff5a4e) : text);
        drawReadout (g, top, "PEAK R", dbText (dbOf (holdR)), holdR >= 0.999f ? juce::Colour (0xffff5a4e) : text);
    }
}

void AnalyzerView::paint (juce::Graphics& g)
{
    const int view = block.getChoice (AB::pView);
    // the view's name, top right
    g.setColour (muted);
    g.setFont (font (9.5f, true));
    g.drawText (AB::viewNames()[view].toUpperCase() + (block.get (AB::pFreeze) > 0.5f ? "   (FROZEN)" : ""),
                getLocalBounds().reduced (12, 6).withHeight (14), juce::Justification::centredRight);
    const float maxHz = (float) juce::jmin (20000.0, block.getSampleRate() * 0.5);
    switch (view)
    {
        case AB::Goniometer:  drawGoniometer (g); break;
        case AB::Vectorscope: drawVectorscope (g); break;
        case AB::Correlation: drawCorrelation (g); break;
        case AB::Balance:     drawBalance (g); break;
        case AB::Stereogram:
        {
            const auto p = plot();
            g.setColour (juce::Colour (0xff0b0c10));
            g.fillRect (p);
            if (scope.isValid()) g.drawImageAt (scope, (int) p.getX(), (int) p.getY());
            g.setColour (juce::Colours::white.withAlpha (0.1f));
            g.drawVerticalLine ((int) p.getCentreX(), p.getY(), p.getBottom());
            g.setFont (mono (8.5f));
            g.setColour (dim);
            g.drawText ("L", juce::Rectangle<float> (p.getX(), p.getBottom() + 1.0f, 20.0f, 11.0f), juce::Justification::centredLeft);
            g.drawText ("C", juce::Rectangle<float> (20.0f, 11.0f).withCentre ({ p.getCentreX(), p.getBottom() + 6.5f }), juce::Justification::centred);
            g.drawText ("R", juce::Rectangle<float> (p.getRight() - 20.0f, p.getBottom() + 1.0f, 20.0f, 11.0f), juce::Justification::centredRight);
            for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
            {
                const float y = p.getY() + p.getHeight() * (1.0f - std::log (hz / minHz) / std::log (maxHz / minHz));
                g.drawText (hz >= 1000.0f ? juce::String ((int) (hz / 1000.0f)) + "k" : juce::String ((int) hz), juce::Rectangle<float> (p.getX() + 2.0f, y - 5.0f, 30.0f, 10.0f), juce::Justification::centredLeft);
            }
            break;
        }
        case AB::Spectrogram: drawImageView (g, image, juce::String ((int) (maxHz / 1000.0f)) + " kHz", "20 Hz", {}); break;
        case AB::MelSpectrogram: drawImageView (g, image, "16 kHz (mel)", "30 Hz", {}); break;
        case AB::Chromagram:  drawImageView (g, image, {}, {}, { "B", "A#", "A", "G#", "G", "F#", "F", "E", "D#", "D", "C#", "C" }); break;
        case AB::Cepstrogram: drawImageView (g, image, "1 ms  (1 kHz)", "20 ms  (50 Hz)", {}); break;
        case AB::Spectrum:    drawSpectrum (g); break;
        case AB::Rta:         drawRta (g); break;
        case AB::Waterfall:   drawWaterfall (g); break;
        case AB::Waveform:    drawWaveform (g); break;
        case AB::Oscilloscope: drawOscilloscope (g); break;
        case AB::Loudness:    drawLoudness (g); break;
        case AB::Peak:        drawBars (g, false); break;
        case AB::Rms:         drawBars (g, true); break;
        case AB::Vu:          break;   // the two needles are children
        default: break;
    }
}

} // namespace rig
