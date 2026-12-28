#include "RigMatch.h"
#include "Preview.h"
#include "Randomiser.h"
#include <juce_dsp/juce_dsp.h>

namespace rig::match
{
namespace
{
template <typename F> void each (Node& n, F&& f)
{
    if (auto* c = dynamic_cast<Chain*> (&n)) for (auto& k : c->nodes) each (*k, f);
    else if (auto* s = dynamic_cast<Split*> (&n)) for (auto& b : s->branches) each (*b->chain, f);
    else if (auto* b = dynamic_cast<Block*> (&n)) f (*b);
}
void set (Block& b, const char* id, float v) { if (const int i = b.indexOf (id); i >= 0) b.set (i, v); }
void noPlugins (juce::ValueTree v)
{
    for (int i = v.getNumChildren(); --i >= 0;)
    {
        auto c = v.getChild (i);
        if (c["type"].toString() == nodeTypeToString (NodeType::Plugin)) v.removeChild (i, nullptr); else noPlugins (c);
    }
}
/** The note in a frame (0: none, or more than one). */
double noteIn (const float* x, int n, double rate)
{
    const int order = 15; const int N = 1 << order; if (n * 2 > N) return 0;
    static juce::dsp::FFT fft (order);
    std::vector<float> w ((size_t) N * 2, 0.0f); float e = 0;
    for (int i = 0; i < n; ++i) { w[(size_t) i] = x[i]; e += x[i] * x[i]; }
    if (e / (float) n < 1.0e-6f) return 0;
    fft.performRealOnlyForwardTransform (w.data());
    for (int k = 0; k <= N / 2; ++k) { const float a = w[(size_t) k * 2], b = w[(size_t) k * 2 + 1]; w[(size_t) k * 2] = a * a + b * b; w[(size_t) k * 2 + 1] = 0; }
    for (int k = N / 2 + 1; k < N; ++k) { w[(size_t) k * 2] = w[(size_t) (N - k) * 2]; w[(size_t) k * 2 + 1] = 0; }
    fft.performRealOnlyInverseTransform (w.data());
    auto at = [&] (int lag) { return w[(size_t) lag] / w[0] * (float) n / (float) (n - lag); };
    const int lo = (int) (rate / 800.0), hi = juce::jmin (n / 2, (int) (rate / 38.0));
    int best = 0; float top = 0; bool down = false;
    for (int q = 2; q < hi; ++q) { if (at (q) < 0.2f) down = true; if (down && q >= lo && at (q) > top) top = at (q); }
    if (top < 0.86f) return 0;
    down = false;
    for (int q = 2; q < hi - 1; ++q) { if (at (q) < 0.2f) down = true; if (down && q >= lo && at (q) > top * 0.93f && at (q) >= at (q - 1) && at (q) >= at (q + 1)) { best = q; break; } }
    return best > 0 ? rate / best : 0;
}
}

Take play (Engine& e, const std::vector<float>& given, double sampleRate)
{
    Take t; t.rate = sampleRate;
    auto state = e.getState (false).createCopy(); noPlugins (state);
    Engine copy; copy.setKeys (e.isKeys()); copy.setState (state, false);
    copy.inputMode = Engine::Input1;
    constexpr int block = 512; const int note = (int) t.rate, total = given.empty() ? note * 4 : (int) given.size();
    copy.prepare (t.rate, block);
    t.in = given; t.in.resize ((size_t) total, 0.0f);
    // four plucked strings, one after the other
    const int keys[4] { 40, 47, 52, 59 }; juce::Random q (5);
    for (int k = 0; k < 4 && given.empty(); ++k)
    {
        const double hz = 440.0 * std::exp2 ((keys[k] - (e.isBass() ? 12 : 0) - 69) / 12.0), period = t.rate / hz;
        std::vector<float> line ((size_t) period + 2); float z = 0, lp = 0;
        for (auto& v : line) { z += 0.55f * (q.nextFloat() * 2.0f - 1.0f - z); v = z; }
        const int len = (int) line.size() - 1; const float f = (float) (period - (int) period);
        for (int i = 0; i < note; ++i)
        {
            const auto a = (size_t) (i % (len + 1));
            const float x = line[a]; lp = 0.5f * (x + lp) * 0.9985f; line[a] = lp; juce::ignoreUnused (f);
            t.in[(size_t) (k * note + i)] = x * 0.5f * juce::jmin (1.0f, (float) (note - i) / 500.0f);
        }
    }
    t.l.assign ((size_t) total, 0.0f); t.r = t.l;
    juce::MidiBuffer none;
    for (int at = 0; at + block <= total; at += block)
    {
        std::copy_n (t.in.begin() + at, block, t.l.begin() + at); std::copy_n (t.in.begin() + at, block, t.r.begin() + at);
        float* ch[2] { t.l.data() + at, t.r.data() + at }; juce::AudioBuffer<float> b (ch, 2, block);
        copy.process (b, none);
    }
    return t;
}

juce::ValueTree tone (Engine& e, const std::vector<float>& played, double sampleRate)
{
    constexpr int size = 8192;
    std::vector<std::vector<float>> found; std::vector<float> l, r;
    auto listen = [&] (const Take& t)
    {
        found.clear();
        const int n = (int) juce::jmin (t.in.size(), t.l.size(), t.r.size()), hop = juce::jmax (size / 4, (n - size) / 60);
        for (int at = 0; at + size <= n && found.size() < 48; at += hop)
        {
            const double f0 = noteIn (t.in.data() + at, size, t.rate); if (f0 <= 0) continue;
            l.assign (t.l.begin() + at, t.l.begin() + at + size); r.assign (t.r.begin() + at, t.r.begin() + at + size);
            for (auto& m : kin::moments (l, r, t.rate, f0, 1, 128)) found.push_back (m);
        }
    };
    Take take;
    if (played.size() > 48000) { take = play (e, played, sampleRate); listen (take); }
    if (found.size() < 6) { take = play (e); listen (take); }
    if (found.size() < 3) return {};
    // each as loud as the others: it is the tone that counts
    for (auto& m : found) { float top = 1.0e-9f; for (float x : m) top = juce::jmax (top, x); for (auto& x : m) x /= top; }
    std::vector<std::vector<float>> some; for (int i = 0; i < 24; ++i) some.push_back (found[(size_t) i * found.size() / 24]);
    juce::ValueTree v ("SOUND");
    v.setProperty ("cut", LayerBlock::cutRef ("From " + e.presetName, some), nullptr);
    v.setProperty ("bands", kin::bandsText (kin::bandsOf (take.l, take.r, take.rate)), nullptr);
    juce::StringArray dirts; std::vector<Block*> rooms;
    each (e.getRoot(), [&] (Block& b)
    {
        if (b.bypassed.load()) return;
        rooms.push_back (&b);
        switch (b.getType())
        {
            case NodeType::Amp: case NodeType::TubeAmp: case NodeType::Nam: case NodeType::Overdrive: dirts.add ("1"); break;
            case NodeType::Distortion: case NodeType::Fuzz: case NodeType::BassDrive: dirts.add ("3"); break;
            case NodeType::Crusher: dirts.add ("4"); break;
            case NodeType::Punish: dirts.add ("6"); break;
            default: break;
        }
    });
    if (! dirts.isEmpty()) v.setProperty ("dirts", dirts.joinIntoString (" "), nullptr);
    const auto spaces = kin::describe ({}, nullptr, rooms);
    for (const auto& s : spaces) v.appendChild (s.createCopy(), nullptr);
    return v;
}

//==============================================================================
bool make (Engine& e, const juce::ValueTree& sound, const juce::String& name, juce::Random& rng, float amount, const juce::String& ref, juce::StringArray* what)
{
    if (! sound.hasType ("SOUND")) return false;
    amount = juce::jlimit (0.0f, 1.0f, amount);
    auto say = [what] (const juce::String& s) { if (what != nullptr) what->add (s); };
    auto range = [&rng] (float a, float b) { return a + (b - a) * rng.nextFloat(); };
    const auto theirs = kin::partsOf (sound, "layer"), sections = kin::partsOf (sound, "section"), rooms = kin::partsOf (sound, "space");

    std::vector<std::unique_ptr<LayerBlock>> models; std::vector<int> dirts; float lowest = 0;
    for (auto& t : theirs)
    {
        auto b = std::make_unique<LayerBlock>(); b->fromState (t); lowest = juce::jmin (lowest, b->getBase (LayerBlock::pTune));
        if (b->getBase (LayerBlock::pFDrive) > 1.0f) dirts.push_back (juce::roundToInt (b->getBase (LayerBlock::pDirt)));
        if (b->isModel()) models.push_back (std::move (b));
    }
    for (auto& s : sections) { MasterBlock m; m.fromState (s); if (m.getBase (MasterBlock::pDirtOn) > 0.5f) dirts.push_back (juce::roundToInt (m.getBase (MasterBlock::pDirtType))); }
    for (auto& d : juce::StringArray::fromTokens (sound["dirts"].toString(), " ", "")) dirts.push_back (d.getIntValue());

    // how loud each is from low to high, before anything changes
    const auto other = kin::bands (sound);
    const auto mine = play (e); const auto own = kin::bandsOf (mine.l, mine.r, mine.rate);

    Engine::UndoGroup group (e);
    auto& root = e.getRoot();
    auto inPlace = [&] (NodeType t) -> Block* { Block* f = nullptr; each (root, [&] (Block& b) { if (f == nullptr && b.getType() == t && ! b.locked.load()) f = &b; }); return f; };
    auto locked = [&] (Category c) { bool l = false; each (root, [&] (Block& b) { l = l || (b.getCategory() == c && b.locked.load()); }); return l; };
    auto first = [&] (std::initializer_list<Category> cs) { for (size_t i = 0; i < root.nodes.size(); ++i) { bool hit = dynamic_cast<Split*> (root.nodes[i].get()) != nullptr; for (auto c : cs) hit = hit || root.nodes[i]->getCategory() == c; if (hit) return (int) i; } return (int) root.nodes.size(); };
    // after the last amp or cabinet: where a room begins
    auto afterAmp = [&] { int at = 0; for (size_t i = 0; i < root.nodes.size(); ++i) { const auto c = root.nodes[i]->getCategory(); if (c == Category::Amp || c == Category::Cab || c == Category::Drive || dynamic_cast<Split*> (root.nodes[i].get()) != nullptr) at = (int) i + 1; } return at; };
    auto add = [&] (NodeType t, int at) { return dynamic_cast<Block*> (e.insert (e.createNode (t), root, at)); };
    bool any = false;

    // far: another amp
    if (amount > 0.72f)
        for (auto& id : [&] { juce::StringArray ids; each (root, [&] (Block& b) { if (! b.locked.load() && b.getCategory() == Category::Amp) ids.add (b.id); }); return ids; }())
        { Randomiser dice (e); dice.randomiseType (id); say ("Another amp"); any = true; break; }

    // its dirt, in front of the amp
    if (! dirts.empty() && ! locked (Category::Drive))
    {
        static const NodeType kinds[] { NodeType::Boost, NodeType::Overdrive, NodeType::Punish, NodeType::Fuzz, NodeType::Crusher, NodeType::Fuzz, NodeType::Distortion, NodeType::Distortion };
        const int d = juce::jlimit (0, 7, dirts[(size_t) rng.nextInt ((int) dirts.size())]);
        Block* b = nullptr;
        // (instead of a drive that is there, not on top of it)
        for (auto& n : root.nodes) if (b == nullptr && n->getCategory() == Category::Drive && ! n->locked.load()) b = dynamic_cast<Block*> (n.get());
        if (b != nullptr && b->getType() != kinds[d]) b = dynamic_cast<Block*> (e.replace (b->id, e.createNode (kinds[d])));
        else if (b == nullptr) b = add (kinds[d], first ({ Category::Amp, Category::Cab, Category::Delay, Category::Reverb }));
        if (b != nullptr)
        {
            const float push = range (0.2f, 0.45f) + 0.3f * amount;
            if (b->hasModels() && amount > 0.35f) { b->set (b->getModelParam(), (float) rng.nextInt (juce::roundToInt (b->getSpecs()[(size_t) b->getModelParam()].max) + 1)); b->onChoiceChanged (b->getModelParam()); }
            if (const int k = b->dirtKnob(); k >= 0) b->set (k, b->getSpecs()[(size_t) k].fromProportion (push));
            if (kinds[d] == NodeType::Punish) { set (*b, "mode", 2); set (*b, "amount", 30 + 40 * amount); }
            if (kinds[d] == NodeType::Fuzz) set (*b, "octave", d == 5 ? 1.0f : 0.0f);
            if (kinds[d] == NodeType::Crusher) { set (*b, "mix", 25 + 45 * amount); }
            b->touched(); any = true; say ("Its dirt: " + Dirt::names()[d] + ", as a " + b->getName());
        }
    }

    // what it is made of, ringing to the guitar
    if (! models.empty())
    {
        auto* b = inPlace (NodeType::Object); if (b == nullptr) b = add (NodeType::Object, afterAmp());
        if (b != nullptr)
        {
            const auto& m = *models[(size_t) rng.nextInt ((int) models.size())]; using L = LayerBlock; using O = ObjectBlock;
            const std::pair<int, int> same[] { { O::pKind, L::pKind }, { O::pMorph, L::pMorph }, { O::pSize, L::pSize }, { O::pMat, L::pMat }, { O::pStiff, L::pStiff }, { O::pBody, L::pBody }, { O::pRough, L::pRough }, { O::pChaos, L::pChaos } };
            for (auto [to, from] : same) b->set (to, m.getBase (from) + (to == O::pKind ? 0.0f : range (-14.0f, 14.0f) * amount));
            b->set (O::pRing, juce::jlimit (0.4f, 14.0f, m.getBase (L::pRing) * range (0.7f, 1.3f)));
            b->set (O::pNote, juce::jlimit (24.0f, 60.0f, 48.0f + std::round (m.getBase (L::pTune)) - (e.isBass() ? 12.0f : 0.0f)));
            b->set (O::pBy, 0); b->set (O::pMix, range (18, 30) + 22 * amount);
            b->touched(); any = true; say ("What it is made of, ringing to you: " + static_cast<O*> (b)->objectName().toLowerCase());
        }
    }

    // its room
    for (auto type : { NodeType::Delay, NodeType::Reverb })
        for (auto& s : rooms)
        {
            if (nodeTypeFromString (s["type"].toString()) != type || (type == NodeType::Delay && rng.nextFloat() < 0.4f * amount) || locked (type == NodeType::Delay ? Category::Delay : Category::Reverb)) continue;
            auto* b = inPlace (type); const bool was = b != nullptr;
            if (b == nullptr) b = add (type, type == NodeType::Delay ? juce::jmax (afterAmp(), first ({ Category::Reverb })) : (int) root.nodes.size());
            if (b == nullptr) break;
            const int mix = b->indexOf ("mix"); const float amountIn = was && mix >= 0 ? b->getBase (mix) : type == NodeType::Reverb ? 24.0f : 20.0f;
            auto v = s.createCopy(); v.setProperty ("id", b->id, nullptr); v.removeProperty ("part", nullptr);
            { const juce::ScopedLock sl (e.getLock()); b->fromState (v); }
            if (mix >= 0) b->set (mix, juce::jlimit (12.0f, 45.0f, amountIn));
            b->bypassed = false; b->touched(); any = true; say (type == NodeType::Reverb ? "Its room" : "Its echoes"); break;
        }

    // its speed: something in the rig moves as it does
    const auto speeds = juce::StringArray::fromTokens (sound["speeds"].toString(), " ", "");
    if (! speeds.isEmpty() && speeds[0].isNotEmpty())
        if (auto* o = inPlace (NodeType::Object))
        {
            const auto& s = speeds[rng.nextInt (speeds.size())]; auto& lfo = e.mods.source (1);
            float secs = juce::jmax (0.2f, s.getFloatValue());
            if (const int sync = s.fromFirstOccurrenceOf ("/", false, false).getIntValue(); sync > 0) secs = (float) (PathMod::syncBeats (sync) * 60.0 / juce::jmax (30.0, e.mods.hostBpm.load() > 0 ? e.mods.hostBpm.load() : (double) e.mods.bpm.load()));
            while (secs > 50.0f) secs *= 0.5f;
            lfo.set (LfoMod::pShape, 1); lfo.set (LfoMod::pSync, 0); lfo.set (LfoMod::pRate, 1.0f / secs); lfo.set (LfoMod::pDepth, 100);
            e.addModRoute (1, o->id, ObjectBlock::pMorph, 0.12f + 0.3f * amount); e.addModRoute (1, o->id, ObjectBlock::pPlace, 0.1f + 0.2f * amount);
            any = true; say ("Its speed: one round every " + juce::String (secs, secs < 10 ? 1 : 0) + " s");
        }

    // and space for it
    if (! locked (Category::Eq))
    {
        Block* eq = nullptr; each (root, [&] (Block& b) { if (b.getType() == NodeType::Eq && b.presetName == "Leaves it space" && ! b.locked.load()) eq = &b; });
        if (eq == nullptr) eq = add (NodeType::Eq, (int) root.nodes.size());
        if (eq != nullptr)
        {
            // where both are strongest, from 250 Hz to 4 kHz
            float top = -100, mineTop = -100; for (int i = 0; i < kin::numBands; ++i) { top = juce::jmax (top, other[(size_t) i]); mineTop = juce::jmax (mineTop, own[(size_t) i]); }
            int at = 3; float worst = -200;
            for (int i = 2; i <= 6; ++i) if (const float both = juce::jmin (other[(size_t) i] - top, own[(size_t) i] - mineTop); both > worst) { worst = both; at = i; }
            const bool low = juce::jmax (other[0], other[1]) > top - 9.0f;
            for (int i = 0; i < eq->numParams(); ++i) eq->set (i, eq->getSpecs()[(size_t) i].def);
            eq->set (EqBlock::pHpf, e.isBass() ? (low ? 55.0f : 30.0f) : low ? 125.0f : 80.0f);
            const float hz = 62.5f * std::exp2 ((float) at);
            eq->set (EqBlock::pMidFreq, hz); eq->set (EqBlock::pMid, -juce::jlimit (1.5f, 4.5f, 4.5f + worst * 0.2f)); eq->set (EqBlock::pMidQ, 1.1f);
            eq->presetName = "Leaves it space"; eq->touched(); any = true;
            say ("Space for it: " + eq->formatValue (EqBlock::pMid) + " at " + juce::String (juce::roundToInt (hz)) + " Hz" + (low && ! e.isBass() ? ", lows left to it" : ""));
        }
    }
    if (! any) return false;

    // as loud as it was
    auto power = [] (const Take& t) { double p = 0; for (size_t i = 0; i < t.l.size(); ++i) p += t.l[i] * t.l[i] + t.r[i] * t.r[i]; return p / (double) juce::jmax ((size_t) 1, t.l.size() * 2); };
    const double want = power (mine);
    for (int go = 0; go < 4 && want > 1.0e-9; ++go)
    {
        // (more than once: a limiter or a gate in the way makes one step too short)
        const double is = power (play (e)); if (is < 1.0e-9) break;
        float db = (float) (10.0 * std::log10 (want / is)); if (std::abs (db) < 0.7f) break;
        for (int i = (int) root.nodes.size(); --i >= 0 && std::abs (db) > 0.05f;)
            if (auto& n = *root.nodes[(size_t) i]; ! n.locked.load()) { const float was = n.outTrimDb.load(), to = juce::jlimit (-24.0f, 12.0f, was + db); n.outTrimDb = to; db -= to - was; if (n.getCategory() == Category::Amp || n.getCategory() == Category::Drive) break; }
    }

    if (ref.isNotEmpty() && e.mods.track (0).ear.hears().isEmpty()) e.hearTrack (0, ref);
    e.presetName = e.presetName.upToFirstOccurrenceOf (" with ", false, false) + " with " + kin::plainName (name);
    e.notifyGraphChanged(); e.markDirty();
    return true;
}
} // namespace rig::match
