#include "FxDisplay.h"
#include "../Engine/Motion.h"
#include "AnalyzerView.h"

namespace rig
{
using namespace theme;

static constexpr float minHz = 20.0f, maxHz = 20000.0f;

FxDisplay::FxDisplay (Engine& e, Block& b) : FxDisplay (e.analyzer, b)
{
    engine = &e;
}

FxDisplay::FxDisplay (AnalyzerTap& t, Block& b)
    : tap (t), block (b), visual (b.getVisual()), colour (colourFor (b))
{
    preHist.assign (fftSize, 0.0f);
    postHist.assign (fftSize, 0.0f);
    fftData.assign (fftSize * 2, 0.0f);
    scratch.assign (fftSize, 0.0f);
    envIn.assign (180, -100.0f);
    envGain.assign (180, 0.0f);
    setOpaque (false);   // the glass has rounded corners: what's behind must show through them (no flashing corners)
    if (visual == Visual::Analyzer)
        if (auto* ab = dynamic_cast<AnalyzerBlock*> (&b))
        {
            analyzer = std::make_unique<AnalyzerView> (*ab);
            addAndMakeVisible (*analyzer);
            return;   // it runs its own clock
        }
    startTimerHz (30);
}

FxDisplay::~FxDisplay() { stopTimer(); }

void FxDisplay::resized()
{
    if (analyzer != nullptr) analyzer->setBounds (getLocalBounds());
}

//==============================================================================
juce::Rectangle<float> FxDisplay::plot() const
{
    auto p = getLocalBounds().toFloat().reduced (10.0f, 10.0f).withTrimmedBottom (12.0f);
    if (visual == Visual::Cab) p = p.withTrimmedLeft (cabArea().getWidth() + 14.0f);   // the speaker sits beside the curve
    return p;
}

float FxDisplay::xForHz (float hz) const
{
    const auto p = plot();
    return p.getX() + p.getWidth() * std::log (juce::jlimit (minHz, maxHz, hz) / minHz) / std::log (maxHz / minHz);
}

float FxDisplay::hzForX (float x) const
{
    const auto p = plot();
    return minHz * std::pow (maxHz / minHz, juce::jlimit (0.0f, 1.0f, (x - p.getX()) / p.getWidth()));
}

float FxDisplay::yForDb (float db, float range) const
{
    const auto p = plot();
    return p.getCentreY() - juce::jlimit (-range, range, db) / range * (p.getHeight() * 0.5f);
}

float FxDisplay::dbForY (float y, float range) const
{
    const auto p = plot();
    return (p.getCentreY() - y) / (p.getHeight() * 0.5f) * range;
}

//==============================================================================
void FxDisplay::pullSpectrum()
{
    auto pull = [this] (bool post, std::vector<float>& hist)
    {
        const int got = tap.read (post, scratch.data(), fftSize);
        if (got <= 0) return;
        std::move (hist.begin() + got, hist.end(), hist.begin());
        std::copy (scratch.begin(), scratch.begin() + got, hist.end() - got);
    };
    pull (false, preHist);
    pull (true, postHist);

    const int w = juce::jmax (1, (int) plot().getWidth());
    if ((int) preDisp.size() != w) { preDisp.assign ((size_t) w, -120.0f); postDisp.assign ((size_t) w, -120.0f); }

    auto analyse = [this, w] (const std::vector<float>& hist, std::vector<float>& disp)
    {
        std::copy (hist.begin(), hist.end(), fftData.begin());
        std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);
        window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());
        const float sr = (float) juce::jmax (8000.0, (engine != nullptr ? engine->getSampleRate() : block.getSampleRate()));
        const float norm = 4.0f / (float) fftSize;
        for (int x = 0; x < w; ++x)
        {
            const float f0 = hzForX (plot().getX() + (float) x), f1 = hzForX (plot().getX() + (float) x + 1.0f);
            int b0 = (int) (f0 / sr * fftSize), b1 = juce::jmax (b0 + 1, (int) (f1 / sr * fftSize));
            b0 = juce::jlimit (1, fftSize / 2 - 1, b0); b1 = juce::jlimit (b0 + 1, fftSize / 2, b1);
            float m = 0;
            for (int k = b0; k < b1; ++k) m = juce::jmax (m, fftData[(size_t) k]);
            const float db = gainToDb (m * norm) + 4.5f * std::log2 (juce::jmax (f0, 20.0f) / 1000.0f) * 0.5f; // gentle tilt, like most analysers
            auto& d = disp[(size_t) x];
            d = db > d ? db : juce::jmax (db, d - 1.6f);
        }
    };
    analyse (preHist, preDisp);
    analyse (postHist, postDisp);
}

void FxDisplay::timerCallback()
{
    if (visual == Visual::Tuner)
    {
        if (auto* tb = dynamic_cast<TunerBlock*> (&block))
            tunerReading = tb->getReading();
        const float target = tunerReading.valid ? juce::jlimit (-50.0f, 50.0f, tunerReading.cents) : 0.0f;
        needle += (target - needle) * 0.35f;
        if (tunerReading.valid) strobePhase += tunerReading.cents * 0.012f;
        if (centsHistory.size() < 120) centsHistory.resize (120, -1000.0f);
        std::move (centsHistory.begin() + 1, centsHistory.end(), centsHistory.begin());
        centsHistory.back() = tunerReading.valid ? target : -1000.0f;
    }
    if (visual == Visual::Spectrum || visual == Visual::Response || visual == Visual::Cab || wanted)
        pullSpectrum();
    if (visual == Visual::Gate)
        if (auto* gb = dynamic_cast<GateBlock*> (&block))
        {
            if (gateOpen.size() != envIn.size())
            {
                gateOpen.assign (envIn.size(), 0);
                std::fill (envGain.begin(), envGain.end(), gb->get (GateBlock::pRange));
            }
            std::move (envIn.begin() + 1, envIn.end(), envIn.begin());
            std::move (envGain.begin() + 1, envGain.end(), envGain.begin());
            std::move (gateOpen.begin() + 1, gateOpen.end(), gateOpen.begin());
            envIn.back() = gb->takeKeyPeakDb();
            envGain.back() = gb->takeGainDb();
            gateOpen.back() = gb->isOpen() ? 1 : 0;
        }
    if (visual == Visual::Envelope || visual == Visual::Dynamics)
    {
        std::move (envIn.begin() + 1, envIn.end(), envIn.begin());
        std::move (envGain.begin() + 1, envGain.end(), envGain.begin());
        envIn.back() = block.meterIn.load();
        envGain.back() = block.meterGr.load();
    }
    repaint();
}

//==============================================================================
void FxDisplay::drawGrid (juce::Graphics& g, bool freqAxis, float dbRange)
{
    const auto p = plot();
    g.setColour (juce::Colour (0xff1c1d22));
    if (freqAxis)
    {
        g.setFont (mono (9.5f));
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            const float x = xForHz (f);
            g.setColour (juce::Colour (0xff22242a));
            g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
            g.setColour (dim);
            g.drawText (f >= 1000.0f ? juce::String ((int) (f / 1000.0f)) + "k" : juce::String ((int) f),
                        (int) x - 16, (int) p.getBottom() + 1, 32, 12, juce::Justification::centred);
        }
        for (float db = -dbRange; db <= dbRange; db += dbRange / 3.0f)
        {
            g.setColour (db == 0.0f ? juce::Colour (0xff2e3038) : juce::Colour (0xff1e2025));
            g.drawHorizontalLine ((int) yForDb (db, dbRange), p.getX(), p.getRight());
        }
    }
}

void FxDisplay::drawSpectrum (juce::Graphics& g)
{
    if (preDisp.empty()) return;
    const auto p = plot();
    auto toY = [&p] (float db) { return p.getBottom() - juce::jlimit (0.0f, 1.0f, (db + 90.0f) / 90.0f) * p.getHeight(); };

    juce::Path pre, post;
    pre.startNewSubPath (p.getX(), p.getBottom());
    for (size_t x = 0; x < preDisp.size(); ++x) pre.lineTo (p.getX() + (float) x, toY (preDisp[x]));
    pre.lineTo (p.getRight(), p.getBottom());
    pre.closeSubPath();
    g.setColour (juce::Colour (0xff3a3d46).withAlpha (0.55f));
    g.fillPath (pre);

    for (size_t x = 0; x < postDisp.size(); ++x)
    {
        const float y = toY (postDisp[x]);
        if (x == 0) post.startNewSubPath (p.getX(), y); else post.lineTo (p.getX() + (float) x, y);
    }
    g.setColour (colour.withAlpha (0.5f));
    g.strokePath (post, juce::PathStrokeType (1.2f));
}

void FxDisplay::drawResponse (juce::Graphics& g)
{
    const float range = 18.0f;
    drawGrid (g, true, range);
    drawSpectrum (g);
    const auto p = plot();

    juce::Path curve, fill;
    for (float x = p.getX(); x <= p.getRight(); x += 2.0f)
    {
        const float y = yForDb (block.responseDb (hzForX (x)), range);
        if (x == p.getX()) { curve.startNewSubPath (x, y); fill.startNewSubPath (x, p.getCentreY()); }
        else curve.lineTo (x, y);
        fill.lineTo (x, y);
    }
    fill.lineTo (p.getRight(), p.getCentreY());
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.28f), 0, p.getY(), colour.withAlpha (0.03f), 0, p.getBottom(), false));
    g.fillPath (fill);
    g.setColour (colour);
    g.strokePath (curve, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (const float live = block.liveFrequency(); live > 0.0f)
    {
        const float x = xForHz (live);
        g.setColour (colour.withAlpha (0.6f));
        g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
        g.setFont (mono (10.0f));
        g.drawText (juce::String ((int) live) + " Hz", (int) x + 4, (int) p.getY(), 70, 14, juce::Justification::centredLeft);
    }

    // EQ handles
    const auto hs = eqHandles();
    for (int i = 0; i < (int) hs.size(); ++i)
    {
        const auto c = hs[(size_t) i].pos;
        const bool active = i == dragHandle || i == hoverHandle;
        g.setColour (bg);
        g.fillEllipse (c.x - 8, c.y - 8, 16, 16);
        g.setColour (active ? text : colour);
        g.drawEllipse (c.x - 7, c.y - 7, 14, 14, 2.0f);
        g.setFont (font (9.0f, true));
        g.drawText (juce::String (i + 1), juce::Rectangle<float> (c.x - 8, c.y - 8, 16, 16), juce::Justification::centred);
    }
}

void FxDisplay::drawDynamics (juce::Graphics& g)
{
    const bool low = block.getType() == NodeType::Gate || block.getType() == NodeType::Expander;
    const float lo = low ? -90.0f : -60.0f;
    auto area = plot();
    auto meter = area.removeFromRight (16.0f);
    area.removeFromRight (8.0f);
    const float side = juce::jmin (area.getWidth(), area.getHeight());
    const auto sq = area.withSizeKeepingCentre (side, side);

    auto toX = [&] (float db) { return sq.getX() + (db - lo) / -lo * sq.getWidth(); };
    auto toY = [&] (float db) { return sq.getBottom() - (juce::jlimit (lo, 6.0f, db) - lo) / -lo * sq.getHeight(); };

    // GR history behind
    juce::Path hist;
    for (size_t i = 0; i < envGain.size(); ++i)
    {
        const float x = sq.getX() + sq.getWidth() * (float) i / (float) (envGain.size() - 1);
        const float y = sq.getY() + juce::jlimit (0.0f, 1.0f, -envGain[i] / 24.0f) * sq.getHeight() * 0.5f;
        if (i == 0) hist.startNewSubPath (x, sq.getY());
        hist.lineTo (x, y);
    }
    hist.lineTo (sq.getRight(), sq.getY());
    hist.closeSubPath();
    g.setColour (red.withAlpha (0.12f));
    g.fillPath (hist);

    g.setColour (juce::Colour (0xff22242a));
    for (float d = lo; d <= 0.0f; d += low ? 15.0f : 10.0f)
    {
        g.drawVerticalLine ((int) toX (d), sq.getY(), sq.getBottom());
        g.drawHorizontalLine ((int) toY (d), sq.getX(), sq.getRight());
    }
    g.setColour (border);
    g.drawRect (sq);
    g.setColour (dim);
    const float dash[] = { 3.0f, 4.0f };
    g.drawDashedLine ({ sq.getX(), sq.getBottom(), sq.getRight(), sq.getY() }, dash, 2, 1.0f);

    juce::Path curve;
    for (float d = lo; d <= 0.0f; d += 0.5f)
    {
        const float y = toY (block.transferDb (d));
        if (d == lo) curve.startNewSubPath (toX (d), y); else curve.lineTo (toX (d), y);
    }
    g.setColour (colour);
    g.strokePath (curve, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved));

    // the signal riding on the curve
    const float in = block.meterIn.load();
    if (in > lo)
    {
        const juce::Point<float> dot (toX (in), toY (block.transferDb (in)));
        g.setColour (colour.withAlpha (0.25f));
        g.fillEllipse (dot.x - 10, dot.y - 10, 20, 20);
        g.setColour (text);
        g.fillEllipse (dot.x - 4.5f, dot.y - 4.5f, 9, 9);
    }

    // gain reduction meter
    g.setColour (bg);
    g.fillRoundedRectangle (meter, 3.0f);
    const float gr = juce::jlimit (0.0f, 1.0f, -block.meterGr.load() / 24.0f);
    g.setColour (red);
    g.fillRoundedRectangle (meter.withHeight (meter.getHeight() * gr), 3.0f);
    g.setColour (muted);
    g.setFont (mono (10.0f));
    g.drawText ("GR " + juce::String (block.meterGr.load(), 1), sq.toNearestInt().removeFromBottom (16).translated (0, 12),
                juce::Justification::centredRight);
}

void FxDisplay::drawShaper (juce::Graphics& g)
{
    auto area = plot();
    auto curveBox = area.removeFromLeft (juce::jmin (area.getHeight(), area.getWidth() * 0.45f));
    area.removeFromLeft (12.0f);

    g.setColour (juce::Colour (0xff22242a));
    g.drawHorizontalLine ((int) curveBox.getCentreY(), curveBox.getX(), curveBox.getRight());
    g.drawVerticalLine ((int) curveBox.getCentreX(), curveBox.getY(), curveBox.getBottom());
    g.setColour (border);
    g.drawRect (curveBox);

    juce::Path c;
    for (int i = 0; i <= 200; ++i)
    {
        const float x = -1.0f + 2.0f * (float) i / 200.0f;
        const float y = juce::jlimit (-1.2f, 1.2f, block.shape (x));
        const float px = curveBox.getCentreX() + x * curveBox.getWidth() * 0.5f;
        const float py = curveBox.getCentreY() - y * curveBox.getHeight() * 0.42f;
        if (i == 0) c.startNewSubPath (px, py); else c.lineTo (px, py);
    }
    g.setColour (colour);
    g.strokePath (c, juce::PathStrokeType (2.2f));

    // a sine going in and what comes out
    juce::Path in, out;
    for (int i = 0; i <= 240; ++i)
    {
        const float t = (float) i / 240.0f;
        const float s = std::sin (t * juce::MathConstants<float>::twoPi * 2.0f) * 0.9f;
        const float px = area.getX() + t * area.getWidth();
        const float yi = area.getCentreY() - s * area.getHeight() * 0.42f;
        const float yo = area.getCentreY() - juce::jlimit (-1.2f, 1.2f, block.shape (s)) * area.getHeight() * 0.42f;
        if (i == 0) { in.startNewSubPath (px, yi); out.startNewSubPath (px, yo); }
        else { in.lineTo (px, yi); out.lineTo (px, yo); }
    }
    g.setColour (dim);
    g.strokePath (in, juce::PathStrokeType (1.2f));
    g.setColour (colour);
    g.strokePath (out, juce::PathStrokeType (2.0f));
    g.setColour (muted);
    g.setFont (mono (10.0f));
    g.drawText ("in -> out", area.toNearestInt().removeFromBottom (14).translated (0, 12), juce::Justification::centredRight);
}

void FxDisplay::drawLfo (juce::Graphics& g)
{
    const auto p = plot();
    const float depth = juce::jlimit (0.05f, 1.0f, block.lfoDepth());
    g.setColour (juce::Colour (0xff22242a));
    g.drawHorizontalLine ((int) p.getCentreY(), p.getX(), p.getRight());

    juce::Path c;
    const int steps = 300;
    for (int i = 0; i <= steps; ++i)
    {
        const double ph = 2.0 * i / steps;
        const float y = p.getCentreY() - block.lfoShape (ph) * depth * p.getHeight() * 0.42f;
        const float x = p.getX() + p.getWidth() * (float) i / steps;
        if (i == 0) c.startNewSubPath (x, y); else c.lineTo (x, y);
    }
    g.setColour (colour.withAlpha (0.25f));
    g.strokePath (c, juce::PathStrokeType (6.0f));
    g.setColour (colour);
    g.strokePath (c, juce::PathStrokeType (2.0f));

    const double ph = block.lfoPhase();
    for (int k = 0; k < 2; ++k)
    {
        const float x = p.getX() + p.getWidth() * (float) ((ph + k) / 2.0);
        const float y = p.getCentreY() - block.lfoShape (ph) * depth * p.getHeight() * 0.42f;
        g.setColour (colour.withAlpha (0.3f));
        g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
        g.setColour (text);
        g.fillEllipse (x - 5, y - 5, 10, 10);
    }
    g.setColour (muted);
    g.setFont (mono (10.0f));
    g.drawText (juce::String (block.lfoRate(), 2) + " Hz   depth " + juce::String (juce::roundToInt (depth * 100)) + "%",
                p.toNearestInt().removeFromBottom (14).translated (0, 12), juce::Justification::centredRight);
}

void FxDisplay::drawDelay (juce::Graphics& g)
{
    std::vector<DelayTap> taps;
    block.getTaps (taps);
    const auto p = plot();
    float maxT = 1.0f;
    for (auto& t : taps) maxT = juce::jmax (maxT, t.timeSec);
    maxT = std::ceil (maxT * 2.0f) / 2.0f;

    auto toX = [&] (float t) { return p.getX() + t / maxT * p.getWidth(); };
    const float mid = p.getCentreY();
    g.setColour (juce::Colour (0xff22242a));
    g.drawHorizontalLine ((int) mid, p.getX(), p.getRight());
    g.setFont (mono (9.5f));
    for (float t = 0.5f; t < maxT; t += 0.5f)
    {
        g.setColour (juce::Colour (0xff1e2025));
        g.drawVerticalLine ((int) toX (t), p.getY(), p.getBottom());
        g.setColour (dim);
        g.drawText (juce::String (t, 1) + "s", (int) toX (t) - 15, (int) p.getBottom() + 1, 30, 12, juce::Justification::centred);
    }

    // dry hit
    g.setColour (text);
    g.fillRoundedRectangle (toX (0) , p.getY() + 4, 4, p.getHeight() - 8, 2);

    for (auto& t : taps)
    {
        const float h = juce::jlimit (0.0f, 1.0f, (gainToDb (t.gain) + 60.0f) / 60.0f) * p.getHeight() * 0.48f;
        const float x = toX (t.timeSec);
        const auto c = t.side < 0 ? blue : (t.side > 0 ? teal : colour);
        g.setColour (c.withAlpha (0.25f));
        if (t.side <= 0) g.fillRect (x - 5, mid - h, 10.0f, h);
        if (t.side >= 0) g.fillRect (x - 5, mid, 10.0f, h);
        g.setColour (c);
        if (t.side <= 0) g.fillRoundedRectangle (x - 2, mid - h, 4, h, 2);
        if (t.side >= 0) g.fillRoundedRectangle (x - 2, mid, 4, h, 2);
    }
    g.setColour (muted);
    g.setFont (font (10.0f, true));
    g.drawText ("L", p.toNearestInt().removeFromTop (14), juce::Justification::topRight);
    g.drawText ("R", p.toNearestInt().removeFromBottom (14), juce::Justification::bottomRight);
}

void FxDisplay::drawReverb (juce::Graphics& g)
{
    float pre, rt60, damping, size;
    block.getDecay (pre, rt60, damping, size);
    const auto p = plot();
    const float total = pre * 0.001f + rt60 * 1.15f;
    auto toX = [&] (float t) { return p.getX() + t / total * p.getWidth(); };
    auto toY = [&] (float db) { return p.getY() + juce::jlimit (0.0f, 1.0f, -db / 70.0f) * p.getHeight(); };

    g.setFont (mono (9.5f));
    for (float t = 0.5f; t < total; t += total > 6 ? 2.0f : 0.5f)
    {
        g.setColour (juce::Colour (0xff1e2025));
        g.drawVerticalLine ((int) toX (t), p.getY(), p.getBottom());
        g.setColour (dim);
        g.drawText (juce::String (t, 1) + "s", (int) toX (t) - 15, (int) p.getBottom() + 1, 30, 12, juce::Justification::centred);
    }

    const float t0 = pre * 0.001f;
    auto tail = [&] (float rt, juce::Colour c, bool filled)
    {
        juce::Path path;
        path.startNewSubPath (toX (t0), p.getBottom());
        path.lineTo (toX (t0), toY (-3.0f));
        for (float t = t0; t <= total; t += total / 200.0f)
            path.lineTo (toX (t), toY (-3.0f - 60.0f * (t - t0) / rt));
        if (filled)
        {
            path.lineTo (p.getRight(), p.getBottom());
            path.closeSubPath();
            g.setGradientFill (juce::ColourGradient (c.withAlpha (0.35f), toX (t0), 0, c.withAlpha (0.02f), p.getRight(), 0, false));
            g.fillPath (path);
        }
        else
        {
            g.setColour (c);
            g.strokePath (path, juce::PathStrokeType (1.8f));
        }
    };
    tail (rt60, colour, true);
    tail (rt60, colour, false);
    tail (rt60 * (1.0f - damping * 0.75f), teal.withAlpha (0.8f), false);   // highs die sooner with damping

    // early reflections
    juce::Random rnd (7);
    for (int i = 0; i < 14; ++i)
    {
        const float t = t0 + (0.004f + 0.08f * size) * (float) i / 14.0f + rnd.nextFloat() * 0.004f;
        const float h = (0.4f + 0.6f * rnd.nextFloat()) * (1.0f - (float) i / 18.0f);
        g.setColour (text.withAlpha (0.7f));
        g.fillRect (toX (t), toY (-3.0f - (1.0f - h) * 20.0f), 2.0f, p.getBottom() - toY (-3.0f - (1.0f - h) * 20.0f));
    }
    g.setColour (muted);
    g.setFont (mono (10.0f));
    g.drawText ("RT60 " + juce::String (rt60, 1) + "s   highs " + juce::String (rt60 * (1.0f - damping * 0.75f), 1) + "s",
                p.toNearestInt().removeFromTop (14), juce::Justification::topRight);
}

void FxDisplay::drawEnvelope (juce::Graphics& g)
{
    const auto p = plot();
    auto toY = [&p] (float db) { return p.getBottom() - juce::jlimit (0.0f, 1.0f, (db + 70.0f) / 70.0f) * p.getHeight(); };
    juce::Path in, gain;
    for (size_t i = 0; i < envIn.size(); ++i)
    {
        const float x = p.getX() + p.getWidth() * (float) i / (float) (envIn.size() - 1);
        if (i == 0) { in.startNewSubPath (x, p.getBottom()); gain.startNewSubPath (x, p.getCentreY() - envGain[i] / 18.0f * p.getHeight() * 0.5f); }
        in.lineTo (x, toY (envIn[i]));
        gain.lineTo (x, p.getCentreY() - juce::jlimit (-18.0f, 18.0f, envGain[i]) / 18.0f * p.getHeight() * 0.5f);
    }
    in.lineTo (p.getRight(), p.getBottom());
    in.closeSubPath();
    g.setColour (juce::Colour (0xff3a3d46).withAlpha (0.6f));
    g.fillPath (in);
    g.setColour (juce::Colour (0xff22242a));
    g.drawHorizontalLine ((int) p.getCentreY(), p.getX(), p.getRight());
    g.setColour (colour);
    g.strokePath (gain, juce::PathStrokeType (2.0f));
    g.setColour (muted);
    g.setFont (mono (10.0f));
    g.drawText ("input (grey)  gain change (line)", p.toNearestInt().removeFromBottom (14).translated (0, 12), juce::Justification::centredRight);
}

float FxDisplay::gateY (float db) const
{
    const auto p = plot();
    return p.getY() + juce::jlimit (0.0f, 1.0f, -db / 90.0f) * p.getHeight();
}

void FxDisplay::drawGate (juce::Graphics& g)
{
    // a scrolling picture: the key level, the open / close thresholds, and the gate itself
    auto* gb = dynamic_cast<GateBlock*> (&block);
    if (gb == nullptr) return;
    auto p = plot();
    const auto lane = juce::Rectangle<float> (p.getX(), p.getBottom() + 3.0f, p.getWidth(), 6.0f);
    const float thr = gb->get (GateBlock::pThreshold), hyst = gb->get (GateBlock::pHysteresis);
    const size_t n = envIn.size();
    auto xAt = [&] (size_t i) { return p.getX() + p.getWidth() * (float) i / (float) (n - 1); };

    g.setColour (juce::Colour (0xff1c1d22));
    for (float d = -15.0f; d > -90.0f; d -= 15.0f)
        g.drawHorizontalLine ((int) gateY (d), p.getX(), p.getRight());
    g.setFont (mono (9.0f));
    g.setColour (dim);
    for (float d : { -15.0f, -45.0f, -75.0f })
        g.drawText (juce::String ((int) d), juce::Rectangle<float> (p.getRight() - 28.0f, gateY (d) - 11.0f, 26.0f, 10.0f), juce::Justification::centredRight);

    // the key level, filled from the bottom
    juce::Path key;
    key.startNewSubPath (p.getX(), p.getBottom());
    for (size_t i = 0; i < n; ++i) key.lineTo (xAt (i), gateY (juce::jmax (-90.0f, envIn[i])));
    key.lineTo (p.getRight(), p.getBottom());
    key.closeSubPath();
    juce::ColourGradient grad (colour.withAlpha (0.35f), 0.0f, p.getY(), juce::Colour (0xff3a3d46).withAlpha (0.25f), 0.0f, p.getBottom(), false);
    g.setGradientFill (grad);
    g.fillPath (key);
    g.setColour (colour.withAlpha (0.55f));
    juce::Path keyLine;
    for (size_t i = 0; i < n; ++i)
    {
        const float y = gateY (juce::jmax (-90.0f, envIn[i]));
        if (i == 0) keyLine.startNewSubPath (xAt (i), y); else keyLine.lineTo (xAt (i), y);
    }
    g.strokePath (keyLine, juce::PathStrokeType (1.0f));

    // the gain: 0 dB at the top, down to the range when closed (same scale as the level)
    juce::Path gainLine;
    for (size_t i = 0; i < n; ++i)
    {
        const float y = gateY (juce::jmax (-90.0f, envGain[i]));
        if (i == 0) gainLine.startNewSubPath (xAt (i), y); else gainLine.lineTo (xAt (i), y);
    }
    g.setColour (text.withAlpha (0.85f));
    g.strokePath (gainLine, juce::PathStrokeType (1.6f));

    // open (threshold) and close (threshold - hysteresis) lines; drag the threshold
    const float ty = gateY (thr), cy = gateY (thr - hyst);
    if (hyst > 0.1f)
    {
        g.setColour (accent.withAlpha (0.07f));
        g.fillRect (juce::Rectangle<float> (p.getX(), ty, p.getWidth(), cy - ty));
        const float dash[] = { 4.0f, 4.0f };
        g.setColour (accent.withAlpha (0.55f));
        g.drawDashedLine ({ p.getX(), cy, p.getRight(), cy }, dash, 2, 1.0f);
    }
    g.setColour (draggingThreshold ? accent.brighter (0.3f) : accent);
    g.drawLine (p.getX(), ty, p.getRight(), ty, draggingThreshold ? 2.5f : 1.6f);
    g.setFont (mono (10.0f));
    g.drawText ("OPEN " + juce::String (thr, 0), juce::Rectangle<float> (p.getX() + 4.0f, ty - 14.0f, 90.0f, 12.0f), juce::Justification::centredLeft);
    if (hyst > 0.1f)
    {
        g.setColour (accent.withAlpha (0.7f));
        g.drawText ("CLOSE " + juce::String (thr - hyst, 0), juce::Rectangle<float> (p.getX() + 4.0f, cy + 2.0f, 90.0f, 12.0f), juce::Justification::centredLeft);
    }

    // the state lane underneath: lit where the gate was open
    g.setColour (juce::Colour (0xff1c1d22));
    g.fillRoundedRectangle (lane, 2.0f);
    g.setColour (green.withAlpha (0.8f));
    for (size_t i = 0; i + 1 < n && i < gateOpen.size(); ++i)
        if (gateOpen[i]) g.fillRect (juce::Rectangle<float> (xAt (i), lane.getY(), xAt (i + 1) - xAt (i) + 0.5f, lane.getHeight()));

    // badges
    auto badges = p.toNearestInt().removeFromTop (16).withTrimmedRight (34);
    auto badge = [&] (const juce::String& t, juce::Colour c)
    {
        const int w = juce::GlyphArrangement::getStringWidthInt (font (9.5f, true), t) + 12;
        auto r = badges.removeFromRight (w).toFloat();
        badges.removeFromRight (4);
        g.setColour (c.withAlpha (0.18f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (c);
        g.setFont (font (9.5f, true));
        g.drawText (t, r, juce::Justification::centred);
    };
    const bool isOpen = gb->isOpen();
    badge (isOpen ? "OPEN" : "CLOSED", isOpen ? green : red);
    if (gb->getChoice (GateBlock::pKey) == 1) badge ("KEY: RIG IN", teal);
    if (gb->isDual()) badge ("DUAL", purple);
    if (gb->get (GateBlock::pListen) > 0.5f) badge ("LISTEN", accent);
    if (gb->getLatency() > 0) badge ("LOOKAHEAD", muted);
}

juce::Rectangle<float> FxDisplay::stepsArea() const { return plot().withTrimmedTop (20.0f); }
juce::Rectangle<float> FxDisplay::laneTab (int i) const { const auto p = plot(); const float w = 52.0f; return { p.getRight() - w * (float) (MotionBlock::numLanes - i), p.getY() - 2.0f, w - 3.0f, 17.0f }; }

void FxDisplay::drawSteps (juce::Graphics& g)
{
    // Motion: its steps, a lane at a time (draw on them), the one playing lit; badges for the modules that are on
    auto* m = dynamic_cast<MotionBlock*> (&block);
    if (m == nullptr) return;
    static const juce::Colour lanes[] { juce::Colour (0xffF2A541), juce::Colour (0xff5AA9E6), juce::Colour (0xff3DDC97), juce::Colour (0xffFF6B8A) };
    const auto lane = (MotionBlock::Lane) juce::jlimit (0, (int) MotionBlock::numLanes - 1, motionLane);
    const auto c = lane == 0 ? colour : lanes[lane];
    const auto a = stepsArea();
    const int steps = m->stepCount(), now = (int) m->playPosition();
    const float depth = m->get (MotionBlock::pDepth) * 0.01f, w = a.getWidth() / 16.0f;
    const bool following = MotionBlock::layersAround && m->getChoice (MotionBlock::pFollow) > 0;
    const bool idle = (lane == MotionBlock::Cutoffs && (m->getChoice (MotionBlock::pFSrc) != 3 || m->get (MotionBlock::pFilter) < 1.0f)) || (lane == MotionBlock::Pans && m->get (MotionBlock::pPan) < 1.0f);
    for (int k = 0; k < 16; ++k)
    {
        const bool in = k < steps, lit = k == now && in;
        const auto cell = juce::Rectangle<float> (a.getX() + (float) k * w, a.getY(), w, a.getHeight()).reduced (2.0f, 0.0f);
        g.setColour (juce::Colour (0xff1c1d22).brighter ((k / 4) % 2 == 0 ? 0.05f : 0.0f).withAlpha (in ? 1.0f : 0.4f));
        g.fillRoundedRectangle (cell, 2.0f);
        if (lit) { g.setColour (c.withAlpha (0.16f)); g.fillRoundedRectangle (cell, 2.0f); }
        const float v = m->laneValue (lane, k), alpha = (in ? 1.0f : 0.25f) * (idle ? 0.4f : 1.0f);
        g.setColour (c.withAlpha (alpha * (lit ? 1.0f : k % 4 == 0 ? 0.75f : 0.55f)));
        if (lane == MotionBlock::Pans)
        {
            const float mid = cell.getCentreY(), y = cell.getY() + 2 + (cell.getHeight() - 4) * v;
            g.fillRoundedRectangle (cell.withTop (juce::jmin (mid, y) - 1).withBottom (juce::jmax (mid, y) + 1), 2.0f);
        }
        else if (lane == MotionBlock::Repeats)
        {
            const int n = MotionBlock::repeatsOf (v);
            const float gap = 2.0f, h = (cell.getHeight() - 16.0f - gap * (float) (n - 1)) / (float) n;
            for (int q = 0; q < n && n > 1; ++q) g.fillRoundedRectangle (cell.withY (cell.getY() + 2.0f + (float) q * (h + gap)).withHeight (juce::jmax (1.5f, h)), 1.5f);
            g.setColour ((n > 1 ? text : dim).withAlpha (in ? 1.0f : 0.3f)); g.setFont (mono (9.5f));
            g.drawText (juce::String (n) + "x", cell.withTop (cell.getBottom() - 13.0f), juce::Justification::centred, false);
        }
        else
        {
            g.fillRoundedRectangle (cell.withTop (cell.getBottom() - juce::jmax (2.0f, cell.getHeight() * v)), 2.0f);
            // how far down the gate really goes
            if (lane == MotionBlock::Levels && depth < 0.99f && v < 0.99f) { const float real = 1.0f - depth * (1.0f - v); g.setColour (c.withAlpha (alpha * 0.22f)); g.fillRoundedRectangle (cell.withTop (cell.getBottom() - cell.getHeight() * real), 2.0f); }
        }
    }
    // the playhead
    g.setColour (text.withAlpha (0.7f));
    g.drawVerticalLine ((int) (a.getX() + (float) m->playPosition() * w), a.getY(), a.getBottom());
    for (int i = 0; i < MotionBlock::numLanes; ++i)
    {
        const auto t = laneTab (i); const auto lc = i == 0 ? colour : lanes[i];
        if (i == motionLane) { g.setColour (lc.withAlpha (0.22f)); g.fillRoundedRectangle (t, 4.0f); }
        g.setColour (i == motionLane ? lc : muted); g.setFont (font (10.0f, true)); g.drawText (MotionBlock::laneNames()[i], t, juce::Justification::centred, false);
    }
    // what else is on
    auto badges = plot().toNearestInt().removeFromTop (14).withRight ((int) laneTab (0).getX() - 6);
    auto badge = [&] (const juce::String& t, juce::Colour bc)
    {
        const int bw = juce::GlyphArrangement::getStringWidthInt (font (9.0f, true), t) + 10;
        if (bw > badges.getWidth()) return;
        auto r = badges.removeFromLeft (bw).toFloat();
        badges.removeFromLeft (4);
        g.setColour (bc.withAlpha (0.18f));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (bc);
        g.setFont (font (9.0f, true));
        g.drawText (t, r, juce::Justification::centred);
    };
    badge ((following ? "IN STEP: " + m->formatValue (MotionBlock::pFollow, m->get (MotionBlock::pFollow)) : m->get (MotionBlock::pOwn) > 0.5f ? juce::String ("DRAWN") : m->formatValue (MotionBlock::pPattern, m->get (MotionBlock::pPattern))).toUpperCase(), colour);
    if (m->get (MotionBlock::pFilter) > 0.5f || m->getChoice (MotionBlock::pFType) != 0) badge ("FILTER", juce::Colour (0xff3DDC97));
    if (m->get (MotionBlock::pDirtAmt) > 0.5f) badge ("DIRT", juce::Colour (0xffFF6B8A));
    if (m->get (MotionBlock::pD1Mix) > 0.5f || m->get (MotionBlock::pD2Mix) > 0.5f) badge ("ECHOES", juce::Colour (0xff5AA9E6));
    if (m->get (MotionBlock::pIrMix) > 0.5f) badge ("SPACE", juce::Colour (0xffA897FF));
    if (m->get (MotionBlock::pPump) > 0.5f) badge ("PUMP", juce::Colour (0xffF2A541));
}

void FxDisplay::stepsMenu()
{
    auto* m = dynamic_cast<MotionBlock*> (&block); if (m == nullptr) return;
    juce::PopupMenu menu; const auto lane = (MotionBlock::Lane) motionLane;
    auto change = [safe = juce::Component::SafePointer<FxDisplay> (this), lane] (std::function<void (MotionBlock&, std::array<float, 16>&, int)> f)
    {
        return [safe, lane, f]
        {
            if (safe == nullptr) return;
            auto* b = dynamic_cast<MotionBlock*> (&safe->block); if (b == nullptr) return;
            if (safe->engine != nullptr) safe->engine->checkpoint();
            std::array<float, 16> v; for (int i = 0; i < 16; ++i) v[(size_t) i] = b->laneValue (lane, i);
            f (*b, v, b->stepCount());
            for (int i = 0; i < 16; ++i) b->setLane (lane, i, v[(size_t) i]);
            if (safe->onEdited) safe->onEdited();
            safe->repaint();
        };
    };
    using V = std::array<float, 16>;
    menu.addSectionHeader (MotionBlock::laneNames()[lane] + " steps");
    menu.addItem ("One step later", change ([] (MotionBlock&, V& v, int n) { std::rotate (v.begin(), v.begin() + n - 1, v.begin() + n); }));
    menu.addItem ("One step sooner", change ([] (MotionBlock&, V& v, int n) { std::rotate (v.begin(), v.begin() + 1, v.begin() + n); }));
    menu.addItem ("Backwards", change ([] (MotionBlock&, V& v, int n) { std::reverse (v.begin(), v.begin() + n); }));
    menu.addItem ("Upside down", change ([] (MotionBlock&, V& v, int) { for (auto& x : v) x = 1.0f - x; }));
    menu.addItem ("Shuffle", change ([] (MotionBlock&, V& v, int n) { juce::Random r; for (int i = n; --i > 0;) std::swap (v[(size_t) i], v[(size_t) r.nextInt (i + 1)]); }));
    menu.addItem ("Throw the dice on these", change ([] (MotionBlock&, V& v, int) { juce::Random r; for (auto& x : v) x = r.nextFloat() < 0.3f ? 0.0f : r.nextFloat(); }));
    menu.addSeparator();
    menu.addItem (lane == MotionBlock::Levels ? "Back to the pattern" : "Clear", [safe = juce::Component::SafePointer<FxDisplay> (this), lane] { if (safe == nullptr) return; if (auto* b = dynamic_cast<MotionBlock*> (&safe->block)) { if (safe->engine != nullptr) safe->engine->checkpoint(); b->clearLane (lane); if (safe->onEdited) safe->onEdited(); safe->repaint(); } });
    menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition());
}

void FxDisplay::paint (juce::Graphics& g)
{
    drawGlass (g, getLocalBounds().toFloat(), 7.0f);

    switch (visual)
    {
        case Visual::Response: drawResponse (g); break;
        case Visual::Dynamics: drawDynamics (g); break;
        case Visual::Shaper:   drawShaper (g); break;
        case Visual::Lfo:      drawLfo (g); break;
        case Visual::Delay:    drawDelay (g); break;
        case Visual::Reverb:   drawReverb (g); break;
        case Visual::Envelope: drawEnvelope (g); break;
        case Visual::Tuner:    drawTuner (g); break;
        case Visual::Gate:     drawGate (g); break;
        case Visual::Cab:      drawResponse (g); drawCab (g); break;
        case Visual::Modulator:
        case Visual::Spectrum: drawGrid (g, true, 18.0f); drawSpectrum (g); break;
        case Visual::Wavetable: drawWavetable (g); break;
        case Visual::Sample:   drawSample (g); break;
        case Visual::Steps:    drawSteps (g); break;
        case Visual::None:     break;
    }

    if (highlight.isNotEmpty())
    {
        g.setFont (font (15.0f, true));
        const auto r = juce::Rectangle<int> (12, 10, juce::GlyphArrangement::getStringWidthInt (font (15.0f, true), highlight) + 16, 24);
        g.setColour (bg.withAlpha (0.85f));
        g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (text);
        g.drawText (highlight, r, juce::Justification::centred);
    }
}

//==============================================================================
void FxDisplay::drawWavetable (juce::Graphics& g)
{
    // the table as a stack of frames in perspective, the one playing lit (Serum-style)
    auto* sb = dynamic_cast<SynthBlock*> (&block);
    if (sb == nullptr) return;
    auto area = getLocalBounds().toFloat().reduced (14.0f, 12.0f);
    auto label = area.removeFromBottom (14.0f);
    const auto* t = sb->tableFor (0);
    if (t == nullptr) return;
    // where the notes are in it (with the envelope), or where the knob is while nothing plays
    bool playing = false;
    for (auto& w : sb->sounding) playing = playing || w.load (std::memory_order_relaxed) != 0;
    const float pos = playing ? sb->livePosition (0) : sb->get (SynthBlock::pPosA) * 0.01f;
    const int frames = t->frames, shown = juce::jmin (frames, 24);
    const float depthX = area.getWidth() * 0.22f, depthY = area.getHeight() * 0.34f;
    const auto face = area.withTrimmedRight (depthX).withTrimmedTop (depthY);
    auto wavePath = [&] (int f, float dx, float dy)
    {
        juce::Path p;
        const float* w = t->frame (f);
        const int pts = 160;
        for (int i = 0; i <= pts; ++i)
        {
            const float x = face.getX() + dx + face.getWidth() * (float) i / (float) pts;
            const float y = face.getCentreY() - dy - w[(i * Wavetable::size / pts) & (Wavetable::size - 1)] * face.getHeight() * 0.42f;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        return p;
    };
    for (int k = shown - 1; k >= 0; --k)
    {
        const float d = (float) k / (float) juce::jmax (1, shown - 1);
        const int f = juce::roundToInt (d * (float) (frames - 1));
        g.setColour (colour.withAlpha (0.10f + 0.12f * (1.0f - d)));
        g.strokePath (wavePath (f, d * depthX, d * depthY), juce::PathStrokeType (1.0f));
    }
    // the frame playing now
    const int now = juce::roundToInt (pos * (float) (frames - 1));
    const float d = pos;
    auto live = wavePath (now, d * depthX, d * depthY);
    auto fill = live;
    fill.lineTo (face.getRight() + d * depthX, face.getCentreY() - d * depthY);
    fill.lineTo (face.getX() + d * depthX, face.getCentreY() - d * depthY);
    fill.closeSubPath();
    g.setColour (colour.withAlpha (0.14f));
    g.fillPath (fill);
    g.setColour (colour.withAlpha (0.25f));
    g.strokePath (live, juce::PathStrokeType (5.0f));
    g.setColour (colour);
    g.strokePath (live, juce::PathStrokeType (1.8f));

    g.setFont (mono (10.0f));
    g.setColour (muted);
    juce::String txt = "A  " + t->name + "  " + juce::String (juce::roundToInt (pos * 100.0f)) + "%";
    if (sb->get (SynthBlock::pLevelB) > 0.5f)
        if (const auto* tb = sb->tableFor (1))
            txt << "      B  " << tb->name << "  " << juce::roundToInt ((playing ? sb->livePosition (1) : sb->get (SynthBlock::pPosB) * 0.01f) * 100.0f) << "%";
    g.drawText (txt, label, juce::Justification::centredLeft);
}

void FxDisplay::drawSample (juce::Graphics& g)
{
    // the sound, its region and loop, and where every voice is in it
    auto* sb = dynamic_cast<SamplerBlock*> (&block);
    if (sb == nullptr) return;
    auto area = getLocalBounds().toFloat().reduced (14.0f, 12.0f);
    auto label = area.removeFromBottom (14.0f);
    const auto* s = sb->currentSample();
    g.setFont (mono (10.0f));
    if (s == nullptr || s->peaks.empty())
    {
        g.setColour (dim);
        g.drawText ("No sound loaded - open one, or drop a file on the block", area, juce::Justification::centred);
        return;
    }
    const float start = sb->get (SamplerBlock::pStart) * 0.01f;
    const float len = sb->get (SamplerBlock::pLength) * 0.01f * (1.0f - start);
    const float x0 = area.getX() + area.getWidth() * start, x1 = area.getX() + area.getWidth() * juce::jmin (1.0f, start + len);
    g.setColour (colour.withAlpha (0.08f));
    g.fillRect (juce::Rectangle<float> (x0, area.getY(), juce::jmax (1.0f, x1 - x0), area.getHeight()));
    const int cols = juce::jmax (1, (int) area.getWidth());
    for (int x = 0; x < cols; ++x)
    {
        const float pk = s->peaks[(size_t) juce::jlimit (0, (int) s->peaks.size() - 1, x * (int) s->peaks.size() / cols)];
        const float px = area.getX() + (float) x;
        const bool in = px >= x0 && px <= x1;
        g.setColour (in ? colour.withAlpha (0.85f) : dim.withAlpha (0.5f));
        const float h = juce::jmax (0.5f, pk * area.getHeight() * 0.45f);
        g.fillRect (px, area.getCentreY() - h, 1.0f, h * 2.0f);
    }
    g.setColour (colour);
    g.fillRect (x0, area.getY(), 1.5f, area.getHeight());
    if (sb->get (SamplerBlock::pLoop) > 0.5f) g.fillRect (x1 - 1.5f, area.getY(), 1.5f, area.getHeight());
    for (auto& ph : sb->playheads)
    {
        const float p = ph.load (std::memory_order_relaxed);
        if (p < 0.0f) continue;
        const float x = area.getX() + area.getWidth() * juce::jlimit (0.0f, 1.0f, p);
        g.setColour (text.withAlpha (0.9f));
        g.fillRect (x - 0.5f, area.getY(), 1.5f, area.getHeight());
    }
    g.setColour (muted);
    g.drawText (s->name + "   " + sb->formatValue (SamplerBlock::pModeS) + "   root " + sb->formatValue (SamplerBlock::pRoot), label, juce::Justification::centredLeft);
}

//==============================================================================
void FxDisplay::drawTuner (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced (12.0f, 10.0f);
    const auto& r = tunerReading;
    const bool valid = r.valid;
    const float cents = needle;
    const bool inTune = valid && std::abs (r.cents) < 3.0f;
    const auto c = ! valid ? dim : (inTune ? teal : (std::abs (r.cents) < 15.0f ? accent : red));
    const bool isMuted = block.get (TunerBlock::pMute) > 0.5f && ! block.bypassed.load();

    // left: the note, big
    auto left = area.removeFromLeft (juce::jmin (area.getWidth() * 0.34f, 150.0f));
    g.setColour (c);
    g.setFont (font (juce::jmin (left.getHeight() * 0.55f, 76.0f), true));
    g.drawText (valid ? r.note : juce::String ("-"), left.withTrimmedBottom (left.getHeight() * 0.3f).toNearestInt(), juce::Justification::centred);
    g.setFont (mono (11.0f));
    g.setColour (isMuted ? accent : theme::muted);
    juce::String sub = block.bypassed.load() ? juce::String ("switch on to tune")
                     : valid ? juce::String (r.frequency, 1) + " Hz" : juce::String ("play a string");
    g.drawText (sub, left.removeFromBottom (left.getHeight() * 0.3f).toNearestInt(), juce::Justification::centredTop);
    if (isMuted)
    {
        g.setFont (font (10.0f, true));
        g.drawText ("OUTPUT MUTED", left.removeFromBottom (14).toNearestInt(), juce::Justification::centred);
    }
    area.removeFromLeft (10.0f);

    // right top: strobe band (scrolls left when flat, right when sharp, stands still in tune)
    auto strobe = area.removeFromTop (area.getHeight() * 0.28f);
    g.setColour (juce::Colour (0xff0c0d10));
    g.fillRoundedRectangle (strobe, 6.0f);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (strobe, 6.0f);
        g.reduceClipRegion (clip);
        const float period = 26.0f;
        const float off = std::fmod (strobePhase * period, period);
        for (float x = strobe.getX() - period + off; x < strobe.getRight(); x += period)
        {
            g.setColour ((valid ? c : dim).withAlpha (valid ? 0.85f : 0.25f));
            g.fillRect (x, strobe.getY(), period * 0.5f, strobe.getHeight() * 0.5f);
            g.fillRect (x + period * 0.5f, strobe.getCentreY(), period * 0.5f, strobe.getHeight() * 0.5f);
        }
    }
    area.removeFromTop (10.0f);

    // right middle: cents scale with needle
    auto scale = area.removeFromTop (area.getHeight() * 0.5f);
    const float cx = scale.getCentreX(), half = scale.getWidth() * 0.5f - 12.0f;
    g.setFont (mono (9.5f));
    for (int i = -50; i <= 50; i += 10)
    {
        const float x = cx + (float) i / 50.0f * half;
        const bool major = i % 50 == 0 || i == 0;
        g.setColour (i == 0 ? teal : (major ? borderHi : juce::Colour (0xff2a2c33)));
        const float th = i == 0 ? scale.getHeight() * 0.62f : scale.getHeight() * (major ? 0.42f : 0.28f);
        g.fillRect (x - (i == 0 ? 1.5f : 0.75f), scale.getY() + 2.0f, i == 0 ? 3.0f : 1.5f, th);
        if (i % 25 == 0 || i == 0 || std::abs (i) == 50)
        {
            g.setColour (dim);
            g.drawText ((i > 0 ? "+" : "") + juce::String (i), (int) x - 16, (int) (scale.getBottom() - 13.0f), 32, 12, juce::Justification::centred);
        }
    }
    g.setColour (teal.withAlpha (0.10f));
    g.fillRect (cx - 3.0f / 50.0f * half, scale.getY(), 6.0f / 50.0f * half, scale.getHeight() - 14.0f);
    if (valid)
    {
        const float x = cx + cents / 50.0f * half;
        g.setColour (c.withAlpha (0.25f));
        g.fillRoundedRectangle (x - 7.0f, scale.getY() - 2.0f, 14.0f, scale.getHeight() - 10.0f, 7.0f);
        g.setColour (c);
        g.fillRoundedRectangle (x - 2.5f, scale.getY(), 5.0f, scale.getHeight() - 14.0f, 2.5f);
        g.setFont (font (13.0f, true));
        g.drawText ((r.cents >= 0 ? "+" : "") + juce::String (r.cents, 1) + " c", scale.withTrimmedBottom (14).toNearestInt().removeFromRight (70),
                    juce::Justification::topRight);
    }
    area.removeFromTop (6.0f);

    // right bottom: tuning history (how steady the note is)
    if (area.getHeight() > 18.0f && ! centsHistory.empty())
    {
        g.setColour (juce::Colour (0xff1e2025));
        g.drawHorizontalLine ((int) area.getCentreY(), area.getX(), area.getRight());
        juce::Path hp;
        bool started = false;
        for (size_t i = 0; i < centsHistory.size(); ++i)
        {
            const float v = centsHistory[i];
            const float x = area.getX() + area.getWidth() * (float) i / (float) (centsHistory.size() - 1);
            if (v < -999.0f) { started = false; continue; }
            const float y = area.getCentreY() - juce::jlimit (-50.0f, 50.0f, v) / 50.0f * area.getHeight() * 0.5f;
            if (! started) { hp.startNewSubPath (x, y); started = true; } else hp.lineTo (x, y);
        }
        g.setColour (c.withAlpha (0.8f));
        g.strokePath (hp, juce::PathStrokeType (1.5f));
        g.setColour (dim);
        g.setFont (mono (9.5f));
        g.drawText ("A = " + juce::String (juce::roundToInt (block.get (TunerBlock::pReference))) + " Hz", area.toNearestInt(), juce::Justification::bottomRight);
    }
}

//==============================================================================
std::vector<FxDisplay::Handle> FxDisplay::eqHandles() const
{
    std::vector<Handle> hs;
    if (block.getType() != NodeType::Eq) return hs;
    const float range = 18.0f;
    auto add = [&] (int fp, int gp)
    {
        const float f = block.get (fp);
        const float db = gp >= 0 ? block.get (gp) : 0.0f;
        hs.push_back ({ fp, gp, { xForHz (f), yForDb (db, range) } });
    };
    add (EqBlock::pHpf, -1);
    add (EqBlock::pLowFreq, EqBlock::pLow);
    add (EqBlock::pMidFreq, EqBlock::pMid);
    add (EqBlock::pHighFreq, EqBlock::pHigh);
    add (EqBlock::pLpf, -1);
    return hs;
}

int FxDisplay::hitHandle (juce::Point<float> pt) const
{
    const auto hs = eqHandles();
    int best = -1;
    float bestD = 16.0f;
    for (int i = 0; i < (int) hs.size(); ++i)
        if (const float d = hs[(size_t) i].pos.getDistanceFrom (pt); d < bestD) { bestD = d; best = i; }
    return best;
}

juce::Rectangle<float> FxDisplay::cabArea() const
{
    const auto b = getLocalBounds().toFloat().reduced (10.0f);
    const float side = juce::jmin (b.getHeight(), b.getWidth() * 0.42f);
    return b.withWidth (side).withSizeKeepingCentre (side, side);
}

void FxDisplay::moveMic (juce::Point<float> at)
{
    // across the cone: where on the speaker. Up and down: how far back from the grille.
    const auto a = cabArea();
    const float R = a.getWidth() * 0.5f * 0.86f;
    const float pos = juce::jlimit (0.0f, 1.0f, std::abs (at.x - a.getCentreX()) / R);
    const float dist = juce::jlimit (0.0f, 1.0f, (a.getCentreY() + R * 0.55f - at.y) / (R * 1.4f));
    block.set (CabBlock::pPosition, std::round (pos * 100.0f));
    block.set (CabBlock::pDistance, std::round (dist * 100.0f));
    highlight = "Mic  " + block.formatValue (CabBlock::pPosition) + "   " + block.formatValue (CabBlock::pDistance);
    if (onEdited) onEdited();
    repaint();
}

void FxDisplay::drawCab (juce::Graphics& g)
{
    auto* cb = dynamic_cast<CabBlock*> (&block);
    if (cb == nullptr) return;
    const auto a = cabArea();
    const auto ctr = a.getCentre();
    const float R = a.getWidth() * 0.5f;
    const auto& spec = cb->cab();

    // the baffle and the speaker, front on
    g.setColour (juce::Colour (0xff0a0a0c));
    g.fillRoundedRectangle (a, 8.0f);
    g.setColour (juce::Colour (0xff1f1f25));
    g.drawRoundedRectangle (a.reduced (0.5f), 8.0f, 1.0f);
    for (int i = 0; i < 4; ++i)   // mounting bolts
        drawScrew (g, { ctr.x + (i % 2 == 0 ? -1.0f : 1.0f) * R * 0.86f, ctr.y + (i < 2 ? -1.0f : 1.0f) * R * 0.86f }, 2.6f);
    const float rim = R * 0.90f, cone = R * 0.80f, cap = R * 0.27f;
    {
        juce::ColourGradient frame (juce::Colour (0xff2b2b32), ctr.x, ctr.y - rim, juce::Colour (0xff111114), ctr.x, ctr.y + rim, false);
        g.setGradientFill (frame);
        g.fillEllipse (ctr.x - rim, ctr.y - rim, rim * 2.0f, rim * 2.0f);
        juce::ColourGradient paper (juce::Colour (0xff09090b), ctr.x, ctr.y, juce::Colour (0xff222228), ctr.x, ctr.y + cone, true);
        g.setGradientFill (paper);
        g.fillEllipse (ctr.x - cone, ctr.y - cone, cone * 2.0f, cone * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.045f));
        for (float k : { 0.42f, 0.56f, 0.70f, 0.84f })
            g.drawEllipse (ctr.x - cone * k, ctr.y - cone * k, cone * k * 2.0f, cone * k * 2.0f, 1.0f);
        juce::ColourGradient dome (juce::Colour (0xff34343c), ctr.x - cap * 0.4f, ctr.y - cap, juce::Colour (0xff0d0d10), ctr.x + cap * 0.3f, ctr.y + cap, false);
        g.setGradientFill (dome);
        g.fillEllipse (ctr.x - cap, ctr.y - cap, cap * 2.0f, cap * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawEllipse (ctr.x - cap, ctr.y - cap, cap * 2.0f, cap * 2.0f, 1.0f);
    }

    // the mic: a dot where it points, bigger as it comes closer, with a ring that widens as it backs off
    const float pos = cb->get (CabBlock::pPosition) * 0.01f, dist = cb->get (CabBlock::pDistance) * 0.01f;
    const float reach = R * 0.86f;
    const juce::Point<float> mic (ctr.x + pos * reach, ctr.y + reach * 0.55f - dist * reach * 1.4f);
    g.setColour (colour.withAlpha (0.25f));
    g.drawLine (ctr.x, mic.y, mic.x, mic.y, 1.0f);
    const float spread = 9.0f + dist * 26.0f;
    g.setColour (colour.withAlpha (0.10f));
    g.fillEllipse (mic.x - spread, mic.y - spread, spread * 2.0f, spread * 2.0f);
    g.setColour (colour.withAlpha (0.45f));
    g.drawEllipse (mic.x - spread, mic.y - spread, spread * 2.0f, spread * 2.0f, 1.0f);
    drawLed (g, mic, draggingMic ? 6.5f : 5.5f, colour, true);

    g.setColour (muted);
    g.setFont (font (9.5f, true).withExtraKerningFactor (0.08f));
    g.drawText (juce::String (spec.cones) + " x " + juce::String ((int) spec.inches) + "\"   " + spec.speakers.toUpperCase(),
                a.toNearestInt().reduced (8, 5).removeFromTop (12), juce::Justification::centredLeft);
    g.setColour (dim);
    g.setFont (font (9.5f));
    g.drawText ("drag the mic: across = cap to edge, up = further back", a.toNearestInt().reduced (8, 4).removeFromBottom (12), juce::Justification::centredLeft);
}

void FxDisplay::mouseMove (const juce::MouseEvent& e)
{
    if (visual == Visual::Steps)
    {
        bool tab = false; for (int i = 0; i < MotionBlock::numLanes; ++i) tab = tab || laneTab (i).contains (e.position);
        setMouseCursor (tab ? juce::MouseCursor::PointingHandCursor : stepsArea().contains (e.position) ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
        return;
    }
    if (visual == Visual::Cab)
    {
        setMouseCursor (cabArea().contains (e.position) ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
        return;
    }
    if (visual == Visual::Gate)
    {
        setMouseCursor (std::abs (e.position.y - gateY (block.getBase (GateBlock::pThreshold))) < 10.0f ? juce::MouseCursor::UpDownResizeCursor
                                                                                                        : juce::MouseCursor::NormalCursor);
        return;
    }
    const int h = hitHandle (e.position);
    if (h != hoverHandle) { hoverHandle = h; setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); repaint(); }
}

void FxDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (visual == Visual::Steps)
    {
        for (int i = 0; i < MotionBlock::numLanes; ++i) if (laneTab (i).contains (e.position)) { motionLane = i; repaint(); return; }
        if (! stepsArea().contains (e.position)) return;
        if (e.mods.isPopupMenu()) { stepsMenu(); return; }
        if (engine != nullptr) engine->checkpoint();
        motionLast = -1; motionHeld = juce::jlimit (0, 15, (int) ((e.position.x - stepsArea().getX()) / (stepsArea().getWidth() / 16.0f)));
        mouseDrag (e);
        return;
    }
    dragHandle = hitHandle (e.position);
    draggingThreshold = visual == Visual::Gate && std::abs (e.position.y - gateY (block.getBase (GateBlock::pThreshold))) < 10.0f;
    if (draggingThreshold) mouseDrag (e);
    draggingMic = visual == Visual::Cab && cabArea().contains (e.position);
    if (draggingMic) { if (engine != nullptr) engine->checkpoint(); moveMic (e.position); }
}

void FxDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (visual == Visual::Steps)
    {
        auto* m = dynamic_cast<MotionBlock*> (&block); if (m == nullptr || motionHeld < 0) return;
        const auto a = stepsArea(); const auto lane = (MotionBlock::Lane) motionLane;
        float v = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight());
        if (lane == MotionBlock::Pans) { v = 1.0f - v; if (std::abs (v - 0.5f) < 0.05f) v = 0.5f; }
        else if (v < 0.05f) v = 0.0f; else if (v > 0.96f) v = 1.0f;
        const int c = juce::jlimit (0, 15, (int) ((e.position.x - a.getX()) / (a.getWidth() / 16.0f))), from = juce::jmin (c, motionHeld), to = juce::jmax (c, motionHeld);
        if (motionLast < 0) motionLast = v;
        // a quick stroke draws every step it crossed
        for (int i = from; i <= to; ++i) m->setLane (lane, i, from == to ? v : motionLast + (v - motionLast) * (float) std::abs (i - motionHeld) / (float) (to - from));
        motionHeld = c; motionLast = v;
        highlight = "Step " + juce::String (c + 1) + "  " + (lane == MotionBlock::Repeats ? juce::String (MotionBlock::repeatsOf (v)) + "x" : lane == MotionBlock::Pans ? (v == 0.5f ? juce::String ("centre") : (v < 0.5f ? "left " : "right ") + juce::String (juce::roundToInt (std::abs (v - 0.5f) * 200.0f)) + "%") : juce::String (juce::roundToInt (v * 100.0f)) + "%");
        if (onEdited) onEdited();
        repaint();
        return;
    }
    if (draggingThreshold)
    {
        const auto p = plot();
        block.set (GateBlock::pThreshold, (float) juce::roundToInt (-90.0f * (e.position.y - p.getY()) / p.getHeight()));
        highlight = "Threshold " + block.formatValue (GateBlock::pThreshold);
        if (onEdited) onEdited();
        repaint();
        return;
    }
    if (draggingMic) { moveMic (e.position); return; }
    if (dragHandle < 0) return;
    const auto h = eqHandles()[(size_t) dragHandle];
    block.set (h.freqParam, hzForX (e.position.x));
    if (h.gainParam >= 0) block.set (h.gainParam, dbForY (e.position.y, 18.0f));
    highlight = block.getSpecs()[(size_t) h.freqParam].name + " " + block.formatValue (h.freqParam)
              + (h.gainParam >= 0 ? "   " + block.formatValue (h.gainParam) : juce::String());
    if (onEdited) onEdited();
    repaint();
}

void FxDisplay::mouseUp (const juce::MouseEvent&)
{
    if (motionHeld >= 0) { motionHeld = -1; highlight.clear(); repaint(); }
    if (dragHandle >= 0 || draggingThreshold || draggingMic) { highlight.clear(); repaint(); }
    draggingMic = false;
    dragHandle = -1;
    draggingThreshold = false;
}

void FxDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (visual == Visual::Steps) return;
    const int h = hitHandle (e.position);
    if (h < 0) return;
    const auto hd = eqHandles()[(size_t) h];
    if (hd.gainParam >= 0) block.set (hd.gainParam, 0.0f);
    else block.set (hd.freqParam, block.getSpecs()[(size_t) hd.freqParam].def);
    if (onEdited) onEdited();
}

void FxDisplay::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    // only the EQ's mid handle uses the wheel (its Q); anywhere else the wheel scrolls whatever holds the display
    if (block.getType() != NodeType::Eq || hitHandle (e.position) != 2) { Component::mouseWheelMove (e, w); return; }
    block.set (EqBlock::pMidQ, block.getBase (EqBlock::pMidQ) * (w.deltaY > 0 ? 1.12f : 0.89f));
    highlight = "Mid Q " + block.formatValue (EqBlock::pMidQ);
    if (onEdited) onEdited();
}

} // namespace rig
