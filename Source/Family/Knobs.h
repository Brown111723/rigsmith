#pragma once

#include "Family/Theme.h"

namespace ts
{
/** A compact rotary knob: a thin ring with its value arc, the name under it (the value while you hover or
    drag), double-click for its default. A choice knob steps through its options and shows their names. */
class RotaryKnob : public juce::Slider
{
public:
    RotaryKnob (const juce::String& nm = {}, juce::Colour c = col::accent) : name (nm), colour (c)
    {
        setSliderStyle (juce::Slider::RotaryVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        setMouseDragSensitivity (180);
        setVelocityModeParameters (1.0, 1, 0.0, false);
    }
    juce::String name;
    juce::Colour colour;
    juce::StringArray choices;                       // a stepped knob's option names
    std::function<juce::String (double)> format;     // the value as text (else the slider's own)
    bool bipolar = false;                            // the arc grows from the middle

    void setRangeFrom (float lo, float hi, float def, float skewCentre = 0.0f, float step = 0.0f)
    {
        juce::NormalisableRange<double> r (lo, hi, step);
        if (skewCentre > lo && skewCentre < hi) r.setSkewForCentre (skewCentre);
        setNormalisableRange (r);
        setDoubleClickReturnValue (true, def);
        bipolar = lo < 0.0f && hi > 0.0f;
    }
    juce::String valueText() const
    {
        if (! choices.isEmpty()) return choices[juce::jlimit (0, choices.size() - 1, juce::roundToInt (getValue()))];
        return format ? format (getValue()) : const_cast<RotaryKnob*> (this)->getTextFromValue (getValue());
    }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const bool hot = isMouseOverOrDragging();
        const float labelH = juce::jmin (13.0f, b.getHeight() * 0.3f);
        auto txt = b.removeFromBottom (labelH);
        const float s = juce::jmin (b.getWidth(), b.getHeight());
        auto r = b.withSizeKeepingCentre (s, s).reduced (2.0f);
        const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
        const float p = (float) valueToProportionOfLength (getValue());
        const float from = bipolar ? (float) valueToProportionOfLength (0.0) : 0.0f;
        const auto c = isEnabled() ? colour : col::dim;
        auto arc = [&] (float p0, float p1, juce::Colour cc, float w)
        {
            juce::Path path;
            path.addCentredArc (r.getCentreX(), r.getCentreY(), r.getWidth() * 0.5f - w, r.getHeight() * 0.5f - w, 0.0f,
                                a0 + (a1 - a0) * juce::jmin (p0, p1), a0 + (a1 - a0) * juce::jmax (p0, p1), true);
            g.setColour (cc);
            g.strokePath (path, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        // drawn like Rigsmith's knobs: a shadow, the track, the lit arc with its glow, a machined cap and a white pointer
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (r.reduced (r.getWidth() * 0.12f).translated (0.0f, 2.0f));
        arc (0.0f, 1.0f, juce::Colour (0xff252831), 2.6f);
        if (std::abs (p - from) > 0.002f)
        {
            arc (from, p, c.withAlpha (hot ? 0.32f : 0.2f), 5.5f);
            arc (from, p, hot ? c.brighter (0.2f) : c, 2.6f);
        }
        const auto cc = r.getCentre();
        const float rad = r.getWidth() * 0.5f;
        const float capR = rad - 6.0f;
        if (capR > 2.0f)
        {
            juce::ColourGradient cap (juce::Colour (0xff30343f), cc.x - capR * 0.3f, cc.y - capR * 0.4f, juce::Colour (0xff14161b), cc.x + capR, cc.y + capR, true);
            cap.addColour (0.6, juce::Colour (0xff1d2027));
            g.setGradientFill (cap);
            g.fillEllipse (juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (cc));
            g.setColour (juce::Colour (0xff2d313c));
            g.drawEllipse (juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (cc), 1.0f);
        }
        const float ang = a0 + (a1 - a0) * p - juce::MathConstants<float>::halfPi;
        g.setColour (isEnabled() ? juce::Colour (0xffe5e7eb) : col::dim);
        g.drawLine (cc.x + std::cos (ang) * (capR - 7.0f > 1.0f ? capR - 7.0f : rad * 0.18f), cc.y + std::sin (ang) * (capR - 7.0f > 1.0f ? capR - 7.0f : rad * 0.18f),
                    cc.x + std::cos (ang) * (capR - 1.5f), cc.y + std::sin (ang) * (capR - 1.5f), 1.8f);
        g.setColour (hot ? col::bright : col::muted);
        g.setFont (Fonts::ui (juce::jmin (9.5f, labelH * 0.78f), true));
        g.drawText (hot ? valueText() : name.toUpperCase(), txt.expanded (8.0f, 0.0f), juce::Justification::centred, false);
    }
    juce::String getTooltip() override
    {
        const auto own = juce::SettableTooltipClient::getTooltip();
        return (own.isNotEmpty() ? own + "\n" : juce::String()) + name + ": " + valueText() + (choices.isEmpty() ? "   (drag; double-click for its default)" : "   (drag to choose)");
    }
};

/** A row of buttons where one is chosen (a segmented switch). */
class SegmentedButtons : public juce::Component, public juce::SettableTooltipClient
{
public:
    SegmentedButtons (juce::StringArray labels, juce::Colour c = col::accent) : colour (c)
    {
        for (auto& l : labels)
        {
            auto* b = buttons.add (new juce::TextButton (l));
            b->getProperties().set ("flat", true);
            b->setColour (juce::TextButton::buttonOnColourId, colour.withAlpha (0.85f));
            b->setColour (juce::TextButton::textColourOnId, juce::Colour (0xff120D05));
            b->onClick = [this, i = buttons.size() - 1] { setSelected (i, true); };
            addAndMakeVisible (b);
        }
    }
    std::function<void (int)> onChange;
    int getSelected() const { return selected; }
    void setSelected (int i, bool notify = false)
    {
        selected = i;
        for (int k = 0; k < buttons.size(); ++k) buttons[k]->setToggleState (k == i, juce::dontSendNotification);
        if (notify && onChange) onChange (i);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xff17191d));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
        g.setColour (col::line2);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 6.0f, 1.0f);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (2);
        const int w = r.getWidth() / juce::jmax (1, buttons.size());
        for (auto* b : buttons) b->setBounds (r.removeFromLeft (w));
        if (! buttons.isEmpty()) buttons.getLast()->setBounds (buttons.getLast()->getBounds().withRight (getWidth() - 2));
    }
    juce::OwnedArray<juce::TextButton> buttons;

private:
    juce::Colour colour;
    int selected = -1;
};
} // namespace ts
