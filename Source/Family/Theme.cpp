#include "Family/Theme.h"
#include "UI/Icons.h"
#include "RigFonts.h"

namespace ts
{
static LookAndFeel* theLnf = nullptr;

LookAndFeel* tracksmithLookAndFeel() { return theLnf; }
void restoreTracksmithLookAndFeel()
{
    if (theLnf != nullptr && &juce::LookAndFeel::getDefaultLookAndFeel() != theLnf)
        juce::LookAndFeel::setDefaultLookAndFeel (theLnf);
}

juce::Font Fonts::ui (float h, bool bold)
{
    auto tf = theLnf != nullptr ? (bold ? theLnf->semibold : theLnf->regular) : nullptr;
    return tf != nullptr ? juce::Font (juce::FontOptions (tf).withHeight (h)) : juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}
juce::Font Fonts::medium (float h)
{
    auto tf = theLnf != nullptr ? theLnf->medium : nullptr;
    return tf != nullptr ? juce::Font (juce::FontOptions (tf).withHeight (h)) : juce::Font (juce::FontOptions (h));
}
juce::Font Fonts::mono (float h)
{
    auto tf = theLnf != nullptr ? theLnf->monoTf : nullptr;
    return tf != nullptr ? juce::Font (juce::FontOptions (tf).withHeight (h)) : juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, juce::Font::plain));
}
juce::Font Fonts::wordmark (float h)
{
    auto tf = theLnf != nullptr ? theLnf->wide : nullptr;
    return tf != nullptr ? juce::Font (juce::FontOptions (tf).withHeight (h)) : juce::Font (juce::FontOptions (h, juce::Font::bold));
}

juce::String formatDb (float db)
{
    if (db <= -59.5f) return "-inf";
    return (db > 0.05f ? "+" : "") + juce::String (db, 1);
}

LookAndFeel::LookAndFeel()
{
    theLnf = this;
    regular  = juce::Typeface::createSystemTypefaceFor (RigFonts::InterRegular_ttf, RigFonts::InterRegular_ttfSize);
    medium   = juce::Typeface::createSystemTypefaceFor (RigFonts::InterMedium_ttf, RigFonts::InterMedium_ttfSize);
    semibold = juce::Typeface::createSystemTypefaceFor (RigFonts::InterSemiBold_ttf, RigFonts::InterSemiBold_ttfSize);
    monoTf   = juce::Typeface::createSystemTypefaceFor (RigFonts::IBMPlexMonoRegular_ttf, RigFonts::IBMPlexMonoRegular_ttfSize);
    wide     = juce::Typeface::createSystemTypefaceFor (RigFonts::MichromaRegular_ttf, RigFonts::MichromaRegular_ttfSize);

    setColour (juce::ResizableWindow::backgroundColourId, col::bg);
    setColour (juce::DocumentWindow::backgroundColourId, col::bg);
    setColour (juce::TextButton::buttonColourId, col::raised);
    setColour (juce::TextButton::buttonOnColourId, col::accent);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, col::bg);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::TextEditor::backgroundColourId, col::bg);
    setColour (juce::TextEditor::textColourId, col::text);
    setColour (juce::TextEditor::highlightColourId, col::accent.withAlpha (0.35f));
    setColour (juce::TextEditor::focusedOutlineColourId, col::accent);
    setColour (juce::TextEditor::outlineColourId, col::line);
    setColour (juce::CaretComponent::caretColourId, col::accent);
    setColour (juce::ComboBox::backgroundColourId, col::raised);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::outlineColourId, col::line2);
    setColour (juce::ComboBox::arrowColourId, col::muted);
    setColour (juce::PopupMenu::backgroundColourId, col::card);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent.withAlpha (0.18f));
    setColour (juce::PopupMenu::highlightedTextColourId, col::bright);
    setColour (juce::PopupMenu::headerTextColourId, col::muted);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::thumbColourId, col::bright);
    setColour (juce::Slider::trackColourId, col::accent);
    setColour (juce::Slider::rotarySliderFillColourId, col::accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, col::line2);
    setColour (juce::ScrollBar::thumbColourId, col::line2);
    setColour (juce::ListBox::backgroundColourId, col::panel);
    setColour (juce::ListBox::textColourId, col::text);
    setColour (juce::ToggleButton::textColourId, col::text);
    setColour (juce::ToggleButton::tickColourId, col::bg);
    setColour (juce::TooltipWindow::backgroundColourId, col::card);
    setColour (juce::TooltipWindow::textColourId, col::text);
    setColour (juce::AlertWindow::backgroundColourId, col::card);
    setColour (juce::AlertWindow::textColourId, col::text);
    setColour (juce::AlertWindow::outlineColourId, col::line2);
    setColour (juce::ProgressBar::backgroundColourId, col::raised);
    setColour (juce::ProgressBar::foregroundColourId, col::accent);
    setColour (juce::TableHeaderComponent::backgroundColourId, col::raised);
    setColour (juce::TableHeaderComponent::textColourId, col::text);
    setColour (juce::TableHeaderComponent::outlineColourId, col::line);
    setColour (juce::TabbedButtonBar::tabTextColourId, col::muted);
    setColour (juce::TabbedButtonBar::frontTextColourId, col::bright);
    setColour (juce::TabbedComponent::backgroundColourId, col::panel);
    setColour (juce::TabbedComponent::outlineColourId, col::line);
    setColour (juce::GroupComponent::outlineColourId, col::line2);
    setColour (juce::GroupComponent::textColourId, col::muted);
    setColour (juce::DirectoryContentsDisplayComponent::highlightColourId, col::accent.withAlpha (0.3f));
}

void LookAndFeel::refreshAccent()
{
    setColour (juce::TextButton::buttonOnColourId, col::accent);
    setColour (juce::TextEditor::highlightColourId, col::accent.withAlpha (0.35f));
    setColour (juce::TextEditor::focusedOutlineColourId, col::accent);
    setColour (juce::CaretComponent::caretColourId, col::accent);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent.withAlpha (0.18f));
    setColour (juce::Slider::trackColourId, col::accent);
    setColour (juce::Slider::rotarySliderFillColourId, col::accent);
    setColour (juce::ProgressBar::foregroundColourId, col::accent);
    setColour (juce::DirectoryContentsDisplayComponent::highlightColourId, col::accent.withAlpha (0.3f));
    for (int i = 0; i < juce::Desktop::getInstance().getNumComponents(); ++i)
        if (auto* c = juce::Desktop::getInstance().getComponent (i)) { c->sendLookAndFeelChange(); c->repaint(); }
}

juce::Typeface::Ptr LookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName() && regular != nullptr)
        return f.isBold() ? semibold : regular;
    return LookAndFeel_V4::getTypefaceForFont (f);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    if ((bool) b.getProperties().getWithDefault ("flat", false))
    {
        // a segment of a segmented control: only the chosen one is filled
        if (on || over) { g.setColour (on ? b.findColour (juce::TextButton::buttonOnColourId) : col::raised); g.fillRoundedRectangle (r, 6.0f); }
        return;
    }
    auto fill = on ? b.findColour (juce::TextButton::buttonOnColourId) : c;
    if (over) fill = fill.brighter (0.08f);
    if (down) fill = fill.darker (0.1f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (on ? fill.brighter (0.15f) : col::line2);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    const auto tc = b.findColour (b.getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId)
                  .withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f);
    g.setColour (tc);
    if ((bool) b.getProperties().getWithDefault ("dropdown", false))
    {
        // drawn like a combo box: the text on the left, the same chevron on the right
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (10, 2).withTrimmedRight (16), juce::Justification::centredLeft, 1);
        drawDropChevron (g, juce::Rectangle<float> ((float) b.getWidth() - 24.0f, 0.0f, 20.0f, (float) b.getHeight()));
        return;
    }
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 2), juce::Justification::centred, 2);
}

void drawDropChevron (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    juce::Path arrow;
    const float ax = r.getCentreX(), ay = r.getCentreY();
    arrow.startNewSubPath (ax - 4, ay - 2);
    arrow.lineTo (ax, ay + 2);
    arrow.lineTo (ax + 4, ay - 2);
    g.setColour (c);
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void makeDropdown (juce::TextButton& b)
{
    b.getProperties().set ("dropdown", true);
    b.repaint();
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    auto sw = r.removeFromLeft (32.0f).withSizeKeepingCentre (30.0f, 18.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? col::accent : (over ? col::line2.brighter (0.1f) : col::line2));
    g.fillRoundedRectangle (sw, 9.0f);
    g.setColour (col::bright);
    g.fillEllipse (on ? sw.getRight() - 16.0f : sw.getX() + 2.0f, sw.getY() + 2.0f, 14.0f, 14.0f);
    g.setColour (b.findColour (juce::ToggleButton::textColourId));
    g.setFont (Fonts::ui (12.5f));
    g.drawFittedText (b.getButtonText(), r.toNearestInt().withTrimmedLeft (6), juce::Justification::centredLeft, 2);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float d = juce::jmin (r.getWidth(), r.getHeight());
    auto c = r.withSizeKeepingCentre (d, d);
    const float rad = d * 0.5f - 2.0f;
    const float ang = start + pos * (end - start);
    juce::Path bgArc, valArc;
    bgArc.addCentredArc (c.getCentreX(), c.getCentreY(), rad, rad, 0, start, end, true);
    g.setColour (col::line2);
    g.strokePath (bgArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0 && (bool) s.getProperties().getWithDefault ("bipolar", true);
    const float from = bipolar ? start + (end - start) * (float) s.valueToProportionOfLength (0.0) : start;
    valArc.addCentredArc (c.getCentreX(), c.getCentreY(), rad, rad, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
    g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.4f));
    g.strokePath (valArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col::raised);
    g.fillEllipse (c.reduced (d * 0.2f));
    g.setColour (col::bright);
    const auto p1 = c.getCentre().getPointOnCircumference (rad * 0.25f, ang), p2 = c.getCentre().getPointOnCircumference (rad * 0.62f, ang);
    g.drawLine ({ p1, p2 }, 2.0f);
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style == juce::Slider::LinearBar)
    {
        // a value bar: filled up to the value, its number drawn over it by the slider
        auto r = juce::Rectangle<int> (x, y, w, h).toFloat();
        g.setColour (juce::Colour (0xff0B0C0F));
        g.fillRoundedRectangle (r, 4.0f);
        const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
        const float zero = bipolar ? (float) x + (float) s.valueToProportionOfLength (0.0) * (float) w : (float) x;
        g.setColour (s.findColour (juce::Slider::trackColourId).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.4f));
        g.fillRoundedRectangle (juce::Rectangle<float> (juce::jmin (zero, pos), (float) y, std::abs (pos - zero), (float) h).getIntersection (r), 3.0f);
        g.setColour (col::line2);
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
        return;
    }
    if (style == juce::Slider::LinearVertical)
    {
        // a fader
        const float cx = x + w * 0.5f;
        g.setColour (juce::Colour (0xff07080A));
        g.fillRoundedRectangle (cx - 2.5f, (float) y, 5.0f, (float) h, 2.5f);
        g.setColour (col::line);
        g.drawRoundedRectangle (cx - 2.5f, (float) y, 5.0f, (float) h, 2.5f, 1.0f);
        // the cap: flat, dark, a line in the track's colour
        auto cap = juce::Rectangle<float> (juce::jmin (30.0f, w - 4.0f), 16.0f).withCentre ({ cx, pos });
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (cap.translated (0, 1.5f), 4.0f);
        g.setColour (s.isMouseOverOrDragging() ? col::raised.brighter (0.12f) : col::raised.brighter (0.05f));
        g.fillRoundedRectangle (cap, 4.0f);
        g.setColour (col::line2.brighter (0.2f));
        g.drawRoundedRectangle (cap.reduced (0.5f), 4.0f, 1.0f);
        g.setColour (s.findColour (juce::Slider::trackColourId));
        g.fillRoundedRectangle (cap.withSizeKeepingCentre (cap.getWidth() - 10.0f, 2.0f), 1.0f);
        return;
    }
    // horizontal: a thin bar with a fill (from the centre for bipolar controls like pan)
    auto r = juce::Rectangle<float> ((float) x, y + h * 0.5f - 2.5f, (float) w, 5.0f);
    g.setColour (col::line);
    g.fillRoundedRectangle (r, 2.5f);
    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const float zero = bipolar ? (float) (x + w * s.valueToProportionOfLength (0.0)) : (float) x;
    g.setColour (s.findColour (juce::Slider::trackColourId).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.4f));
    g.fillRoundedRectangle (juce::Rectangle<float> (juce::jmin (zero, pos), r.getY(), std::abs (pos - zero), r.getHeight()), 2.5f);
    g.setColour (col::bright);
    g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ pos, r.getCentreY() }));
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (c.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (col::line2);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
    drawDropChevron (g, juce::Rectangle<float> ((float) w - 24.0f, 0.0f, 20.0f, (float) h));
}

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (col::card);
    g.setColour (col::line2);
    g.drawRect (0, 0, w, h);
}

void LookAndFeel::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor& t)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (t.findColour (juce::TextEditor::backgroundColourId));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (t.hasKeyboardFocus (true) ? t.findColour (juce::TextEditor::focusedOutlineColourId) : t.findColour (juce::TextEditor::outlineColourId));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

void LookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool)
{
    juce::Rectangle<float> thumb = vertical ? juce::Rectangle<float> ((float) x + 2, (float) thumbStart, (float) w - 4, (float) thumbSize)
                                            : juce::Rectangle<float> ((float) thumbStart, (float) y + 2, (float) thumbSize, (float) h - 4);
    g.setColour (over ? col::dim : col::line2);
    g.fillRoundedRectangle (thumb, 3.0f);
}

void LookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.fillAll (col::card);
    g.setColour (col::line2);
    g.drawRect (0, 0, w, h);
    g.setColour (col::text);
    g.setFont (Fonts::ui (13.0f));
    g.drawFittedText (text, 8, 4, w - 16, h - 8, juce::Justification::centredLeft, 4);
}

void LookAndFeel::drawProgressBar (juce::Graphics& g, juce::ProgressBar&, int w, int h, double progress, const juce::String& text)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h);
    g.setColour (col::raised);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (col::accent);
    if (progress >= 0) g.fillRoundedRectangle (r.withWidth ((float) (w * juce::jlimit (0.0, 1.0, progress))), 6.0f);
    g.setColour (col::bright);
    g.setFont (Fonts::ui (12.0f, true));
    g.drawText (text, r, juce::Justification::centred);
}

//==============================================================================
void drawLogo (juce::Graphics& g, juce::Rectangle<float> area, float spin, juce::Colour accent)
{
    // one reel: a rim, the tape wound on it, three windows that turn, the hub
    const float d = juce::jmin (area.getWidth(), area.getHeight());
    const auto c = area.getCentre();
    const float R = d * 0.5f - 1.0f;
    g.setColour (col::card);
    g.fillEllipse (c.x - R, c.y - R, R * 2, R * 2);
    g.setColour (accent.withAlpha (0.28f));
    g.drawEllipse (c.x - R * 0.72f, c.y - R * 0.72f, R * 1.44f, R * 1.44f, R * 0.32f);   // the tape on it
    g.setColour (accent);
    g.drawEllipse (c.x - R, c.y - R, R * 2, R * 2, juce::jmax (1.4f, R * 0.11f));
    for (int k = 0; k < 3; ++k)
    {
        const float a = spin + (float) k * juce::MathConstants<float>::twoPi / 3.0f;
        juce::Path win;
        win.addCentredArc (c.x, c.y, R * 0.55f, R * 0.55f, 0.0f, a - 0.55f, a + 0.55f, true);
        g.strokePath (win, juce::PathStrokeType (R * 0.26f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (col::header);
    g.fillEllipse (c.x - R * 0.2f, c.y - R * 0.2f, R * 0.4f, R * 0.4f);
    g.setColour (accent);
    g.drawEllipse (c.x - R * 0.2f, c.y - R * 0.2f, R * 0.4f, R * 0.4f, juce::jmax (1.0f, R * 0.08f));
}

ChipButton::ChipButton (const juce::String& name, juce::Path p, const juce::String& l) : juce::Button (name), icon (std::move (p)), label (l)
{
    setClickingTogglesState (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

int ChipButton::preferredWidth() const
{
    return 44 + (showLabel && label.isNotEmpty() ? juce::GlyphArrangement::getStringWidthInt (Fonts::ui (10.5f, true), label) + 8 : 0);
}

void ChipButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool open = getToggleState();
    g.setColour (open ? col::raised.brighter (0.06f) : (over ? col::raised : col::card));
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (open ? col::muted.withAlpha (0.6f) : col::line2);
    g.drawRoundedRectangle (r, 7.0f, 1.0f);
    auto in = r.reduced (8.0f, 0.0f).translated (0.0f, down ? 0.5f : 0.0f);
    auto ic = in.removeFromLeft (16.0f).withSizeKeepingCentre (15.0f, 15.0f);
    g.setColour (lit ? litColour : (over || open ? col::bright : col::muted));
    if (glyph.isNotEmpty())
    {
        g.setFont (Fonts::ui (15.0f, true));
        g.drawText (glyph, ic.expanded (2.0f), juce::Justification::centred);
    }
    else
    {
        auto p = icon;
        p.applyTransform (p.getTransformToScaleToFit (ic, true));
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // a switch: the icon half lights on hover, apart from the chevron
    if (onIconClick != nullptr && over)
    {
        const bool chev = onChevron (getMouseXYRelative());
        g.setColour (col::line2);
        g.drawVerticalLine (getWidth() - 20, r.getY() + 7.0f, r.getBottom() - 7.0f);
        juce::ignoreUnused (chev);
    }
    if (showLabel && label.isNotEmpty())
    {
        in.removeFromLeft (6.0f);
        g.setFont (Fonts::ui (10.5f, true));
        g.setColour (lit ? col::bright : col::muted);
        g.drawText (label, in.removeFromLeft ((float) juce::GlyphArrangement::getStringWidthInt (Fonts::ui (10.5f, true), label) + 2.0f), juce::Justification::centredLeft);
    }
    // the chevron: down to open it, up to fold it
    auto ch = in.removeFromRight (10.0f);
    juce::Path v;
    const float cx = ch.getCentreX(), cy = ch.getCentreY();
    if (open) { v.startNewSubPath (cx - 3.5f, cy + 1.5f); v.lineTo (cx, cy - 2.0f); v.lineTo (cx + 3.5f, cy + 1.5f); }
    else      { v.startNewSubPath (cx - 3.5f, cy - 1.5f); v.lineTo (cx, cy + 2.0f); v.lineTo (cx + 3.5f, cy - 1.5f); }
    g.setColour (col::muted);
    g.strokePath (v, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (lit)
    {
        g.setColour (litColour.withAlpha (0.35f));
        g.fillEllipse (r.getRight() - 10.0f, r.getY() + 3.0f, 7.0f, 7.0f);
        g.setColour (litColour);
        g.fillEllipse (r.getRight() - 9.0f, r.getY() + 4.0f, 5.0f, 5.0f);
    }
}

[[maybe_unused]] static void drawOldLogo (juce::Graphics& g, juce::Rectangle<float> area, float spin, juce::Colour accent)
{
    // 46 x 32 design units
    const float s = juce::jmin (area.getWidth() / 46.0f, area.getHeight() / 32.0f);
    auto tf = juce::AffineTransform::scale (s).translated (area.getX(), area.getY());
    juce::Path tape;
    tape.startNewSubPath (4, 14); tape.lineTo (14, 29); tape.lineTo (32, 29); tape.lineTo (42, 14);
    g.setColour (col::text.withAlpha (0.8f));
    g.strokePath (tape, juce::PathStrokeType (1.3f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), tf);
    g.setColour (col::text);
    g.fillRoundedRectangle (juce::Rectangle<float> (19, 26.5f, 8, 4.5f).transformedBy (tf), 1.2f * s);
    auto reel = [&] (float cx, float wound, float woundW)
    {
        const auto c = juce::Point<float> (cx, 12).transformedBy (tf);
        const float r = 10.5f * s;
        g.setColour (col::card);
        g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        g.setColour (accent);
        g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.6f * s);
        g.setColour (accent.withAlpha (0.45f));
        const float wr = wound * s;
        g.drawEllipse (c.x - wr, c.y - wr, wr * 2, wr * 2, woundW * s);
        g.setColour (accent);
        for (int k = 0; k < 3; ++k)
        {
            const float a = spin + k * juce::MathConstants<float>::twoPi / 3.0f;
            const auto p = c.getPointOnCircumference (5.8f * s, a);
            g.fillEllipse (p.x - 1.7f * s, p.y - 1.7f * s, 3.4f * s, 3.4f * s);
        }
        g.setColour (col::bg);
        g.fillEllipse (c.x - 1.8f * s, c.y - 1.8f * s, 3.6f * s, 3.6f * s);
        g.setColour (accent);
        g.drawEllipse (c.x - 1.8f * s, c.y - 1.8f * s, 3.6f * s, 3.6f * s, 1.2f * s);
    };
    reel (12, 7.2f, 3.4f);
    reel (34, 4.6f, 2.2f);
}

//==============================================================================
IconButton::IconButton (const juce::String& name, juce::Path p, bool f) : juce::Button (name), icon (std::move (p)), filled (f)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void IconButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    if (glyph != 0)
    {
        icons::drawGlyphButton (g, getLocalBounds().toFloat().reduced (0.5f), glyph, getToggleState(), over, down, on, isEnabled());
        return;
    }
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool st = getToggleState();
    auto fill = st ? on.withAlpha (0.18f) : base;
    if (over) fill = fill.brighter (0.06f);
    if (down) fill = fill.darker (0.1f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (st ? on : border);
    g.drawRoundedRectangle (r, 7.0f, 1.0f);
    auto ic = r.reduced (r.getHeight() * 0.28f);
    auto p = icon;
    p.applyTransform (p.getTransformToScaleToFit (ic, true));
    g.setColour (st ? on : iconColour);
    if (filled) g.fillPath (p);
    else g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

namespace icons
{
    juce::Path play() { juce::Path p; p.addTriangle (7, 4, 20, 12, 7, 20); return p; }
    juce::Path pause() { juce::Path p; p.addRoundedRectangle (6, 5, 4.5f, 14, 1.2f); p.addRoundedRectangle (13.5f, 5, 4.5f, 14, 1.2f); return p; }
    juce::Path stop() { juce::Path p; p.addRoundedRectangle (5, 5, 14, 14, 2); return p; }
    juce::Path record() { juce::Path p; p.addEllipse (5, 5, 14, 14); return p; }
    juce::Path toStart() { juce::Path p; p.addRectangle (5, 5, 2.5f, 14); p.addTriangle (19, 5, 9, 12, 19, 19); return p; }
    juce::Path loop()
    {
        juce::Path p;
        p.startNewSubPath (17, 2); p.lineTo (21, 6); p.lineTo (17, 10);
        p.startNewSubPath (3, 11); p.quadraticTo (3, 6, 8, 6); p.lineTo (21, 6);
        p.startNewSubPath (7, 22); p.lineTo (3, 18); p.lineTo (7, 14);
        p.startNewSubPath (21, 13); p.quadraticTo (21, 18, 16, 18); p.lineTo (3, 18);
        return p;
    }
    juce::Path metronome()
    {
        juce::Path p;
        p.startNewSubPath (9, 3); p.lineTo (15, 3); p.lineTo (18, 21); p.lineTo (6, 21); p.closeSubPath();
        p.startNewSubPath (12, 15); p.lineTo (17, 6);
        return p;
    }
    juce::Path mic()
    {
        juce::Path p;
        p.addRoundedRectangle (9, 3, 6, 11, 3);
        p.startNewSubPath (5, 11); p.quadraticTo (5, 18, 12, 18); p.quadraticTo (19, 18, 19, 11);
        p.startNewSubPath (12, 18); p.lineTo (12, 21);
        return p;
    }
    juce::Path send() { juce::Path p; p.startNewSubPath (12, 19); p.lineTo (12, 5); p.startNewSubPath (5, 12); p.lineTo (12, 5); p.lineTo (19, 12); return p; }
    juce::Path chevronDown() { juce::Path p; p.startNewSubPath (7, 10); p.lineTo (12, 15); p.lineTo (17, 10); return p; }
    juce::Path browser()
    {
        juce::Path p;
        p.addRoundedRectangle (4, 4, 16, 16, 3);
        p.startNewSubPath (9, 4); p.lineTo (9, 20);
        p.startNewSubPath (12, 9); p.lineTo (17, 9);
        p.startNewSubPath (12, 12.5f); p.lineTo (17, 12.5f);
        p.startNewSubPath (12, 16); p.lineTo (16, 16);
        return p;
    }
    juce::Path plus() { juce::Path p; p.startNewSubPath (12, 5); p.lineTo (12, 19); p.startNewSubPath (5, 12); p.lineTo (19, 12); return p; }
    juce::Path faders()
    {
        juce::Path p;
        for (float x : { 5.0f, 12.0f, 19.0f }) { p.startNewSubPath (x, 3); p.lineTo (x, 21); }
        p.addRoundedRectangle (2.5f, 13.0f, 5.0f, 3.5f, 1.0f);
        p.addRoundedRectangle (9.5f, 6.0f, 5.0f, 3.5f, 1.0f);
        p.addRoundedRectangle (16.5f, 15.0f, 5.0f, 3.5f, 1.0f);
        return p;
    }
    void drawDice (juce::Graphics& g, juce::Rectangle<float> box, juce::Colour c) { rig::drawIcon (g, rig::Icon::Dice, box, c); }
    void drawLock (juce::Graphics& g, juce::Rectangle<float> box, juce::Colour c, bool closed) { rig::drawIcon (g, closed ? rig::Icon::Lock : rig::Icon::Unlock, box, c); }
    void drawGlyphButton (juce::Graphics& g, juce::Rectangle<float> r, int glyph, bool on, bool over, bool down, juce::Colour onColour, bool enabled)
    {
        // quiet until you need it: no box at rest, a soft one under the mouse, lit when on (a closed lock is on)
        const bool lit = on || glyph == LockClosed;
        if (lit)
        {
            g.setColour (onColour.withAlpha (down ? 0.24f : 0.15f));
            g.fillRoundedRectangle (r, 7.0f);
            g.setColour (onColour.withAlpha (0.75f));
            g.drawRoundedRectangle (r.reduced (0.5f), 7.0f, 1.0f);
        }
        else if (over || down)
        {
            g.setColour (juce::Colours::white.withAlpha (down ? 0.10f : 0.065f));
            g.fillRoundedRectangle (r, 7.0f);
        }
        const auto ic = ! enabled ? col::dim.withAlpha (0.5f) : (lit ? onColour : (over ? col::bright : col::muted));
        const auto box = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight())).reduced (juce::jmin (r.getWidth(), r.getHeight()) * 0.2f);
        if (glyph == Dice) drawDice (g, box, ic);
        else if (glyph == Mute || glyph == Solo)
        {
            g.setColour (ic);
            g.setFont (Fonts::ui (juce::jmax (8.0f, box.getHeight() * 1.05f), true));
            g.drawText (glyph == Mute ? "M" : "S", box.expanded (2.0f), juce::Justification::centred, false);
        }
        else drawLock (g, box, ic, glyph == LockClosed);
    }
    juce::Colour glyphColour (int glyph)
    {
        switch (glyph)
        {
            case LockOpen: case LockClosed: return col::warn;
            case Mute: return juce::Colour (0xffFF5F57);
            case Solo: return juce::Colour (0xffF2D16B);
            default: return col::accent;
        }
    }
    void drawGlyphStrip (juce::Graphics& g, juce::Rectangle<float> r, bool locked, bool muted, bool solo, int hover, bool showDice)
    {
        const float w = r.getWidth() / 4.0f;
        const int glyphs[] { Dice, locked ? LockClosed : LockOpen, Mute, Solo };
        const bool on[] { false, false, muted, solo };
        for (int k = 0; k < 4; ++k)
        {
            if (k == 0 && ! showDice) continue;
            auto b = juce::Rectangle<float> (r.getX() + w * (float) k, r.getY(), w, r.getHeight()).reduced (1.0f);
            drawGlyphButton (g, b, glyphs[k], on[k], hover == k, false, glyphColour (glyphs[k]), ! (k == 0 && locked));
        }
    }
    int glyphStripHit (juce::Rectangle<float> r, juce::Point<float> p)
    {
        if (! r.contains (p)) return -1;
        return juce::jlimit (0, 3, (int) ((p.x - r.getX()) / (r.getWidth() / 4.0f)));
    }
    juce::Path dice()
    {
        juce::Path p;
        p.addRoundedRectangle (3, 3, 18, 18, 4);
        p.addEllipse (7, 7, 2.6f, 2.6f); p.addEllipse (14.4f, 14.4f, 2.6f, 2.6f); p.addEllipse (10.7f, 10.7f, 2.6f, 2.6f);
        return p;
    }
    juce::Path lock (bool closed)
    {
        juce::Path p;
        p.addRoundedRectangle (5, 11, 14, 10, 2);
        p.startNewSubPath (8, 11); p.lineTo (8, 7); p.quadraticTo (8, 3, 12, 3); p.quadraticTo (16, 3, 16, 7);
        if (closed) p.lineTo (16, 11);
        return p;
    }
    juce::Path panic()
{
    juce::Path p;
    // an octagon, outlined, with "!" cut through it
    juce::Path oct;
    for (int k = 0; k < 8; ++k)
    {
        const float a = juce::MathConstants<float>::twoPi * ((float) k + 0.5f) / 8.0f;
        const juce::Point<float> pt (12.0f + 10.5f * std::cos (a), 12.0f + 10.5f * std::sin (a));
        if (k == 0) oct.startNewSubPath (pt); else oct.lineTo (pt);
    }
    oct.closeSubPath();
    juce::PathStrokeType (2.0f, juce::PathStrokeType::mitered).createStrokedPath (p, oct);
    p.addRoundedRectangle (10.8f, 6.0f, 2.4f, 8.0f, 1.2f);
    p.addEllipse (10.7f, 15.6f, 2.6f, 2.6f);
    return p;
}

juce::Path gear()
    {
        juce::Path p;
        p.addEllipse (8, 8, 8, 8);
        for (int i = 0; i < 8; ++i)
        {
            const float a = i * juce::MathConstants<float>::twoPi / 8.0f;
            p.startNewSubPath (12 + 6 * std::cos (a), 12 + 6 * std::sin (a));
            p.lineTo (12 + 9.5f * std::cos (a), 12 + 9.5f * std::sin (a));
        }
        return p;
    }
    juce::Path sparkle()
    {
        juce::Path p;
        p.startNewSubPath (12, 2); p.lineTo (14.2f, 8.6f); p.lineTo (21, 11); p.lineTo (14.2f, 13.4f);
        p.lineTo (12, 20); p.lineTo (9.8f, 13.4f); p.lineTo (3, 11); p.lineTo (9.8f, 8.6f); p.closeSubPath();
        return p;
    }
    juce::Path undo()
    {
        juce::Path p;
        p.startNewSubPath (8, 5); p.lineTo (4, 9); p.lineTo (8, 13);
        p.startNewSubPath (4, 9); p.lineTo (15, 9); p.quadraticTo (20, 9, 20, 14); p.quadraticTo (20, 19, 15, 19); p.lineTo (9, 19);
        return p;
    }
    juce::Path scissors()
    {
        juce::Path p;
        p.addEllipse (3, 14, 6, 6); p.addEllipse (15, 14, 6, 6);
        p.startNewSubPath (8, 15); p.lineTo (18, 3);
        p.startNewSubPath (16, 15); p.lineTo (6, 3);
        return p;
    }
    juce::Path branch()
    {
        juce::Path p;
        p.addEllipse (4, 3, 5, 5); p.addEllipse (4, 16, 5, 5); p.addEllipse (15, 7, 5, 5);
        p.startNewSubPath (6.5f, 8); p.lineTo (6.5f, 16);
        p.startNewSubPath (17.5f, 12); p.quadraticTo (17.5f, 15, 9, 17);
        return p;
    }
    juce::Path quantize()
    {
        juce::Path p;
        for (float x : { 4.0f, 12.0f, 20.0f }) { p.startNewSubPath (x, 3); p.lineTo (x, 21); }
        p.addRoundedRectangle (4, 7, 8, 4, 1.0f);
        p.addRoundedRectangle (12, 14, 8, 4, 1.0f);
        return p;
    }
    juce::Path tooltip()
    {
        juce::Path p;
        p.startNewSubPath (6, 4); p.lineTo (18, 4); p.quadraticTo (21, 4, 21, 7); p.lineTo (21, 13); p.quadraticTo (21, 16, 18, 16);
        p.lineTo (11, 16); p.lineTo (7, 20); p.lineTo (7, 16); p.lineTo (6, 16); p.quadraticTo (3, 16, 3, 13); p.lineTo (3, 7); p.quadraticTo (3, 4, 6, 4);
        p.startNewSubPath (10, 8.5f); p.quadraticTo (10, 6.5f, 12, 6.5f); p.quadraticTo (14, 6.5f, 14, 8.5f); p.quadraticTo (14, 10, 12, 11); p.lineTo (12, 12);
        p.addEllipse (11.4f, 13.2f, 1.2f, 1.2f);
        return p;
    }
    juce::Path copy()
    {
        juce::Path p;
        p.addRoundedRectangle (8, 8, 12, 13, 2.0f);
        p.startNewSubPath (5, 16); p.lineTo (4, 16); p.lineTo (4, 3); p.lineTo (15, 3); p.lineTo (15, 5);
        return p;
    }
    juce::Path paste()
    {
        juce::Path p;
        p.addRoundedRectangle (5, 5, 14, 16, 2.0f);
        p.addRoundedRectangle (9, 3, 6, 4, 1.0f);
        p.startNewSubPath (9, 12); p.lineTo (15, 12); p.startNewSubPath (9, 16); p.lineTo (13, 16);
        return p;
    }
    juce::Path duplicate()
    {
        juce::Path p;
        p.addRoundedRectangle (3, 8, 9, 8, 1.5f);
        p.addRoundedRectangle (12, 8, 9, 8, 1.5f);
        p.startNewSubPath (16.5f, 10.5f); p.lineTo (16.5f, 13.5f); p.startNewSubPath (15, 12); p.lineTo (18, 12);
        return p;
    }
    juce::Path split()
    {
        juce::Path p;
        p.addRoundedRectangle (2, 8, 8, 8, 1.5f);
        p.addRoundedRectangle (14, 8, 8, 8, 1.5f);
        p.startNewSubPath (12, 3); p.lineTo (12, 21);
        return p;
    }
    juce::Path glue()
    {
        juce::Path p;
        p.addRoundedRectangle (3, 8, 18, 8, 1.5f);
        p.startNewSubPath (12, 8); p.lineTo (12, 16);
        p.startNewSubPath (9, 4); p.lineTo (12, 6); p.lineTo (15, 4);
        p.startNewSubPath (9, 20); p.lineTo (12, 18); p.lineTo (15, 20);
        return p;
    }
    juce::Path trash()
    {
        juce::Path p;
        p.startNewSubPath (4, 6); p.lineTo (20, 6);
        p.startNewSubPath (9, 6); p.lineTo (9, 3.5f); p.lineTo (15, 3.5f); p.lineTo (15, 6);
        p.startNewSubPath (6, 6); p.lineTo (7, 20); p.lineTo (17, 20); p.lineTo (18, 6);
        p.startNewSubPath (10.5f, 10); p.lineTo (10.5f, 16); p.startNewSubPath (13.5f, 10); p.lineTo (13.5f, 16);
        return p;
    }
    juce::Path mute()
    {
        juce::Path p;
        p.startNewSubPath (3, 9); p.lineTo (7, 9); p.lineTo (12, 4); p.lineTo (12, 20); p.lineTo (7, 15); p.lineTo (3, 15); p.closeSubPath();
        p.startNewSubPath (15, 9); p.lineTo (21, 15); p.startNewSubPath (21, 9); p.lineTo (15, 15);
        return p;
    }
    juce::Path selectAll()
    {
        juce::Path p;
        for (float x = 3; x < 21; x += 4) { p.startNewSubPath (x, 3); p.lineTo (x + 2, 3); p.startNewSubPath (x, 21); p.lineTo (x + 2, 21); }
        for (float y = 3; y < 21; y += 4) { p.startNewSubPath (3, y); p.lineTo (3, y + 2); p.startNewSubPath (21, y); p.lineTo (21, y + 2); }
        p.addRoundedRectangle (8, 9, 8, 6, 1.0f);
        return p;
    }
    juce::Path redo()
    {
        auto p = undo();
        p.applyTransform (juce::AffineTransform::scale (-1.0f, 1.0f, 12.0f, 12.0f));
        return p;
    }
    juce::Path loopSelection()
    {
        juce::Path p;
        p.startNewSubPath (4, 4); p.lineTo (4, 20); p.startNewSubPath (20, 4); p.lineTo (20, 20);
        p.startNewSubPath (7, 9); p.lineTo (17, 9); p.lineTo (14, 6);
        p.startNewSubPath (17, 15); p.lineTo (7, 15); p.lineTo (10, 18);
        return p;
    }
    juce::Path pin()
    {
        juce::Path p; p.startNewSubPath (8, 3); p.lineTo (16, 3); p.startNewSubPath (9.5f, 3); p.lineTo (9.5f, 10); p.lineTo (6, 14); p.lineTo (18, 14); p.lineTo (14.5f, 10); p.lineTo (14.5f, 3); p.startNewSubPath (12, 14); p.lineTo (12, 21);
        return p;
    }
    juce::Path star() { juce::Path p; p.addStar ({ 12, 12.8f }, 5, 4.4f, 10.0f); return p; }
    juce::Path eye (bool open)
    {
        juce::Path p; p.startNewSubPath (2, 12); p.quadraticTo (12, 2, 22, 12); p.quadraticTo (12, 22, 2, 12); p.closeSubPath(); p.addEllipse (9, 9, 6, 6);
        if (! open) { p.startNewSubPath (4, 21); p.lineTo (20, 3); }
        return p;
    }
    juce::Path popOut()
    {
        juce::Path p;
        p.startNewSubPath (6, 18); p.lineTo (18, 6);
        p.startNewSubPath (9, 6); p.lineTo (18, 6); p.lineTo (18, 15);
        return p;
    }
    juce::Path bend()
    {
        juce::Path p;
        p.startNewSubPath (3, 12);
        for (int i = 0; i <= 18; ++i) p.lineTo (3.0f + (float) i, 12.0f + std::sin ((float) i * 1.4f) * (i < 9 ? 3.0f : 6.0f) * (i % 2 ? 1.0f : 0.6f));
        for (float x : { 8.0f, 16.0f }) { p.startNewSubPath (x, 3); p.lineTo (x, 6); p.startNewSubPath (x, 18); p.lineTo (x, 21); }
        return p;
    }
    juce::Path fit()
    {
        juce::Path p;
        p.startNewSubPath (3, 8); p.lineTo (3, 3); p.lineTo (8, 3);
        p.startNewSubPath (16, 3); p.lineTo (21, 3); p.lineTo (21, 8);
        p.startNewSubPath (21, 16); p.lineTo (21, 21); p.lineTo (16, 21);
        p.startNewSubPath (8, 21); p.lineTo (3, 21); p.lineTo (3, 16);
        p.addRoundedRectangle (8, 9, 8, 6, 1.0f);
        return p;
    }
    juce::Path reverse()
    {
        juce::Path p;
        p.startNewSubPath (20, 8); p.lineTo (5, 8); p.lineTo (8, 5); p.startNewSubPath (5, 8); p.lineTo (8, 11);
        p.startNewSubPath (4, 16); p.lineTo (19, 16); p.lineTo (16, 13); p.startNewSubPath (19, 16); p.lineTo (16, 19);
        return p;
    }
    juce::Path pencil()
    {
        juce::Path p;
        p.startNewSubPath (4, 20); p.lineTo (5, 15); p.lineTo (16, 4); p.lineTo (20, 8); p.lineTo (9, 19); p.closeSubPath();
        p.startNewSubPath (14, 6); p.lineTo (18, 10);
        return p;
    }
    juce::Path magnet()
    {
        // a horseshoe magnet, open at the top, its poles banded (tilted a little, as magnets are drawn)
        juce::Path p;
        p.startNewSubPath (4.0f, 3.0f);
        p.lineTo (4.0f, 12.0f);
        p.addCentredArc (12.0f, 12.0f, 8.0f, 8.0f, 0.0f, -juce::MathConstants<float>::halfPi, -1.5f * juce::MathConstants<float>::pi, false);
        p.lineTo (20.0f, 3.0f);
        p.lineTo (15.0f, 3.0f);
        p.lineTo (15.0f, 12.0f);
        p.addCentredArc (12.0f, 12.0f, 3.0f, 3.0f, 0.0f, juce::MathConstants<float>::halfPi, 1.5f * juce::MathConstants<float>::pi, false);
        p.lineTo (9.0f, 3.0f);
        p.closeSubPath();
        // the poles' bands
        p.startNewSubPath (4.0f, 7.0f); p.lineTo (9.0f, 7.0f);
        p.startNewSubPath (15.0f, 7.0f); p.lineTo (20.0f, 7.0f);
        p.applyTransform (juce::AffineTransform::rotation (-0.5f, 12.0f, 12.0f));
        return p;
    }
    juce::Path zoomIn()
    {
        juce::Path p;
        p.addEllipse (3, 3, 13, 13);
        p.startNewSubPath (14, 14); p.lineTo (21, 21);
        p.startNewSubPath (9.5f, 6.5f); p.lineTo (9.5f, 12.5f); p.startNewSubPath (6.5f, 9.5f); p.lineTo (12.5f, 9.5f);
        return p;
    }
    juce::Path zoomOut()
    {
        juce::Path p;
        p.addEllipse (3, 3, 13, 13);
        p.startNewSubPath (14, 14); p.lineTo (21, 21);
        p.startNewSubPath (6.5f, 9.5f); p.lineTo (12.5f, 9.5f);
        return p;
    }
    juce::Path autoBend()
    {
        auto p = bend();
        p.startNewSubPath (19, 2); p.lineTo (19, 7); p.startNewSubPath (16.5f, 4.5f); p.lineTo (21.5f, 4.5f);
        return p;
    }
    juce::Path punch()
    {
        juce::Path p;
        p.startNewSubPath (3, 6); p.lineTo (3, 18); p.startNewSubPath (21, 6); p.lineTo (21, 18);
        p.addRoundedRectangle (7, 9, 10, 6, 1.5f);
        return p;
    }
}

} // namespace ts
