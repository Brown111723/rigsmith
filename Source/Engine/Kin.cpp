#include "Kin.h"
#include "Preview.h"
#include <juce_dsp/juce_dsp.h>

namespace rig::kin
{
static juce::CriticalSection& listLock() { static juce::CriticalSection c; return c; }
static std::vector<Member*>& list() { static std::vector<Member*> v; return v; }
static int nextId() { static std::atomic<int> n { 0 }; return ++n; }

Member::Member() : kinId (nextId()) { const juce::ScopedLock sl (listLock()); list().push_back (this); }
Member::~Member() { const juce::ScopedLock sl (listLock()); auto& v = list(); v.erase (std::remove (v.begin(), v.end(), this), v.end()); }
void Member::setTrack (const juce::String& t) { const juce::ScopedLock sl (lock); track = t; }
juce::String Member::getTrack() const { const juce::ScopedLock sl (lock); return track; }
std::vector<Member*> all() { const juce::ScopedLock sl (listLock()); return list(); }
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
