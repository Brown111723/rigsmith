#include "Engine/Engine.h"
#include "Engine/Blocks.h"
#include "Engine/Fx.h"
#include "Engine/Hold.h"
#include "Engine/Ghost.h"
#include "Engine/Kin.h"
#include "Engine/Layer.h"
#include "Engine/Shelves.h"
#include "Engine/Preview.h"
#include <iostream>

using namespace rig;

namespace
{
/** One effect on its own, a sound through it in blocks. */
std::vector<float> through (Node& n, const std::vector<float>& in, int block = 256)
{
    std::vector<float> out; juce::AudioBuffer<float> b (2, block);
    for (size_t at = 0; at + (size_t) block <= in.size(); at += (size_t) block) { for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in.data() + at, block); n.process (b, block); out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + block); }
    return out;
}
std::vector<float> sine (float hz, double seconds, float g = 0.5f) { std::vector<float> v ((size_t) (48000 * seconds)); for (size_t i = 0; i < v.size(); ++i) v[i] = g * std::sin (6.2831853f * hz * (float) i / 48000.0f); return v; }
float rms (const std::vector<float>& v, size_t a, size_t z) { double s = 0; z = juce::jmin (z, v.size()); for (size_t i = a; i < z; ++i) s += v[i] * v[i]; return (float) std::sqrt (s / (double) juce::jmax ((size_t) 1, z - a)); }
float db (float x) { return 20.0f * std::log10 (juce::jmax (1.0e-9f, x)); }
std::unique_ptr<Block> make (Engine& e, NodeType t) { auto n = e.createNode (t); auto* b = dynamic_cast<Block*> (n.release()); b->prepare (48000.0, 256); return std::unique_ptr<Block> (b); }
}

void rangeTests (std::function<void (bool, const juce::String&)> check)
{
    Engine e; e.prepare (48000.0, 256);
    auto quiet = [&e] { auto b = make (e, NodeType::Gain); b->set (0, b->getSpecs()[0].min); return b; };   // as far down as it goes
    {
        // an effect that does nothing, on a range: the sound is as it was
        juce::String worst; float most = 0;
        for (float hz : { 60.0f, 200.0f, 420.0f, 1000.0f, 2500.0f, 9000.0f }) { auto b = make (e, NodeType::Gain); b->rangeOn = true; b->rangeLo = 400.0f; b->rangeHi = 2600.0f; const auto y = through (*b, sine (hz, 0.6)); const float d = std::abs (db (rms (y, 14400, 28000)) - db (0.5f * 0.70711f)); if (d > most) { most = d; worst = juce::String (hz, 0) + " Hz " + juce::String (d, 2) + " dB"; } }
        check (most < 0.1f, "range: the two sides add up to the sound again (" + worst + ")");
        auto level = [&] (float hz, bool only) { auto b = quiet(); b->rangeOn = true; b->rangeLo = 400.0f; b->rangeHi = 2600.0f; b->rangeOnly = only; return db (rms (through (*b, sine (hz, 0.6)), 14400, 28000)) - db (0.5f * 0.70711f); };
        const float below = level (60, false), in = level (1000, false), above = level (12000, false), alone = level (60, true);
        check (below > -0.3f && above > -0.3f && in < -25 && alone < -25, "range: only what is inside goes in (60 Hz " + juce::String (below, 1) + ", 1 kHz " + juce::String (in, 1) + ", 12 kHz " + juce::String (above, 1) + ", 60 Hz alone " + juce::String (alone, 1) + ")");
    }
    {
        // the hits and what rings: a note every half second
        std::vector<float> x; for (int k = 0; k < 6; ++k) for (int i = 0; i < 24000; ++i) x.push_back (0.6f * std::sin (6.2831853f * 220.0f * (float) i / 48000.0f) * std::exp (-(float) i / 9600.0f));
        auto part = [&] (int p) { auto b = quiet(); b->rangePart = p; const auto y = through (*b, x); const size_t at = 24000 * 4; return std::pair { db (rms (y, at + 24, at + 960) / rms (x, at + 24, at + 960)), db (rms (y, at + 9600, at + 19200) / rms (x, at + 9600, at + 19200)) }; };
        const auto hits = part (1), ring = part (2), all = part (0);
        check (hits.first < -6 && hits.second > -0.5f && ring.first > -4 && ring.second < -25 && all.first < -25, "hits or sustain: an effect on the hits leaves the ring, and the other way round (hits " + juce::String (hits.first, 1) + "/" + juce::String (hits.second, 1) + ", ring " + juce::String (ring.first, 1) + "/" + juce::String (ring.second, 1) + ")");
    }
    {
        // a low string that only rings is all ring
        std::vector<float> x; for (int i = 0; i < 48000 * 2; ++i) { float y = 0; for (int h = 1; h < 9; ++h) y += std::sin (6.2831853f * 73.42f * (float) h * (float) i / 48000.0f + (float) h) / (float) h; x.push_back (0.25f * y); }
        auto b = quiet(); b->rangePart = 1; const auto y = through (*b, x); check (std::abs (db (rms (y, 48000, 90000) / rms (x, 48000, 90000))) < 0.2f, "hits or sustain: a low D that only rings is never taken for a hit");
    }
    {
        // turned on and moved while it sounds: no clicks
        auto b = make (e, NodeType::Gain); const auto x = sine (300, 1.0); std::vector<float> y; juce::AudioBuffer<float> q (2, 256); float jump = 0, last = 0;
        for (int at = 0; at + 256 <= (int) x.size(); at += 256) { if (at == 256 * 30) { b->rangeOn = true; b->rangeLo = 500.0f; } if (at == 256 * 70) b->rangeLo = 100.0f; if (at == 256 * 110) b->rangeOn = false; for (int c = 0; c < 2; ++c) q.copyFrom (c, 0, x.data() + at, 256); b->process (q, 256); for (int i = 0; i < 256; ++i) { const float v = q.getSample (0, i); if (at > 0) jump = juce::jmax (jump, std::abs (v - last)); last = v; } }
        check (jump < 0.5f * 6.2831853f * 300.0f / 48000.0f * 1.6f, "range: turned on, moved and off again without a click (" + juce::String (jump, 4) + ")");
    }
    {
        auto b = make (e, NodeType::Overdrive); b->rangeOn = true; b->rangeLo = 320.0f; b->rangeHi = 6500.0f; b->rangePart = 1; auto c = make (e, NodeType::Overdrive); c->fromState (b->toState()); auto d = make (e, NodeType::Overdrive); c->rangeText();
        check (c->rangeOn.load() && std::abs (c->rangeLo.load() - 320) < 1 && c->rangePart.load() == 1 && c->rangeText() == "320 Hz - 6.5 kHz, hits" && ! d->toState().hasProperty ("rangeLo"), "range: saved with the effect (" + c->rangeText() + ")");
    }
    {
        // asleep when nothing plays, and the same as ever when something does
        int never = 0, late = 0; juce::StringArray which;
        for (auto t : { NodeType::Overdrive, NodeType::Comp, NodeType::Eq, NodeType::Chorus, NodeType::Reverb, NodeType::Delay, NodeType::Dimension, NodeType::Punish, NodeType::Pitch })
        {
            auto b = make (e, t); std::vector<float> x = sine (200, 0.4); x.resize (48000 * 40, 0.0f); through (*b, x); if (! b->isResting()) { ++never; which.add (b->getName()); }
            const auto y = through (*b, sine (200, 0.4)); if (b->isResting() || rms (y, 9600, 19200) < 0.02f) ++late;
        }
        check (never == 0 && late == 0, "sleep: effects rest when nothing plays and wake at once " + which.joinIntoString (", "));
        auto b = make (e, NodeType::Reverb); std::vector<float> x = sine (200, 0.4); x.resize (48000 * 40, 0.0f); through (*b, x); std::vector<float> z (48000 * 20, 0.0f); const auto t0 = juce::Time::getMillisecondCounterHiRes(); through (*b, z); const double slept = juce::Time::getMillisecondCounterHiRes() - t0;
        auto w = make (e, NodeType::Reverb); const auto loud = sine (200, 20.0); const auto t1 = juce::Time::getMillisecondCounterHiRes(); through (*w, loud); const double awake = juce::Time::getMillisecondCounterHiRes() - t1;
        check (slept < awake * 0.25, "sleep: a reverb asleep costs " + juce::String (slept / 200.0, 3) + " % of a core, awake " + juce::String (awake / 200.0, 2) + " %");
    }

    // ---- Hold
    {
        auto tone = [] (const std::vector<float>& v, size_t a, size_t n, float hz) { double c = 0, s2 = 0; for (size_t i = 0; i < n && a + i < v.size(); ++i) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (double) i / (double) n), t = 6.283185307 * hz * (double) i / 48000.0; c += w * v[a + i] * std::cos (t); s2 += w * v[a + i] * std::sin (t); } return (float) (4.0 * std::sqrt (c * c + s2 * s2) / (double) n); };
        // a D minor chord, struck, that dies away in a second and a half
        const float notes[] { 73.42f, 110.0f, 146.83f, 174.61f, 220.0f }; std::vector<float> x (48000 * 12, 0.0f); for (float f : notes) for (int h = 1; h < 6; ++h) for (size_t i = 0; i < 48000 * 3; ++i) x[i] += 0.07f / (float) h * std::sin (6.2831853f * f * (float) h * (float) i / 48000.0f) * std::exp (-(float) i / 24000.0f);
        auto hold = [&] (int into, float drift, double press, double release, double* worst = nullptr)
        {
            auto b = make (e, NodeType::Hold); b->set (HoldBlock::pInto, (float) into); b->set (HoldBlock::pDrift, drift); b->set (HoldBlock::pFoot, 0); b->set (HoldBlock::pDark, 10); std::vector<float> out; juce::AudioBuffer<float> q (2, 128); double most = 0;
            for (size_t at = 0; at + 128 <= x.size(); at += 128) { const double t = (double) at / 48000; b->set (HoldBlock::pOn, t >= press && t < release ? 1.0f : 0.0f); for (int c = 0; c < 2; ++c) q.copyFrom (c, 0, x.data() + at, 128); const auto t0 = juce::Time::getHighResolutionTicks(); b->process (q, 128); most = juce::jmax (most, juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0) * 1000); out.insert (out.end(), q.getReadPointer (0), q.getReadPointer (0) + 128); }
            if (worst != nullptr) *worst = most; return out;
        };
        double worst = 0; const auto y = hold (0, 0, 0.5, 9.0, &worst); juce::String said; bool there = true; for (float f : notes) { const float a = tone (y, 48000 * 4, 24000, f), z = tone (y, 48000 * 8, 24000, f), was = tone (x, 9600, 12000, f); said << juce::roundToInt (db (a / was)) << "/" << juce::roundToInt (db (z / was)) << " "; there = there && std::abs (db (a / was)) < 9 && std::abs (db (z / a)) < 2; }
        const float off = tone (y, 48000 * 4, 48000, 128.0f), on = tone (y, 48000 * 4, 48000, 146.83f);
        check (there && db (off / on) < -25, "hold: the chord goes on, every note of it, in tune and as loud (" + said + "dB at 4 s / 8 s; between the notes " + juce::String (db (off / on), 0) + ")");
        check (rms (y, 48000 * 11, 48000 * 12) < 0.05f * rms (y, 48000 * 7, 48000 * 8), "hold: let go, it goes");
        check (worst < 2.67, "hold: the most one block of 128 took: " + juce::String (worst, 2) + " ms of 2.67");
        juce::StringArray levels; bool fine = true; for (int into = 0; into < 4; ++into) { const auto z = hold (into, 60, 0.5, 20); float pk = 0; bool finite = true; for (float v : z) { finite = finite && std::isfinite (v); pk = juce::jmax (pk, std::abs (v)); } const float r = db (rms (z, 48000 * 4, 48000 * 11) / rms (x, 0, 24000)); levels.add (juce::String (juce::roundToInt (r))); fine = fine && finite && pk < 1.5f && std::abs (r) < 9; }
        check (fine, "hold: a string, a choir, a machine and air, each about as loud (" + levels.joinIntoString (" ") + " dB)");
        const auto choir = hold (1, 20, 0.5, 20); check (tone (choir, 48000 * 5, 48000, 110.0f / 2) > 0.1f * tone (choir, 48000 * 5, 48000, 110.0f), "hold: the choir has an octave under it");
        // pressed just before the strike: it waits for the ring
        std::vector<float> late (48000 * 2, 0.0f); late.insert (late.end(), x.begin(), x.end()); std::swap (late, x); const auto w = hold (0, 0, 1.95, 20); check (rms (w, 48000 * 6, 48000 * 7) > 0.01f, "hold: pressed early (" + juce::String (db (rms (w, 48000 * 6, 48000 * 7)), 0) + " dB)"); std::swap (late, x);
        // a recording's presses, done again
        auto b = make (e, NodeType::Hold); auto* h = dynamic_cast<HoldBlock*> (b.get()); juce::AudioBuffer<float> q (2, 256); q.clear(); RigIo::bpm = 120; RigIo::recording = true; juce::String wrote, again;
        for (int k = 0; k < 800; ++k) { RigIo::ppq = k * 256 / 24000.0; RigFeet::moved (64, k > 200 && k < 400 ? 127 : 0); b->process (q, 256); wrote << (h->isHolding() ? "1" : "0"); }
        RigIo::recording = false; auto c = make (e, NodeType::Hold); c->fromState (b->toState()); auto* h2 = dynamic_cast<HoldBlock*> (c.get()); for (int k = 0; k < 800; ++k) { RigIo::ppq = k * 256 / 24000.0; c->process (q, 256); again << (h2->isHolding() ? "1" : "0"); } RigIo::ppq = -1; RigIo::bpm = 0;
        check (h->remembered() == 2 && wrote.containsChar ('1') && wrote == again, "hold: a recording's presses are remembered, saved and played again (" + juce::String (h2->remembered()) + ")");
    }
    // ---- Ghost
    {
        struct Other : kin::Member { juce::String kinName() const override { return "Voice"; } juce::ValueTree kinSound() override { return {}; } bool kinPlaysOnly() const override { return true; } void play (const float* x, int n) { publish (0, x, x, n); } } voice;
        juce::Random r (3); std::vector<float> buzz (48000 * 4); { float ph = 0; for (auto& v : buzz) { ph += 110.0f / 48000.0f; ph -= std::floor (ph); v = 0.3f * (2 * ph - 1); } }   // (a saw: something of everything)
        // the other: a low hum for a second, a high one for a second, then nothing
        auto run = [&] (int silent, float mix) { auto b = make (e, NodeType::Ghost); auto* g = dynamic_cast<GhostBlock*> (b.get()); g->hears()->listenTo (voice.kinRef()); g->look(); b->set (GhostBlock::pMix, mix); b->set (GhostBlock::pSilent, (float) silent); std::vector<float> out; juce::AudioBuffer<float> q (2, 256); std::vector<float> o (256); for (size_t at = 0; at + 256 <= buzz.size(); at += 256) { for (size_t i = 0; i < 256; ++i) { const size_t k = at + i; o[i] = k < 48000 ? 0.3f * std::sin (6.2831853f * 220.0f * (float) k / 48000.0f) : k < 96000 ? 0.3f * std::sin (6.2831853f * 2200.0f * (float) k / 48000.0f) : 0.0f; } voice.play (o.data(), 256); for (int c = 0; c < 2; ++c) q.copyFrom (c, 0, buzz.data() + at, 256); b->process (q, 256); out.insert (out.end(), q.getReadPointer (0), q.getReadPointer (0) + 256); } return out; };
        auto bright = [] (const std::vector<float>& v, size_t a, size_t z) { float lp = 0; double lo = 0, hi = 0; for (size_t i = a; i < z; ++i) { lp += 0.08f * (v[i] - lp); lo += lp * lp; hi += (v[i] - lp) * (v[i] - lp); } return (float) (10 * std::log10 (hi / lo)); };
        const auto y = run (0, 100); const float a = bright (y, 24000, 46000), z = bright (y, 72000, 94000), gone = db (rms (y, 168000, 190000) / rms (y, 24000, 46000)); check (a < -6 && z > 8 && gone < -25, "ghost: takes the other's shape as it plays (" + juce::String (a, 0) + " dB of highs, then " + juce::String (z, 0) + "), and goes quiet with it (" + juce::String (gone, 0) + ")");
        const auto s = run (1, 100), k = run (2, 100), d = run (0, 0); float diff = 0; for (size_t i = 0; i < d.size(); ++i) diff = juce::jmax (diff, std::abs (d[i] - buzz[i]));
        check (std::abs (db (rms (s, 168000, 190000) / rms (buzz, 168000, 190000))) < 3 && db (rms (k, 168000, 190000) / rms (k, 72000, 94000)) > -6 && diff < 1.0e-6f, "ghost: or stays itself, or keeps the last shape; at nothing, it is not there (" + juce::String (db (rms (s, 168000, 190000) / rms (buzz, 168000, 190000)), 1) + ", " + juce::String (db (rms (k, 168000, 190000) / rms (k, 72000, 94000)), 1) + ", " + juce::String (diff, 6) + ")");
        auto loud = db (rms (y, 24000, 46000) / rms (buzz, 24000, 46000)); check (std::abs (loud) < 8, "ghost: about as loud as it was (" + juce::String (loud, 1) + " dB)");
        auto b = make (e, NodeType::Ghost); dynamic_cast<GhostBlock*> (b.get())->hears()->listenTo (voice.kinRef()); auto c = make (e, NodeType::Ghost); c->fromState (b->toState()); check (c->hears()->hears() == voice.kinRef() && c->getDetail().startsWith ("by "), "ghost: who it hears is saved (" + c->getDetail() + ")");
        auto t = make (e, NodeType::Ghost); auto* g = dynamic_cast<GhostBlock*> (t.get()); g->hears()->listenTo (voice.kinRef()); g->look(); t->set (GhostBlock::pMix, 100); t->set (GhostBlock::pDetail, 32); const auto t0 = juce::Time::getMillisecondCounterHiRes(); juce::AudioBuffer<float> q (2, 256); for (size_t at = 0; at + 256 <= buzz.size(); at += 256) { voice.play (buzz.data() + at, 256); for (int ch = 0; ch < 2; ++ch) q.copyFrom (ch, 0, buzz.data() + at, 256); t->process (q, 256); } std::cout << "      ghost, 32 bands: " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / 40.0, 2) << " % of a core" << std::endl;
    }
    // ---- your own objects
    {
        struct T { float hz, level, lasts; }; const std::vector<T> gate { { 91.0f, 0.12f, 1.1f }, { 184.2f, 0.9f, 3.4f }, { 311.0f, 0.5f, 2.2f }, { 486.5f, 0.35f, 1.6f }, { 742.0f, 0.3f, 1.9f }, { 1203.0f, 0.25f, 0.9f }, { 1811.0f, 0.18f, 0.7f }, { 2604.0f, 0.12f, 0.5f }, { 4120.0f, 0.08f, 0.3f } };
        auto hit = [&] (double rate) { juce::Random r (9); std::vector<float> v ((size_t) (rate * 4.5), 0.0f); for (size_t i = 0; i < v.size(); ++i) { v[i] = (r.nextFloat() - 0.5f) * 0.0006f; const double t = (double) i / rate - 0.4; if (t < 0) continue; v[i] += (r.nextFloat() - 0.5f) * 0.8f * (float) std::exp (-t / 0.002); for (auto& q : gate) v[i] += 0.35f * q.level * (float) (std::sin (6.283185307 * q.hz * t) * std::exp (-6.91 * t / q.lasts)); } return v; };
        for (double rate : { 48000.0, 44100.0 })
        {
            const auto x = hit (rate); const auto o = OwnObject::listen (x.data(), (int) x.size(), rate, "Garden gate"); int found = 0; float pitchOff = 0, longOff = 0; for (auto& q : gate) for (int i = 0; i < o.count; ++i) { const float f = o.hz * o.ratio[(size_t) i]; if (std::abs (f / q.hz - 1) < 0.01f) { ++found; pitchOff = juce::jmax (pitchOff, std::abs (f / q.hz - 1) * 1731.0f); longOff = juce::jmax (longOff, std::abs (o.lasts[(size_t) i] * o.ring / q.lasts - 1)); break; } }
            check (found == (int) gate.size() && o.count <= 14 && pitchOff < 12 && longOff < 0.35f && std::abs (o.hz - 184.2f) < 1, "own object: " + juce::String (o.count) + " tones heard of the " + juce::String ((int) gate.size()) + " there are, main note " + o.noteText() + " (at most " + juce::String (pitchOff, 1) + " cents and " + juce::String (juce::roundToInt (longOff * 100)) + " % of length out)");
            if (rate < 48000) continue;
            const auto line = o.write(); const auto* p = OwnObject::find (line); check (p != nullptr && p == OwnObject::find (line) && p->count == o.count && p->name == "Garden gate" && OwnObject::find ("rubbish") == nullptr, "own object: kept as a line of text (" + juce::String (line.length()) + " letters)");
            LayerBlock b; check (b.useOwn (line) && b.isModel() && shelf::objectName (b) == "Garden gate", "own object: a layer plays it");
            // struck at its own note it rings as it did
            auto played = [&] (LayerBlock& l, int note) { const auto q = Preview::render (l.toState(), note, 3.5, 3.5, 48000.0); return q.l; };
            const auto y = played (b, o.note()); const auto again = OwnObject::listen (y.data(), (int) y.size(), 48000.0, "x"); int same = 0; for (auto& q : gate) for (int i = 0; i < again.count; ++i) if (std::abs (again.hz * again.ratio[(size_t) i] / (q.hz * std::exp2 (((float) o.note() - (69 + 12 * std::log2 (o.hz / 440))) / 12)) - 1) < 0.008f) { ++same; break; }
            check (same >= (int) gate.size() - 2 && rms (y, 2400, 48000) > 0.01f, "own object: struck, it rings with the same tones (" + juce::String (same) + " of " + juce::String ((int) gate.size()) + "), for " + juce::String (again.ring, 1) + " s");
            LayerBlock c; c.fromState (b.toState()); LayerBlock d; const auto text = shelf::write (b); shelf::read (d, text); check (c.ownRef() == line && d.ownRef() == line && std::abs (d.getBase (LayerBlock::pRing) - b.getBase (LayerBlock::pRing)) < 0.01f, "own object: saved with the layer, and as text");
            LayerBlock t; t.useOwn (line); t.set (LayerBlock::pMorph, 100); float r[48]; const int k = ModelVoice::modeRatios (t.modelSettings(), r, 48); bool whole = true; for (int i = 0; i < k; ++i) if (r[i] > 1.9f) whole = whole && std::abs (r[i] - std::round (r[i])) < 0.01f; check (whole, "own object: pulled into tune, its tones are harmonics");
            bool fine = true; for (int ex = 0; ex < 4; ++ex) for (float size : { 5.0f, 50.0f, 95.0f }) { LayerBlock q; q.useOwn (line); q.set (LayerBlock::pExciter, (float) ex); q.set (LayerBlock::pSize, size); const auto z = played (q, 45); float pk = 0; for (float v : z) { if (! std::isfinite (v)) fine = false; pk = juce::jmax (pk, std::abs (v)); } fine = fine && pk > 0.01f && pk < 2.5f; if (! (pk > 0.01f && pk < 2.5f)) std::cout << "      " << ex << " size " << size << " peak " << pk << std::endl; } check (fine, "own object: hammered, picked, bowed and blown, tiny and huge");
            shelf::applyObject (b, "War drum"); check (b.own() == nullptr && shelf::objectName (b) == "War drum", "own object: and a built-in one takes its place");
        }
        const std::vector<float> hush (48000, 0.0f); check (OwnObject::listen (hush.data(), 48000, 48000, "x").count == 0, "own object: nothing in silence");
    }
}
