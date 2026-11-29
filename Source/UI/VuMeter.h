#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Theme.h"

namespace rig
{
/** An analogue VU meter: a needle with real VU ballistics (about 300 ms to settle), a cream-on-graphite face,
    -20 to +3 VU, and 0 VU lined up at -18 dBFS (where a well-staged signal sits). Feed it the latest peak
    (or RMS) of the signal as often as you like; it does its own timing. A small red lamp lights past +3. */
class VuMeter : public juce::Component,
                public juce::SettableTooltipClient,
                private juce::Timer
{
public:
    explicit VuMeter (const juce::String& label = "VU", float referenceDbfs = -18.0f) : name (label), ref (referenceDbfs)
    {
        setTooltip (name + " meter: 0 VU is " + juce::String (referenceDbfs, 0) + " dBFS. Aim for the needle around 0 on the loud parts; red past +3");
        startTimerHz (60);
    }

    /** The newest level (linear, 0..1+); the strongest since the last frame counts. */
    void setLevel (float linear) { pending = juce::jmax (pending, std::abs (linear)); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        // the case and face
        g.setColour (juce::Colour (0xff0d0d10));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (theme::border);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        auto face = r.reduced (3.0f);
        juce::ColourGradient fg (juce::Colour (0xff2a2722), face.getX(), face.getY(), juce::Colour (0xff1a1916), face.getX(), face.getBottom(), false);
        g.setGradientFill (fg);
        g.fillRoundedRectangle (face, 4.0f);

        // the arc: a pivot below the face
        const float span = 0.80f;   // radians either side of straight up
        // a wide, short face hides its pivot below the window, like the real thing
        const float rad = juce::jmax (10.0f, juce::jmin (face.getHeight() * 1.6f, (face.getWidth() * 0.5f - 12.0f) / std::sin (span)));
        const juce::Point<float> pivot (face.getCentreX(), face.getY() + 17.0f + rad);
        auto angleFor = [&] (float vu) { return -span + 2.0f * span * juce::jlimit (0.0f, 1.0f, (vu + 20.0f) / 23.0f); };
        auto at = [&] (float a, float d) { return juce::Point<float> (pivot.x + d * std::sin (a), pivot.y - d * std::cos (a)); };

        {
            juce::Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (face.toNearestInt());
            const juce::Colour cream (0xffe9dfc7), red (0xffe5533f);
            juce::Path scale, hot;
            scale.addCentredArc (pivot.x, pivot.y, rad, rad, 0.0f, angleFor (-20.0f), angleFor (0.0f), true);
            hot.addCentredArc (pivot.x, pivot.y, rad, rad, 0.0f, angleFor (0.0f), angleFor (3.0f), true);
            g.setColour (cream.withAlpha (0.75f));
            g.strokePath (scale, juce::PathStrokeType (1.2f));
            g.setColour (red);
            g.strokePath (hot, juce::PathStrokeType (3.0f));
            const bool big = face.getWidth() > 90.0f;
            g.setFont (theme::font (big ? 8.5f : 7.5f));
            for (float vu : { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
            {
                const float a = angleFor (vu);
                const bool major = vu == -20.0f || vu == -10.0f || vu == -5.0f || vu == 0.0f || vu == 3.0f || (big && (vu == -7.0f || vu == -3.0f));
                g.setColour (vu > 0.0f ? red : cream.withAlpha (0.8f));
                g.drawLine (juce::Line<float> (at (a, rad - (major ? 5.0f : 3.0f)), at (a, rad + 1.0f)), major ? 1.3f : 1.0f);
                if (major)
                {
                    const auto p = at (a, rad + 8.0f);
                    g.drawText (vu > 0.0f ? "+" + juce::String ((int) vu) : juce::String ((int) vu), juce::Rectangle<float> (20.0f, 10.0f).withCentre (p), juce::Justification::centred, false);
                }
            }
            g.setColour (cream.withAlpha (0.55f));
            g.setFont (theme::font (big ? 10.0f : 8.5f, true));
            g.drawText (name, juce::Rectangle<float> (70.0f, 12.0f).withCentre ({ pivot.x, juce::jmin (pivot.y - rad * 0.45f, face.getBottom() - 9.0f) }), juce::Justification::centred, false);

            // the needle
            const float a = angleFor (shownVu);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.drawLine (juce::Line<float> (at (a, rad * 0.35f).translated (1.0f, 1.5f), at (a, rad + 3.0f).translated (1.0f, 1.5f)), 1.6f);
            g.setColour (juce::Colour (0xfff2efe8));
            g.drawLine (juce::Line<float> (at (a, rad * 0.35f), at (a, rad + 3.0f)), 1.4f);
        }
        // the peak lamp
        const auto lamp = juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ face.getRight() - 7.0f, face.getY() + 7.0f });
        if (lampTicks > 0) { g.setColour (juce::Colour (0xffff4b3a).withAlpha (0.35f)); g.fillEllipse (lamp.expanded (3.0f)); }
        g.setColour (lampTicks > 0 ? juce::Colour (0xffff4b3a) : juce::Colour (0xff3a1c1a));
        g.fillEllipse (lamp);
    }

private:
    void timerCallback() override
    {
        const float lin = pending;
        pending = 0.0f;
        const float db = juce::Decibels::gainToDecibels (lin, -80.0f);
        const float target = db - ref;   // VU
        // VU ballistics: a second-order needle, 99 % of a step in about 300 ms, a little overshoot
        const float dt = 1.0f / 60.0f, w = 2.0f * juce::MathConstants<float>::pi * 2.1f, zeta = 0.81f;
        const float acc = w * w * (juce::jlimit (-23.0f, 6.0f, target) - shownVu) - 2.0f * zeta * w * vel;
        vel += acc * dt;
        shownVu = juce::jlimit (-24.0f, 5.0f, shownVu + vel * dt);
        if (target > 3.0f) lampTicks = 24; else if (lampTicks > 0) --lampTicks;
        if (std::abs (shownVu - lastPainted) > 0.02f || lampTicks == 23 || lampTicks == 1) { lastPainted = shownVu; repaint(); }
    }

    juce::String name;
    float ref;
    float pending = 0.0f, shownVu = -23.0f, vel = 0.0f, lastPainted = 1000.0f;
    int lampTicks = 0;
};

} // namespace rig
