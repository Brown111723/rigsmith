#include "EffectPanel.h"
#include "RangeStrip.h"
#include "Engine/Hold.h"
#include "Engine/Ghost.h"
#include "Engine/Kin.h"
#include "GraphView.h"   // cardKnobs: the pedal's own knobs
#include "Inspector.h"
#include "../Engine/Engine.h"
#include "../Engine/FactoryPresets.h"

namespace rig
{
using namespace theme;

namespace
{
bool pitchLike (const juce::String& id)
{
    const auto l = id.toLowerCase();
    for (auto* w : { "semi", "pitch", "tune", "fine", "interval", "octave", "transpose", "key", "scale", "harmony", "shift", "voice1", "voice2" })
        if (l.contains (w)) return true;
    return false;
}

juce::Colour lit (juce::Colour c) { return c.withMultipliedSaturation (1.05f).brighter (0.15f); }
}

void rollKeepingPitch (Block& b, juce::Random& rng, float amount)
{
    std::vector<std::pair<int, float>> keep;
    for (int i = 0; i < b.numParams(); ++i)
        if (pitchLike (b.getSpecs()[(size_t) i].id) || i == b.getModelParam()) keep.push_back ({ i, b.getBase (i) });
    b.randomise (rng, amount);
    for (auto [i, v] : keep) b.set (i, v);
    b.presetName.clear();
    b.touched();
}

//==============================================================================
/** A fader on a card: its name, its value, a track you drag (double-click: back to its default). */
class EffectPanel::Fader : public juce::Component,
                           public juce::SettableTooltipClient
{
    // (named Fader for history: a knob now, like the pedals' - an arc, a cap and a pointer, its name under it,
    // its value in a little bubble over it while you hover or turn it)
public:
    juce::String name;
    juce::Colour colour;
    bool horizontal = false;   // unused
    bool big = false;          // the Mix knob: larger, its name in the effect's colour
    std::function<float()> getP, getLiveP;
    std::function<void (float)> setP;
    std::function<juce::String()> valueText;
    std::function<void()> begin, end, reset, rightClick;

    static constexpr float startA = -0.75f * juce::MathConstants<float>::pi, endA = 0.75f * juce::MathConstants<float>::pi;
    static int itemWidth (bool isBig) { return isBig ? 92 : 66; }

    juce::Rectangle<float> knobArea() const
    {
        auto r = getLocalBounds().toFloat().withTrimmedTop (16.0f).withTrimmedBottom (big ? 20.0f : 18.0f);
        const float d = juce::jmin (r.getWidth() - 4.0f, r.getHeight(), big ? 66.0f : 48.0f);
        return r.withSizeKeepingCentre (d, d);
    }
    void paint (juce::Graphics& g) override
    {
        const float p = juce::jlimit (0.0f, 1.0f, getP ? getP() : 0.0f);
        const auto k = knobArea();
        const auto c = k.getCentre();
        const float rad = k.getWidth() * 0.5f - 4.0f;
        const float stroke = big ? 3.5f : 2.8f;
        const bool hot = isMouseOverOrDragging();
        // the shadow, the track, the lit arc with its glow
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (k.reduced (big ? 5.5f : 4.5f).translated (0.0f, 3.0f));
        juce::Path track;
        track.addCentredArc (c.x, c.y, rad, rad, 0.0f, startA, endA, true);
        g.setColour (juce::Colour (0xff252831));
        g.strokePath (track, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float va = startA + (endA - startA) * p;
        if (p > 0.001f)
        {
            juce::Path val;
            val.addCentredArc (c.x, c.y, rad, rad, 0.0f, startA, va, true);
            g.setColour (colour.withAlpha (hot ? 0.32f : 0.2f));
            g.strokePath (val, juce::PathStrokeType (stroke + (big ? 6.0f : 4.0f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (colour);
            g.strokePath (val, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        // modulation: where it is now
        if (getLiveP)
        {
            const float lp = juce::jlimit (0.0f, 1.0f, getLiveP());
            if (std::abs (lp - p) > 0.01f)
            {
                const float la = startA + (endA - startA) * lp;
                g.setColour (theme::text.withAlpha (0.85f));
                g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ c.x + rad * std::sin (la), c.y - rad * std::cos (la) }));
            }
        }
        // the cap
        const float capR = rad - (big ? 5.5f : 4.5f);
        juce::ColourGradient cap (juce::Colour (0xff30343f), c.x - capR * 0.3f, c.y - capR * 0.4f, juce::Colour (0xff14161b), c.x + capR, c.y + capR, true);
        cap.addColour (0.6, juce::Colour (0xff1d2027));
        g.setGradientFill (cap);
        g.fillEllipse (juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (c));
        g.setColour (juce::Colour (0xff2d313c));
        g.drawEllipse (juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (c), 1.0f);
        // the pointer
        {
            const float r0 = rad - (big ? 8.0f : 6.5f), r1 = rad - (big ? 16.0f : 12.5f);
            g.setColour (juce::Colour (0xffe5e7eb));
            g.drawLine (c.x + r0 * std::sin (va), c.y - r0 * std::cos (va), c.x + r1 * std::sin (va), c.y - r1 * std::cos (va), big ? 2.2f : 1.8f);
        }
        // the name under it
        g.setColour (big ? colour : (hot ? theme::text : juce::Colour (0xff8b92a2)));
        g.setFont (font (big ? 11.0f : 10.0f, true));
        g.drawText (name.toUpperCase(), getLocalBounds().toFloat().withTop (k.getBottom() + 4.0f).withHeight (14.0f), juce::Justification::centred, true);
        // the value, in a bubble over it while hovered or turned
        if (hot && valueText)
        {
            const auto v = valueText();
            const float w = (float) juce::GlyphArrangement::getStringWidthInt (mono (10.0f), v) + 12.0f;
            auto bub = juce::Rectangle<float> (juce::jmin (w, (float) getWidth()), 15.0f).withCentre ({ c.x, 8.0f });
            g.setColour (juce::Colour (0xff0d0e12));
            g.fillRoundedRectangle (bub, 4.0f);
            g.setColour (juce::Colour (0xff343844));
            g.drawRoundedRectangle (bub, 4.0f, 1.0f);
            g.setColour (juce::Colour (0xfff3f4f6));
            g.setFont (mono (10.0f));
            g.drawText (v, bub, juce::Justification::centred, false);
        }
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { if (rightClick) rightClick(); return; }
        if (begin) begin();
        startP = getP ? getP() : 0.0f;
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || ! setP) return;
        // up turns it up: 154 px for the whole way (Shift: fine)
        const float scale = e.mods.isShiftDown() ? 0.2f : 1.0f;
        setP (juce::jlimit (0.0f, 1.0f, startP - (float) e.getDistanceFromDragStartY() / 154.0f * scale));
        repaint();
    }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && end) end(); repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (begin) begin(); if (reset) reset(); if (end) end(); repaint(); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        // in a list that scrolls, the wheel scrolls it (Ctrl: turns the knob)
        if (! e.mods.isCommandDown() && findParentComponentOfClass<juce::Viewport>() != nullptr) { Component::mouseWheelMove (e, w); return; }
        if (! setP || ! getP) return;
        if (begin) begin();
        setP (juce::jlimit (0.0f, 1.0f, getP() + (w.deltaY != 0.0f ? w.deltaY : w.deltaX) * 0.08f));
        if (end) end();
        repaint();
    }

private:
    float startP = 0.0f;
};

//==============================================================================
/** An on / off switch with its name on the left (they stack in a little box, like the pedal rack's). */
class ToggleRow : public juce::Component,
                  public juce::SettableTooltipClient
{
public:
    juce::String name;
    juce::Colour colour;
    std::function<bool()> isOn;
    std::function<void()> flip;
    static int preferredWidth (const juce::String& n) { return juce::GlyphArrangement::getStringWidthInt (font (9.0f, true), n.toUpperCase()) + 10 + 34; }
    void paint (juce::Graphics& g) override
    {
        const bool on = isOn && isOn();
        auto r = getLocalBounds().toFloat();
        auto sw = r.removeFromRight (34.0f).withSizeKeepingCentre (34.0f, 18.0f);
        g.setColour (juce::Colour (0xff8b92a2));
        g.setFont (font (9.0f, true));
        g.drawText (name.toUpperCase(), r, juce::Justification::centredLeft, true);
        g.setColour (on ? colour.withAlpha (0.14f) : juce::Colour (0xff101115));
        g.fillRoundedRectangle (sw, 9.0f);
        g.setColour (on ? colour.withAlpha (0.55f) : juce::Colour (0xff2d313b));
        g.drawRoundedRectangle (sw.reduced (0.5f), 9.0f, 1.0f);
        const auto thumb = juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ on ? sw.getRight() - 9.0f : sw.getX() + 9.0f, sw.getCentreY() });
        if (on) { g.setColour (colour.withAlpha (0.4f)); g.fillEllipse (thumb.expanded (3.0f)); }
        g.setColour (on ? colour : juce::Colour (0xff6b7280));
        g.fillEllipse (thumb);
    }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && flip) { flip(); repaint(); } }
};

//==============================================================================
/** A row of rounded pills (the mode buttons): one lit. A single pill is an on / off switch. */
class Pills : public juce::Component,
              public juce::SettableTooltipClient
{
public:
    juce::StringArray names;
    juce::Colour colour;
    std::function<int()> selected;          // -1: none lit
    std::function<void (int)> pick;
    bool fill = false;    // a row of tabs: share the whole width
    int preferredWidth() const
    {
        int w = 0;
        for (auto& n : names) w += juce::GlyphArrangement::getStringWidthInt (font (9.5f, true), n.toUpperCase()) + 16;
        return juce::jmax (40, w + 4);
    }
    juce::Rectangle<float> pill (int k) const
    {
        if (fill && names.size() > 0)
        {
            const float w = ((float) getWidth() - 4.0f) / (float) names.size();
            return { 2.0f + w * (float) k, 0.0f, w, (float) getHeight() };
        }
        const float total = (float) preferredWidth(), scale = juce::jmin (1.0f, (float) getWidth() / total);
        float x = 2.0f * scale;
        for (int i = 0; i < k; ++i) x += ((float) juce::GlyphArrangement::getStringWidthInt (font (9.5f, true), names[i].toUpperCase()) + 16.0f) * scale;
        const float w = ((float) juce::GlyphArrangement::getStringWidthInt (font (9.5f, true), names[k].toUpperCase()) + 16.0f) * scale;
        return { x, 0.0f, w, (float) getHeight() };
    }
    void paint (juce::Graphics& g) override
    {
        const int sel = selected ? selected() : -1;
        auto box = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (juce::Colour (0xff101115));
        g.fillRoundedRectangle (box, 6.0f);
        g.setColour (juce::Colour (0xff282b33));
        g.drawRoundedRectangle (box, 6.0f, 1.0f);
        for (int k = 0; k < names.size(); ++k)
        {
            auto p = pill (k).reduced (2.0f, 3.0f);
            const bool on = k == sel, over = hover == k;
            if (on)
            {
                g.setColour (colour.withAlpha (0.18f));
                g.fillRoundedRectangle (p, 4.0f);
                g.setColour (colour.withAlpha (0.35f));
                g.drawRoundedRectangle (p, 4.0f, 1.0f);
            }
            g.setColour (on ? colour : (over ? juce::Colour (0xffd1d5db) : juce::Colour (0xff7c8291)));
            g.setFont (font (9.5f, true));
            g.drawText (names[k].toUpperCase(), p, juce::Justification::centred, true);
        }
    }
    int at (juce::Point<int> pos) const { for (int k = 0; k < names.size(); ++k) if (pill (k).contains (pos.toFloat())) return k; return -1; }
    void mouseMove (const juce::MouseEvent& e) override { const int h = at (e.getPosition()); if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { const int k = at (e.getPosition()); if (k >= 0 && pick) pick (k); repaint(); }
private:
    int hover = -1;
};

//==============================================================================
/** Two controls on one pad: left / right is one, down / up the other. */
class EffectPanel::XYPad : public juce::Component,
                           public juce::SettableTooltipClient
{
public:
    juce::String xName, yName;
    juce::Colour colour;
    std::function<float()> getX, getY;
    std::function<void (float, float)> set;
    std::function<juce::String()> valueText;
    std::function<void()> begin, end;

    juce::Rectangle<float> inner() const { return getLocalBounds().toFloat().reduced (8.0f).withTrimmedTop (16.0f).withTrimmedLeft (10.0f).withTrimmedBottom (12.0f); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (card);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (border);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        g.setColour (muted);
        g.setFont (font (9.5f, true));
        g.drawText ((xName + " / " + yName).toUpperCase(), r.withHeight (18.0f).withTrimmedTop (3.0f), juce::Justification::centred, true);
        auto in = inner();
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (in, 4.0f);
        g.setColour (border);
        g.drawRoundedRectangle (in, 4.0f, 1.0f);
        g.setColour (border.brighter (0.15f).withAlpha (0.7f));
        g.drawHorizontalLine ((int) in.getCentreY(), in.getX() + 2, in.getRight() - 2);
        g.drawVerticalLine ((int) in.getCentreX(), in.getY() + 2, in.getBottom() - 2);
        const float px = in.getX() + in.getWidth() * juce::jlimit (0.0f, 1.0f, getX ? getX() : 0.5f);
        const float py = in.getBottom() - in.getHeight() * juce::jlimit (0.0f, 1.0f, getY ? getY() : 0.5f);
        g.setColour (colour.withAlpha (0.18f));
        g.drawHorizontalLine ((int) py, in.getX() + 2, in.getRight() - 2);
        g.drawVerticalLine ((int) px, in.getY() + 2, in.getBottom() - 2);
        for (float k : { 26.0f, 16.0f })
        {
            g.setColour (colour.withAlpha (k > 20.0f ? 0.12f : 0.28f));
            g.fillEllipse (juce::Rectangle<float> (k, k).withCentre ({ px, py }));
        }
        g.setColour (lit (colour));
        g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ px, py }));
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ px, py }));
        g.setColour (dim);
        g.setFont (font (9.0f));
        g.drawText (xName, in.withY (in.getBottom() + 1.0f).withHeight (11.0f), juce::Justification::centred, true);
        {
            juce::Graphics::ScopedSaveState s (g);
            g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, in.getX() - 6.0f, in.getCentreY()));
            g.drawText (yName, juce::Rectangle<float> (in.getX() - 6.0f - in.getHeight() * 0.5f, in.getCentreY() - 6.0f, in.getHeight(), 11.0f), juce::Justification::centred, true);
        }
        if (isMouseButtonDown() && valueText)
        {
            g.setColour (theme::text.withAlpha (0.9f));
            g.setFont (mono (10.0f));
            g.drawText (valueText(), in.reduced (6.0f, 4.0f), juce::Justification::topRight, true);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { if (begin) begin(); mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        auto in = inner();
        if (set) set (juce::jlimit (0.0f, 1.0f, (e.position.x - in.getX()) / in.getWidth()), juce::jlimit (0.0f, 1.0f, (in.getBottom() - e.position.y) / in.getHeight()));
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { if (end) end(); repaint(); }
};

/** Hold's switch: big enough to hit, lit while the chord goes on, and what else presses it. */
class HoldSwitch : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    HoldSwitch (HoldBlock& b, juce::Colour c) : block (b), colour (c) { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTooltip ("Press it while a chord rings and the chord goes on for ever. Press again to let it go.\nAlso: the H key, a foot pedal (choose which below), or automation"); startTimerHz (20); }
    std::function<void()> changed;
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f); const bool on = block.isHolding(), over = isMouseOver(); const float env = (float) block.livePhase.load();
        g.setColour (on ? colour.withAlpha (0.13f) : juce::Colour (over ? 0xff1a1d22 : 0xff121419)); g.fillRoundedRectangle (r, 8); g.setColour (on ? colour.withAlpha (0.8f) : juce::Colour (0xff242730)); g.drawRoundedRectangle (r, 8, 1);
        const int kept = block.remembered(); const float under = kept > 0 ? 48.0f : 32.0f, d = juce::jmin (84.0f, r.getHeight() - under - 18.0f, r.getWidth() - 24.0f), top = r.getY() + juce::jmax (8.0f, (r.getHeight() - d - 10 - under) * 0.5f); auto text = r.withTop (top + d + 10); const auto c = juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX(), top + d * 0.5f });
        if (on) { g.setColour (colour.withAlpha (0.12f + 0.25f * env)); g.fillEllipse (c.expanded (5)); }
        drawFootswitch (g, c, colour, on);
        g.setColour (on ? lit (colour) : theme::text); g.setFont (font (12.5f, true)); g.drawText (on ? "Holding" : "Hold", text.removeFromTop (17), juce::Justification::centred, false); g.setColour (muted); g.setFont (font (10.0f)); g.drawFittedText ("Click, H key or pedal", text.removeFromTop (14).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        if (kept > 0) { g.setColour (colour); g.drawFittedText ("Remembers " + juce::String ((kept + 1) / 2) + (kept > 2 ? " presses" : " press"), text.removeFromTop (14).toNearestInt(), juce::Justification::centred, 1, 0.7f); }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu()) { block.press(); repaint(); return; }
        juce::PopupMenu m; juce::Component::SafePointer<HoldSwitch> s (this); m.addItem ("Forget the presses it remembers from recording", block.remembered() > 0, false, [s] { if (s == nullptr) return; s->block.forgetMoves(); if (s->changed) s->changed(); s->repaint(); }); m.showMenuAsync (juce::PopupMenu::Options().withMousePosition());
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); }
private:
    void timerCallback() override { if (isShowing()) repaint(); }
    HoldBlock& block; juce::Colour colour;
};

/** The tracks there are to be haunted by. */
void EffectPanel::fillTracks()
{
    auto* ear = block.hears(); if (ear == nullptr || tracks == nullptr) return;
    const auto all = kin::audible (host.notThis != nullptr ? host.notThis : host.engine != nullptr ? host.engine->kinMe : nullptr); const auto now = ear->hears(); juce::String s = now + "|"; for (auto& h : all) s << h.ref << h.name << "|"; if (s == tracksFor) return; tracksFor = s;
    const juce::ScopedValueSetter<bool> sv (syncing, true); tracks->clear (juce::dontSendNotification); trackRefs.clear(); tracks->addItem ("Nobody", 1); int part = 0; auto* who = kin::heardAs (now, nullptr, part), * owner = who; int sel = now.isEmpty() ? 1 : 0;
    for (auto& h : all) { trackRefs.push_back (h.ref); tracks->addItem (h.name, (int) trackRefs.size() + 1); if (h.ref == now || (owner != nullptr && h.id == owner->kinId && h.part == part)) sel = (int) trackRefs.size() + 1; }
    if (sel > 0) tracks->setSelectedId (sel, juce::dontSendNotification); else tracks->setText (kin::earName (now) + " (not here)", juce::dontSendNotification);
}

bool EffectPanel::hasRange() const { const auto t = block.getType(); return t != NodeType::Analyzer && t != NodeType::Tuner && t != NodeType::Send && t != NodeType::Return && block.getCategory() != Category::Source && ! compact; }

//==============================================================================
EffectPanel::EffectPanel (Block& b, Host h, std::unique_ptr<FxDisplay> d)
    : block (b), host (std::move (h)), colour (categoryColour (b.getCategory())), display (std::move (d))
{
    if (display != nullptr)
    {
        display->onEdited = [this] { block.presetName.clear(); done(); };
        addAndMakeVisible (*display);
    }
    inMeter = std::make_unique<TrimMeter> ("IN", -24.0f, 24.0f);
    outMeter = std::make_unique<TrimMeter> ("OUT", -24.0f, 24.0f);
    inMeter->getTrim = [this] { return block.inTrimDb.load(); };
    inMeter->setTrim = [this] (float db) { block.inTrimDb = db; done(); };
    outMeter->getTrim = [this] { return block.outTrimDb.load(); };
    outMeter->setTrim = [this] (float db) { block.outTrimDb = db; done(); };
    inMeter->setTooltip ("Level in: drag the handle to trim it (double-click: 0 dB)");
    outMeter->setTooltip ("Level out: drag the handle to trim it (double-click: 0 dB)");
    range = std::make_unique<RangeStrip> (RangeStrip::Of { b.rangeOn, b.rangeLo, b.rangeHi, b.rangePart, b.rangeOnly }, colour); range->begin = [this] { begin(); }; range->edited = [this] { done(); };
    if (display != nullptr) { display->wantSpectrum (true); range->level = [this] (float p) { return display->inputDb (p); }; }
    addAndMakeVisible (*range);
    if (auto* h2 = dynamic_cast<HoldBlock*> (&b)) { holdSwitch = std::make_unique<HoldSwitch> (*h2, colour); holdSwitch->changed = [this] { done(); }; addAndMakeVisible (*holdSwitch); }
    addAndMakeVisible (*inMeter);
    addAndMakeVisible (*outMeter);

    diceBtn.onClick = [this]
    {
        if (host.isLocked ? host.isLocked() : block.locked.load()) return;
        begin();
        if (host.roll) host.roll();
        else { juce::Random rng; rollKeepingPitch (block, rng); }
        done();
        build();
    };
    lockBtn.setClickingTogglesState (false);
    lockBtn.onClick = [this]
    {
        const bool now = ! (host.isLocked ? host.isLocked() : block.locked.load());
        if (host.setLocked) host.setLocked (now); else block.locked = now;
        if (host.edited) host.edited();
        timerCallback();
    };
    closeBtn.onClick = [this] { if (host.onRemove) juce::MessageManager::callAsync ([cb = host.onRemove] { cb(); }); };
    collapseBtn.onClick = [this] { setFolded (! compact); };
    addAndMakeVisible (diceBtn);
    addAndMakeVisible (lockBtn);
    addAndMakeVisible (collapseBtn);
    addChildComponent (closeBtn);
    closeBtn.setVisible (host.onRemove != nullptr);

    presets.setTooltip ("Presets: starting points" + juce::String (host.engine != nullptr ? ", yours, and Save" : ""));
    presets.onChange = [this]
    {
        if (syncing) return;
        const int r = presets.getSelectedId();
        const auto& f = factoryPresets (block.getType());
        if (r == 1)
        {
            begin();
            for (int i = 0; i < block.numParams(); ++i)
                if (block.getSpecs()[(size_t) i].id != "capture") block.set (i, block.getSpecs()[(size_t) i].def);
            block.presetName.clear();
            block.mixPct = 100.0f;
            done();
        }
        else if (r >= 100 && r - 100 < (int) f.size())
        {
            begin();
            applyFactoryPreset (block, f[(size_t) (r - 100)]);
            block.presetName = f[(size_t) (r - 100)].name;
            done();
        }
        else if (r >= 1000 && host.engine != nullptr && r - 1000 < userFiles.size())
        {
            const auto file = userFiles[r - 1000];
            const auto id = block.id;
            auto* eng = host.engine;
            juce::MessageManager::callAsync ([eng, id, file] { if (auto* n = eng->loadBlockPreset (id, file)) n->presetName = file.getFileNameWithoutExtension(); });
            return;
        }
        else if (r == 2 && host.engine != nullptr)
        {
            auto* w = new juce::AlertWindow ("Save preset", "Name this " + block.getName() + " setting", juce::MessageBoxIconType::NoIcon, this);
            w->addTextEditor ("name", block.presetName, "Name");
            w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
            w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            juce::Component::SafePointer<EffectPanel> safe (this);
            w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int res)
            {
                const auto name = w->getTextEditorContents ("name").trim();
                if (safe == nullptr || res != 1 || name.isEmpty()) return;
                if (safe->host.engine->saveBlockPreset (safe->block, name)) { safe->block.presetName = name; safe->buildPresets(); }
            }), true);
        }
        buildPresets();
        build();
    };
    addAndMakeVisible (presets);

    model.setTooltip ("Model: the kind of unit it behaves like");
    model.onChange = [this]
    {
        if (syncing || modelParam < 0) return;
        begin();
        block.set (modelParam, (float) (model.getSelectedId() - 1));
        block.onChoiceChanged (modelParam);
        if (block.hasModels()) block.applyModelStock();
        block.presetName.clear();
        done();
        build();
    };
    addChildComponent (model);

    build();
    if (block.panelFolded) setFolded (true);
    startTimerHz (20);
}

EffectPanel::~EffectPanel()
{
    stopTimer();
}

void EffectPanel::setFolded (bool f)
{
    compact = f;
    block.panelFolded = f;
    if (display != nullptr) display->setVisible (! compact);
    inMeter->setHorizontal (compact);
    outMeter->setHorizontal (compact);
    collapseBtn.setTooltip (compact ? "Unfold: the display and meters back" : "Fold the effect down to its controls");
    resized();
    repaint();
    if (host.relayout) juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<EffectPanel> (this)] { if (safe != nullptr && safe->host.relayout) safe->host.relayout(); });
}

int EffectPanel::heightFor (int width) const
{
    if (! compact)
    {
        // a narrow panel with many controls wraps them onto more lines: tall enough for its deck at this width
        // and a display above it (the deck sits beside the 86-wide meters, inside an 18 / 14 margin)
        // (steps are drawn on, so they get more room)
        const int need = 1 + 44 + 14 + (block.getVisual() == Visual::Steps ? 200 : 120) + 10 + (hasRange() ? 44 : 0) + deckHeightFor (width - 2 - 86 - 36) + 14 + 1;
        return juce::jmax (preferredHeight(), need);
    }
    // the header, the meters' strip, then the deck's rows (as many as its controls need at this width)
    const int inner = width - 2 - 36;
    int knobs = 0, sws = 0, tgs = 0, w = 0;
    for (auto* f : faders) { ++knobs; w += (f->big ? Fader::itemWidth (true) + 48 : Fader::itemWidth (false)) + 12; }
    for (auto* c : switches)
    {
        if ((bool) c->getProperties()["toggle"]) { ++tgs; continue; }
        ++sws;
        w += juce::jmax ((int) c->getProperties().getWithDefault ("prefW", 60), 60) + 12;
    }
    juce::ignoreUnused (knobs, sws);
    const int rows = w > inner ? 2 : 1;
    const int tgH = tgs * 24 + 14;
    const int deckH = rows * 86 + (rows - 1) * 8 + juce::jmax (0, tgH - 86) + (pageTabs != nullptr ? 34 : 0);
    return 44 + 12 + 24 + 8 + deckH + 14;
}

int EffectPanel::deckHeightFor (int W) const
{
    // as layoutBody packs it: the pedal's knobs | Mix | the rest on the first line, what doesn't fit on more
    std::vector<int> left, right;
    int mixW = 0, tgs = 0, tgW = 0;
    for (auto* f : faders)
    {
        const auto role = f->getProperties()["role"].toString();
        if (role == "mix") mixW = Fader::itemWidth (true) + 48;
        else if (role == "basic") left.push_back (Fader::itemWidth (false));
        else right.push_back (Fader::itemWidth (false));
    }
    for (auto* c : switches)
    {
        const int pw = (int) c->getProperties().getWithDefault ("prefW", 0);
        if ((bool) c->getProperties()["toggle"]) { ++tgs; tgW = juce::jmax (tgW, pw > 0 ? pw : c->getWidth()); }
        else right.push_back (juce::jmax (pw > 0 ? pw : c->getWidth(), 60));
    }
    if (tgs > 0) right.push_back (tgW + 20);
    const int gap = 12;
    auto widthOf = [gap] (const std::vector<int>& v) { int w = 0; for (int x : v) w += x + gap; return juce::jmax (0, w - gap); };
    std::vector<int> overflow;
    while (! right.empty() && widthOf (left) + mixW + widthOf (right) + 2 * gap > W) { overflow.insert (overflow.begin(), right.back()); right.pop_back(); }
    int rows = 1, used = -1;
    for (int w : overflow)
    {
        if (used < 0 || used + gap + w > W - 2 * gap) { ++rows; used = w; }
        else used += gap + w;
    }
    const int tgH = tgs * 24 + 14;
    return rows * 86 + (rows - 1) * 8 + juce::jmax (0, tgH - 86) + (pageTabs != nullptr ? 34 : 0);
}

bool EffectPanel::on() const { return host.isOn ? host.isOn() : ! block.bypassed.load(); }
void EffectPanel::begin() { if (host.beginEdit) host.beginEdit(); }
void EffectPanel::done()
{
    block.touched();
    if (host.edited) host.edited();
    repaint();
}

juce::String EffectPanel::signature() const
{
    juce::String s;
    for (int i : block.panelOrder()) s << block.getParamName (i) << ";";
    s << "|" << block.numParams() << "|" << (modelParam >= 0 ? block.getChoice (modelParam) : -1);
    return s;
}

juce::String EffectPanel::displayTitle() const
{
    switch (block.getCategory())
    {
        case Category::Dynamics:   return "Transfer curve";
        case Category::Drive:      return "Saturation curve";
        case Category::Modulation: return "Modulation wave";
        case Category::Delay:      return "Echo timeline";
        case Category::Reverb:     return "Decay";
        case Category::Filter:
        case Category::Eq:         return "Response";
        default:                   return "Live view";
    }
}

juce::String EffectPanel::controlsTitle() const
{
    switch (block.getCategory())
    {
        case Category::Dynamics:   return "Dynamics";
        case Category::Drive:      return "Drive & tone";
        case Category::Modulation: return "Wave & character";
        case Category::Delay:      return "Echo & feedback";
        case Category::Reverb:     return "Space & decay";
        case Category::Filter:
        case Category::Eq:         return "Tone & character";
        default:                   return "Controls";
    }
}

void EffectPanel::buildPresets()
{
    const juce::ScopedValueSetter<bool> sv (syncing, true);
    presets.clear (juce::dontSendNotification);
    presets.addItem ("Init (defaults)", 1);
    factoryIds.clear();
    const auto& f = factoryPresets (block.getType());
    if (! f.empty())
    {
        presets.addSectionHeading ("Starting points");
        for (size_t i = 0; i < f.size(); ++i) presets.addItem (f[i].name, 100 + (int) i);
    }
    userFiles.clear();
    if (host.engine != nullptr)
    {
        userFiles = host.engine->getBlockPresets (block);
        presets.addSectionHeading ("Yours");
        for (int i = 0; i < userFiles.size(); ++i) presets.addItem (userFiles[i].getFileNameWithoutExtension(), 1000 + i);
        presets.addSeparator();
        presets.addItem ("Save preset...", 2);
    }
    presets.setText (block.presetName.isNotEmpty() ? block.presetName : juce::String ("Default"), juce::dontSendNotification);
}

void EffectPanel::build()
{
    built = signature();
    faders.clear();
    pad.reset();
    switches.clear();
    switchLabels.clear();
    pageTabs.reset();

    modelParam = block.getModelParam() >= 0 ? block.getModelParam() : block.indexOf ("model");
    if (modelParam >= 0 && ! block.getSpecs()[(size_t) modelParam].isChoice()) modelParam = -1;
    {
        const juce::ScopedValueSetter<bool> sv (syncing, true);
        model.clear (juce::dontSendNotification);
        if (modelParam >= 0)
        {
            const auto names = block.getChoiceNames (modelParam);
            for (int i = 0; i < names.size(); ++i) model.addItem (names[i], i + 1);
            model.setSelectedId (block.getChoice (modelParam) + 1, juce::dontSendNotification);
        }
        model.setVisible (modelParam >= 0);
    }
    buildPresets();

    // what to show: the panel's own order (a model hides what the real unit doesn't have)
    std::vector<int> order = block.panelOrder();
    if (order.empty()) for (int i = 0; i < block.numParams(); ++i) order.push_back (i);
    std::vector<int> cont, choice, toggle;
    int mixParam = -1;
    for (int i : order)
    {
        if (i == modelParam || ! juce::isPositiveAndBelow (i, block.numParams())) continue;
        const auto& s = block.getSpecs()[(size_t) i];
        if (s.id == "capture" || (holdSwitch != nullptr && i == HoldBlock::pOn)) continue;
        if (s.id == "page" && s.isChoice())
        {
            // pages (an amp's Basic / Preamp / Power...): a row of tabs over the deck
            auto tabs = std::make_unique<Pills>();
            tabs->names = block.getChoiceNames (i);
            tabs->colour = colour;
            tabs->fill = true;
            tabs->selected = [this, i] { return block.getChoice (i); };
            tabs->pick = [this, i] (int k)
            {
                block.set (i, (float) k);
                // another page has other controls: rebuilt, and the host lays the panels out again (its height changes)
                juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<EffectPanel> (this)]
                {
                    if (safe == nullptr) return;
                    safe->build();
                    if (safe != nullptr && safe->host.relayout) safe->host.relayout();
                });
            };
            tabs->setTooltip ("Pages: the amp's parts, a page at a time");
            addAndMakeVisible (*tabs);
            pageTabs = std::move (tabs);
            continue;
        }
        if (s.id.equalsIgnoreCase ("mix") && ! s.isChoice() && ! s.toggle) { mixParam = i; continue; }
        if (s.toggle) toggle.push_back (i);
        else if (s.isChoice()) choice.push_back (i);
        else cont.push_back (i);
    }

    auto paramFader = [this] (int i)
    {
        auto* f = faders.add (new Fader());
        f->name = block.getParamName (i);
        f->colour = colour;
        const auto& s = block.getSpecs()[(size_t) i];
        f->getP = [this, i] { return block.getSpecs()[(size_t) i].toProportion (block.getBase (i)); };
        f->getLiveP = [this, i] { return block.getSpecs()[(size_t) i].toProportion (block.get (i)); };
        f->setP = [this, i] (float p) { block.set (i, block.getSpecs()[(size_t) i].fromProportion (p)); block.presetName.clear(); done(); };
        f->valueText = [this, i] { return block.formatValue (i); };
        f->begin = [this] { begin(); };
        f->end = [] {};
        f->reset = [this, i] { block.set (i, block.getSpecs()[(size_t) i].def); done(); };
        f->rightClick = [this, i, f] { if (host.paramMenu) host.paramMenu (i, f); };
        f->setTooltip (s.name + ": drag (Shift: fine), double-click for its default" + juce::String (host.paramMenu ? ", right-click to learn or modulate" : ""));
        addAndMakeVisible (f);
        return f;
    };

    // Mix: the big knob in the middle, the block's own or the panel's dry / wet (not on a meter: it doesn't change the sound)
    // (a block with pages has Mix on its first page only)
    const int pageParam = block.indexOf ("page");
    const bool meterOnly = block.getType() == NodeType::Analyzer || block.getType() == NodeType::Tuner
                        || (pageTabs != nullptr && pageParam >= 0 && block.getChoice (pageParam) != 0);
    if (mixParam >= 0) { auto* f = paramFader (mixParam); f->name = block.getSpecs()[(size_t) mixParam].name; f->big = true; f->getProperties().set ("role", "mix"); }
    else if (! meterOnly)
    {
        auto* f = faders.add (new Fader());
        f->big = true;
        f->getProperties().set ("role", "mix");
        f->name = "Mix";
        f->colour = colour;
        f->getP = [this] { return block.mixPct.load() * 0.01f; };
        f->setP = [this] (float p) { block.mixPct = p * 100.0f; done(); };
        f->valueText = [this] { return juce::String (juce::roundToInt (block.mixPct.load())) + " %"; };
        f->begin = [this] { begin(); };
        f->reset = [this] { block.mixPct = 100.0f; done(); };
        f->setTooltip ("Mix: the dry sound against the effect (double-click: 100 %)");
        addAndMakeVisible (f);
    }

    // the pair that belongs on a pad
    static const std::vector<std::pair<const char*, const char*>> pairs {
        { "rate", "depth" }, { "speed", "depth" }, { "time", "feedback" }, { "size", "decay" }, { "decay", "damping" }, { "decay", "tone" },
        { "cutoff", "res" }, { "cutoff", "resonance" }, { "freq", "q" }, { "centre", "feedback" }, { "manual", "feedback" },
        { "threshold", "ratio" }, { "drive", "tone" }, { "gain", "tone" }, { "fuzz", "tone" }, { "low", "high" }, { "attack", "release" }
    };
    int px = -1, py = -1;
    if (false)
        for (auto& [a, b] : pairs)
        {
            int ia = -1, ib = -1;
            for (int i : cont) { const auto& id = block.getSpecs()[(size_t) i].id; if (id.equalsIgnoreCase (a)) ia = i; if (id.equalsIgnoreCase (b)) ib = i; }
            if (ia >= 0 && ib >= 0) { px = ia; py = ib; break; }
        }
    // the pedal's own knobs (the ones on its card) on the left of Mix, the rest on the right
    const auto face = cardKnobs (block, 4);
    for (int i : face)
        if (std::find (cont.begin(), cont.end(), i) != cont.end()) paramFader (i)->getProperties().set ("role", "basic");
    for (int i : cont)
        if (std::find (face.begin(), face.end(), i) == face.end()) paramFader (i)->getProperties().set ("role", "adv");
    if (px >= 0)
    {
        pad = std::make_unique<XYPad>();
        pad->xName = block.getParamName (px);
        pad->yName = block.getParamName (py);
        pad->colour = colour;
        pad->getX = [this, px] { return block.getSpecs()[(size_t) px].toProportion (block.getBase (px)); };
        pad->getY = [this, py] { return block.getSpecs()[(size_t) py].toProportion (block.getBase (py)); };
        pad->set = [this, px, py] (float x, float y)
        {
            block.set (px, block.getSpecs()[(size_t) px].fromProportion (x));
            block.set (py, block.getSpecs()[(size_t) py].fromProportion (y));
            block.presetName.clear();
            done();
        };
        pad->valueText = [this, px, py] { return block.formatValue (px) + "  /  " + block.formatValue (py); };
        pad->begin = [this] { begin(); };
        pad->setTooltip ("Drag: " + pad->xName + " left / right, " + pad->yName + " down / up");
        addAndMakeVisible (*pad);
    }

    // who it hears
    tracks = nullptr; tracksFor = {};
    if (block.hears() != nullptr)
    {
        auto* l = switchLabels.add (new juce::Label ({}, "HAUNTED BY")); l->setFont (font (9.5f, true)); l->setColour (juce::Label::textColourId, muted); addAndMakeVisible (l);
        tracks = new juce::ComboBox(); switches.add (tracks); tracks->getProperties().set ("param", -1); tracks->getProperties().set ("label", switchLabels.size() - 1); tracks->getProperties().set ("prefW", 170); tracks->setSize (170, 24); tracks->setTooltip ("The track that speaks through this one: a voice, a kit, another guitar"); tracks->setTextWhenNothingSelected ("Choose a track");
        tracks->onChange = [this] { if (syncing || block.hears() == nullptr) return; const int i = tracks->getSelectedId() - 2; begin(); block.hears()->listenTo (i >= 0 && i < (int) trackRefs.size() ? trackRefs[(size_t) i] : juce::String()); if (auto* g = dynamic_cast<GhostBlock*> (&block)) g->look(); done(); };
        addAndMakeVisible (tracks); fillTracks();
    }

    // switches: a few options as buttons, many as a drop-down, on / off as a lit button
    for (int i : choice)
    {
        const auto names = block.getChoiceNames (i);
        auto* l = switchLabels.add (new juce::Label ({}, block.getParamName (i).toUpperCase()));
        l->setFont (font (9.5f, true));
        l->setColour (juce::Label::textColourId, muted);
        addAndMakeVisible (l);
        int longest = 0;
        for (auto& n : names) longest = juce::jmax (longest, n.length());
        if (names.size() <= 5 && longest <= 10)
        {
            auto* row = new Pills();
            switches.add (row);
            row->getProperties().set ("param", i);
            row->getProperties().set ("label", switchLabels.size() - 1);
            row->names = names;
            row->colour = colour;
            row->selected = [this, i] { return block.getChoice (i); };
            row->pick = [this, i] (int k) { begin(); block.set (i, (float) k); block.onChoiceChanged (i); block.presetName.clear(); done(); juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<EffectPanel> (this)] { if (safe != nullptr) safe->build(); }); };
            row->setSize (row->preferredWidth(), 24);
            row->getProperties().set ("prefW", row->preferredWidth());
            addAndMakeVisible (row);
        }
        else
        {
            auto* c = new juce::ComboBox();
            c->getProperties().set ("param", i);
            c->getProperties().set ("label", switchLabels.size() - 1);
            for (int k = 0; k < names.size(); ++k) c->addItem (names[k], k + 1);
            c->setSelectedId (block.getChoice (i) + 1, juce::dontSendNotification);
            c->onChange = [this, i, c] { begin(); block.set (i, (float) (c->getSelectedId() - 1)); block.onChoiceChanged (i); block.presetName.clear(); done(); juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<EffectPanel> (this)] { if (safe != nullptr) safe->build(); }); };
            c->setSize (150, 24);
            c->getProperties().set ("prefW", 150);
            switches.add (c);
            addAndMakeVisible (c);
        }
    }
    for (int i : toggle)
    {
        auto* b = new ToggleRow();
        b->getProperties().set ("param", i);
        b->getProperties().set ("label", -1);
        b->getProperties().set ("toggle", true);
        b->name = block.getParamName (i);
        b->colour = colour;
        b->isOn = [this, i] { return block.getBase (i) > 0.5f; };
        b->flip = [this, i] { begin(); block.set (i, block.getBase (i) > 0.5f ? 0.0f : 1.0f); block.presetName.clear(); done(); };
        b->setSize (ToggleRow::preferredWidth (b->name), 20);
        b->getProperties().set ("prefW", ToggleRow::preferredWidth (b->name));
        switches.add (b);
        addAndMakeVisible (b);
    }
    resized();
    repaint();
}

void EffectPanel::refresh()
{
    const juce::ScopedValueSetter<bool> sv (syncing, true);
    if (modelParam >= 0) model.setSelectedId (block.getChoice (modelParam) + 1, juce::dontSendNotification);
    for (auto* s : switches)
    {
        const int i = (int) s->getProperties()["param"];
        if (! juce::isPositiveAndBelow (i, block.numParams())) continue;
        if (auto* c = dynamic_cast<juce::ComboBox*> (s)) c->setSelectedId (block.getChoice (i) + 1, juce::dontSendNotification);
        else s->repaint();
    }
    presets.setText (block.presetName.isNotEmpty() ? block.presetName : juce::String ("Default"), juce::dontSendNotification);
    repaint();
}

void EffectPanel::timerCallback()
{
    if (signature() != built) { build(); return; }
    inMeter->setLevel (block.peakIn.exchange (0.0f));
    outMeter->setLevel (block.peakOut.exchange (0.0f));
    const bool locked = host.isLocked ? host.isLocked() : block.locked.load();
    lockBtn.setIcon (locked ? Icon::Lock : Icon::Unlock);
    lockBtn.setHighlighted (locked);
    diceBtn.setEnabled (! locked);
    for (auto* f : faders) f->repaint();
    if (pad != nullptr) pad->repaint();
    static int tick = 0;
    if (++tick % 10 == 0) { refresh(); fillTracks(); }
    repaint (titleBar.withWidth (40));
    repaint (autoR.expanded (2));
}

//==============================================================================
void EffectPanel::resized()
{
    auto r = getLocalBounds().reduced (1);
    // the header: light, name, kind | PRESET, MODEL | dice, lock, fold (, close)
    titleBar = r.removeFromTop (44);
    toolBar = {};
    {
        auto t = titleBar.reduced (16, 0);
        if (host.onRemove) { closeBtn.setBounds (t.removeFromRight (28).withSizeKeepingCentre (28, 28)); t.removeFromRight (4); }
        collapseBtn.setBounds (t.removeFromRight (28).withSizeKeepingCentre (28, 28));
        t.removeFromRight (6);
        lockBtn.setBounds (t.removeFromRight (28).withSizeKeepingCentre (28, 28));
        t.removeFromRight (6);
        diceBtn.setBounds (t.removeFromRight (28).withSizeKeepingCentre (28, 28));
        t.removeFromRight (18);
        // name and kind on the left
        const int nameW = juce::jmin (260, juce::GlyphArrangement::getStringWidthInt (theme::display (14.0f, 0.2f), block.getName().toUpperCase())
                                           + juce::GlyphArrangement::getStringWidthInt (font (10.0f, true), categoryName (block.getCategory()).toUpperCase()) + 60);
        powerR = t.removeFromLeft (20);
        tagR = t.removeFromLeft (nameW);
        gripR = titleBar.withRight (tagR.getRight());
        t.removeFromLeft (12);
        // the combos, centred in what's left
        const int pw = juce::jmin (170, juce::jmax (110, t.getWidth() / 2 - 60)), mw = modelParam >= 0 ? juce::jmin (150, juce::jmax (100, t.getWidth() / 2 - 60)) : 0;
        const int total = 48 + pw + (modelParam >= 0 ? 14 + 44 + mw : 0);
        auto mid = t.withSizeKeepingCentre (juce::jmin (t.getWidth(), total), 26);
        presetLabelR = mid.removeFromLeft (48);
        presets.setBounds (mid.removeFromLeft (pw));
        if (modelParam >= 0)
        {
            mid.removeFromLeft (14);
            modelLabelR = mid.removeFromLeft (44);
            model.setBounds (mid.removeFromLeft (mw));
        }
    }
    if (compact)
    {
        // folded: the meters lie down in a strip across the top, the controls under them
        stripR = {};
        auto strip = r.removeFromTop (12 + 24 + 8).reduced (18, 0).withTrimmedTop (12).withTrimmedBottom (8);
        autoR = strip.removeFromRight (62).withSizeKeepingCentre (62, 22);
        strip.removeFromRight (14);
        const int mw = (strip.getWidth() - 20) / 2;
        inMeter->setBounds (strip.removeFromLeft (mw));
        strip.removeFromLeft (20);
        outMeter->setBounds (strip.removeFromLeft (mw));
        r.reduce (18, 0);
        r.removeFromBottom (14);
        rightArea = r;
        leftArea = {};
        layoutBody (r);
        return;
    }
    // the IN / OUT strip down the left
    stripR = r.removeFromLeft (86);
    {
        auto st = stripR.reduced (10, 14);
        autoR = st.removeFromBottom (24).withSizeKeepingCentre (62, 22);
        st.removeFromBottom (10);
        auto pair = st.withSizeKeepingCentre (26 * 2 + 14, st.getHeight());
        inMeter->setBounds (pair.removeFromLeft (26));
        pair.removeFromLeft (14);
        outMeter->setBounds (pair.removeFromLeft (26));
    }
    // the work area: the display on top, the deck of controls under it
    r.reduce (18, 14);
    rightArea = r;
    leftArea = {};
    layoutBody (r);
}

void EffectPanel::layoutBody (juce::Rectangle<int> r)
{
    // the items, in order: the pedal's knobs | Mix | the rest (knobs, then switches, then a box of toggles)
    std::vector<Fader*> basic, adv;
    Fader* mix = nullptr;
    for (auto* f : faders)
    {
        const auto role = f->getProperties()["role"].toString();
        if (role == "mix") mix = f; else if (role == "basic") basic.push_back (f); else adv.push_back (f);
    }
    std::vector<juce::Component*> sw, tg;
    for (auto* c : switches) ((bool) c->getProperties()["toggle"] ? tg : sw).push_back (c);
    auto prefW = [] (juce::Component* c) { const int p = (int) c->getProperties().getWithDefault ("prefW", 0); return p > 0 ? p : c->getWidth(); };

    struct Item { juce::Component* c = nullptr; int w = 0; int kind = 0; };   // 0 knob, 1 switch (+ label under), 2 toggle box
    if (mix != nullptr) mix->big = true;
    std::vector<Item> left, right;
    for (auto* f : basic) left.push_back ({ f, Fader::itemWidth (false), 0 });
    for (auto* f : adv) right.push_back ({ f, Fader::itemWidth (false), 0 });
    for (auto* c : sw) right.push_back ({ c, juce::jmax (prefW (c), 60), 1 });
    int tgW = 0;
    for (auto* c : tg) tgW = juce::jmax (tgW, prefW (c));
    if (! tg.empty()) right.push_back ({ nullptr, tgW + 20, 2 });

    const int rowH = 86, gap = 12;
    const int mixW = mix != nullptr ? Fader::itemWidth (true) + 48 : 0;   // with room for its dividers
    auto widthOf = [&] (const std::vector<Item>& v) { int w = 0; for (auto& it : v) w += it.w + gap; return juce::jmax (0, w - gap); };
    // what doesn't fit on the deck's line wraps to further lines, as many as it takes
    std::vector<Item> overflow;
    while (! right.empty() && widthOf (left) + mixW + widthOf (right) + 2 * gap > r.getWidth())
    {
        overflow.insert (overflow.begin(), right.back());
        right.pop_back();
    }
    std::vector<std::vector<Item>> lines;
    for (auto& it : overflow)
    {
        if (lines.empty() || widthOf (lines.back()) + gap + it.w > r.getWidth() - 2 * gap) lines.emplace_back();
        lines.back().push_back (it);
    }
    // the range, along the bottom of the display
    const bool ranged = hasRange(); range->setVisible (ranged); const int rangeH = ranged ? 44 : 0;
    const int rows = 1 + (int) lines.size();
    const int tgH = (int) tg.size() * 24 + 14;
    const int tabsH = pageTabs != nullptr ? 34 : 0;
    const int deckH = rows * rowH + (rows - 1) * 8 + juce::jmax (0, tgH - rowH) + tabsH;

    // the display is the star: when the deck would squash it (two rows of controls, or a meter like the Analyzer),
    // the controls go into a column beside it instead, and the display keeps the full height
    {
        const bool meter = block.getType() == NodeType::Analyzer || block.getType() == NodeType::Tuner;
        const int displayH = r.getHeight() - deckH - 10 - rangeH;
        if (display != nullptr && ! compact && r.getWidth() >= 520 && (meter || displayH < r.getHeight() * 55 / 100))
        {
            std::vector<Fader*> knobs;
            if (mix != nullptr) knobs.push_back (mix);
            for (auto* f : basic) knobs.push_back (f);
            for (auto* f : adv) knobs.push_back (f);
            for (int colW = 240; colW <= juce::jmin (440, r.getWidth() * 48 / 100); colW += 40)
            {
                const int cellW = 68, cellH = 78;
                const int perRow = juce::jmax (1, (colW - 8) / cellW);
                const int knobRows = ((int) knobs.size() + perRow - 1) / perRow;
                const int tgRows = ((int) tg.size() + 1) / 2;
                const int need = tabsH + knobRows * cellH + (int) sw.size() * 30 + tgRows * 24 + (tg.empty() ? 0 : 10);
                if (need > r.getHeight() && colW + 40 <= juce::jmin (440, r.getWidth() * 48 / 100)) continue;
                if (need > r.getHeight() + 20) break;   // it doesn't fit even wide: the deck below, as usual
                auto col = r.removeFromRight (colW);
                r.removeFromRight (14);
                if (ranged) { range->setBounds (r.removeFromBottom (34)); r.removeFromBottom (10); }
                if (holdSwitch != nullptr) { holdSwitch->setVisible (true); holdSwitch->setBounds (r.removeFromRight (136)); r.removeFromRight (12); }
                display->setBounds (r);
                deckR = col;
                mixZone = {};
                toggleBox = {};
                if (pageTabs != nullptr) pageTabs->setBounds (col.removeFromTop (tabsH).withTrimmedBottom (8));
                // the knobs in a grid, Mix first
                auto grid = col.removeFromTop (knobRows * cellH);
                for (size_t k = 0; k < knobs.size(); ++k)
                {
                    const int row = (int) k / perRow, c = (int) k % perRow;
                    const int inRow = juce::jmin (perRow, (int) knobs.size() - row * perRow);
                    const int x0 = grid.getX() + (grid.getWidth() - inRow * cellW) / 2;
                    knobs[k]->big = false;
                    knobs[k]->setBounds (x0 + c * cellW, grid.getY() + row * cellH, cellW, cellH);
                }
                // the switches: a name on the left, the control on the right
                for (auto* c : sw)
                {
                    auto line = col.removeFromTop (30).withTrimmedBottom (4);
                    const int li = (int) c->getProperties().getWithDefault ("label", -1);
                    if (juce::isPositiveAndBelow (li, switchLabels.size()))
                    {
                        switchLabels[li]->setJustificationType (juce::Justification::centredLeft);
                        switchLabels[li]->setBounds (line.removeFromLeft (juce::jmin (96, line.getWidth() / 3)));
                    }
                    c->setBounds (line.withSizeKeepingCentre (juce::jmin (line.getWidth(), juce::jmax (prefW (c), 120)), dynamic_cast<juce::ComboBox*> (c) != nullptr ? 26 : 24)
                                      .withX (line.getRight() - juce::jmin (line.getWidth(), juce::jmax (prefW (c), 120))));
                }
                // the toggles, two to a line, in their little box
                if (! tg.empty())
                {
                    col.removeFromTop (4);
                    toggleBox = col.removeFromTop (tgRows * 24 + 6);
                    auto in = toggleBox.reduced (8, 3);
                    for (size_t k = 0; k < tg.size(); ++k)
                    {
                        auto line = juce::Rectangle<int> (in.getX(), in.getY() + (int) (k / 2) * 24, in.getWidth(), 22);
                        tg[k]->setBounds (k % 2 == 0 ? line.removeFromLeft (line.getWidth() / 2 - 6) : line.removeFromRight (line.getWidth() / 2 - 6));
                    }
                }
                return;
            }
        }
    }
    deckR = r.removeFromBottom (juce::jmin (r.getHeight(), deckH));
    if (ranged) { r.removeFromBottom (10); range->setBounds (r.removeFromBottom (34)); }
    if (holdSwitch != nullptr)
    {
        // beside the display; folded away with it, the pedal and the key still press it
        holdSwitch->setVisible (! compact); auto d = r.withTrimmedBottom (10); if (! compact) { holdSwitch->setBounds (d.removeFromRight (136)); r.removeFromRight (148); }
    }
    if (display != nullptr) display->setBounds (compact ? juce::Rectangle<int>() : r.withTrimmedBottom (10));
    if (display == nullptr || compact) deckR = deckR.withY (rightArea.getY()).withHeight (deckR.getHeight());
    if (pageTabs != nullptr) pageTabs->setBounds (deckR.removeFromTop (tabsH).withTrimmedBottom (8).reduced (4, 0));

    toggleBox = {};
    auto place = [&] (const std::vector<Item>& items, juce::Rectangle<int> zone)
    {
        // spread evenly across the zone
        const int used = widthOf (items);
        const int spare = juce::jmax (0, zone.getWidth() - used);
        const int pad = items.empty() ? 0 : spare / (int) (items.size() + 1);
        int x = zone.getX() + pad;
        for (auto& it : items)
        {
            auto cell = juce::Rectangle<int> (x, zone.getY(), it.w, zone.getHeight());
            if (it.kind == 0) it.c->setBounds (cell.withSizeKeepingCentre (it.w, juce::jmin (rowH, cell.getHeight())));
            else if (it.kind == 1)
            {
                // the switch, its name under it
                auto box = cell.withSizeKeepingCentre (it.w, 24 + 6 + 14);
                it.c->setBounds (box.removeFromTop (dynamic_cast<juce::ComboBox*> (it.c) != nullptr ? 26 : 24));
                const int li = (int) it.c->getProperties().getWithDefault ("label", -1);
                if (juce::isPositiveAndBelow (li, switchLabels.size()))
                {
                    switchLabels[li]->setJustificationType (juce::Justification::centred);
                    switchLabels[li]->setBounds (box.withTrimmedTop (4));
                }
            }
            else
            {
                toggleBox = cell.withSizeKeepingCentre (it.w, tgH);
                auto in = toggleBox.reduced (10, 7);
                for (auto* c : tg) { c->setBounds (in.removeFromTop (20)); in.removeFromTop (4); }
            }
            x += it.w + gap + pad;
        }
    };
    auto line = deckR.removeFromTop (juce::jmax (rowH, juce::jmin (deckR.getHeight(), tgH)));
    const int leftW = (line.getWidth() - mixW) / 2;
    auto lz = line.removeFromLeft (juce::jmax (widthOf (left), leftW - (widthOf (right) > leftW ? (widthOf (right) - leftW) : 0)));
    mixZone = line.removeFromLeft (mixW);
    if (mix != nullptr) mix->setBounds (mixZone.withSizeKeepingCentre (Fader::itemWidth (true), juce::jmin (line.getHeight(), 104)));
    place (left, lz);
    place (right, line);
    for (auto& l : lines)
    {
        deckR.removeFromTop (8);
        place (l, deckR.removeFromTop (rowH));
    }
}

void EffectPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xff16181c));
    g.fillRoundedRectangle (r, 12.0f);
    const bool isOn = on();
    // the header
    {
        auto hb = titleBar.toFloat();
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip;
            clip.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), hb.getBottom() - r.getY(), 12.0f, 12.0f, true, true, false, false);
            g.reduceClipRegion (clip);
            g.setColour (juce::Colour (0xff1a1c22));
            g.fillRect (hb);
        }
        g.setColour (juce::Colour (0xff262930));
        g.drawHorizontalLine (titleBar.getBottom(), r.getX(), r.getRight());
        // the light: on / off (click it)
        const auto led = juce::Rectangle<float> (12.0f, 12.0f).withCentre (powerR.toFloat().getCentre());
        if (isOn)
        {
            g.setColour (colour.withAlpha (0.22f)); g.fillEllipse (led.expanded (6.0f));
            g.setColour (colour.withAlpha (0.45f)); g.fillEllipse (led.expanded (2.5f));
            juce::ColourGradient lg (juce::Colours::white.interpolatedWith (colour, 0.25f), led.getX() + 4.0f, led.getY() + 4.0f, colour.darker (0.6f), led.getRight(), led.getBottom(), true);
            lg.addColour (0.55, colour);
            g.setGradientFill (lg);
        }
        else g.setColour (juce::Colour (0xff2a2d36));
        g.fillEllipse (led);
        // the name and its kind
        auto t = tagR.toFloat().withTrimmedLeft (8.0f);
        g.setColour (isOn ? juce::Colour (0xfff3f4f6) : muted);
        g.setFont (theme::display (14.0f, 0.2f));
        const auto nm = block.panelTitle().toUpperCase();
        const float nw = (float) juce::GlyphArrangement::getStringWidthInt (theme::display (14.0f, 0.2f), nm);
        g.drawText (nm, t, juce::Justification::centredLeft, true);
        g.setColour (juce::Colour (0xff6d7382));
        g.setFont (font (10.0f, true));
        g.drawText (categoryName (block.getCategory()).toUpperCase(), t.withTrimmedLeft (nw + 12.0f), juce::Justification::centredLeft, true);
        // the combos' names
        g.setColour (juce::Colour (0xff686e7d));
        g.setFont (font (9.0f, true));
        g.drawText ("PRESET", presetLabelR, juce::Justification::centredLeft, false);
        if (modelParam >= 0) g.drawText ("MODEL", modelLabelR, juce::Justification::centredLeft, false);
    }
    // the IN / OUT strip (folded: they lie in a strip under the header)
    if (! stripR.isEmpty())
    {
        auto st = stripR.toFloat();
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (r.getX(), st.getY(), st.getRight() - r.getX(), r.getBottom() - st.getY(), 12.0f, 12.0f, false, false, true, false);
        g.reduceClipRegion (clip);
        g.setColour (juce::Colour (0xff131519));
        g.fillRect (st);
        g.setColour (juce::Colour (0xff262930));
        g.drawVerticalLine (stripR.getRight(), st.getY(), st.getBottom());
    }
    {
        // AUTO gain
        const bool autoOn = block.autoGain.load();
        auto a = autoR.toFloat();
        g.setColour (autoOn ? colour.withAlpha (0.12f) : juce::Colour (0xff111216));
        g.fillRoundedRectangle (a, 5.0f);
        g.setColour (autoOn ? colour.withAlpha (0.65f) : juce::Colour (0xff2b2f3a));
        g.drawRoundedRectangle (a.reduced (0.5f), 5.0f, 1.0f);
        g.setColour (autoOn ? colour : juce::Colour (0xff7c8291));
        g.setFont (font (9.5f, true));
        const float prog = block.autoGainProgress.load();
        g.drawText (autoOn && prog < 1.0f ? "LEARN" : "AUTO", a, juce::Justification::centred, false);
        if (autoOn && prog < 1.0f) { g.setColour (colour); g.fillRect (a.getX() + 4.0f, a.getBottom() - 3.0f, (a.getWidth() - 8.0f) * prog, 1.5f); }
    }
    // the display's frame
    if (display != nullptr && ! compact && display->isVisible())
    {
        auto d = display->getBounds().toFloat().expanded (1.0f);
        g.setColour (juce::Colour (0xff0d0f12));
        g.fillRoundedRectangle (d, 8.0f);
        g.setColour (juce::Colour (0xff242730));
        g.drawRoundedRectangle (d, 8.0f, 1.0f);
        g.setColour (colour.withAlpha (0.8f));
        g.setFont (font (9.0f, true));
    }
    // Mix's dividers, the toggles' box
    if (! mixZone.isEmpty())
    {
        g.setColour (juce::Colour (0xff262930));
        g.drawVerticalLine (mixZone.getX(), (float) mixZone.getY() + 8.0f, (float) mixZone.getBottom() - 8.0f);
        g.drawVerticalLine (mixZone.getRight() - 1, (float) mixZone.getY() + 8.0f, (float) mixZone.getBottom() - 8.0f);
    }
    if (! toggleBox.isEmpty())
    {
        g.setColour (juce::Colour (0xff111317));
        g.fillRoundedRectangle (toggleBox.toFloat(), 8.0f);
        g.setColour (juce::Colour (0xff23262e));
        g.drawRoundedRectangle (toggleBox.toFloat().reduced (0.5f), 8.0f, 1.0f);
    }
    g.setColour (juce::Colour (0xff262930));
    g.drawRoundedRectangle (r, 12.0f, 1.0f);
    if (! isOn)
    {
        g.setColour (juce::Colour (0xff16181c).withAlpha (0.5f));
        g.fillRect (getLocalBounds().withTrimmedTop (titleBar.getBottom() + 1).reduced (2));
    }
}

void EffectPanel::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (host.panelMenu) host.panelMenu();
        return;
    }
    if (autoR.contains (e.getPosition()))
    {
        // AUTO: the effect comes out as loud as it went in (it learns while you play)
        begin();
        const bool now = ! block.autoGain.load();
        block.autoGain = now;
        if (now) block.requestRelearn();
        done();
        repaint();
        return;
    }
    if (powerR.expanded (4).contains (e.getPosition()))
    {
        const bool now = ! on();
        if (host.setOn) host.setOn (now); else block.bypassed = ! now;
        if (host.edited) host.edited();
        repaint();
    }
}

void EffectPanel::mouseDrag (const juce::MouseEvent& e)
{
    if (host.dragDescription.isEmpty() || ! gripR.contains (e.getMouseDownPosition()) || e.getDistanceFromDragStart() < 6) return;
    if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this); c != nullptr && ! c->isDragAndDropActive())
        c->startDragging (host.dragDescription, this);
}

} // namespace rig
