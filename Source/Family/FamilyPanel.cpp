#include "FamilyPanel.h"

namespace ts::ui
{
using namespace rig;
static juce::Colour roleColour (int i) { static const juce::Colour c[] { juce::Colour (0xffC9A6FF), juce::Colour (0xffF2A33A), juce::Colour (0xff4FD8FF), juce::Colour (0xff3DDC97) }; return c[juce::jlimit (0, 3, i)]; }
static juce::String nowOf (const kin::Member& m) { return m.kinName().fromLastOccurrenceOf (": ", false, false); }
static juce::String trackOf (const kin::Member& m) { const auto t = m.getTrack(); return t.isNotEmpty() ? t : m.kinName().upToLastOccurrenceOf (": ", false, false); }

FamilyPanel::FamilyPanel (kin::Member& me) : parentId (me.kinId) { setSize (W, H); startTimerHz (15); }
kin::Member* FamilyPanel::parent() const { return kin::find (parentId); }

void FamilyPanel::start (juce::StringArray r) { if (todo.isEmpty() && parent() != nullptr) { said.clear(); todo = r; growing = todo[0]; wait = 3; repaint(); } }
void FamilyPanel::timerCallback()
{
    // one at a time, so that it shows what it is at
    if (! todo.isEmpty() && --wait <= 0)
    {
        auto* p = parent(); if (p == nullptr) { work.reset(); todo.clear(); growing.clear(); repaint(); return; }
        if (work == nullptr) work = std::make_unique<kin::Growing> (*p, todo, distance);
        const bool more = work->step(); said = work->problem; todo = work->todo; growing = more ? todo[0] : juce::String(); if (! more) { todo.clear(); work.reset(); } wait = 2;
    }
    repaint();
}

juce::Rectangle<float> FamilyPanel::tab (int i) const { return { 104.0f + (float) i * 108.0f, 16, 104, 32 }; }
juce::Rectangle<float> FamilyPanel::shut() const { return { (float) W - 46, 16, 32, 32 }; }
juce::Rectangle<float> FamilyPanel::source() const { return { 20, 60, (float) W - 40, 58 }; }
juce::Rectangle<float> FamilyPanel::box (int i) const { const float w = ((float) W - 52) / 2; return { 20 + (float) (i % 2) * (w + 12), 130 + (float) (i / 2) * 126, w, 116 }; }
juce::Rectangle<float> FamilyPanel::dice (int i) const { const auto b = box (i); return { b.getRight() - 46, b.getY() + 10, 36, 32 }; }
juce::Rectangle<float> FamilyPanel::lock (int i) const { return dice (i).translated (-42, 0); }
juce::Rectangle<float> FamilyPanel::slider() const { return { 24, 424, 370, 10 }; }
juce::Rectangle<float> FamilyPanel::makeIt() const { return { (float) W - 190, 398, 170, 48 }; }

void FamilyPanel::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const auto m = getMouseXYRelative().toFloat(); auto over = [&m, this] (juce::Rectangle<float> b) { return isMouseOver() && b.contains (m); };
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r, 14); card (g, r.reduced (3), 12, col::panel); g.setColour (col::line2); g.drawRoundedRectangle (r.reduced (3.5f), 12, 1);
    g.setColour (col::bright); g.setFont (Fonts::wordmark (15)); g.drawText ("MATCH", 22, 16, 90, 32, juce::Justification::centredLeft);
    static const char* const tabs[] { "This sound", "Whole song" }; for (int i = 0; i < 2; ++i) { card (g, tab (i), 7, i == 1 ? col::accent : over (tab (i)) ? chipOn : chip); label (g, tabs[i], tab (i), 12.5f, true, i == 1 ? col::bg : col::text, juce::Justification::centred); }
    label (g, "Lock what you love", { (float) W - 220, 16, 164, 32 }, 12, false, soft, juce::Justification::centredRight);
    if (over (shut())) card (g, shut(), 7, chipOn); { const auto c = shut().getCentre(); g.setColour (soft); g.drawLine (c.x - 5, c.y - 5, c.x + 5, c.y + 5, 1.6f); g.drawLine (c.x - 5, c.y + 5, c.x + 5, c.y - 5, 1.6f); }

    auto* p = parent(); card (g, source(), 10, over (source()) ? col::raised : col::card); g.setColour (col::accent.withAlpha (0.75f)); g.drawRoundedRectangle (source().reduced (0.5f), 10, 1);
    label (g, "Everything grows from", { 36, 66, 200, 18 }, 11.5f, false, soft); label (g, p != nullptr ? trackOf (*p) + ":  " + nowOf (*p) : juce::String ("Choose a sound"), { 36, 84, (float) W - 110, 26 }, 15, true, col::bright); drawDropChevron (g, { (float) W - 54, 78, 22, 22 }, soft);

    const auto mine = p != nullptr ? kin::roleOf (*p) : juce::String(); static const char* const why[] { "Held and moving, made of the same tones", "The same tones, low, on something plain", "The same tones, in time with the song", "Drums made of it, broken the same way" };
    for (int i = 0; i < 4; ++i)
    {
        const auto role = kin::roles()[i]; const auto b = box (i); auto* who = p != nullptr ? kin::inRole (role, p) : nullptr; const bool self = role == mine && who == nullptr, busy = growing == role, locked = who != nullptr && who->familyLock.load();
        card (g, b, 10, col::card); g.setColour (locked ? col::accent.withAlpha (0.6f) : col::line2); g.drawRoundedRectangle (b.reduced (0.5f), 10, 1); g.setColour (roleColour (i).withAlpha (who != nullptr || self ? 1.0f : 0.45f)); g.fillRoundedRectangle (b.getX() + 14, b.getY() + 20, 11, 11, 3);
        label (g, who != nullptr ? trackOf (*who) : role, { b.getX() + 33, b.getY() + 10, b.getWidth() - 128, 32 }, 13, false, soft);
        if (! self)
        {
            if (who != nullptr) icons::drawGlyphButton (g, lock (i), locked ? icons::LockClosed : icons::LockOpen, locked, over (lock (i)), false, col::accent);
            icons::drawGlyphButton (g, dice (i), icons::Dice, false, over (dice (i)), false, col::accent, ! locked);
        }
        const auto text = busy ? juce::String ("Growing...") : self ? juce::String ("This one") : who != nullptr ? nowOf (*who) : kin::stage().add ? juce::String ("Adds a track") : juce::String ("No track for it yet");
        g.setColour (busy ? col::accent : who != nullptr || self ? col::bright : soft); g.setFont (Fonts::ui (15, true)); g.drawFittedText (text, b.withTrimmedTop (48).withHeight (28).reduced (14, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f); label (g, self ? "The others grow from it" : why[i], b.withTrimmedTop (80).withHeight (20).reduced (14, 0), 11.5f, false, soft);
    }
    label (g, "Close family", { 24, 394, 140, 18 }, 12, false, col::text); label (g, "Distant cousins", { 254, 394, 140, 18 }, 12, false, col::text, juce::Justification::centredRight);
    const auto s = slider(); g.setColour (col::line2); g.fillRoundedRectangle (s, 5); g.setColour (col::accent); g.fillRoundedRectangle (s.withWidth (s.getWidth() * distance), 5); g.setColour (col::bright); g.fillEllipse (juce::Rectangle<float> (22, 22).withCentre ({ s.getX() + s.getWidth() * distance, s.getCentreY() }));
    card (g, makeIt(), 10, growing.isNotEmpty() ? chipOn : over (makeIt()) ? col::accent.brighter (0.15f) : col::accent); label (g, growing.isNotEmpty() ? "Growing..." : "Make a family", makeIt(), 14.5f, true, growing.isNotEmpty() ? col::text : col::bg, juce::Justification::centred);
    if (said.isNotEmpty()) { g.setColour (col::warn); g.setFont (Fonts::ui (11.5f)); g.drawFittedText (said, 24, 440, W - 230, 22, juce::Justification::centredLeft, 2, 0.8f); }
}
void FamilyPanel::mouseDown (const juce::MouseEvent& e)
{
    const auto at = e.position; if (shut().contains (at)) { if (onClose) onClose(); return; } if (tab (0).contains (at)) { if (onThisSound) onThisSound(); return; } if (! todo.isEmpty()) return;
    if (slider().expanded (12, 14).contains (at)) { sliding = true; mouseDrag (e); return; }
    if (source().contains (at))
    {
        juce::PopupMenu m; juce::Component::SafePointer<FamilyPanel> s (this); for (auto* k : kin::all()) if (! k->kinPlaysOnly()) m.addItem (trackOf (*k) + ": " + nowOf (*k), true, k->kinId == parentId, [s, id = k->kinId] { if (s != nullptr) { s->parentId = id; s->repaint(); } });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (source().toNearestInt()))); return;
    }
    auto* p = parent(); if (p == nullptr) return; const auto mine = kin::roleOf (*p);
    for (int i = 0; i < 4; ++i)
    {
        const auto role = kin::roles()[i]; auto* who = kin::inRole (role, p); if (role == mine && who == nullptr) continue;
        if (who != nullptr && lock (i).contains (at)) { who->familyLock = ! who->familyLock.load(); repaint(); return; }
        if (dice (i).contains (at) && ! (who != nullptr && who->familyLock.load())) { start ({ role }); return; }
    }
    if (makeIt().contains (at)) { juce::StringArray r; for (auto& role : kin::roles()) { auto* who = kin::inRole (role, p); if (role == mine || (who != nullptr && who->familyLock.load())) continue; r.add (role); } if (! r.isEmpty()) start (r); else { said = "Everything is locked"; repaint(); } }
}
void FamilyPanel::mouseDrag (const juce::MouseEvent& e) { if (sliding) { distance = juce::jlimit (0.0f, 1.0f, (e.position.x - slider().getX()) / slider().getWidth()); repaint(); } }
void FamilyPanel::mouseUp (const juce::MouseEvent&) { sliding = false; }
juce::String FamilyPanel::getTooltip()
{
    const auto m = getMouseXYRelative().toFloat(); for (int i = 0; i < 4; ++i) { const auto r = kin::roles()[i].toLowerCase(); if (dice (i).contains (m)) return "Another " + r + (i == 3 ? "" : " sound") + " from the same family"; if (lock (i).contains (m)) return "Keep this one: making a family leaves it alone"; }
    if (slider().expanded (12, 14).contains (m)) return "How far from it they may go"; if (source().contains (m)) return "The sound the others are made out of. Click to choose another: a guitar rig can be it too"; if (makeIt().contains (m)) return "Gives every track that isn't locked a sound made out of this one" + juce::String (kin::stage().add ? ", and adds the tracks that are missing. One Ctrl+Z takes it all back" : ""); return {};
}
} // namespace ts::ui
