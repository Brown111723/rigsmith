#include "ModPanel.h"
#include "../Engine/Kin.h"

namespace rig
{
using namespace theme;

namespace
{
    juce::String noteName (float hz)
    {
        if (hz <= 0.0f) return "-";
        static const char* names[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int n = juce::roundToInt (12.0f * std::log2 (hz / 440.0f)) + 69;
        return juce::String (names[((n % 12) + 12) % 12]) + juce::String (n / 12 - 1);
    }

    juce::Image dragImage (const juce::String& name, juce::Colour c)
    {
        const int w = juce::GlyphArrangement::getStringWidthInt (font (12.0f, true), name) + 34;
        juce::Image img (juce::Image::ARGB, w, 24, true);
        juce::Graphics g (img);
        g.setColour (card.withAlpha (0.95f));
        g.fillRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, 23.0f, 12.0f);
        g.setColour (c);
        g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, 23.0f, 12.0f, 1.5f);
        g.fillEllipse (9.0f, 8.0f, 8.0f, 8.0f);
        g.setColour (text);
        g.setFont (font (12.0f, true));
        g.drawText (name, juce::Rectangle<int> (22, 0, w - 26, 24), juce::Justification::centredLeft);
        return img;
    }

    /** The trace of a source's last few seconds, in a box (-1..1 bottom to top). */
    void drawTrace (juce::Graphics& g, const std::vector<float>& h, juce::Rectangle<float> r, int lastN, juce::Colour c, float thickness, bool fill)
    {
        if (h.empty()) return;
        const int n = juce::jmin ((int) h.size(), lastN);
        const int start = (int) h.size() - n;
        auto yOf = [&] (float v) { return r.getCentreY() - juce::jlimit (-1.0f, 1.0f, v) * r.getHeight() * 0.5f; };
        juce::Path p;
        for (int i = 0; i < n; ++i)
        {
            const float x = r.getX() + r.getWidth() * (float) i / (float) juce::jmax (1, n - 1);
            if (i == 0) p.startNewSubPath (x, yOf (h[(size_t) (start + i)]));
            else p.lineTo (x, yOf (h[(size_t) (start + i)]));
        }
        if (fill)
        {
            juce::Path f (p);
            f.lineTo (r.getRight(), r.getCentreY());
            f.lineTo (r.getX(), r.getCentreY());
            f.closeSubPath();
            g.setColour (c.withAlpha (0.13f));
            g.fillPath (f);
        }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

//==============================================================================
/** One source: name, live trace, value bar, how many knobs it drives. Click to edit, drag to route. */
struct ModPanel::Chip : public juce::Component, public juce::SettableTooltipClient
{
    Chip (ModPanel& o, int i) : owner (o), index (i)
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        setRepaintsOnMouseActivity (true);
        auto& m = owner.engine.mods.source (i);
        setTooltip (m.getName() + ": " + m.describe() + ". Click to edit; drag onto any knob to modulate it");
    }

    void paint (juce::Graphics& g) override
    {
        auto& m = owner.engine.mods.source (index);
        const auto c = m.getColour();
        const bool sel = owner.selected == index;
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (sel ? cardHi : (isMouseOver() ? card.brighter (0.04f) : card));
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (sel ? c : border);
        g.drawRoundedRectangle (r, 7.0f, sel ? 1.6f : 1.0f);

        auto top = r.reduced (8.0f, 5.0f).removeFromTop (16.0f);
        g.setColour (c);
        g.fillEllipse (top.getX(), top.getCentreY() - 3.5f, 7.0f, 7.0f);
        int routes = 0;
        for (auto& rt : owner.engine.mods.routes) routes += rt.source == index;
        g.setColour (routes > 0 && r.getWidth() <= 92.0f ? c : text);
        g.setFont (font (11.5f, true).withExtraKerningFactor (0.05f));
        g.drawText (m.getName().replace ("Track ", "TRK "), top.withTrimmedLeft (12.0f), juce::Justification::centredLeft);
        if (routes > 0 && r.getWidth() > 92.0f)   // (too narrow for a count: its name lights up instead)
        {
            const auto t = juce::String (routes) + juce::String (juce::CharPointer_UTF8 (" \xe2\x86\x92"));
            const float w = (float) juce::GlyphArrangement::getStringWidthInt (font (10.0f, true), t) + 10.0f;
            auto b = top.removeFromRight (w).withSizeKeepingCentre (w, 14.0f);
            g.setColour (c.withAlpha (0.2f));
            g.fillRoundedRectangle (b, 7.0f);
            g.setColour (c);
            g.setFont (font (10.0f, true));
            g.drawText (t, b, juce::Justification::centred);
        }

        auto body = r.reduced (8.0f, 0.0f).withTrimmedTop (24.0f).withTrimmedBottom (9.0f);
        m.readHistory (hist);
        g.setColour (juce::Colour (0xff111215));
        g.fillRoundedRectangle (body.expanded (2.0f, 1.0f), 3.0f);
        drawTrace (g, hist, body.reduced (0.0f, 2.0f), 160, c.withAlpha (0.9f), 1.4f, true);

        // the value now
        const float v = m.value();
        auto bar = r.reduced (8.0f, 0.0f).removeFromBottom (6.0f).withTrimmedBottom (2.0f);
        g.setColour (juce::Colour (0xff111215));
        g.fillRoundedRectangle (bar, 2.0f);
        const float mid = m.isBipolar() ? bar.getCentreX() : bar.getX();
        const float x = m.isBipolar() ? bar.getCentreX() + v * bar.getWidth() * 0.5f : bar.getX() + v * bar.getWidth();
        g.setColour (c);
        g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (mid, x), bar.getY(), juce::jmax (mid, x) + 1.0f, bar.getBottom()), 2.0f);
    }

    // click to edit; dragging leaves the editor alone (so you can drop onto the knobs showing there)
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mouseWasDraggedSinceMouseDown()) owner.select (index); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.getDistanceFromDragStart() < 5) return;
        if (auto* dc = juce::DragAndDropContainer::findParentDragContainerFor (this); dc != nullptr && ! dc->isDragAndDropActive())
        {
            auto& m = owner.engine.mods.source (index);
            dc->startDragging ("modsrc:" + juce::String (index), this, juce::ScaledImage (dragImage (m.getName(), m.getColour())), false);
        }
    }

    ModPanel& owner;
    const int index;
    std::vector<float> hist;
};

//==============================================================================
/** A picture of what the selected source does: waveform, ADSR, the steps, the level window, the note range. */
struct ModPanel::Display : public juce::Component
{
    explicit Display (ModPanel& o) : owner (o) {}

    Modulator& mod() const { return owner.engine.mods.source (owner.selected); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff111215));
        g.setColour (border);
        g.drawRect (getLocalBounds());
        auto r = getLocalBounds().toFloat().reduced (10.0f, 10.0f);
        auto& m = mod();
        const auto c = m.getColour();
        switch (m.getKind())
        {
            case ModKind::Lfo:   paintLfo (g, r, m, c); break;
            case ModKind::Env:   paintEnv (g, r, dynamic_cast<EnvMod&> (m), c); break;
            case ModKind::Seq:   paintSeq (g, r, dynamic_cast<SeqMod&> (m), c); break;
            case ModKind::Level: paintLevel (g, r, dynamic_cast<LevelMod&> (m), c); break;
            case ModKind::Pitch: paintPitch (g, r, dynamic_cast<PitchMod&> (m), c); break;
            case ModKind::Track: paintTrack (g, r, dynamic_cast<TrackMod&> (m), c); break;
            default: break;
        }
    }

    static void label (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, juce::Justification j, juce::Colour c = muted)
    {
        g.setColour (c);
        g.setFont (mono (10.0f));
        g.drawText (t, r, j);
    }

    void paintLfo (juce::Graphics& g, juce::Rectangle<float> r, Modulator& m, juce::Colour c)
    {
        auto& lfo = dynamic_cast<LfoMod&> (m);
        const bool bi = lfo.isBipolar();
        auto plot = r.withTrimmedBottom (14.0f);
        g.setColour (juce::Colour (0xff22242a));
        g.drawHorizontalLine ((int) plot.getCentreY(), plot.getX(), plot.getRight());
        auto yOf = [&] (float v)   // v: -1..1 shape; unipolar shown 0..1 from the bottom
        {
            const float o = bi ? v : (v + 1.0f) * 0.5f;
            return bi ? plot.getCentreY() - o * plot.getHeight() * 0.45f : plot.getBottom() - o * plot.getHeight() * 0.9f;
        };
        juce::Path p;
        const int steps = 200;
        for (int i = 0; i <= steps; ++i)
        {
            const double ph = 2.0 * i / steps;   // two cycles
            const float y = yOf (lfo.lfoShape (ph));
            const float x = plot.getX() + plot.getWidth() * (float) i / steps;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (c.withAlpha (0.85f));
        g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // where it is now
        const float ph = m.livePos.load();
        const float x = plot.getX() + plot.getWidth() * ph * 0.5f;
        const float v = m.value() / juce::jmax (0.01f, m.get (LfoMod::pDepth) * 0.01f);
        const float y = bi ? plot.getCentreY() - v * plot.getHeight() * 0.45f : plot.getBottom() - v * plot.getHeight() * 0.9f;
        g.setColour (c.withAlpha (0.25f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (text);
        g.fillEllipse (x - 4.0f, y - 4.0f, 8.0f, 8.0f);
        const int sync = lfo.getChoice (LfoMod::pSync);
        label (g, r.removeFromBottom (12.0f), (sync > 0 ? lfo.getSpecs()[LfoMod::pSync].choices[sync] + " (" + juce::String (owner.tempoNow(), 0) + " BPM)"
                                                        : juce::String (lfo.get (LfoMod::pRate), 2) + " Hz")
                                                + (bi ? "   bipolar" : "   unipolar"), juce::Justification::centredLeft);
    }

    void paintEnv (juce::Graphics& g, juce::Rectangle<float> r, EnvMod& m, juce::Colour c)
    {
        auto plot = r.withTrimmedBottom (14.0f);
        // the input level against the threshold, down the left
        auto meter = plot.removeFromLeft (10.0f);
        plot.removeFromLeft (10.0f);
        const float lvl = gainToDb (owner.levelNow());
        auto yDb = [&] (float db) { return meter.getBottom() - juce::jlimit (0.0f, 1.0f, (db + 70.0f) / 70.0f) * meter.getHeight(); };
        g.setColour (juce::Colour (0xff1c1d22));
        g.fillRect (meter);
        g.setColour (lvl > m.get (EnvMod::pThreshold) ? c : dim);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (meter.getX(), yDb (lvl), meter.getRight(), meter.getBottom()));
        g.setColour (text);
        g.fillRect (meter.getX() - 2.0f, yDb (m.get (EnvMod::pThreshold)) - 1.0f, meter.getWidth() + 4.0f, 2.0f);

        // ADSR, each stage's width by its time (gently compressed so short ones stay visible)
        auto w = [] (float ms) { return std::sqrt (juce::jmax (1.0f, ms)); };
        const float a = w (m.get (EnvMod::pAttack)), d = w (m.get (EnvMod::pDecay)), s = 18.0f, rl = w (m.get (EnvMod::pRelease));
        const float total = a + d + s + rl;
        const float sus = m.get (EnvMod::pSustain) * 0.01f;
        auto X = [&] (float t) { return plot.getX() + plot.getWidth() * t / total; };
        auto Y = [&] (float v) { return plot.getBottom() - v * plot.getHeight(); };
        juce::Path p;
        p.startNewSubPath (X (0), Y (0));
        p.lineTo (X (a), Y (1));
        p.quadraticTo (X (a + d * 0.3f), Y (sus + (1.0f - sus) * 0.15f), X (a + d), Y (sus));
        p.lineTo (X (a + d + s), Y (sus));
        p.quadraticTo (X (a + d + s + rl * 0.25f), Y (sus * 0.15f), X (total), Y (0));
        juce::Path f (p);
        f.closeSubPath();
        g.setColour (c.withAlpha (0.12f));
        g.fillPath (f);
        g.setColour (c.withAlpha (0.9f));
        g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // the stage lit, the level now
        const int st = m.liveStage.load();
        const float lv = m.livePos.load();
        static const char* stages[] { "idle", "attack", "decay", "sustain", "release" };
        g.setColour (text.withAlpha (0.8f));
        g.drawHorizontalLine ((int) Y (lv), plot.getX(), plot.getRight());
        const float sx = st == EnvMod::Attack ? X (a * lv) : st == EnvMod::Decay ? X (a + d * 0.5f) : st == EnvMod::Sustain ? X (a + d + s * 0.5f)
                       : st == EnvMod::Release ? X (a + d + s + rl * (1.0f - lv / juce::jmax (0.01f, sus))) : X (0);
        g.setColour (text);
        g.fillEllipse (sx - 4.0f, Y (lv) - 4.0f, 8.0f, 8.0f);
        label (g, r.removeFromBottom (12.0f), juce::String ("in ") + (lvl > -99.0f ? juce::String (lvl, 0) : juce::String ("-inf")) + " dB   " + stages[juce::jlimit (0, 4, st)],
               juce::Justification::centredLeft);
    }

    juce::Rectangle<float> stepArea() const { return getLocalBounds().toFloat().reduced (10.0f, 10.0f).withTrimmedBottom (14.0f); }

    void paintSeq (juce::Graphics& g, juce::Rectangle<float> r, SeqMod& m, juce::Colour c)
    {
        auto area = stepArea();
        const int n = m.numSteps();
        const int cur = m.liveStage.load();
        const float bw = area.getWidth() / SeqMod::maxSteps;
        for (int i = 0; i < SeqMod::maxSteps; ++i)
        {
            auto col = juce::Rectangle<float> (area.getX() + bw * i, area.getY(), bw, area.getHeight()).reduced (1.5f, 0.0f);
            const bool on = i < n;
            g.setColour (juce::Colour (on ? 0xff1c1d22 : 0xff151619));
            g.fillRoundedRectangle (col, 2.0f);
            const float v = m.getBase (SeqMod::pStep1 + i);
            auto bar = col.withTop (col.getBottom() - v * col.getHeight());
            g.setColour (! on ? dim.withAlpha (0.3f) : (i == cur ? c : c.withAlpha (0.55f)));
            g.fillRoundedRectangle (bar, 2.0f);
            if (i == cur && on)
            {
                g.setColour (text);
                g.fillRect (col.getX(), col.getBottom() + 3.0f, col.getWidth(), 2.0f);
            }
        }
        const int sync = m.getChoice (SeqMod::pSync);
        label (g, r.removeFromBottom (12.0f).translated (0.0f, 2.0f), juce::String (n) + " steps   " + (sync > 0 ? m.getSpecs()[SeqMod::pSync].choices[sync] : juce::String (m.get (SeqMod::pRate), 1) + " Hz")
                                                + "   draw the steps", juce::Justification::centredLeft);
    }

    void paintLevel (juce::Graphics& g, juce::Rectangle<float> r, LevelMod& m, juce::Colour c)
    {
        auto plot = r.withTrimmedBottom (14.0f);
        auto meter = plot.removeFromTop (plot.getHeight() * 0.5f).reduced (0.0f, 8.0f);
        auto xDb = [&] (float db) { return meter.getX() + juce::jlimit (0.0f, 1.0f, (db + 70.0f) / 70.0f) * meter.getWidth(); };
        g.setColour (juce::Colour (0xff1c1d22));
        g.fillRoundedRectangle (meter, 3.0f);
        const float lo = m.get (LevelMod::pFloor), hi = m.get (LevelMod::pCeiling);
        g.setColour (c.withAlpha (0.15f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (xDb (lo), meter.getY(), xDb (hi), meter.getBottom()));
        const float db = m.liveDb.load();
        g.setColour (dim);
        g.fillRoundedRectangle (meter.withRight (xDb (db)), 3.0f);
        g.setColour (c);
        g.fillRect (xDb (lo) - 1.0f, meter.getY() - 4.0f, 2.0f, meter.getHeight() + 8.0f);
        g.fillRect (xDb (hi) - 1.0f, meter.getY() - 4.0f, 2.0f, meter.getHeight() + 8.0f);
        label (g, { meter.getX(), meter.getBottom() + 2.0f, meter.getWidth(), 12.0f }, "floor " + juce::String (lo, 0) + "  ceiling " + juce::String (hi, 0) + " dB",
               juce::Justification::centred);
        // output 0..1
        auto out = plot.reduced (0.0f, 14.0f).withTrimmedTop (4.0f);
        g.setColour (juce::Colour (0xff1c1d22));
        g.fillRoundedRectangle (out, 3.0f);
        g.setColour (c);
        g.fillRoundedRectangle (out.withWidth (out.getWidth() * juce::jlimit (0.0f, 1.0f, m.livePos.load())), 3.0f);
        label (g, r.removeFromBottom (12.0f), "in " + (db > -99.0f ? juce::String (db, 0) : juce::String ("-inf")) + " dB   out " + juce::String (juce::roundToInt (m.livePos.load() * 100.0f)) + "%",
               juce::Justification::centredLeft);
    }

    void paintTrack (juce::Graphics& g, juce::Rectangle<float> r, TrackMod& m, juce::Colour c)
    {
        const auto who = kin::earName (m.ear.hears());
        g.setColour (who.isEmpty() ? muted : text); g.setFont (font (13.0f, true));
        g.drawFittedText (who.isEmpty() ? juce::String ("Choose a track to listen to") : who, r.removeFromTop (18.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
        const auto foot = r.removeFromBottom (12.0f); auto plot = r.withTrimmedTop (4.0f).withTrimmedBottom (6.0f);
        g.setColour (juce::Colour (0xff1c1d22)); g.fillRoundedRectangle (plot, 3.0f);
        m.readHistory (hist);
        juce::Path p; const int n = juce::jmin ((int) hist.size(), 300), from = (int) hist.size() - n;
        p.startNewSubPath (plot.getX(), plot.getBottom());
        for (int i = 0; i < n; ++i) p.lineTo (plot.getX() + plot.getWidth() * (float) i / (float) (n - 1), plot.getBottom() - juce::jlimit (0.0f, 1.0f, hist[(size_t) (from + i)]) * (plot.getHeight() - 4.0f));
        p.lineTo (plot.getRight(), plot.getBottom()); p.closeSubPath();
        g.setColour (c.withAlpha (0.35f)); g.fillPath (p); g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.4f));
        const float db = m.liveDb.load();
        label (g, foot, who.isEmpty() ? juce::String ("a kick, a guitar, a pad...") : ! m.ear.found() ? juce::String ("not here right now") : "in " + (db > -99.0f ? juce::String (db, 0) : juce::String ("-inf")) + " dB", juce::Justification::centredLeft);
    }
    std::vector<float> hist;

    void paintPitch (juce::Graphics& g, juce::Rectangle<float> r, PitchMod& m, juce::Colour c)
    {
        const float hz = m.liveHz.load();
        auto plot = r.withTrimmedBottom (14.0f);
        g.setColour (hz > 0.0f ? c : dim);
        g.setFont (font (30.0f, true));
        g.drawText (noteName (hz), plot.removeFromTop (plot.getHeight() * 0.55f), juce::Justification::centred);
        auto line = plot.withSizeKeepingCentre (plot.getWidth(), 8.0f);
        g.setColour (juce::Colour (0xff1c1d22));
        g.fillRoundedRectangle (line, 4.0f);
        const float pos = m.livePos.load();
        g.setColour (c);
        g.fillRoundedRectangle (line.withWidth (juce::jmax (8.0f, line.getWidth() * pos)), 4.0f);
        label (g, { line.getX(), line.getBottom() + 3.0f, line.getWidth(), 12.0f }, noteName (m.get (PitchMod::pLow)), juce::Justification::centredLeft);
        label (g, { line.getX(), line.getBottom() + 3.0f, line.getWidth(), 12.0f }, noteName (m.get (PitchMod::pHigh)), juce::Justification::centredRight);
        label (g, r.removeFromBottom (12.0f), hz > 0.0f ? juce::String (hz, 1) + " Hz" : juce::String ("play a note"), juce::Justification::centredLeft);
    }

    // drawing the sequencer's steps
    void mouseDown (const juce::MouseEvent& e) override { drawStep (e); }
    void mouseDrag (const juce::MouseEvent& e) override { drawStep (e); }
    void drawStep (const juce::MouseEvent& e)
    {
        auto* seq = dynamic_cast<SeqMod*> (&mod());
        if (seq == nullptr) return;
        const auto a = stepArea();
        const int i = juce::jlimit (0, SeqMod::maxSteps - 1, (int) ((e.position.x - a.getX()) / a.getWidth() * SeqMod::maxSteps));
        float v = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight());
        if (e.mods.isShiftDown()) v = std::round (v * 4.0f) / 4.0f;
        seq->set (SeqMod::pStep1 + i, v);
        owner.engine.markDirty();
        repaint();
    }

    ModPanel& owner;
};

//==============================================================================
/** How far a source moves a knob: -100..+100%, filled from the middle; the thin line is what it's
    adding right now. Drag sideways, double-click for +50%. */
struct ModPanel::DepthBar : public juce::Component, public juce::SettableTooltipClient
{
    DepthBar (ModPanel& o, int routeIndex) : owner (o), index (routeIndex)
    {
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
        setRepaintsOnMouseActivity (true);
    }
    const ModRoute* route() const
    {
        return juce::isPositiveAndBelow (index, (int) owner.engine.mods.routes.size()) ? &owner.engine.mods.routes[(size_t) index] : nullptr;
    }
    void paint (juce::Graphics& g) override
    {
        auto* r = route();
        if (r == nullptr) return;
        auto& src = owner.engine.mods.source (r->source);
        auto b = getLocalBounds().toFloat().reduced (0.5f, 3.0f);
        g.setColour (juce::Colour (0xff111215));
        g.fillRoundedRectangle (b, 4.0f);
        g.setColour (isMouseOverOrDragging() ? borderHi : border);
        g.drawRoundedRectangle (b, 4.0f, 1.0f);
        const float mid = b.getCentreX();
        const float x = mid + r->amount * b.getWidth() * 0.5f;
        g.setColour (src.getColour().withAlpha (0.55f));
        g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (mid, x), b.getY() + 2.0f, juce::jmax (mid, x), b.getBottom() - 2.0f), 3.0f);
        // what it adds right now
        const float live = mid + r->amount * src.value() * b.getWidth() * 0.5f;
        g.setColour (text);
        g.fillRect (live - 1.0f, b.getY() + 1.0f, 2.0f, b.getHeight() - 2.0f);
        g.setColour (dim);
        g.drawVerticalLine ((int) mid, b.getY() + 2.0f, b.getBottom() - 2.0f);
        const int pct = juce::roundToInt (r->amount * 100.0f);
        g.setColour (text);
        g.setFont (mono (10.5f));
        g.drawText ((pct > 0 ? "+" : "") + juce::String (pct) + "%", b.reduced (5.0f, 0.0f), pct >= 0 ? juce::Justification::centredLeft : juce::Justification::centredRight);
    }
    void mouseDown (const juce::MouseEvent&) override { if (auto* r = route()) start = r->amount; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float sens = e.mods.isShiftDown() ? 0.25f : 1.0f;
        set (start + (float) e.getDistanceFromDragStartX() / (getWidth() * 0.5f) * sens);
    }
    void mouseDoubleClick (const juce::MouseEvent&) override { set (0.5f); }
    void set (float a)
    {
        a = juce::jlimit (-1.0f, 1.0f, std::round (a * 100.0f) / 100.0f);
        owner.engine.mods.setAmount (index, a);
        owner.engine.markDirty();
        repaint();
    }
    ModPanel& owner;
    const int index;
    float start = 0.0f;
};

/** One knob a source moves: what it is (click to go to that block), how far, remove. */
struct ModPanel::RouteRow : public juce::Component
{
    RouteRow (ModPanel& o, int routeIndex, bool showSource) : owner (o), index (routeIndex), depth (o, routeIndex), withSource (showSource)
    {
        auto& r = owner.engine.mods.routes[(size_t) index];
        target = r.target;
        auto& src = owner.engine.mods.source (r.source);
        name.setText (owner.engine.describeModTarget (r.target, r.param), juce::dontSendNotification);
        name.setFont (font (11.5f, true));
        name.setMinimumHorizontalScale (0.7f);
        name.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (name);
        depth.setTooltip ("How far " + src.getName() + " moves this knob: drag sideways (Shift: finer), double-click for +50%. "
                          "Negative moves it the other way. The white line is what it's adding right now");
        addAndMakeVisible (depth);
        remove.onClick = [this]
        {
            auto& e = owner.engine;
            const int i = index;
            juce::MessageManager::callAsync ([&e, i, sp = juce::Component::SafePointer<ModPanel> (&owner)]
            {
                e.removeModRoute (i);
                if (sp != nullptr) sp->rebuildRoutes();
            });
        };
        addAndMakeVisible (remove);
        setMouseCursor (target.startsWith ("mod:") ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
        setRepaintsOnMouseActivity (true);
    }

    void paint (juce::Graphics& g) override
    {
        if (isMouseOver (true))
        {
            g.setColour (cardHi.withAlpha (0.6f));
            g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.0f);
        }
        auto& r = owner.engine.mods.routes[(size_t) juce::jmin (index, (int) owner.engine.mods.routes.size() - 1)];
        // the target block's colour
        if (auto* b = owner.engine.findModTarget (target))
        {
            g.setColour (dynamic_cast<Modulator*> (b) != nullptr ? dynamic_cast<Modulator*> (b)->getColour() : colourFor (*b));
            g.fillRoundedRectangle (4.0f, (float) getHeight() * 0.5f - 6.0f, 3.0f, 12.0f, 1.5f);
        }
        juce::ignoreUnused (r);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! e.mouseWasDraggedSinceMouseDown() && ! target.startsWith ("mod:") && owner.onSelectBlock) owner.onSelectBlock (target);
        else if (target.startsWith ("mod:")) owner.select (target.substring (4).getIntValue());
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (0, 1);
        r.removeFromLeft (12);
        remove.setBounds (r.removeFromRight (r.getHeight()).reduced (2));
        r.removeFromRight (4);
        depth.setBounds (r.removeFromRight (juce::jlimit (90, 150, r.getWidth() * 2 / 5)));
        r.removeFromRight (8);
        name.setBounds (r);
    }

    ModPanel& owner;
    const int index;
    juce::String target;
    juce::Label name;
    DepthBar depth;
    IconButton remove { Icon::Close, "Remove this modulation" };
    bool withSource;
};

/** In the All view: a source heading (click to edit that source). */
struct ModPanel::GroupRow : public juce::Component
{
    GroupRow (ModPanel& o, int s) : owner (o), source (s)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setRepaintsOnMouseActivity (true);
    }
    void paint (juce::Graphics& g) override
    {
        auto& m = owner.engine.mods.source (source);
        auto r = getLocalBounds().toFloat().reduced (0.0f, 2.0f);
        g.setColour (isMouseOver() ? cardHi : card);
        g.fillRoundedRectangle (r, 4.0f);
        auto row = r.reduced (8.0f, 0.0f);
        g.setColour (m.getColour());
        g.fillEllipse (row.removeFromLeft (8.0f).withSizeKeepingCentre (8.0f, 8.0f));
        row.removeFromLeft (6.0f);
        g.setFont (font (11.5f, true));
        g.drawText (m.getName(), row.removeFromLeft (52.0f), juce::Justification::centredLeft);
        // a live meter and the source's speed / time
        auto meter = row.removeFromRight (60.0f).withSizeKeepingCentre (60.0f, 5.0f);
        g.setColour (juce::Colour (0xff111215));
        g.fillRoundedRectangle (meter, 2.0f);
        const float v = m.value();
        const float x0 = m.isBipolar() ? meter.getCentreX() : meter.getX();
        const float x1 = m.isBipolar() ? meter.getCentreX() + v * meter.getWidth() * 0.5f : meter.getX() + v * meter.getWidth();
        g.setColour (m.getColour());
        g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (x0, x1), meter.getY(), juce::jmax (x0, x1) + 1.0f, meter.getBottom()), 2.0f);
        g.setColour (muted);
        g.setFont (mono (10.0f));
        g.drawText (summary (m), row.reduced (4.0f, 0.0f), juce::Justification::centredLeft);
    }
    static juce::String summary (Modulator& m)
    {
        switch (m.getKind())
        {
            case ModKind::Lfo:   return m.getSpecs()[LfoMod::pShape].choices[m.getChoice (LfoMod::pShape)] + "  " + m.formatValue (LfoMod::pRate);
            case ModKind::Env:   return "A " + m.formatValue (EnvMod::pAttack) + "  R " + m.formatValue (EnvMod::pRelease);
            case ModKind::Seq:   return juce::String (dynamic_cast<SeqMod&> (m).numSteps()) + " steps  " + m.formatValue (SeqMod::pRate);
            case ModKind::Level: return m.formatValue (LevelMod::pFloor) + " .. " + m.formatValue (LevelMod::pCeiling);
            case ModKind::Pitch: return "glide " + m.formatValue (PitchMod::pGlide);
            case ModKind::Track: { const auto h = kin::earName (dynamic_cast<TrackMod&> (m).ear.hears()); return h.isEmpty() ? juce::String ("nobody yet") : h; }
            default: break;
        }
        return {};
    }
    void mouseUp (const juce::MouseEvent&) override { owner.select (source); }
    ModPanel& owner;
    const int source;
};

//==============================================================================
ModPanel::ModPanel (Engine& e) : engine (e)
{
    for (int i : ModMatrix::rigSources())
        addChildComponent (chips.add (new Chip (*this, i)));
    display = std::make_unique<Display> (*this);
    addChildComponent (*display);
    addChildComponent (editor);

    editorTitle.setFont (font (14.0f, true));
    editorBlurb.setFont (font (11.5f));
    editorBlurb.setColour (juce::Label::textColourId, muted);
    editorBlurb.setMinimumHorizontalScale (0.8f);
    addChildComponent (editorTitle);
    addChildComponent (editorBlurb);

    for (auto* t : { &thisTab, &allTab })
    {
        t->setClickingTogglesState (false);
        t->setColour (juce::TextButton::buttonOnColourId, purple.withAlpha (0.28f));
        t->setColour (juce::TextButton::textColourOnId, text);
        t->setColour (juce::TextButton::textColourOffId, muted);
        addChildComponent (t);
    }
    thisTab.setRadioGroupId (77);
    allTab.setRadioGroupId (77);
    thisTab.onClick = [this] { showAllRoutes (false); };
    allTab.onClick = [this] { showAllRoutes (true); };
    allTab.setTooltip ("Every modulation in this rig, by source: change how far each one goes, jump to the block, or remove it");
    routesView.setViewedComponent (&routesHolder, false);
    routesView.setScrollBarsShown (true, false);
    routesView.setScrollBarThickness (6);
    addChildComponent (routesView);
    routesHint.setFont (font (11.5f));
    routesHint.setColour (juce::Label::textColourId, dim);
    routesHint.setJustificationType (juce::Justification::centred);
    routesHint.setInterceptsMouseClicks (false, false);
    routesHolder.addChildComponent (routesHint);

    tempo.setSliderStyle (juce::Slider::LinearBar);
    tempo.setRange (40.0, 240.0, 1.0);
    tempo.setTextValueSuffix (" BPM");
    tempo.setColour (juce::Slider::trackColourId, purple.withAlpha (0.3f));
    tempo.setValue (engine.mods.bpm.load(), juce::dontSendNotification);
    tempo.setTooltip ("Tempo for synced LFOs and the sequencer. In a DAW the host's tempo is used instead");
    tempo.onValueChange = [this] { engine.mods.bpm = (float) tempo.getValue(); engine.markDirty(); };
    addChildComponent (tempo);
    tempoLabel.setFont (font (11.0f, true));
    tempoLabel.setColour (juce::Label::textColourId, muted);
    tempoLabel.setJustificationType (juce::Justification::centredRight);
    addChildComponent (tempoLabel);

    setRepaintsOnMouseActivity (true);
    buildEditor();
    startTimerHz (30);
}

ModPanel::~ModPanel()
{
    stopTimer();
    engine.mods.watching = false;
}

void ModPanel::updateWatching()
{
    // the sources only run when something uses them, or when you're looking at them
    engine.mods.watching = isShowing() && ! collapsed;
}

void ModPanel::setCollapsed (bool c)
{
    collapsed = c;
    for (auto* ch : chips) ch->setVisible (! c);
    for (auto* comp : std::initializer_list<juce::Component*> { display.get(), &editor, &editorTitle, &editorBlurb, &thisTab, &allTab,
                                                                &routesView, &tempo, &tempoLabel })
        comp->setVisible (! c);
    if (! c) rebuildRoutes();
    updateWatching();
    resized();
    repaint();
    if (onCollapsedChanged) onCollapsedChanged (c);
}

void ModPanel::showAllRoutes (bool all)
{
    allRoutes = all;
    rebuildRoutes();
}

float ModPanel::tempoNow() const
{
    const double h = engine.mods.hostBpm.load();
    return (float) (h > 0.0 ? h : engine.mods.bpm.load());
}

float ModPanel::levelNow() const
{
    return dbToGain (dynamic_cast<LevelMod&> (engine.mods.source (7)).liveDb.load());
}

void ModPanel::select (int s)
{
    if (! isRigSource (s)) return;
    selected = s;
    buildEditor();
    rebuildRoutes();
    repaint();
}

void ModPanel::buildEditor()
{
    knobs.clear(); knobParam.clear();
    combos.clear(); comboLabels.clear(); comboParam.clear();
    toggles.clear(); toggleParam.clear();

    auto& m = engine.mods.source (selected);
    const auto c = m.getColour();
    editorTitle.setText (m.getName(), juce::dontSendNotification);
    editorTitle.setColour (juce::Label::textColourId, c);
    editorBlurb.setText (m.describe(), juce::dontSendNotification);
    const auto target = ModMatrix::targetFor (selected);

    if (m.getKind() == ModKind::Track)
    {
        // who it listens to
        const int which = selected - ModMatrix::firstTrack;
        auto* l = comboLabels.add (new juce::Label ({}, "Listens to")); l->setFont (font (11.0f, true)); l->setColour (juce::Label::textColourId, muted); editor.addAndMakeVisible (l);
        auto* cb = combos.add (new juce::ComboBox());
        auto heard = kin::audible (engine.kinMe); shownTracks = tracksSignature();
        const auto now = engine.mods.track (which).ear.hears(); int part = 0; auto* who = kin::heardAs (now, engine.kinMe, part); int sel = 1;
        cb->addItem ("Nobody", 1);
        for (size_t i = 0; i < heard.size(); ++i) { cb->addItem (heard[i].name, (int) i + 2); if (who != nullptr && who->kinId == heard[i].id && part == heard[i].part) sel = (int) i + 2; }
        if (sel == 1 && now.isNotEmpty()) { sel = (int) heard.size() + 2; cb->addItem (kin::earName (now) + " (not here)", sel); }
        cb->setSelectedId (sel, juce::dontSendNotification);
        cb->onChange = [this, cb, heard, which] { const int i = cb->getSelectedId() - 2; if (i < (int) heard.size()) engine.hearTrack (which, i < 0 ? juce::String() : heard[(size_t) i].ref); };
        editor.addAndMakeVisible (cb); comboParam.push_back (-1);
        if (which == 0)
        {
            auto room = [&] (const juce::String& name, std::atomic<float>& value, float lo, float hi, float mid, const juce::String& unit, const juce::String& tip)
            {
                auto* k = knobs.add (new Knob (name, c)); k->slider.setRange (lo, hi, 0.0); k->slider.setSkewFactorFromMidPoint (mid); k->slider.setValue (value.load(), juce::dontSendNotification);
                k->formatValue = [&value, unit] { return value.load() < 0.05f ? juce::String ("Off") : juce::String (juce::roundToInt (value.load())) + " " + unit; };
                k->slider.onValueChange = [&value, k] { value = (float) k->slider.getValue(); k->refreshText(); };
                k->slider.setTooltip (tip); k->refreshText(); editor.addAndMakeVisible (k); knobParam.push_back (-1);
            };
            room ("Make room", engine.duckDb, 0.0f, 36.0f, 10.0f, "dB", "Everything here dips this far each time Track A plays: a kick through a wall of guitars. It stays when you change the preset");
            room ("Back in", engine.duckReleaseMs, 20.0f, 2000.0f, 200.0f, "ms", "How long it takes to come back up");
        }
    }

    for (int i = 0; i < m.numParams(); ++i)
    {
        if (m.getKind() == ModKind::Seq && i >= SeqMod::pStep1) break;   // drawn in the display
        const auto& sp = m.getSpecs()[(size_t) i];
        if (sp.toggle)
        {
            auto* t = toggles.add (new juce::ToggleButton (sp.name));
            t->setToggleState (m.getBase (i) > 0.5f, juce::dontSendNotification);
            t->onClick = [this, &m, i, t] { m.set (i, t->getToggleState() ? 1.0f : 0.0f); engine.markDirty(); };
            editor.addAndMakeVisible (t);
            toggleParam.push_back (i);
            continue;
        }
        if (sp.isChoice())
        {
            auto* l = comboLabels.add (new juce::Label ({}, sp.name));
            l->setFont (font (11.0f, true));
            l->setColour (juce::Label::textColourId, muted);
            editor.addAndMakeVisible (l);
            auto* cb = combos.add (new juce::ComboBox());
            cb->addItemList (sp.choices, 1);
            cb->setSelectedItemIndex (juce::roundToInt (m.getBase (i)), juce::dontSendNotification);
            cb->onChange = [this, &m, i, cb] { m.set (i, (float) cb->getSelectedItemIndex()); engine.markDirty(); };
            editor.addAndMakeVisible (cb);
            comboParam.push_back (i);
            continue;
        }
        auto* k = knobs.add (new Knob (sp.name, c));
        k->slider.setRange (sp.min, sp.max, sp.decimals == 0 && sp.unit.isEmpty() ? 1.0 : 0.0);
        if (sp.hasCentre && sp.centre > sp.min && sp.centre < sp.max)
            k->slider.setSkewFactorFromMidPoint (sp.centre);
        k->slider.setDoubleClickReturnValue (true, sp.def);
        k->slider.setValue (m.getBase (i), juce::dontSendNotification);
        k->formatValue = [&m, i] { return m.formatValue (i, m.getBase (i)); };
        k->setModTarget (engine, m, target, i);
        k->slider.onValueChange = [this, &m, i, k] { m.set (i, (float) k->slider.getValue()); k->refreshText(); engine.markDirty(); };
        k->onRightClick = [this, &m, target, i, k] { showKnobMenu (engine, m, target, i, k, nullptr); };
        k->slider.setTooltip (sp.name + ". Drop another source here to modulate it (an envelope speeding up this LFO...). Right-click: modulation");
        k->refreshText();
        editor.addAndMakeVisible (k);
        knobParam.push_back (i);
    }
    display->setMouseCursor (m.getKind() == ModKind::Seq ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
    resized();
}

bool ModPanel::isRigSource (int s) { const auto& v = ModMatrix::rigSources(); return std::find (v.begin(), v.end(), s) != v.end(); }
juce::String ModPanel::tracksSignature() const { juce::String s; for (auto& h : kin::audible (engine.kinMe)) s << h.name << "/"; for (int i = 0; i < ModMatrix::numTracks; ++i) s << engine.mods.track (i).ear.hears() << "/"; return s; }

juce::String ModPanel::routesSignature() const
{
    juce::String s;
    s << selected << (allRoutes ? "A" : "S");
    for (auto& r : engine.mods.routes)
        s << "|" << r.source << r.target << ":" << r.param;
    return s;
}

void ModPanel::rebuildRoutes()
{
    routeRows.clear();
    shownRoutes = routesSignature();
    auto& routes = engine.mods.routes;
    const auto& m = engine.mods.source (selected);

    thisTab.setButtonText (m.getName() + " goes to");
    allTab.setButtonText ("All (" + juce::String ((int) routes.size()) + ")");
    thisTab.setToggleState (! allRoutes, juce::dontSendNotification);
    allTab.setToggleState (allRoutes, juce::dontSendNotification);

    const int rowH = 26, headH = 26;
    int y = 0;
    const int w = juce::jmax (10, routesView.getWidth() - 8);
    if (allRoutes)
    {
        for (int s : ModMatrix::rigSources())
        {
            bool any = false;
            for (auto& r : routes) any |= r.source == s;
            if (! any) continue;
            auto* g = routeRows.add (new GroupRow (*this, s));
            g->setBounds (0, y, w, headH);
            routesHolder.addAndMakeVisible (g);
            y += headH;
            for (size_t i = 0; i < routes.size(); ++i)
                if (routes[i].source == s)
                {
                    auto* row = routeRows.add (new RouteRow (*this, (int) i, false));
                    row->setBounds (0, y, w, rowH);
                    routesHolder.addAndMakeVisible (row);
                    y += rowH;
                }
            y += 4;
        }
    }
    else
        for (size_t i = 0; i < routes.size(); ++i)
            if (routes[i].source == selected)
            {
                auto* row = routeRows.add (new RouteRow (*this, (int) i, false));
                row->setBounds (0, y, w, rowH);
                routesHolder.addAndMakeVisible (row);
                y += rowH;
            }

    const bool empty = routeRows.isEmpty();
    routesHint.setVisible (empty);
    routesHint.setText (allRoutes ? "Nothing is modulated yet.\nDrag a source on the left onto any knob."
                                  : "Drag " + m.getName() + " onto any knob to make it move:\na block's knob below, or another source's knob here.",
                        juce::dontSendNotification);
    const int h = empty ? routesView.getHeight() : y;
    routesHolder.setSize (w + 8, juce::jmax (h, 10));
    routesHint.setBounds (0, 0, w, juce::jmax (40, routesView.getHeight()));
}

void ModPanel::timerCallback()
{
    updateWatching();
    if (engine.mods.pickedFlash.exchange (false)) pickGlow = 1.0f;
    else pickGlow *= 0.8f;

    if (collapsed)
    {
        // the bar shows the busy sources' meters
        if (engine.mods.hasRoutes.load()) repaint (headerArea);
        return;
    }

    for (auto* c : chips) c->repaint();
    display->repaint();
    for (auto* r : routeRows) r->repaint();
    if (routesSignature() != shownRoutes) rebuildRoutes();

    // knobs follow MIDI, presets, undo
    auto& m = engine.mods.source (selected);
    for (size_t i = 0; i < knobParam.size(); ++i)
        if (knobParam[i] >= 0 && ! knobs[(int) i]->slider.isMouseButtonDown() && knobs[(int) i]->slider.getValue() != m.getBase (knobParam[i]))
        {
            knobs[(int) i]->slider.setValue (m.getBase (knobParam[i]), juce::dontSendNotification);
            knobs[(int) i]->refreshText();
        }
    if (m.getKind() == ModKind::Track && ++sinceTracks > 30) { sinceTracks = 0; if (tracksSignature() != shownTracks && ! combos[0]->isPopupActive()) { buildEditor(); return; } }
    for (size_t i = 0; i < comboParam.size(); ++i)
        if (comboParam[i] >= 0 && combos[(int) i]->getSelectedItemIndex() != juce::roundToInt (m.getBase (comboParam[i])))
            combos[(int) i]->setSelectedItemIndex (juce::roundToInt (m.getBase (comboParam[i])), juce::dontSendNotification);
    for (size_t i = 0; i < toggleParam.size(); ++i)
        toggles[(int) i]->setToggleState (m.getBase (toggleParam[i]) > 0.5f, juce::dontSendNotification);

    const double host = engine.mods.hostBpm.load();
    if (tempo.isVisible() != (host <= 0.0)) { tempo.setVisible (host <= 0.0); resized(); }
    tempoLabel.setText (host > 0.0 ? "Host tempo " + juce::String (host, 1) + " BPM" : juce::String ("Tempo"), juce::dontSendNotification);
    if (! tempo.isMouseButtonDown() && std::abs (tempo.getValue() - engine.mods.bpm.load()) > 0.01)
        tempo.setValue (engine.mods.bpm.load(), juce::dontSendNotification);
    repaint (headerArea);
}

void ModPanel::mouseUp (const juce::MouseEvent& e)
{
    // the header bar opens / closes the section
    if (headerArea.contains (e.getPosition()) && ! e.mouseWasDraggedSinceMouseDown())
        setCollapsed (! collapsed);
}

void ModPanel::mouseMove (const juce::MouseEvent& e)
{
    const bool over = headerArea.contains (e.getPosition());
    if (over != headerHover) { headerHover = over; repaint (headerArea); }
    setMouseCursor (over ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void ModPanel::paint (juce::Graphics& g)
{
    g.fillAll (panel);
    g.setColour (border);
    g.drawHorizontalLine (0, 0.0f, (float) getWidth());
    if (headerHover && isMouseOver())
    {
        g.setColour (cardHi.withAlpha (0.35f));
        g.fillRect (headerArea.withX (0).withWidth (getWidth()));
    }

    auto h = headerArea;
    // open / closed chevron
    {
        auto c = h.removeFromLeft (16).toFloat().withSizeKeepingCentre (10.0f, 10.0f);
        juce::Path p;
        if (collapsed) { p.startNewSubPath (c.getX() + 2.5f, c.getY()); p.lineTo (c.getRight() - 1.5f, c.getCentreY()); p.lineTo (c.getX() + 2.5f, c.getBottom()); }
        else           { p.startNewSubPath (c.getX(), c.getY() + 2.5f); p.lineTo (c.getCentreX(), c.getBottom() - 1.5f); p.lineTo (c.getRight(), c.getY() + 2.5f); }
        g.setColour (headerHover ? text : muted);
        g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    h.removeFromLeft (4);
    drawIcon (g, Icon::Mod, h.removeFromLeft (22).toFloat().withSizeKeepingCentre (18.0f, 18.0f), purple);
    h.removeFromLeft (6);
    g.setColour (text);
    g.setFont (font (12.0f, true).withExtraKerningFactor (0.12f));
    const int tw = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), "MODULATION") + 6;
    g.drawText ("MODULATION", h.removeFromLeft (tw), juce::Justification::centredLeft);
    h.removeFromLeft (12);

    auto& routes = engine.mods.routes;
    if (collapsed)
    {
        if (routes.empty())
        {
            g.setColour (dim);
            g.setFont (font (11.5f));
            g.drawText ("LFOs, envelopes, a step sequencer, your playing level and pitch - drag them onto any knob. Click to open",
                        h, juce::Justification::centredLeft);
            return;
        }
        // each busy source: a dot, its name, a live meter, how many knobs it moves
        for (int s : ModMatrix::rigSources())
        {
            int n = 0;
            for (auto& r : routes) n += r.source == s;
            if (n == 0) continue;
            auto& m = engine.mods.source (s);
            auto cell = h.removeFromLeft (128);
            h.removeFromLeft (8);
            if (cell.getRight() > headerArea.getRight()) break;
            auto cf = cell.toFloat().reduced (0.0f, 6.0f);
            g.setColour (card);
            g.fillRoundedRectangle (cf, 5.0f);
            auto row = cf.reduced (8.0f, 0.0f);
            g.setColour (m.getColour());
            g.fillEllipse (row.removeFromLeft (7.0f).withSizeKeepingCentre (7.0f, 7.0f));
            row.removeFromLeft (5.0f);
            g.setFont (font (11.0f, true));
            g.drawText (m.getName(), row.removeFromLeft (44.0f), juce::Justification::centredLeft);
            g.setColour (muted);
            g.setFont (mono (10.0f));
            g.drawText (juce::String (n) + juce::String (juce::CharPointer_UTF8 ("\xe2\x86\x92")), row.removeFromRight (24.0f), juce::Justification::centredRight);
            auto meter = row.reduced (2.0f, 0.0f).withSizeKeepingCentre (row.getWidth() - 4.0f, 4.0f);
            g.setColour (juce::Colour (0xff111215));
            g.fillRoundedRectangle (meter, 2.0f);
            const float v = m.value();
            const float x0 = m.isBipolar() ? meter.getCentreX() : meter.getX();
            const float x1 = m.isBipolar() ? meter.getCentreX() + v * meter.getWidth() * 0.5f : meter.getX() + v * meter.getWidth();
            g.setColour (m.getColour());
            g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (x0, x1), meter.getY(), juce::jmax (x0, x1) + 1.0f, meter.getBottom()), 2.0f);
        }
        return;
    }

    // the pick light: flashes on every note the envelopes see
    auto light = h.removeFromLeft (12).toFloat().withSizeKeepingCentre (8.0f, 8.0f);
    g.setColour (juce::Colour (0xff2a2c32).interpolatedWith (accent, pickGlow));
    g.fillEllipse (light);
    h.removeFromLeft (4);
    g.setColour (muted);
    g.setFont (font (11.0f));
    g.drawText ("pick", h.removeFromLeft (30), juce::Justification::centredLeft);
    h.removeFromLeft (14);
    g.setColour (dim);
    g.drawText ("Drag a source onto any knob to modulate it. Right-click a knob for more. Click here to close",
                h.withTrimmedRight (240), juce::Justification::centredLeft);

    g.setColour (border);
    g.drawVerticalLine (chipsArea.getRight() + 9, (float) chipsArea.getY(), (float) chipsArea.getBottom());
    g.drawVerticalLine (routesArea.getX() - 10, (float) routesArea.getY(), (float) routesArea.getBottom());
}

void ModPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 0);
    headerArea = r.removeFromTop (collapsed ? collapsedHeight : 32).withTrimmedTop (collapsed ? 0 : 2);
    if (collapsed) return;
    {
        auto h = headerArea;
        tempo.setBounds (h.removeFromRight (96).withSizeKeepingCentre (96, 22));
        h.removeFromRight (6);
        tempoLabel.setBounds (h.removeFromRight (tempo.isVisible() ? 50 : 170));
    }
    r.removeFromBottom (10);

    // left: the sources, three rows
    chipsArea = r.removeFromLeft (juce::jlimit (264, 420, getWidth() * 26 / 100));
    {
        const int gap = 6;
        const int cw = (chipsArea.getWidth() - 3 * gap) / 4, ch = (chipsArea.getHeight() - 2 * gap) / 3;
        for (int i = 0; i < chips.size(); ++i)
            chips[i]->setBounds (chipsArea.getX() + (i % 4) * (cw + gap), chipsArea.getY() + (i / 4) * (ch + gap), cw, ch);
    }
    r.removeFromLeft (20);

    // right: where it goes
    routesArea = r.removeFromRight (juce::jlimit (250, 420, getWidth() * 25 / 100));
    {
        auto s = routesArea;
        auto tabs = s.removeFromTop (24);
        allTab.setBounds (tabs.removeFromRight (70));
        tabs.removeFromRight (4);
        thisTab.setBounds (tabs);
        s.removeFromTop (6);
        routesView.setBounds (s);
        rebuildRoutes();
    }
    r.removeFromRight (20);

    // middle: the selected source
    editorArea = r;
    auto e = r;
    auto titleRow = e.removeFromTop (20);
    editorTitle.setBounds (titleRow.removeFromLeft (64));
    editorBlurb.setBounds (titleRow);
    e.removeFromTop (6);
    auto& m = engine.mods.source (selected);
    const int dw = juce::jlimit (150, m.getKind() == ModKind::Seq ? 300 : 240, e.getWidth() * (m.getKind() == ModKind::Track ? 30 : 36) / 100);
    display->setBounds (e.removeFromLeft (dw));
    e.removeFromLeft (14);
    editor.setBounds (e);

    // controls: choices and switches on top, knobs underneath
    auto c = editor.getLocalBounds();
    auto row = c.removeFromTop (44);
    const int nChoice = combos.size() + toggles.size();
    const int cw = nChoice > 0 ? juce::jmin (120, (row.getWidth() - 6 * (nChoice - 1)) / juce::jmax (1, nChoice)) : 0;
    for (int i = 0; i < combos.size(); ++i)
    {
        auto cell = row.removeFromLeft (cw);
        row.removeFromLeft (6);
        comboLabels[i]->setBounds (cell.removeFromTop (16));
        combos[i]->setBounds (cell.removeFromTop (24));
    }
    for (auto* t : toggles)
    {
        auto cell = row.removeFromLeft (cw);
        row.removeFromLeft (6);
        t->setBounds (cell.withTrimmedTop (16).removeFromTop (24));
    }
    c.removeFromTop (6);
    // (another track's: the finer ones only where there is room to read them)
    const int n = m.getKind() == ModKind::Track ? juce::jmin (knobs.size(), juce::jmax (4, c.getWidth() / 66)) : knobs.size();
    for (int i = 0; i < knobs.size(); ++i) knobs[i]->setVisible (i < n);
    if (n > 0)
    {
        const int kw = juce::jmin (88, c.getWidth() / n);
        const int kh = juce::jmin (c.getHeight(), 116);
        for (int i = 0; i < n; ++i)
            knobs[i]->setBounds (c.getX() + i * kw, c.getY(), kw, kh);
    }
}

} // namespace rig
