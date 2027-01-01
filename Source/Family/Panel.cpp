#include "Panel.h"
#include <juce_dsp/juce_dsp.h>

namespace ts::ui
{
void card (juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour c) { g.setColour (c); g.fillRoundedRectangle (r, radius); }
void label (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float size, bool bold, juce::Colour c, juce::Justification j)
{
    g.setColour (c); g.setFont (Fonts::ui (size, bold)); g.drawText (t, r, j, true);
}
float widthOf (const juce::String& t, float size, bool bold) { return juce::GlyphArrangement::getStringWidth (Fonts::ui (size, bold), t); }

juce::Path arc (juce::Point<float> c, float r, float a, float b)
{
    juce::Path p;
    const float s = juce::MathConstants<float>::pi * 1.25f, w = juce::MathConstants<float>::pi * 1.5f;
    p.addCentredArc (c.x, c.y, r, r, 0, s + w * a - juce::MathConstants<float>::twoPi, s + w * b - juce::MathConstants<float>::twoPi, true);
    return p;
}

void Press::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    if (! quiet || isMouseOver()) card (g, r, 7.0f, on ? lit : isMouseOver() ? chipOn : chip);
    r = r.reduced (chevron || ! glyph.isEmpty() ? 9.0f : 4.0f, 0);
    const auto c = on ? well : quiet ? soft : col::text;
    if (! glyph.isEmpty())
    {
        auto b = r.removeFromLeft (15).withSizeKeepingCentre (14, 14);
        g.setColour (c); g.fillPath (glyph, glyph.getTransformToScaleToFit (b, true)); r.removeFromLeft (4);
    }
    if (chevron)
    {
        auto b = r.removeFromRight (12); const auto m = b.getCentre();
        juce::Path p; p.startNewSubPath (m.x - 4, m.y - 2); p.lineTo (m.x, m.y + 2.5f); p.lineTo (m.x + 4, m.y - 2);
        g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    label (g, text, left ? r.withTrimmedLeft (7) : r, text.length() == 1 ? 17.0f : 12.0f, true, c, chevron || left ? juce::Justification::centredLeft : juce::Justification::centred);
}

juce::Rectangle<float> Choose::cell (int i) const
{
    auto r = getLocalBounds().toFloat().reduced (2);
    if (even) return r.withWidth (r.getWidth() / (float) options.size()).translated (r.getWidth() / (float) options.size() * (float) i, 0);
    float total = 0, x = r.getX();
    for (auto& o : options) total += widthOf (o, 12.0f, true) + 20.0f;
    const float k = r.getWidth() / total;
    for (int j = 0; j < i; ++j) x += (widthOf (options[j], 12.0f, true) + 20.0f) * k;
    return { x, r.getY(), (widthOf (options[i], 12.0f, true) + 20.0f) * k, r.getHeight() };
}
void Choose::paint (juce::Graphics& g)
{
    card (g, getLocalBounds().toFloat(), 8.0f, col::bg);
    const int now = get ? get() : 0;
    for (int i = 0; i < options.size(); ++i)
    {
        if (i == now) card (g, cell (i), 6.0f, colour);
        label (g, options[i], cell (i), 12.0f, true, i == now ? well : plain, juce::Justification::centred);
    }
}
void Choose::mouseUp (const juce::MouseEvent& e) { for (int i = 0; i < options.size(); ++i) if (cell (i).contains (e.position)) { if (set) set (i); repaint(); return; } }

void drawEnvelope (juce::Graphics& g, juce::Rectangle<float> r, const rig::shelf::Envelope& e, bool filter, juce::Colour c)
{
    // not to scale: long and short ones must both be readable, so time is squeezed
    auto t = [] (float ms) { return std::pow (juce::jmax (0.1f, ms) / 1000.0f, 0.42f); };
    const float a = t (e.a), d = e.s < 99 ? t (e.d) * 1.1f : 0.15f, h = 0.55f, rel = t (e.r), all = juce::jmax (2.6f, a + d + h + rel);
    const float s = e.s * 0.01f;
    auto level = [&] (float x) -> float
    {
        x *= all;
        if (x < a) { const float q = x / a; return e.curve >= 0 ? q + e.curve * 0.01f * (q * q * q - q) : q - e.curve * 0.01f * (q * (2 - q) - q); }
        x -= a; if (x < d) return s + (1 - s) * std::exp (-4.2f * x / d);
        x -= d; if (x < h) return s; x -= h;
        return s * std::exp (-4.6f * x / rel);
    };
    juce::Path line, fill;
    const int n = juce::jmax (40, (int) r.getWidth());
    const bool down = filter && e.amount < 0;
    const float depth = filter ? juce::jlimit (0.06f, 1.0f, std::abs (e.amount) * 0.01f) : 1.0f;
    for (int i = 0; i <= n; ++i)
    {
        const float x = (float) i / (float) n;
        float v = level (x) * depth;
        const float y = down ? r.getY() + 2 + v * (r.getHeight() - 4) : r.getBottom() - 1 - v * (r.getHeight() - 3);
        const float px = r.getX() + x * r.getWidth();
        if (i == 0) line.startNewSubPath (px, y); else line.lineTo (px, y);
    }
    fill = line; fill.lineTo (r.getRight(), r.getBottom()); fill.lineTo (r.getX(), r.getBottom()); fill.closeSubPath();
    g.setColour (c.withAlpha (0.18f)); g.fillPath (fill);
    g.setColour (c); g.strokePath (line, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved));
}

void drawObject (juce::Graphics& g, juce::Rectangle<float> r, const rig::ModelVoice::Settings& s, juce::Colour c, double time, float ringing, bool small)
{
    using M = rig::ModelVoice;
    const float th = small ? 1.1f : 1.6f, amp = (0.18f + 0.82f * juce::jmin (1.0f, ringing)) * r.getHeight() * (small ? 0.05f : 0.055f);
    const float wob = (float) std::sin (time * 9.0);
    auto line = [&] (const juce::Path& p, float a, float w) { g.setColour (c.withAlpha (a)); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    const float m = s.morph, big = 0.62f + 0.38f * s.size;
    const auto o = r.withSizeKeepingCentre (r.getWidth() * (0.7f + 0.3f * s.size), r.getHeight());
    const int ghosts = small ? 2 : 5;
    if (s.own != nullptr)
    {
        // your own: the tones it rings with, low to high, as tall as they are loud, trembling
        float ratios[M::maxModes]; const int n = M::modeRatios (s, ratios, M::maxModes); const float lo = std::log (juce::jmax (0.05f, ratios[0])) - 0.3f, hi = std::log (juce::jmax (ratios[0] * 2, ratios[juce::jmax (0, n - 1)])) + 0.3f; juce::Path base; const auto a = o.reduced (4, r.getHeight() * 0.12f);
        for (int i = 0; i < n; ++i) { const float x = a.getX() + a.getWidth() * (std::log (ratios[i]) - lo) / (hi - lo), h = a.getHeight() * juce::jlimit (0.06f, 1.0f, std::pow (s.own->level[(size_t) i], 0.45f)) * (0.86f + 0.14f * (float) std::sin (time * (7 + i * 1.7) + i) * juce::jmin (1.0f, ringing)); g.setColour (c.withAlpha (i == s.own->main ? 1.0f : 0.35f + 0.5f * std::pow (s.own->level[(size_t) i], 0.45f))); const float w = i == s.own->main ? (small ? 2.6f : 4.0f) : (small ? 1.4f : 2.2f); g.fillRoundedRectangle (x - w * 0.5f, a.getBottom() - h, w, h, w * 0.5f); }
        g.setColour (c.withAlpha (0.35f)); g.fillRect (a.getX(), a.getBottom(), a.getWidth(), 1.0f); return;
    }
    if (s.kind == M::Bar)
    {
        // an I-beam that flattens into a sheet
        auto pt = [&] (float t, float off, float ph) { const float sc = 1.12f - 0.35f * t; return juce::Point<float> (o.getX() + o.getWidth() * t, o.getCentreY() + o.getHeight() * (0.10f - 0.20f * t) + off * sc * o.getHeight() + ph * amp * std::sin (juce::MathConstants<float>::pi * (2.5f + 2.0f * s.stiff) * t)); };
        auto run = [&] (juce::Path& p, float off, float ph, bool back, bool start) { for (int i = 0; i <= 40; ++i) { const auto q = pt ((float) (back ? 40 - i : i) / 40.0f, off, ph); if (start && i == 0) p.startNewSubPath (q); else p.lineTo (q); } };
        const float half = juce::jmap (m, 0.17f, 0.30f) * big, lip = juce::jmap (m, 0.05f, 0.004f);
        for (int k = -ghosts; k <= ghosts; ++k) { juce::Path p; run (p, -half, (float) k / (float) ghosts * 1.5f, false, true); run (p, half, (float) k / (float) ghosts * 1.5f, false, true); line (p, 0.22f, 0.9f); }
        juce::Path body; run (body, -half, wob, false, true); run (body, half, wob, true, false); body.closeSubPath();
        g.setColour (c.withAlpha (0.13f)); g.fillPath (body); line (body, 0.9f, th);
        for (float side : { -1.0f, 1.0f }) { juce::Path p; run (p, side * half, wob, false, true); run (p, side * (half - lip * 2), wob, true, false); p.closeSubPath(); g.setColour (c.withAlpha (0.32f)); g.fillPath (p); line (p, 0.9f, th * 0.8f); }
        return;
    }
    if (s.kind == M::Bell)
    {
        // a bell from the side opening out into a gong face-on
        const float R = juce::jmin (o.getWidth() * 0.30f, o.getHeight() * 0.46f) * big, cx = o.getCentreX(), cy = o.getCentreY();
        const int rings = small ? 5 : 9; const float shake = amp * (small ? 0.12f : 0.45f);
        for (int k = 0; k < rings; ++k)
        {
            const float f = (float) (k + 1) / (float) rings;
            juce::Path p;
            for (int i = 0; i <= 72; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * (float) i / 72.0f;
                const float gx = std::cos (a) * R * f, gy = std::sin (a) * R * f;
                // the bell: rings stacked up its height, wider towards the lip
                const float w = R * (0.34f + 0.62f * std::pow (f, 2.6f)), yy = -R * 0.95f + 1.8f * R * f;
                const float bx = std::cos (a) * w, by = yy + std::sin (a) * w * 0.22f;
                const float q = shake * std::sin (a * 4.0f) * f * wob * (k % 2 ? 1.0f : -1.0f);
                const juce::Point<float> v (cx + bx + (gx - bx) * m, cy + by + (gy - by) * m + q);
                if (i == 0) p.startNewSubPath (v); else p.lineTo (v);
            }
            p.closeSubPath();
            if (k == rings - 1) { g.setColour (c.withAlpha (0.10f)); g.fillPath (p); }
            line (p, k == rings - 1 ? 0.95f : 0.18f + 0.4f * f, k == rings - 1 ? th * 1.2f : th * 0.7f);
        }
        // the bell's two sides, crown to lip, gone by the time it is a gong
        if (m < 0.7f)
            for (float side : { -1.0f, 1.0f })
            {
                juce::Path p;
                for (int i = 0; i <= 30; ++i) { const float f = (float) i / 30.0f, w = R * (0.34f + 0.62f * std::pow (f, 2.6f)); const juce::Point<float> v (cx + side * (w + (R * f - w) * m), cy + (-R * 0.95f + 1.8f * R * f) * (1.0f - m)); if (i == 0) p.startNewSubPath (v); else p.lineTo (v); }
                line (p, 0.95f * (0.7f - m) / 0.7f, th * 1.2f);
            }
        return;
    }
    if (s.kind == M::Wire)
    {
        const int strands = 1 + (int) (m * 6.0f);
        const float sag = o.getHeight() * 0.16f * m;
        for (int k = 0; k < strands; ++k)
            for (int gh = small ? 0 : -2; gh <= (small ? 0 : 2); ++gh)
            {
                juce::Path p; const float off = ((float) k - (float) (strands - 1) * 0.5f) * (small ? 3.0f : 6.0f);
                for (int i = 0; i <= 60; ++i)
                {
                    const float t = (float) i / 60.0f, e = std::sin (juce::MathConstants<float>::pi * t);
                    const float y = o.getCentreY() + off * (0.4f + 0.6f * std::sin (t * 9.0f + (float) k)) + sag * (e - 0.5f) + amp * 1.8f * e * std::sin (t * juce::MathConstants<float>::pi * 3.0f + (float) k * 0.5f) * (gh == 0 ? wob : (float) gh * 0.6f);
                    if (i == 0) p.startNewSubPath (o.getX(), y); else p.lineTo (o.getX() + o.getWidth() * t, y);
                }
                line (p, gh == 0 ? 0.95f : 0.2f, gh == 0 ? th * (1.0f + s.size) : 0.9f);
            }
        for (float x : { o.getX(), o.getRight() }) { g.setColour (c.withAlpha (0.5f)); g.fillRoundedRectangle (x - 2.5f, o.getCentreY() - o.getHeight() * 0.22f, 5.0f, o.getHeight() * 0.44f, 2.5f); }
        return;
    }
    if (s.kind == M::Skin)
    {
        const float rx = o.getWidth() * 0.42f * big, ry = o.getHeight() * juce::jmap (m, 0.20f, 0.26f) * big, cx = o.getCentreX(), cy = o.getCentreY() - (1 - m) * o.getHeight() * 0.13f;
        const int rings = small ? 5 : 11;
        for (int k = rings; k >= 1; --k)
        {
            const float f = (float) k / (float) rings; juce::Path p;
            for (int i = 0; i <= 64; ++i) { const float a = juce::MathConstants<float>::twoPi * (float) i / 64.0f; const float h = amp * 2.4f * std::cos (f * 5.0f) * (1 - f) * wob; const juce::Point<float> v (cx + std::cos (a) * rx * f, cy + std::sin (a) * ry * f - h); if (i == 0) p.startNewSubPath (v); else p.lineTo (v); }
            p.closeSubPath();
            if (k == rings) { g.setColour (c.withAlpha (0.12f)); g.fillPath (p); }
            line (p, k == rings ? 0.95f : 0.35f, k == rings ? th * 1.3f : 0.9f);
        }
        if (m < 0.75f)
        {
            // the shell under it
            const float d = o.getHeight() * 0.38f * (0.75f - m) / 0.75f; juce::Path p;
            p.startNewSubPath (cx - rx, cy); p.lineTo (cx - rx * 0.97f, cy + d); p.addCentredArc (cx, cy + d, rx * 0.97f, ry, 0, juce::MathConstants<float>::pi * 1.5f, juce::MathConstants<float>::halfPi, false); p.lineTo (cx + rx, cy);
            line (p, 0.6f, th);
        }
        return;
    }
    if (s.kind == M::Pipe)
    {
        // a bore, and the air standing in it; towards a throat the walls soften
        auto wall = [&] (float t, float side) { const float soften = m * (0.30f * std::sin (t * 7.0f + 0.6f) + 0.16f * std::sin (t * 15.0f)); return o.getCentreY() + side * o.getHeight() * (0.13f + 0.12f * big) * (1.0f + soften + 0.5f * t * t * (0.3f + m)); };
        juce::Path top, bot, in;
        for (int i = 0; i <= 60; ++i) { const float t = (float) i / 60.0f, x = o.getX() + o.getWidth() * t; if (i == 0) { top.startNewSubPath (x, wall (t, -1)); bot.startNewSubPath (x, wall (t, 1)); } else { top.lineTo (x, wall (t, -1)); bot.lineTo (x, wall (t, 1)); } }
        in = top; for (int i = 60; i >= 0; --i) { const float t = (float) i / 60.0f; in.lineTo (o.getX() + o.getWidth() * t, wall (t, 1)); } in.closeSubPath();
        g.setColour (c.withAlpha (0.12f)); g.fillPath (in); line (top, 0.95f, th * 1.2f); line (bot, 0.95f, th * 1.2f);
        for (int k = 0; k < (small ? 3 : 7); ++k)
        {
            juce::Path p; const float ph = (float) k * 0.42f + (float) time * 1.4f;
            for (int i = 0; i <= 60; ++i) { const float t = (float) i / 60.0f, y = o.getCentreY() + (wall (t, 1) - o.getCentreY()) * 0.8f * std::sin (t * juce::MathConstants<float>::pi * 2.5f) * std::sin (ph) * (0.35f + 0.65f * juce::jmin (1.0f, ringing + 0.3f)); const float x = o.getX() + o.getWidth() * t; if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
            line (p, 0.35f, 0.9f);
        }
        return;
    }
    // a spring, whose turns come apart into links
    const int turns = small ? 9 : 15;
    const float rr = o.getHeight() * 0.2f * big;
    if (m < 0.55f)
    {
        juce::Path p;
        for (int i = 0; i <= turns * 24; ++i)
        {
            const float t = (float) i / (float) (turns * 24), a = t * (float) turns * juce::MathConstants<float>::twoPi, sq = t + 0.018f * std::sin (t * 14.0f - (float) time * 5.0f) * (0.4f + ringing);
            const juce::Point<float> v (o.getX() + o.getWidth() * sq + std::cos (a) * rr * 0.32f, o.getCentreY() + std::sin (a) * rr * (1.0f + m * 0.5f * std::sin (t * 21.0f)));
            if (i == 0) p.startNewSubPath (v); else p.lineTo (v);
        }
        line (p, 0.9f, th * 1.3f);
        return;
    }
    const int links = small ? 6 : 9;
    for (int i = 0; i < links; ++i)
    {
        const float t = ((float) i + 0.5f) / (float) links, w = o.getWidth() / (float) links * 1.3f, h = rr * (i % 2 ? 0.42f : 1.05f);
        const float y = o.getCentreY() + o.getHeight() * 0.10f * std::sin (t * juce::MathConstants<float>::pi) + amp * 1.5f * std::sin (t * 11.0f + (float) time * 8.0f);
        juce::Path p; p.addRoundedRectangle (o.getX() + o.getWidth() * t - w * 0.5f, y - h * 0.5f, w, h, h * 0.5f);
        line (p, i % 2 ? 0.65f : 0.95f, th * (i % 2 ? 2.0f : 2.4f));
    }
}
} // namespace ts::ui
