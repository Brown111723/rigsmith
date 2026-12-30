#include "BestOf.h"

namespace ts::ui
{
using namespace rig::judge;
static juce::File choiceFile() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Synsmith").getChildFile ("FirstRoll.txt"); }
static int state = -1;
bool BestOf::wanted() { if (state < 0) state = choiceFile().existsAsFile() ? 0 : 1; return state == 1; }
void BestOf::setWanted (bool on) { state = on ? 1 : 0; if (on) choiceFile().deleteFile(); else { choiceFile().getParentDirectory().createDirectory(); choiceFile().replaceWithText ("The dice stop at the first."); } }
void BestOf::menu (juce::Component& under)
{
    juce::PopupMenu m; m.addSectionHeader ("From the middle of the dice on");
    m.addItem ("Make up to 40, offer the best three", true, wanted(), [] { setWanted (true); }); m.addItem ("The first one that comes (quicker)", true, ! wanted(), [] { setWanted (false); });
    const int n = Taste::get().count(); m.addSeparator(); m.addItem (n == 0 ? juce::String ("It learns from Like and Not for me") : "Forget what I liked (" + juce::String (n) + ")", n > 0, false, [] { Taste::get().forget(); });
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&under).withMinimumWidth (240));
}

BestOf::BestOf() { setSize (W, H); setVisible (false); }
void BestOf::go (float a)
{
    if (contest != nullptr || ! start) return;
    amount = a; contest = start (a); best.clear(); now = -1; said = {};
    setVisible (contest != nullptr); toFront (false); startTimerHz (25); repaint();
}
void BestOf::close() { stopTimer(); contest.reset(); best.clear(); setVisible (false); }
void BestOf::timerCallback()
{
    if (contest == nullptr) { stopTimer(); return; }
    if (contest->finished()) { tried = contest->made(); best = contest->best (3); contest.reset(); stopTimer(); words = describe (best); if (best.empty()) close(); else pick (0); }
    repaint();
}
void BestOf::pick (int i) { if (! juce::isPositiveAndBelow (i, (int) best.size())) return; now = i; if (use) use (best[(size_t) i]); if (hear) hear(); toFront (false); repaint(); }

juce::Rectangle<float> BestOf::box (int i) const { return { 14.0f + (float) i * 102.0f, 40, 98, 64 }; }
juce::Rectangle<float> BestOf::tool (int k) const { return { 326, 40.0f + (float) k * 22.0f, 92, 20 }; }      // like, not for me, more
juce::Rectangle<float> BestOf::shut() const { return { (float) W - 34, 9, 22, 22 }; }

void BestOf::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(), in = r.reduced (4); const auto m = getMouseXYRelative().toFloat();
    juce::DropShadow (juce::Colours::black.withAlpha (0.55f), 4, {}).drawForRectangle (g, in.toNearestInt()); card (g, in, 10, col::raised); g.setColour (col::line2.brighter (0.15f)); g.drawRoundedRectangle (in.reduced (0.5f), 10, 1);
    if (contest != nullptr)
    {
        label (g, "Making up to " + juce::String (contest->wanted()) + ", listening to each", { 16, 12, 330, 22 }, 13, true, col::bright);
        const juce::Rectangle<float> bar (16, 54, (float) W - 32, 8); card (g, bar, 4, well); card (g, bar.withWidth (juce::jmax (8.0f, bar.getWidth() * contest->progress())), 4, wave);
        label (g, juce::String (juce::jmin (contest->made(), contest->wanted())) + " so far", { 16, 72, 200, 18 }, 12, false, soft);
    }
    else
    {
        label (g, "The best of " + juce::String (tried), { 16, 12, 220, 22 }, 13, true, col::bright);
        for (int i = 0; i < (int) best.size(); ++i)
        {
            const auto b = box (i); const bool on = i == now, over = isMouseOver() && b.contains (m); card (g, b, 8, on ? wave.withAlpha (0.22f) : over ? chipOn : chip); if (on) { g.setColour (wave); g.drawRoundedRectangle (b.reduced (0.75f), 8, 1.5f); }
            label (g, juce::String (i + 1), { b.getX(), b.getY() + 7, b.getWidth(), 24 }, 18, true, on ? col::bright : col::text, juce::Justification::centred); label (g, words[i], { b.getX() + 4, b.getY() + 36, b.getWidth() - 8, 18 }, 12, false, on ? col::bright : soft, juce::Justification::centred);
            if (said[(size_t) i] != 0) { g.setColour (said[(size_t) i] > 0 ? taped : juce::Colour (0xffE06C6C)); g.fillEllipse (b.getRight() - 15, b.getY() + 8, 7, 7); }
        }
        static const char* const names[] { "Like it", "Not for me", "Make more" };
        for (int k = 0; k < 3; ++k) { const auto b = tool (k); const bool on = now >= 0 && k < 2 && said[(size_t) now] == (k == 0 ? 1 : -1); card (g, b, 6, on ? (k == 0 ? taped : juce::Colour (0xffE06C6C)) : isMouseOver() && b.contains (m) ? chipOn : chip); label (g, names[k], b, 11.5f, true, on ? juce::Colour (0xff14161A) : col::text, juce::Justification::centred); }
    }
    const auto x = shut(); if (isMouseOver() && x.contains (m)) card (g, x, 6, chipOn); g.setColour (soft); const auto c = x.getCentre(); g.drawLine (c.x - 4, c.y - 4, c.x + 4, c.y + 4, 1.7f); g.drawLine (c.x - 4, c.y + 4, c.x + 4, c.y - 4, 1.7f);
}
void BestOf::mouseUp (const juce::MouseEvent& e)
{
    if (shut().expanded (4).contains (e.position)) { juce::MessageManager::callAsync ([s = juce::Component::SafePointer<BestOf> (this)] { if (s != nullptr) s->close(); }); return; }
    if (contest != nullptr) return;
    for (int i = 0; i < (int) best.size(); ++i) if (box (i).contains (e.position)) { pick (i); return; }
    if (tool (2).contains (e.position)) { go (amount); return; }
    if (now < 0) return;
    for (int k = 0; k < 2; ++k) if (tool (k).contains (e.position)) { said[(size_t) now] = k == 0 ? 1 : -1; Taste::get().add (best[(size_t) now].traits, job, k == 0, best[(size_t) now].name); repaint(); }
}
juce::String BestOf::getTooltip()
{
    const auto p = getMouseXYRelative().toFloat(); if (contest != nullptr) return "Squashed, hissy, dull and silent ones are left out. Close this to stop";
    for (int i = 0; i < (int) best.size(); ++i) if (box (i).contains (p)) return "Have this one, and hear it";
    if (tool (0).contains (p)) return "The dice lean towards sounds like this from now on"; if (tool (1).contains (p)) return "The dice lean away from sounds like this from now on"; if (tool (2).contains (p)) return "Another go, starting from the one you have";
    return {};
}
juce::StringArray BestOf::describe (const std::vector<Entry>& v)
{
    using T = Traits; struct Word { int what; float unit; const char* more; const char* less; };
    static const Word words[] { { T::Crest, 3, "Punchier", "Denser" }, { T::Jumps, 2, "Busier", "Calmer" }, { T::Moves, 3, "More alive", "Steadier" }, { T::Sub, 4, "Deeper", "Lighter" }, { T::Upper, 6, "Brighter", "Darker" }, { T::Middle, 5, "Fuller", "Leaner" }, { T::Air, 8, "Airier", "Closer" }, { T::Wander, 0.4f, "Restless", "Settled" }, { T::Side, 5, "Wider", "Narrower" } };
    juce::StringArray out;
    for (size_t i = 0; i < v.size(); ++i)
    {
        juce::String best ("As you like it"); float most = 0.15f;
        for (auto& w : words) { float mean = 0; for (size_t k = 0; k < v.size(); ++k) if (k != i) mean += v[k].traits.v[(size_t) w.what] / (float) juce::jmax (1, (int) v.size() - 1); const float d = (v[i].traits.v[(size_t) w.what] - mean) / w.unit; const juce::String t (d > 0 ? w.more : w.less); if (v.size() > 1 && std::abs (d) > most && ! out.contains (t)) { most = std::abs (d); best = t; } }
        out.add (best);
    }
    return out;
}
} // namespace ts::ui
