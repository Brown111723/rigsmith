#include "Kin.h"
#include "Preview.h"
#include "Backstage.h"
#include <juce_dsp/juce_dsp.h>

namespace rig::kin
{
static juce::CriticalSection& listLock() { static juce::CriticalSection c; return c; }
static std::vector<Member*>& list() { static std::vector<Member*> v; return v; }
static int nextId() { static std::atomic<int> n { 0 }; return ++n; }

Member::Member (juce::StringArray p) : kinId (nextId()), parts (std::move (p)), own (juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()).getLastCharacters (8))
{
    if (backstage) return;
    for (int i = 0; i < parts.size(); ++i) wires.push_back (Wire::claim());
    const juce::ScopedLock sl (listLock()); list().push_back (this);
}
Member::~Member() { for (int w : wires) Wire::release (w); const juce::ScopedLock sl (listLock()); auto& v = list(); v.erase (std::remove (v.begin(), v.end(), this), v.end()); }
void Member::setTrack (const juce::String& t) { const juce::ScopedLock sl (lock); track = t; }
juce::String Member::getTrack() const { const juce::ScopedLock sl (lock); return track; }
std::vector<Member*> all() { const juce::ScopedLock sl (listLock()); return list(); }
juce::String Member::uid() const { const juce::ScopedLock sl (lock); return own; }
void Member::setUid (const juce::String& u) { if (u.isEmpty()) return; const juce::ScopedLock sl (lock); own = u; }
juce::String Member::role() const { const juce::ScopedLock sl (lock); return part; }
void Member::setRole (const juce::String& r) { const juce::ScopedLock sl (lock); part = r; }
const juce::StringArray& roles() { static const juce::StringArray r { "Pad", "Bass", "Machine", "Drums" }; return r; }
juce::String roleOf (const Member& m)
{
    if (m.kinPlaysOnly()) return {}; if (const auto r = m.role(); r.isNotEmpty() && m.kinCanBe (r)) return r;
    const auto t = m.getTrack().toLowerCase(); static const std::pair<const char*, const char*> names[] { { "bass", "Bass" }, { "sub", "Bass" }, { "drum", "Drums" }, { "kit", "Drums" }, { "pad", "Pad" }, { "string", "Pad" }, { "drone", "Pad" }, { "choir", "Pad" }, { "atmos", "Pad" }, { "machine", "Machine" }, { "pulse", "Machine" }, { "arp", "Machine" }, { "seq", "Machine" }, { "loop", "Machine" }, { "beat", "Machine" } };
    for (auto& [word, r] : names) if (t.contains (word) && m.kinCanBe (r)) return r;
    const auto g = m.kinGuess(); return m.kinCanBe (g) ? g : juce::String();
}
Member* inRole (const juce::String& r, const Member* not_) { for (auto* m : all()) if (m != not_ && roleOf (*m) == r) return m; return nullptr; }
Stage& stage() { static Stage s; return s; }
Growing::Growing (Member& from, const juce::StringArray& which, float d) : name (from.kinName()), fromId (from.kinId), distance (d), all (which.isEmpty())
{
    sound = from.kinSound(); if (! sound.isValid()) { problem = name + " is silent: there is nothing to grow from yet"; return; }
    const auto mine = roleOf (from); for (auto& r : roles()) if (all ? r != mine : which.contains (r)) todo.add (r);
    if (! todo.isEmpty() && stage().begin) stage().begin ("Make a family"); open = true;
}
Growing::~Growing() { if (open && stage().end) stage().end(); }
bool Growing::step()
{
    auto* from = find (fromId); if (todo.isEmpty() || from == nullptr) return false; const auto r = todo[0]; todo.remove (0); auto& host = stage();
    auto* m = inRole (r, from); if (m == nullptr && host.add) { m = host.add (r); if (m != nullptr) m->setRole (r); }
    if (m == nullptr) { nobody.add (r.toLowerCase()); problem = "Nobody here plays the " + nobody.joinIntoString (", ") + ". Open a Synsmith (or a Kitsmith for drums) on another track"; }
    else if (! (all && m->familyLock.load()) && m->kinGrow (sound, name, r, distance)) { m->setRole (r); made.add (r + ": " + m->kinName().fromLastOccurrenceOf (": ", false, false)); }
    return ! todo.isEmpty();
}
juce::StringArray grow (Member& from, const juce::StringArray& which, float distance, juce::String* problem)
{
    Growing g (from, which, distance); while (g.step()) {} if (problem != nullptr) *problem = g.problem; return g.made;
}
juce::String Member::kinRef (int part) const { return uid() + "|" + getTrack().replaceCharacter ('|', '/') + "|" + parts[part]; }
static juce::StringArray words (const juce::String& ref) { auto w = juce::StringArray::fromTokens (ref, "|", ""); while (w.size() < 3) w.add ({}); return w; }
Member* heardAs (const juce::String& ref, const void* me, int& part)
{
    const auto w = words (ref); Member* best = nullptr; int found = 0;
    for (auto* m : all())
    {
        if ((const void*) m == me) continue;
        // (a copied track has its original's number: its name tells them apart)
        const bool same = w[0].isNotEmpty() && m->uid() == w[0], named = w[1].isNotEmpty() && m->getTrack().equalsIgnoreCase (w[1]);
        if (const int s = same && named ? 3 : same ? 2 : named ? 1 : 0; s > found) { best = m; found = s; }
    }
    part = best != nullptr ? juce::jmax (0, best->kinParts().indexOf (w[2], true)) : 0;
    return best;
}
juce::String earName (const juce::String& ref)
{
    if (ref.isEmpty()) return {};
    int part = 0; const auto w = words (ref);
    juce::String t = w[1], p = w[2];
    if (auto* m = heardAs (ref, nullptr, part)) { t = m->getTrack().isNotEmpty() ? m->getTrack() : m->kinName().upToFirstOccurrenceOf (":", false, false); p = part > 0 ? m->kinParts()[part] : juce::String();
        // (two on one track, an instrument and a rig after it: which)
        int same = 0; for (auto* o : all()) same += o->getTrack().isNotEmpty() && o->getTrack() == m->getTrack(); if (same > 1) t += ", " + m->kinName().fromFirstOccurrenceOf (m->getTrack() + ": ", false, false); }
    if (p == "Everything") p.clear();
    return (t.isEmpty() ? juce::String ("Another track") : t) + (p.isEmpty() ? juce::String() : " - " + p);
}
std::vector<Heard> audible (const void* me)
{
    std::vector<Heard> v;
    for (auto* m : all()) if ((const void*) m != me) for (int i = 0; i < m->kinParts().size(); ++i) v.push_back ({ m->kinRef (i), earName (m->kinRef (i)), m->kinId, i });
    return v;
}
Member* find (int id) { for (auto* m : all()) if (m->kinId == id) return m; return nullptr; }

juce::ValueTree describe (const std::vector<LayerBlock*>& layers, const MasterBlock* section, const std::vector<Block*>& effects)
{
    juce::ValueTree v ("SOUND");
    for (auto* l : layers) { auto s = l->toState().createCopy(); s.setProperty ("part", "layer", nullptr); v.appendChild (s, nullptr); }
    if (section != nullptr) { auto s = section->toState().createCopy(); s.setProperty ("part", "section", nullptr); v.appendChild (s, nullptr); }
    for (auto* b : effects) if (! b->bypassed.load() && (b->getType() == NodeType::Reverb || b->getType() == NodeType::Delay)) { auto s = b->toState().createCopy(); s.setProperty ("part", "space", nullptr); v.appendChild (s, nullptr); }
    return v;
}
std::vector<juce::ValueTree> partsOf (const juce::ValueTree& s, const char* what) { std::vector<juce::ValueTree> v; for (const auto& c : s) if (c.getProperty ("part").toString() == what) v.push_back (c); return v; }

std::vector<std::vector<float>> moments (const std::vector<float>& l, const std::vector<float>& r, double rate, double f0, int howMany, int harmonics)
{
    constexpr int order = 13, size = 1 << order;
    if ((int) l.size() < size || r.size() < l.size()) return {};
    juce::dsp::FFT fft (order);
    std::vector<std::vector<float>> found; std::vector<float> power;
    const int hop = juce::jmax (1, ((int) l.size() - size) / (howMany * 2 - 1));
    std::vector<float> w ((size_t) size * 2);
    for (int at = 0; at + size <= (int) l.size() && (int) found.size() < howMany * 2; at += hop)
    {
        std::vector<float> e ((size_t) harmonics, 0.0f);
        // left and right apart, so what is out of phase between them isn't lost
        for (auto* ch : { &l, &r })
        {
            std::fill (w.begin(), w.end(), 0.0f);
            for (int i = 0; i < size; ++i) w[(size_t) i] = (*ch)[(size_t) (at + i)] * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) size));
            fft.performFrequencyOnlyForwardTransform (w.data(), true);
            for (int k = 1; k < size / 2; ++k)
                if (const int h = juce::roundToInt (k * rate / size / f0); h >= 1 && h <= harmonics) e[(size_t) h - 1] += w[(size_t) k] * w[(size_t) k];
        }
        float sum = 0; for (auto& x : e) { sum += x; x = std::sqrt (x); }
        found.push_back (std::move (e)); power.push_back (sum);
    }
    if (found.empty()) return {};
    const float top = *std::max_element (power.begin(), power.end());
    if (top < 1.0e-6f) return {};
    std::vector<std::vector<float>> good, out;
    for (size_t i = 0; i < found.size(); ++i) if (power[i] > top * 1.0e-4f) good.push_back (found[i]);
    for (int i = 0; i < howMany; ++i) out.push_back (good[(size_t) juce::jmin ((int) good.size() - 1, i * (int) good.size() / howMany)]);
    return out;
}

std::vector<std::vector<float>> moments (const juce::ValueTree& s, int howMany, int harmonics)
{
    constexpr double rate = 24000.0, length = 6.0;
    std::vector<float> l, r; float low = 0;
    for (auto& t : partsOf (s, "layer"))
    {
        // the layer with nothing chopping it, as itself
        LayerBlock b; b.fromState (t); b.set (LayerBlock::pRhythm, 0.0f); b.set (LayerBlock::pDrift, 0.0f); low = juce::jmin (low, b.getBase (LayerBlock::pTune));
        const auto p = Preview::render (b.toState(), 48, length, length, rate);
        if (l.empty()) { l = p.l; r = p.r; } else for (size_t i = 0; i < juce::jmin (l.size(), p.l.size()); ++i) { l[i] += p.l[i]; r[i] += p.r[i]; }
    }
    const int octave = juce::jlimit (-24, 0, (int) std::floor (low / 12.0f + 0.01f) * 12);
    return moments (l, r, rate, 440.0 * std::exp2 ((48 + octave - 69) / 12.0), howMany, harmonics);
}

Bands bandsOf (const std::vector<float>& l, const std::vector<float>& r, double rate)
{
    constexpr int order = 12, size = 1 << order; juce::dsp::FFT fft (order); std::array<double, numBands> e {}; int frames = 0;
    std::vector<float> w ((size_t) size * 2);
    for (size_t at = 0; at + size <= juce::jmin (l.size(), r.size()); at += juce::jmax ((size_t) size, l.size() / 60), ++frames)
        for (auto* ch : { &l, &r })
        {
            std::fill (w.begin(), w.end(), 0.0f); for (int i = 0; i < size; ++i) w[(size_t) i] = (*ch)[at + (size_t) i] * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) size));
            fft.performFrequencyOnlyForwardTransform (w.data(), true);
            for (int k = 1; k < size / 2; ++k) if (const int b = juce::roundToInt (std::log2 (k * rate / size / 62.5)); b >= 0 && b < numBands) e[(size_t) b] += (double) w[(size_t) k] * w[(size_t) k];
        }
    Bands out {}; for (size_t i = 0; i < out.size(); ++i) out[i] = (float) (10.0 * std::log10 (juce::jmax (1.0e-12, e[i] / juce::jmax (1, frames)) / (size * size / 16.0))); return out;
}
juce::String bandsText (const Bands& b) { juce::StringArray a; for (float x : b) a.add (juce::String (juce::roundToInt (x))); return a.joinIntoString (" "); }
Bands bands (const juce::ValueTree& s)
{
    if (const auto t = juce::StringArray::fromTokens (s["bands"].toString(), " ", ""); t.size() >= numBands) { Bands b {}; for (int i = 0; i < numBands; ++i) b[(size_t) i] = t[i].getFloatValue(); return b; }
    constexpr double rate = 24000.0; std::vector<float> l, r;
    for (auto& t : partsOf (s, "layer")) { const auto p = Preview::render (t, 48, 2.0, 2.0, rate); if (l.empty()) { l = p.l; r = p.r; } else for (size_t i = 0; i < juce::jmin (l.size(), p.l.size()); ++i) { l[i] += p.l[i]; r[i] += p.r[i]; } }
    return bandsOf (l, r, rate);
}

juce::String plainName (const juce::String& n) { return n.fromLastOccurrenceOf (": ", false, false).upToFirstOccurrenceOf (" from ", false, false); }
juce::String cut (const juce::ValueTree& s, const juce::String& name)
{
    if (const auto c = s.getProperty ("cut").toString(); c.isNotEmpty()) return c;
    const auto m = moments (s); return m.empty() ? juce::String() : LayerBlock::cutRef ("From " + plainName (name), m);
}

static juce::File folder() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Synsmith").getChildFile ("Kept"); }
juce::StringArray kept() { juce::StringArray n; for (auto& f : folder().findChildFiles (juce::File::findFiles, false, "*.xml")) n.add (f.getFileNameWithoutExtension()); n.sort (true); return n; }
juce::ValueTree ofKept (const juce::String& name) { if (auto x = juce::parseXML (folder().getChildFile (name + ".xml"))) if (auto v = juce::ValueTree::fromXml (*x); v.hasType ("SOUND")) return v; return {}; }
bool keep (const juce::ValueTree& s, const juce::String& name)
{
    const auto n = juce::File::createLegalFileName (name).trim();
    if (! s.isValid() || n.isEmpty()) return false;
    folder().createDirectory(); const auto x = s.createXml();
    return x != nullptr && x->writeTo (folder().getChildFile (n + ".xml"));
}
void forget (const juce::String& name) { folder().getChildFile (name + ".xml").deleteFile(); }
} // namespace rig::kin
