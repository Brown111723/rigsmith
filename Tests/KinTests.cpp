// What the instruments hear of each other: wires, Track A and B, making room, the Resonator, Match. RigsmithTests --kin
#include "Engine/Engine.h"
#include "Engine/Kin.h"
#include "Engine/RigMatch.h"
#include "Engine/Shelves.h"
#include <iostream>

using namespace rig;
std::vector<float> makeStrum (double sr, double seconds, bool bass);

namespace
{
int bad = 0;
void check (bool ok, const juce::String& what) { std::cout << (ok ? "ok:   " : "FAIL: ") << what << std::endl; bad += ok ? 0 : 1; }
struct Player : kin::Member
{
    Player (juce::String t, juce::String s, juce::StringArray p = { "Everything" }) : Member (std::move (p)), sound (std::move (s)) { setTrack (t); }
    juce::String kinName() const override { return getTrack() + ": " + sound; }
    juce::ValueTree kinSound() override { return what; }
    void play (int part, const float* x, int n) { publish (part, x, x, n); }
    juce::String sound; juce::ValueTree what;
};
struct Out { float peak = 0, rms = 0; bool finite = true; };
/** Runs an engine for some blocks, the other track playing `beat` (before or after it), a sine or `in` going in. */
struct Runner
{
    Engine& e; Player* other; int part = 0; std::function<float (int)> in, beat; bool first = true; int at = 0;
    Out run (int samples, int block = 256)
    {
        Out o; double s = 0; int c = 0; juce::MidiBuffer none; std::vector<float> b ((size_t) block);
        for (int k = 0; k + block <= samples; k += block)
        {
            juce::AudioBuffer<float> buf (2, block);
            for (int i = 0; i < block; ++i) { const float x = in ? in (at + i) : 0.0f; buf.setSample (0, i, x); buf.setSample (1, i, x); b[(size_t) i] = beat ? beat (at + i) : 0.0f; }
            if (other != nullptr && first) other->play (part, b.data(), block);
            e.process (buf, none);
            if (other != nullptr && ! first) other->play (part, b.data(), block);
            for (int i = 0; i < block; ++i) { const float x = buf.getSample (0, i); o.finite = o.finite && std::isfinite (x); o.peak = juce::jmax (o.peak, std::abs (x)); s += x * x; ++c; }
            at += block;
        }
        o.rms = (float) std::sqrt (s / juce::jmax (1, c)); return o;
    }
};
float sine (int i, double hz, float a) { return a * (float) std::sin (juce::MathConstants<double>::twoPi * hz * i / 48000.0); }
float kick (int i) { const int p = i % 24000; return p < 6000 ? 0.7f * (float) std::exp (-p / 1400.0) * sine (p, 60, 1) : 0.0f; }
void empty (Engine& e) { e.setState (juce::ValueTree ("Rigsmith"), false); e.prepare (48000, 256); }
float db (float x) { return juce::Decibels::gainToDecibels (x); }
}

int kinTests()
{
    bad = 0;
    {
        // names and ears
        auto drums = std::make_unique<Player> ("Drums", "Doom Mass", juce::StringArray { "Everything", "Kick", "Snare" }); Player pad ("Pad", "Viva Emptiness"); int part = 9;
        const auto ref = drums->kinRef (1);
        check (kin::heardAs (ref, nullptr, part) == drums.get() && part == 1 && kin::earName (ref) == "Drums - Kick", "a kick has a name of its own: " + kin::earName (ref));
        drums->setTrack ("Kit"); check (kin::heardAs (ref, nullptr, part) == drums.get() && kin::earName (ref) == "Kit - Kick", "a renamed track is still heard: " + kin::earName (ref));
        drums->setTrack ("Drums"); Player copy ("Drums 2", "Doom Mass", { "Everything", "Kick", "Snare" }); copy.setUid (drums->uid());
        check (kin::heardAs (copy.kinRef (1), nullptr, part) == &copy && kin::heardAs (ref, nullptr, part) == drums.get(), "a copied track and its original aren't mistaken for each other");
        check (kin::heardAs (ref, drums.get(), part) != drums.get(), "nobody hears themselves");
        kin::Ear ear; ear.listenTo (ref); ear.look (&pad); check (ear.found(), "an ear finds it");
        // read before and after the writer, in small steps: no gaps
        for (bool first : { true, false })
        {
            kin::Ear q; q.listenTo (ref); q.look (&pad); int n = 0, jumps = 0; float last = 0; bool on = false; int firstHeard = -1;
            for (int k = 0; k < 60; ++k)
            {
                std::vector<float> b (256), d (256); for (auto& x : b) x = sine (n++, 100, 0.5f);
                if (first) drums->play (1, b.data(), 256);
                q.begin (256); for (int i = 0; i < 256; i += 64) q.read (d.data() + i, 64);
                if (! first) drums->play (1, b.data(), 256);
                for (int i = 0; i < 256; ++i) { if (std::abs (d[(size_t) i] - last) > 0.012f) ++jumps; last = d[(size_t) i]; if (! on && last != 0) { on = true; firstHeard = k * 256 + i; } }
            }
            check (jumps == 0 && firstHeard >= 0 && firstHeard <= 256 + 2, juce::String (first ? "heard as it plays" : "or one block late, if it plays after") + ", without a gap (" + juce::String (firstHeard) + ")");
        }
        const int was = drums->wire (1); drums.reset(); std::vector<float> d (64, 1.0f); ear.begin (64); ear.read (d.data(), 64); check (d[10] == 0.0f, "a track that is deleted is silence"); juce::ignoreUnused (was);
    }
    {
        // making room, and the kick closing a filter
        Player drums ("Drums", "Kit", { "Everything", "Kick" });
        for (bool first : { true, false })
        {
            Engine e; empty (e); e.limiterOn = false; Runner r { e, &drums, 1, [] (int i) { return sine (i, 440, 0.25f); }, {}, first };
            const float open = r.run (48000).rms;
            e.hearTrack (0, drums.kinRef (1)); e.duckDb = 18; r.run (24000 * 2); r.beat = kick; r.run (24000 * 2);
            // just after a hit, and just before the next
            r.at = 0; r.run (512); const float in = r.run (1536).rms; r.run (24000 - 2048 - 2560); const float before = r.run (2048).rms;
            check (db (in / open) < -13 && db (before / open) > -2.0f, juce::String (first ? "" : "(playing after it) ") + "the kick makes room: " + juce::String (db (in / open), 1) + " dB on the hit, " + juce::String (db (before / open), 1) + " dB before the next");
            r.beat = {}; r.run (48000); check (std::abs (db (r.run (4800).rms / open)) < 0.5f, "and nothing without it");
            // in the project, not in the preset
            const auto preset = e.getState (false), project = e.getState (true);
            Engine f; f.setState (project, true); check (f.duckDb.load() == 18.0f && f.mods.track (0).ear.hears() == drums.kinRef (1), "a project keeps it");
            e.setState (preset, false); check (e.duckDb.load() == 18.0f && e.mods.track (0).ear.set(), "another preset leaves it alone");
        }
        Engine e; empty (e); e.limiterOn = false; auto* g = dynamic_cast<Block*> (e.insert (e.createNode (NodeType::Gain), e.getRoot(), 0)); const int level = g->indexOf ("level") >= 0 ? g->indexOf ("level") : 0;
        e.hearTrack (0, drums.kinRef (1)); auto& t = e.mods.track (0); t.set (TrackMod::pReact, 1); t.set (TrackMod::pRelease, 60); e.addModRoute (ModMatrix::firstTrack, g->id, level, -0.6f);
        Runner r { e, &drums, 1, [] (int i) { return sine (i, 440, 0.25f); }, {} }; const float open = r.run (24000).rms; r.at = 0; r.beat = kick; r.run (512); const float in = r.run (1024).rms; r.run (18000); const float after = r.run (2048).rms;
        check (in < open * 0.8f && after > open * 0.95f, "its hits move a knob (" + juce::String (db (in / open), 1) + " dB, then " + juce::String (db (after / open), 1) + ")");
        t.set (TrackMod::pReact, 0); r.at = 0; r.run (1024); check (r.run (1024).rms < open * 0.9f, "or how loud it is does");
    }
    {
        // the Resonator
        Engine e; empty (e); e.limiterOn = false; auto* o = dynamic_cast<ObjectBlock*> (e.insert (e.createNode (NodeType::Object), e.getRoot(), 0));
        const auto strum = makeStrum (48000, 3.0, false); auto in = [&] (int i) { return i < (int) strum.size() ? strum[(size_t) i] : 0.0f; };
        juce::StringArray wrong, levels; float dry = 0;
        { Engine d; empty (d); d.limiterOn = false; Runner r { d, nullptr, 0, in, {} }; dry = r.run (144000).rms; }
        for (int kind = 0; kind < ModelVoice::numKinds; ++kind) for (float morph : { 0.0f, 100.0f }) for (float mat : { 20.0f, 88.0f })
        {
            o->set (ObjectBlock::pKind, (float) kind); o->set (ObjectBlock::pMorph, morph); o->set (ObjectBlock::pMat, mat); o->set (ObjectBlock::pMix, 100); o->set (ObjectBlock::pRing, 2); e.prepare (48000, 256);
            Runner r { e, nullptr, 0, in, {} }; const auto a = r.run (144000); const auto tail = r.run (9600), late = r.run (48000 * 14); const auto end = r.run (9600);
            levels.add (juce::String (juce::roundToInt (db (a.rms / dry))));
            if (! a.finite || a.peak > 1.4f || std::abs (db (a.rms / dry)) > 9.0f || end.peak > 0.01f) wrong.add (o->objectName() + " " + juce::String (db (a.rms / dry), 1) + " dB, peak " + juce::String (a.peak, 2) + ", ends " + juce::String (db (end.peak), 0)); juce::ignoreUnused (tail, late);
        }
        check (wrong.isEmpty(), "every object rings to a guitar, about as loud, and dies away (" + levels.joinIntoString (" ") + ") " + wrong.joinIntoString ("; "));
        // rung by another track, this one silent
        Player gtr ("Guitar", "Lead"); e.hearTrack (0, gtr.kinRef()); o->set (ObjectBlock::pKind, 0); o->set (ObjectBlock::pBy, 1); e.prepare (48000, 256);
        Runner r { e, &gtr, 0, {}, in }; check (r.run (96000).rms > 0.01f, "a guitar on another track rings the plate on this one");
    }
    {
        // a tone as a sound
        Engine e; e.prepare (48000, 256); e.loadStyle (juce::jmin (3, Engine::getNumStyles() - 1));
        const auto t0 = juce::Time::getMillisecondCounterHiRes(); auto v = match::tone (e, {}, 48000);
        check (v.isValid() && v["cut"].toString().startsWith ("cut:") && v["bands"].toString().isNotEmpty(), "a guitar tone becomes a wave (" + juce::String (juce::roundToInt (juce::Time::getMillisecondCounterHiRes() - t0)) + " ms), dirts " + v["dirts"].toString() + ", bands " + v["bands"].toString());
        std::vector<float> riff; for (int i = 0; i < 48000 * 3; ++i) { const double hz = i < 72000 ? 82.41 : 110.0; const float ph = (float) std::fmod (hz * i / 48000.0, 1.0); riff.push_back (0.3f * (2 * ph - 1)); }
        auto w = match::tone (e, riff, 48000); check (w.isValid() && w["cut"].toString() != v["cut"].toString(), "and what was really played makes another");
        LayerBlock l; juce::String err; check (l.loadWave (w["cut"].toString(), err), "a layer can load it " + err);

        // Match: with a Synsmith-like sound
        LayerBlock a, b; juce::StringArray odd; shelf::read (a, "object=War drum;material=80;tune=-12", &odd); shelf::read (b, "wave=Basic shapes/Basic Shapes;cutoff=900;fdrive=40;dirt=Fuzz", &odd); check (a.isModel() && b.getBase (LayerBlock::pFDrive) > 30, "the test sound is what it says " + odd.joinIntoString ("; "));
        ReverbBlock hall; hall.set (hall.indexOf ("decay"), 7.5f); auto s = kin::describe ({ &a, &b }, nullptr, { &hall }); s.setProperty ("speeds", "24/0", nullptr);
        juce::Random rng (juce::Time::currentTimeMillis()); juce::StringArray worst; int done = 0;
        for (int k = 0; k < 24; ++k)
        {
            Engine g; g.prepare (48000, 256); g.loadStyle ((k * 7) % Engine::getNumStyles()); const auto was = g.presetName; const auto blocks = g.getState (false).toXmlString();
            const auto before = match::play (g); juce::StringArray what; const bool ok = match::make (g, s, "Pad: Viva Emptiness", rng, (float) (k % 4) / 3.0f, {}, &what);
            const auto after = match::play (g); double x = 0, y = 0; float pk = 0; for (size_t i = 0; i < before.l.size(); ++i) { x += before.l[i] * before.l[i]; y += after.l[i] * after.l[i]; pk = juce::jmax (pk, std::abs (after.l[i])); }
            const double d = 10 * std::log10 (juce::jmax (1.0e-12, y) / juce::jmax (1.0e-12, x));
            bool room = false, ring = false; std::function<void (Node&)> see = [&] (Node& n) { if (auto* c = dynamic_cast<Chain*> (&n)) for (auto& q : c->nodes) see (*q); else if (auto* sp = dynamic_cast<Split*> (&n)) for (auto& br : sp->branches) see (*br->chain); if (auto* rv = dynamic_cast<ReverbBlock*> (&n)) room = room || std::abs (rv->getBase (rv->indexOf ("decay")) - 7.5f) < 0.01f; ring = ring || n.getType() == NodeType::Object; }; see (g.getRoot());
            if (! ok || ! ring || ! room || std::abs (d) > 3.5 || ! g.presetName.contains (" with Viva Emptiness")) worst.add (g.presetName + " (" + what.joinIntoString (", ") + ")" + (ring ? "" : " no resonator") + (room ? "" : " no room") + " " + juce::String (d, 1) + " dB");
            if (k == 0) for (auto& q : what) std::cout << "      " << q << std::endl;
            if (g.undo() && g.presetName == was && g.getState (false).toXmlString().length() == blocks.length()) ++done;
            // twice isn't two of everything
            if (k < 6) { match::make (g, s, "Pad: X", rng, 0.2f); match::make (g, s, "Pad: X", rng, 0.2f); int objects = 0, eqs = 0; std::function<void (Node&)> n2 = [&] (Node& n) { if (auto* c = dynamic_cast<Chain*> (&n)) for (auto& q : c->nodes) n2 (*q); objects += n.getType() == NodeType::Object; eqs += n.presetName == "Leaves it space"; }; n2 (g.getRoot()); if (objects != 1 || eqs != 1) worst.add ("twice: " + juce::String (objects) + " resonators, " + juce::String (eqs) + " EQs"); }
        }
        check (worst.isEmpty(), "Match: 24 rigs with the pad's metal, dirt, room and speed, as loud as they were: " + worst.joinIntoString ("; "));
        check (done == 24, "each one step to undo (" + juce::String (done) + ")");
        // locked blocks stay
        Engine g; g.prepare (48000, 256); g.loadStyle (5); std::function<void (Node&)> lockAll = [&] (Node& n) { if (auto* c = dynamic_cast<Chain*> (&n)) for (auto& q : c->nodes) lockAll (*q); else if (auto* sp = dynamic_cast<Split*> (&n)) for (auto& br : sp->branches) lockAll (*br->chain); else n.locked = true; }; lockAll (g.getRoot());
        juce::StringArray ids; for (auto& n : g.getRoot().nodes) ids.add (n->toState().toXmlString()); match::make (g, s, "Pad: X", rng, 1.0f); int kept = 0; for (auto& n : g.getRoot().nodes) kept += ids.contains (n->toState().toXmlString()); check (kept == ids.size(), "locked blocks stay as they are (" + juce::String (kept) + " of " + juce::String (ids.size()) + ")");
    }
    std::cout << (bad == 0 ? "Kin: all passed" : "Kin: " + juce::String (bad) + " FAILED") << std::endl;
    return bad;
}
