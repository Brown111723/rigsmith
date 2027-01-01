#pragma once

#include "Theme.h"

namespace rig
{
//==============================================================================
/** The part of the sound an effect works on: a light to turn it on, the sound from low to high with two handles (what is
    between them goes in, the rest goes past), the range by itself to listen to, and all of it / the hits / what rings. */
class RangeStrip : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    /** What it sets (an effect's own). */
    struct Of { std::atomic<bool>& rangeOn; std::atomic<float>& rangeLo; std::atomic<float>& rangeHi; std::atomic<int>& rangePart; std::atomic<bool>& rangeOnly; };
    RangeStrip (Of b, juce::Colour c) : block (b), colour (c) { startTimerHz (24); }
    ~RangeStrip() override { block.rangeOnly = false; }
    std::function<void()> begin, edited; std::function<float (float)> level;
    bool on() const { return block.rangeOn.load(); }
    void resized() override
    {
        auto r = getLocalBounds(); light = r.removeFromLeft (70).reduced (0, 5); r.removeFromLeft (8); const bool tight = getWidth() < 420; if (tight) { light.setWidth (52); r.setLeft (light.getRight() + 5); } const int pad = tight ? 5 : 8; part = r.removeFromRight (tight ? 118 : 156).reduced (0, 5); r.removeFromRight (pad); solo = r.removeFromRight (tight ? 24 : 30).reduced (0, 5); r.removeFromRight (pad); bar = r;
    }
    void paint (juce::Graphics& g) override
    {
        using namespace theme; const bool lit_ = on(); const auto L = light.toFloat();
        g.setColour (lit_ ? colour.withAlpha (0.16f) : juce::Colour (0xff101115)); g.fillRoundedRectangle (L, 6); g.setColour (lit_ ? colour.withAlpha (0.8f) : juce::Colour (0xff282b33)); g.drawRoundedRectangle (L.reduced (0.5f), 6, 1);
        g.setColour (lit_ ? theme::text : muted); g.setFont (font (10.5f, true)); g.drawText ("Range", L, juce::Justification::centred, false);
        const auto B = bar.toFloat(); g.setColour (juce::Colour (0xff0d0f12)); g.fillRoundedRectangle (B, 6);
        {
            juce::Graphics::ScopedSaveState ss (g); juce::Path clip; clip.addRoundedRectangle (B, 6); g.reduceClipRegion (clip);
            juce::Path p; p.startNewSubPath (B.getBottomLeft()); bool any = false;
            for (float x = 0; x <= B.getWidth(); x += 2) { const float db = level ? level (x / B.getWidth()) : -120.0f, h = juce::jlimit (0.0f, 1.0f, (db + 78.0f) / 66.0f); any = any || h > 0.01f; p.lineTo (B.getX() + x, B.getBottom() - h * (B.getHeight() - 5)); }
            p.lineTo (B.getBottomRight()); p.closeSubPath();
            if (any) { g.setColour (juce::Colour (0xff3a404a)); g.fillPath (p); }
            if (lit_)
            {
                const auto in = B.withLeft (xOf (block.rangeLo.load())).withRight (xOf (block.rangeHi.load())); g.setColour (colour.withAlpha (0.15f)); g.fillRect (in);
                if (any) { juce::Graphics::ScopedSaveState s2 (g); g.reduceClipRegion (in.toNearestInt()); g.setColour (colour.withAlpha (0.8f)); g.fillPath (p); }
                for (float x : { in.getX(), in.getRight() }) { const float at = juce::jlimit (B.getX() + 4, B.getRight() - 4, x); g.setColour (theme::text); g.fillRect (at - 0.75f, B.getY(), 1.5f, B.getHeight()); g.fillRoundedRectangle (at - 4, B.getCentreY() - 8, 8, 16, 3); }
                auto hz = [] (float f) { return f < 1000.0f ? juce::String (juce::roundToInt (f)) : juce::String (f / 1000.0f, f < 9950.0f ? 1 : 0) + "k"; };
                g.setColour (theme::text); g.setFont (mono (10.0f)); const float a = in.getX(), z = in.getRight();
                if (a - B.getX() > 44) g.drawText (hz (block.rangeLo.load()), juce::Rectangle<float> (a - 48, B.getY(), 40, B.getHeight()), juce::Justification::centredRight, false); else if (z - a > 90) g.drawText (hz (block.rangeLo.load()), juce::Rectangle<float> (a + 9, B.getY(), 40, B.getHeight()), juce::Justification::centredLeft, false);
                if (B.getRight() - z > 44) g.drawText (hz (block.rangeHi.load()), juce::Rectangle<float> (z + 8, B.getY(), 40, B.getHeight()), juce::Justification::centredLeft, false); else if (z - a > 90) g.drawText (hz (block.rangeHi.load()), juce::Rectangle<float> (z - 49, B.getY(), 40, B.getHeight()), juce::Justification::centredRight, false);
            }
            else { g.setColour (juce::Colour (0xff8a919b)); g.setFont (font (10.5f)); g.drawText (B.getWidth() > 190 ? "Works on everything, low to high" : "Everything", B, juce::Justification::centred, true); }
        }
        g.setColour (juce::Colour (0xff242730)); g.drawRoundedRectangle (B.reduced (0.5f), 6, 1);
        // all of it, the hits, or what rings
        static const char* const names[] { "All", "Hits", "Sustain" }; g.setColour (juce::Colour (0xff101115)); g.fillRoundedRectangle (part.toFloat(), 6); g.setColour (juce::Colour (0xff282b33)); g.drawRoundedRectangle (part.toFloat().reduced (0.5f), 6, 1);
        for (int k = 0; k < 3; ++k) { const auto r = partR (k); const bool now = block.rangePart.load() == k; if (now) { g.setColour (k == 0 ? juce::Colour (0xff2A2F37) : colour.withAlpha (0.28f)); g.fillRoundedRectangle (r.reduced (2, 3), 4); } g.setColour (now ? theme::text : muted); g.setFont (font (10.5f, now)); g.drawText (names[k], r, juce::Justification::centred, false); }
        // listen to the range by itself
        const bool alone = block.rangeOnly.load(); const auto S = solo.toFloat(); g.setColour (alone ? colour.withAlpha (0.2f) : juce::Colour (0xff101115)); g.fillRoundedRectangle (S, 6); g.setColour (alone ? colour : juce::Colour (0xff282b33)); g.drawRoundedRectangle (S.reduced (0.5f), 6, 1);
        const auto e = S.withSizeKeepingCentre (14, 13); juce::Path ph; ph.addCentredArc (e.getCentreX(), e.getCentreY() + 1, 6, 6, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true); g.setColour (alone ? theme::text : muted); g.strokePath (ph, juce::PathStrokeType (1.4f)); g.fillRoundedRectangle (e.getX(), e.getCentreY(), 3.5f, 6, 1.2f); g.fillRoundedRectangle (e.getRight() - 3.5f, e.getCentreY(), 3.5f, 6, 1.2f);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        held = 0;
        if (light.contains (e.getPosition())) { if (begin) begin(); block.rangeOn = ! on(); if (edited) edited(); repaint(); return; }
        if (solo.contains (e.getPosition())) { block.rangeOnly = ! block.rangeOnly.load(); repaint(); return; }
        for (int k = 0; k < 3; ++k) if (partR (k).contains (e.position)) { if (begin) begin(); block.rangePart = k; if (edited) edited(); repaint(); return; }
        if (! bar.expanded (4).contains (e.getPosition())) return;
        if (begin) begin(); if (! on()) { block.rangeOn = true; if (edited) edited(); repaint(); return; }
        const float a = xOf (block.rangeLo.load()), z = xOf (block.rangeHi.load()), x = e.position.x;
        // near a handle: that one; between them: both together
        held = std::abs (x - a) < 12 && std::abs (x - a) <= std::abs (x - z) ? 1 : std::abs (x - z) < 12 ? 2 : x > a && x < z ? 3 : x < a ? 1 : 2; grabLo = placeOf (block.rangeLo.load()); grabHi = placeOf (block.rangeHi.load()); grabX = x; if (held != 3) mouseDrag (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (held == 0) return; const float w = (float) bar.getWidth(), p = juce::jlimit (0.0f, 1.0f, (e.position.x - (float) bar.getX()) / w), least = 0.05f;
        if (held == 1) block.rangeLo = hzAt (juce::jmin (p, placeOf (block.rangeHi.load()) - least));
        if (held == 2) block.rangeHi = hzAt (juce::jmax (p, placeOf (block.rangeLo.load()) + least));
        if (held == 3) { const float d = juce::jlimit (-grabLo, 1.0f - grabHi, (e.position.x - grabX) / w); block.rangeLo = hzAt (grabLo + d); block.rangeHi = hzAt (grabHi + d); }
        if (edited) edited(); repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (on() && bar.contains (e.getPosition())) { block.rangeLo = 20.0f; block.rangeHi = 20000.0f; if (edited) edited(); repaint(); } }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto p = e.getPosition(); setMouseCursor (on() && bar.contains (p) ? juce::MouseCursor::LeftRightResizeCursor : light.contains (p) || part.contains (p) || solo.contains (p) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        setTooltip (light.contains (p) ? "Range: the effect works only on part of the sound, from low to high. The rest goes past it untouched" : solo.contains (p) ? "Hear only the range (until you click again or close this)" : part.contains (p) ? "All: everything goes in. Hits: only the attack of each note. Sustain: only what rings after it" : "Drag the handles, or between them to move both. Double-click: everything again");
    }
private:
    static float placeOf (float hz) { return juce::jlimit (0.0f, 1.0f, std::log (hz / 20.0f) / std::log (1000.0f)); }
    static float hzAt (float p) { return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, p)); }
    juce::Rectangle<float> partR (int k) const { const auto r = part.toFloat(); const float w = r.getWidth(), a[] { 0, 0.25f, 0.57f, 1 }; return { r.getX() + w * a[k], r.getY(), w * (a[k + 1] - a[k]), r.getHeight() }; }
    float xOf (float hz) const { return (float) bar.getX() + (float) bar.getWidth() * placeOf (hz); }
    void timerCallback() override { if (isShowing() && level) repaint (bar); }
    Of block; juce::Colour colour; juce::Rectangle<int> part, light, bar, solo; int held = 0; float grabLo = 0, grabHi = 1, grabX = 0;
};

/** On a pedal: a thin line from low to high with the part it works on lit, and a dot for the hits or a dash for what rings. */
inline void drawRangeMark (juce::Graphics& g, juce::Rectangle<float> r, bool on, float lo, float hi, int part, juce::Colour c)
{
    if (! on && part == 0) return;
    if (part != 0) { auto m = r.removeFromRight (12).withTrimmedLeft (4); g.setColour (c); if (part == 1) g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ m.getX() + 3, m.getCentreY() })); else g.fillRoundedRectangle (m.withSizeKeepingCentre (8, 3), 1.5f); }
    auto at = [&r] (float hz) { return r.getX() + r.getWidth() * juce::jlimit (0.0f, 1.0f, std::log (hz / 20.0f) / std::log (1000.0f)); };
    g.setColour (juce::Colour (0xff2A2F37)); g.fillRoundedRectangle (r, 1.5f); const float a = on ? at (lo) : r.getX(), z = on ? at (hi) : r.getRight(); g.setColour (c); g.fillRoundedRectangle (a, r.getY(), juce::jmax (4.0f, z - a), r.getHeight(), 1.5f);
}
} // namespace rig
