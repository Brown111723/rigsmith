#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

namespace ts
{
namespace col
{
    // the smith family's "Forge" look: graphite, one accent (orange unless Settings > General says otherwise), flat surfaces
    inline const juce::Colour bg       { 0xff0F1114 };
    inline const juce::Colour panel    { 0xff121418 };
    inline const juce::Colour header   { 0xff13161A };
    inline const juce::Colour card     { 0xff171A1F };
    inline const juce::Colour raised   { 0xff1C2026 };
    inline const juce::Colour line     { 0xff1F2329 };
    inline const juce::Colour line2    { 0xff2A2F37 };
    inline const juce::Colour lane     { 0xff15181C };
    inline const juce::Colour text     { 0xffD7DBE0 };
    inline const juce::Colour bright   { 0xffEEF1F4 };
    inline const juce::Colour muted    { 0xff8A919B };
    inline const juce::Colour dim      { 0xff5D646E };
    inline juce::Colour accent         { 0xffFFB547 };   // the theme colour: Settings > General
    inline const juce::Colour warn     { 0xffF2A541 };
    inline const juce::Colour rec      { 0xffE5484D };
    inline const juce::Colour ok       { 0xff3DDC97 };
    inline const juce::Colour info     { 0xff5AA9E6 };
    inline const juce::Colour claude   { 0xffA897FF };
    inline const juce::Colour claudeBg { 0xff17142A };
}

struct Fonts
{
    static juce::Font ui (float h, bool bold = false);
    static juce::Font medium (float h);
    static juce::Font mono (float h);
    static juce::Font wordmark (float h);
};

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    /** The theme colour changed: everything coloured with it follows. */
    void refreshAccent();

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float min, float max, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return Fonts::ui (juce::jmin (13.0f, h * 0.45f), true); }
    juce::Font getLabelFont (juce::Label&) override { return Fonts::ui (13.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return Fonts::ui (12.5f); }
    juce::Font getPopupMenuFont() override { return Fonts::ui (14.0f); }
    juce::Font getMenuBarFont (juce::MenuBarComponent&, int, const juce::String&) override { return Fonts::ui (13.5f); }
    int getMenuBarItemWidth (juce::MenuBarComponent&, int, const juce::String& text) override
    { return juce::GlyphArrangement::getStringWidthInt (Fonts::ui (13.5f), text) + 22; }
    void drawMenuBarBackground (juce::Graphics&, int, int, bool, juce::MenuBarComponent&) override {}
    void drawMenuBarItem (juce::Graphics& g, int w, int h, int, const juce::String& text, bool over, bool open, bool, juce::MenuBarComponent&) override
    {
        if (open || over) { g.setColour (col::text.withAlpha (open ? 0.12f : 0.07f)); g.fillRoundedRectangle (0, 2, (float) w, (float) h - 4, 5.0f); }
        g.setColour (open || over ? col::text : col::text.withAlpha (0.72f));
        g.setFont (Fonts::ui (13.5f));
        g.drawText (text, 0, 0, w, h, juce::Justification::centred);
    }
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override {}
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool down) override;
    int getDefaultScrollbarWidth() override { return 10; }
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
    void drawProgressBar (juce::Graphics&, juce::ProgressBar&, int w, int h, double progress, const juce::String&) override;

    juce::Typeface::Ptr regular, medium, semibold, monoTf, wide;
};

/** Tracksmith's look (hosted editors like Rigsmith's set their own as the global default, so
    Tracksmith's windows set this one explicitly and plug-in windows put it back). */
LookAndFeel* tracksmithLookAndFeel();
void restoreTracksmithLookAndFeel();

/** The dropdown chevron every menu-opening control uses (combo boxes, dropdown buttons, chips). */
void drawDropChevron (juce::Graphics&, juce::Rectangle<float> area, juce::Colour = col::muted);
/** Draws a TextButton like a combo box: text left, the chevron right (for buttons that open a menu or popup). */
void makeDropdown (juce::TextButton&);

/** The logo: one tape reel. spin in radians (it turns while playing); its colour says what's happening
    (green playing, red recording, quiet when stopped). */
void drawLogo (juce::Graphics&, juce::Rectangle<float> area, float spin, juce::Colour accent = col::muted);

/** A fold-out chip in the header (Punch & Record, Metronome, Tools...): an icon, a small chevron,
    and a light when its feature is on. Clicking opens its options row under the header. */
class ChipButton : public juce::Button
{
public:
    ChipButton (const juce::String& name, juce::Path icon, const juce::String& label = {});
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Path icon;
    juce::String label;
    bool lit = false, showLabel = true;
    juce::Colour litColour = col::accent;
    juce::String glyph;                 // a letter drawn instead of the icon ("Q")
    std::function<void()> onIconClick;  // set: the icon switches something on / off, the chevron opens the row
    bool lastOnChevron = true;
    bool onChevron (juce::Point<int> p) const { return p.x >= getWidth() - 20; }
    void mouseDown (const juce::MouseEvent& e) override { lastOnChevron = onChevron (e.getPosition()); juce::Button::mouseDown (e); }
    int preferredWidth() const;
};

/** A small button with a stroke icon drawn from a path. */
class IconButton : public juce::Button
{
public:
    IconButton (const juce::String& name, juce::Path icon, bool filled = false);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Path icon;
    bool filled;
    juce::Colour on = col::accent, base = col::raised, iconColour = col::text, border = col::line2;
    /** The dice and the lock are drawn the one way everywhere (Rigsmith's glyphs, its quiet button):
        set with icons::Glyph. */
    int glyph = 0;
};

/** A small chevron that folds a section away: points down when open, right (or left / up) when folded. */
class FoldButton : public juce::Button
{
public:
    enum Direction { down, right, left, up };
    /** foldedPointsTo: the arrow when folded (where it opens to); openPointsTo: the arrow when open (where it folds to). */
    FoldButton (Direction foldedPointsTo, Direction openPointsTo, const juce::String& tip = "Fold away / show")
        : juce::Button ("fold"), foldedDir (foldedPointsTo), openDir (openPointsTo) { setTooltip (tip); setClickingTogglesState (true); }
    bool isFolded() const { return getToggleState(); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto b = getLocalBounds().toFloat();
        if (over) { g.setColour (col::raised); g.fillRoundedRectangle (b, 5.0f); }
        const auto dir = isFolded() ? foldedDir : openDir;
        const float angle = dir == down ? 0.0f : dir == right ? -juce::MathConstants<float>::halfPi : dir == left ? juce::MathConstants<float>::halfPi : juce::MathConstants<float>::pi;
        juce::Path p;
        p.startNewSubPath (-4.0f, -2.0f); p.lineTo (0.0f, 2.5f); p.lineTo (4.0f, -2.0f);
        p.applyTransform (juce::AffineTransform::rotation (angle).translated (b.getCentreX(), b.getCentreY()));
        g.setColour (over ? col::bright : col::muted);
        g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    Direction foldedDir, openDir;
};

/** Push-to-talk: onPress when pressed, onRelease when let go (a quick click: onClickToggle). */
class HoldButton : public IconButton
{
public:
    using IconButton::IconButton;
    std::function<void()> onPress, onRelease, onTap;
    // raw mouse down / up: drifting off the button while you hold it doesn't end the hold
    void mouseDown (const juce::MouseEvent& e) override
    {
        IconButton::mouseDown (e);
        if (! e.mods.isLeftButtonDown() || held) return;
        held = true;
        pressedAt = juce::Time::getMillisecondCounter();
        if (onPress) onPress();
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        IconButton::mouseUp (e);
        if (! held) return;
        held = false;
        const bool tap = juce::Time::getMillisecondCounter() - pressedAt < 350;
        if (tap && onTap) onTap();
        else if (onRelease) onRelease();
    }
    bool isHeld() const noexcept { return held; }
private:
    bool held = false;
    juce::uint32 pressedAt = 0;
};

namespace icons
{
    juce::Path play();
    juce::Path stop();
    juce::Path pause();
    juce::Path record();
    juce::Path toStart();
    juce::Path loop();
    juce::Path metronome();
    juce::Path mic();
    juce::Path send();
    juce::Path plus();
    juce::Path chevronDown();
    juce::Path browser();
    juce::Path dice();
    /** The shared glyphs (the same as Rigsmith's): dice, open lock, closed lock. */
    enum Glyph { NoGlyph = 0, Dice, LockOpen, LockClosed, Mute, Solo };
    /** The four in a row, always in this order: dice, lock, mute, solo. Lit colours: lock amber, mute red, solo yellow. */
    juce::Colour glyphColour (int glyph);
    /** Draws a dice / lock / mute / solo strip into r (four square buttons); hover: which one (-1 none). */
    void drawGlyphStrip (juce::Graphics&, juce::Rectangle<float> r, bool locked, bool muted, bool solo, int hover, bool showDice = true);
    /** Which of the strip's four the point is over (0 dice, 1 lock, 2 mute, 3 solo), or -1. */
    int glyphStripHit (juce::Rectangle<float> r, juce::Point<float> p);
    void drawDice (juce::Graphics&, juce::Rectangle<float> box, juce::Colour);
    void drawLock (juce::Graphics&, juce::Rectangle<float> box, juce::Colour, bool closed);
    /** A dice or lock button's whole look (box under the mouse, lit when on), as Rigsmith draws them. */
    void drawGlyphButton (juce::Graphics&, juce::Rectangle<float> r, int glyph, bool on, bool over, bool down, juce::Colour onColour, bool enabled = true);
    juce::Path faders();
    juce::Path lock (bool closed);
    juce::Path gear();
    juce::Path panic();   // a stop sign with an exclamation mark
    juce::Path sparkle();
    juce::Path undo();
    juce::Path punch();
    juce::Path scissors();
    juce::Path branch();
    juce::Path quantize();    // notes pulled onto a grid
    juce::Path tooltip();     // a speech bubble with a question mark
    juce::Path copy();
    juce::Path paste();
    juce::Path duplicate();
    juce::Path split();
    juce::Path glue();
    juce::Path trash();
    juce::Path mute();
    juce::Path selectAll();
    juce::Path redo();
    juce::Path loopSelection();
    juce::Path pin();         // keeps a window on top
    juce::Path star();
    juce::Path eye (bool open);
    juce::Path popOut();      // an arrow to the north-east
    juce::Path bend();        // audio bent onto the grid
    juce::Path fit();         // zoom to fit
    juce::Path reverse();
    juce::Path pencil();
    juce::Path magnet();
    juce::Path zoomIn();
    juce::Path zoomOut();
    juce::Path autoBend();    // bend + a spark: every hit at once
}

juce::String formatDb (float db);

} // namespace ts
