#pragma once

#include "Theme.h"
#include "Engine/Layer.h"
#include "Engine/Shelves.h"

namespace ts
{
/** The flat, quiet look Synsmith and Kitsmith share: colours, cards, buttons, and the pictures of what a layer is. */
namespace ui
{
const juce::Colour wave { 0xff5AA9E6 }, model { 0xffF2A05A }, taped { 0xff7FD1A0 }, well { 0xff0C0E11 }, chip { 0xff252A32 }, chipOn { 0xff3A414B }, soft { 0xffA3ABB5 }, plain { 0xffC3C9D1 }, track { 0xff2F353E };
inline juce::Colour of (const rig::LayerBlock* b) { return b == nullptr ? wave : b->isModel() ? model : b->isSample() ? taped : wave; }

void card (juce::Graphics&, juce::Rectangle<float>, float radius = 10.0f, juce::Colour = col::card);
void label (juce::Graphics&, const juce::String&, juce::Rectangle<float>, float size, bool bold, juce::Colour, juce::Justification = juce::Justification::centredLeft);
float widthOf (const juce::String&, float size, bool bold);

/** A level (a peak, 1 = full) as a meter shows it: 0..1 over 54 dB. */
inline float meterOf (float peak) { return juce::jlimit (0.0f, 1.0f, 1.0f + juce::Decibels::gainToDecibels (peak, -60.0f) / 54.0f); }
/** Part of a knob's ring, a..b of its travel (0..1). */
juce::Path arc (juce::Point<float> centre, float radius, float a, float b);

/** A flat button; with a chevron it opens something. */
class Press : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Press (juce::String t = {}, bool drops = false) : text (std::move (t)), chevron (drops) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    int wants() const { return juce::roundToInt (widthOf (text, 12.0f, true)) + 22 + (chevron ? 16 : 0) + (glyph.isEmpty() ? 0 : 18); }
    void setText (const juce::String& t) { if (t != text) { text = t; repaint(); if (auto* p = getParentComponent()) p->resized(); } }
    juce::String text;
    bool chevron = false, on = false, quiet = false, left = false;
    juce::Colour lit = wave;
    juce::Path glyph;
    std::function<void()> onClick;
};

/** One of a few, side by side. */
class Choose : public juce::Component, public juce::SettableTooltipClient
{
public:
    Choose (juce::StringArray o, juce::Colour c) : options (std::move (o)), colour (c) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int wants (int pad = 20) const { int w = 4; for (auto& o : options) w += juce::roundToInt (widthOf (o, 12.0f, true)) + pad; return w; }
    juce::StringArray options;
    juce::Colour colour;
    std::function<int()> get;
    std::function<void (int)> set;
    bool even = false;      // all the same width

private:
    juce::Rectangle<float> cell (int) const;
};

/** Draws one modelled object in a rectangle (its morph, size and how hard it rings). */
void drawObject (juce::Graphics&, juce::Rectangle<float>, const rig::ModelVoice::Settings&, juce::Colour, double time, float ringing, bool small);
/** Draws an ADSR as a thumbnail. */
void drawEnvelope (juce::Graphics&, juce::Rectangle<float>, const rig::shelf::Envelope&, bool filter, juce::Colour);

}
} // namespace ts
