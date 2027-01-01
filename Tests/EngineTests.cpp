// Headless smoke tests for the Rigsmith engine. Build with -DRIGSMITH_TESTS=ON.
#include "Engine/Judge.h"
#include "Engine/Layer.h"
#include "Engine/Master.h"
#include "Engine/Engine.h"
#include "Engine/Randomiser.h"
#include "Engine/Synth.h"
#include "Engine/Engines.h"
#include "T3K/Tone3000.h"
#include "Engine/PluginScanner.h"
#include "Engine/FactoryPresets.h"
#include <cstdio>

using namespace rig;

static int failures = 0;
#define CHECK(cond, msg) do { if (! (cond)) { std::printf ("FAIL: %s\n", juce::String (msg).toRawUTF8()); ++failures; } else std::printf ("ok:   %s\n", juce::String (msg).toRawUTF8()); } while (0)

/** A stand-in for tone3000.com: just enough of the API for the sign-in + download flow. */
struct MockTone3000 : juce::Thread
{
    juce::StreamingSocket listener;
    int port = 0;
    juce::MemoryBlock modelBytes;
    std::atomic<int> tokenCalls { 0 }, unauthorised { 0 };
    juce::String lastTokenBody;

    MockTone3000() : juce::Thread ("mock t3k") {}
    ~MockTone3000() override { signalThreadShouldExit(); listener.close(); stopThread (2000); }
    bool start() { if (! listener.createListener (0, "127.0.0.1")) return false; port = listener.getBoundPort(); startThread(); return true; }
    juce::String origin() const { return "http://127.0.0.1:" + juce::String (port); }

    void run() override
    {
        while (! threadShouldExit())
        {
            std::unique_ptr<juce::StreamingSocket> c (listener.waitForNextConnection());
            if (c == nullptr) continue;
            juce::MemoryOutputStream in;
            char buf[4096];
            int contentLength = -1;
            for (;;)
            {
                if (c->waitUntilReady (true, 2000) != 1) break;
                const int n = c->read (buf, sizeof (buf), false);
                if (n <= 0) break;
                in.write (buf, (size_t) n);
                const auto t = in.toString();
                const int hdrEnd = t.indexOf ("\r\n\r\n");
                if (hdrEnd < 0) continue;
                if (contentLength < 0)
                {
                    contentLength = 0;
                    for (auto& line : juce::StringArray::fromLines (t.substring (0, hdrEnd)))
                        if (line.startsWithIgnoreCase ("Content-Length:")) contentLength = line.fromFirstOccurrenceOf (":", false, false).trim().getIntValue();
                }
                if ((int) in.getDataSize() >= hdrEnd + 4 + contentLength) break;
            }
            const auto req = in.toString();
            const auto line = req.upToFirstOccurrenceOf ("\r\n", false, false);
            const auto method = line.upToFirstOccurrenceOf (" ", false, false);
            const auto target = line.fromFirstOccurrenceOf (" ", false, false).upToFirstOccurrenceOf (" ", false, false);
            const auto path = target.upToFirstOccurrenceOf ("?", false, false);
            const auto body = req.fromFirstOccurrenceOf ("\r\n\r\n", false, false);
            const bool authed = req.contains ("Authorization: Bearer AT1");

            int status = 200;
            juce::String type = "application/json";
            juce::MemoryBlock out;
            auto json = [&] (const juce::String& j) { out.replaceAll (j.toRawUTF8(), j.getNumBytesAsUTF8()); };
            const juce::String tone = R"({"id":42,"title":"Plexi Crunch","gear":"amp-cab","format":"nam","license":"t3k",)"
                                      R"("url":"https://www.tone3000.com/tones/plexi-42","images":[],"user":{"username":"tonemaker","avatar_url":""}})";
            if (method == "POST" && path == "/api/v1/oauth/token")
            {
                ++tokenCalls;
                lastTokenBody = body;
                if (body.contains ("grant_type=authorization_code") && body.contains ("code=CODE1") && body.contains ("code_verifier="))
                    json (R"({"access_token":"AT1","refresh_token":"RT1","token_type":"bearer","expires_in":3600})");
                else { status = 400; json (R"({"error":"invalid_grant"})"); }
            }
            else if (! authed) { status = 401; ++unauthorised; json (R"({"error":"unauthorized"})"); }
            else if (path == "/api/v1/user") json (R"({"id":1,"username":"guitarist","display_name":"Guitar Ist","avatar_url":""})");
            else if (path == "/api/v1/tones/42") json (tone);
            else if (path == "/api/v1/tones/favorited") json ("{\"data\":[" + tone + "],\"page\":1,\"total\":1}");
            else if (path == "/api/v1/models")
            {
                if (target.contains ("architecture=2"))
                    json ("{\"data\":[{\"id\":7,\"tone_id\":42,\"name\":\"Crunch 5\",\"architecture_version\":\"2\",\"model_url\":\"" + origin() + "/files/7.nam\"}]}");
                else json (R"({"data":[]})");
            }
            else if (path == "/files/7.nam") { type = "application/octet-stream"; out = modelBytes; }
            else { status = 404; json ("{}"); }

            juce::String head;
            head << "HTTP/1.1 " << status << (status == 200 ? " OK" : " Error") << "\r\nContent-Type: " << type
                 << "\r\nContent-Length: " << (int) out.getSize() << "\r\nConnection: close\r\n\r\n";
            c->write (head.toRawUTF8(), (int) head.getNumBytesAsUTF8());
            if (out.getSize() > 0) c->write (out.getData(), (int) out.getSize());
            c->close();
        }
    }
};

static float runNoise (Engine& e, int blocks, int blockSize, bool* finite, float amp = 0.2f)
{
    juce::Random rnd (1);
    juce::AudioBuffer<float> buf (2, blockSize);
    juce::MidiBuffer midi;
    float peak = 0;
    *finite = true;
    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            const float x = (rnd.nextFloat() * 2.0f - 1.0f) * amp;
            buf.setSample (0, i, x);
            buf.setSample (1, i, x);
        }
        e.process (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < blockSize; ++i)
            {
                const float y = buf.getSample (ch, i);
                if (! std::isfinite (y)) *finite = false;
                peak = juce::jmax (peak, std::abs (y));
            }
    }
    return peak;
}

// The default rig's amp is a NAM block when the library has captures, else the built-in amp:
// the NAM tests swap one in.
static NamBlock* namAt (Engine& e, size_t index)
{
    auto& nodes = e.getRoot().nodes;
    if (auto* nb = dynamic_cast<NamBlock*> (nodes[index].get())) return nb;
    nodes[index] = std::make_unique<NamBlock>();
    e.prepare (e.getSampleRate(), e.getBlockSize());
    return dynamic_cast<NamBlock*> (nodes[index].get());
}

int runBench (const juce::File& models);
int checkLevels();
int runAudit (const juce::File& models);
int runCalibrate (const juce::File& models);
int auditKnobs (bool verbose);
int runCalibrateAmps();
int runCalibrateKeys (const juce::File&);
int runKeysDemo (const juce::File&, const juce::String&);
juce::String checkKeysLibrary (bool verbose);
int runAmpReport();
int runTubeReport();
int runTubeDebug (int, float, float);
int runTubeResponse (int, float, float);
int runTubeAlias (int, float);
int runTubeRender (const juce::File&, const juce::File&, int, int);
int runRigRender (const juce::File&, const juce::File&, int, int);
namespace rig { int runFit (const juce::File&, int); }

/** Synsmith's rhythms, dirts and master section (v0.35). */
static void checkRhythm()
{
    using R = RhythmIds; using L = LayerBlock; using M = MasterBlock;
    struct Rig
    {
        RigBuses buses; std::vector<std::unique_ptr<L>> layers; std::unique_ptr<M> master; std::vector<std::vector<float>> out; double ppq = -1; bool finite = true; juce::int64 at = 0;
        Rig (int n, bool withMaster)
        {
            buses.prepare (64);
            for (int i = 0; i < n; ++i) { auto b = std::make_unique<L>(); b->slot = i; b->set (L::pFType, 5); b->set (L::pAAtk, 0.1f); b->set (L::pADec, 60); b->set (L::pASus, 0); b->set (L::pARel, 5); b->set (L::pDrift, 0); layers.push_back (std::move (b)); }
            if (withMaster) master = std::make_unique<M>();
        }
        void prepare() { for (auto& l : layers) l->prepare (48000.0, 64); if (master) master->prepare (48000.0, 64); out.assign (layers.size() + 1, {}); }
        void run (double seconds, int noteAt = -1, int offAt = -1, int note = 48)
        {
            const int blocks = (int) (seconds * 750.0);
            for (int k = 0; k < blocks; ++k)
            {
                juce::MidiBuffer midi;
                if (noteAt >= 0 && noteAt / 64 == k) midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 110), noteAt % 64);
                if (offAt >= 0 && offAt / 64 == k) midi.addEvent (juce::MidiMessage::noteOff (1, note), offAt % 64);
                RigMidi::events = &midi; RigBuses::current = &buses; RigIo::offset = 0; RigIo::bpm = 120.0; RigIo::ppq = ppq >= 0 ? ppq + (double) at * 2.0 / 48000.0 : -1.0;
                juce::AudioBuffer<float> mix (2, 64); mix.clear();
                for (size_t i = 0; i < layers.size(); ++i)
                {
                    juce::AudioBuffer<float> b (2, 64); b.clear(); layers[i]->process (b, 64);
                    out[i].insert (out[i].end(), b.getReadPointer (0), b.getReadPointer (0) + 64);
                    for (int c = 0; c < 2; ++c) mix.addFrom (c, 0, b, c, 0, 64);
                }
                if (master) master->process (mix, 64);
                out.back().insert (out.back().end(), mix.getReadPointer (0), mix.getReadPointer (0) + 64);
                for (int i = 0; i < 64; ++i) finite = finite && std::isfinite (mix.getSample (0, i)) && std::isfinite (mix.getSample (1, i));
                RigMidi::events = nullptr; RigBuses::current = nullptr; RigIo::bpm = 0; RigIo::ppq = -1; at += 64;
            }
        }
        // where the sound starts up out of near silence
        static std::vector<int> onsets (const std::vector<float>& x)
        {
            std::vector<int> o; float e = 0; bool open = true;
            for (size_t i = 0; i < x.size(); ++i) { e = juce::jmax (std::abs (x[i]), e * 0.9985f); if (open && e > 0.02f) { o.push_back ((int) i); open = false; } else if (! open && e < 0.004f) open = true; }
            return o;
        }
        static double rms (const std::vector<float>& x, size_t a, size_t b) { double s = 0; b = juce::jmin (b, x.size()); for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i]; return std::sqrt (s / (double) juce::jmax ((size_t) 1, b - a)); }
    };
    auto steps = [] (Block& b, int base, std::initializer_list<float> v) { b.set (base + R::Steps, (float) v.size()); int i = 0; for (float x : v) b.set (base + R::L1 + i++, x); };
    auto near = [] (const std::vector<int>& got, std::initializer_list<int> want, int by) { if (got.size() != want.size()) return false; size_t i = 0; for (int w : want) if (std::abs (got[i++] - w) > by) return false; return true; };
    auto list = [] (const std::vector<int>& v) { juce::String s; for (int x : v) s << x << " "; return s; };
    {
        // one key held for a bar: 1 . . x  at 1/8 -> 0, 3, 4, 7 eighths; a rest is a rest; nothing after the key is up
        Rig r (2, false); auto& a = *r.layers[0]; a.set (L::pRhythm + R::On, 1); a.set (L::pRhythm + R::Mode, 1); a.set (L::pRhythm + R::Rate, 5); steps (a, L::pRhythm, { 1, 0, 0, 1 });
        auto& b = *r.layers[1]; b.set (L::pRhythm + R::On, 1); b.set (L::pRhythm + R::Mode, 1); b.set (L::pRhythm + R::Rate, 5); steps (b, L::pRhythm, { 1, 0, 0 });
        r.prepare(); r.run (3.0, 0, 95000);
        const auto x = Rig::onsets (r.out[0]), y = Rig::onsets (r.out[1]);
        CHECK (near (x, { 0, 36000, 48000, 84000 }, 80) && near (y, { 0, 36000, 72000 }, 80), "one key held is a beat: two layers, four steps against three (" + list (x) + "/ " + list (y) + ")");
    }
    {
        // on the song's grid: a key a little late still catches its step, and the next lands on the beat
        Rig r (1, false); auto& a = *r.layers[0]; a.set (L::pRhythm + R::On, 1); a.set (L::pRhythm + R::Mode, 1); a.set (L::pRhythm + R::Rate, 3); steps (a, L::pRhythm, { 1 });
        r.ppq = 8.0; r.prepare(); r.run (2.0, 2000);
        const auto x = Rig::onsets (r.out[0]);
        CHECK (near (x, { 2000, 24000, 48000, 72000 }, 80), "a late key catches its step, then the song's beat has it (" + list (x) + ")");
    }
    {
        // follow: layer 2 plays layer 1's pattern, layer 1 the master's; swing moves the second of each pair
        Rig r (2, true);
        for (int i = 0; i < 2; ++i) { auto& a = *r.layers[(size_t) i]; a.set (L::pRhythm + R::On, 1); a.set (L::pRhythm + R::Mode, 1); }
        r.layers[0]->set (L::pRhythm + R::From, 5); r.layers[1]->set (L::pRhythm + R::From, 1); r.layers[0]->set (L::pRhythm + R::Rate, 5); steps (*r.layers[0], L::pRhythm, { 1, 1 });
        r.layers[0]->set (L::pRhythm + R::Swing, 50); r.master->set (M::pRhythm + R::Rate, 3); steps (*r.master, M::pRhythm, { 1, 0 });
        r.prepare(); r.run (2.0, 6400);
        const auto x = Rig::onsets (r.out[0]), y = Rig::onsets (r.out[1]);
        CHECK (near (x, { 6400, 54400 }, 80) && near (y, { 6400, 22000, 30400, 46000, 54400, 70000, 78400, 94000 }, 90), "layers follow the master's pattern, or each other's (" + list (x) + "/ " + list (y) + ")");
    }
    {
        // gate: chops, and at depth 0 leaves alone; step pitches play a line
        Rig r (3, false); for (auto& l : r.layers) { l->set (L::pASus, 100); l->set (L::pRhythm + R::On, 1); l->set (L::pRhythm + R::Rate, 3); l->set (L::pRhythm + R::Length, 100); l->set (L::pRhythm + R::Shape, 0); steps (*l, L::pRhythm, { 1, 0 }); }
        r.layers[1]->set (L::pRhythm + R::Depth, 0); steps (*r.layers[2], L::pRhythm, { 1, 1 }); r.layers[2]->set (L::pRhythm + R::P1 + 1, 12);
        r.prepare(); r.run (1.0, 0);
        auto crossings = [] (const std::vector<float>& x, int a, int b) { int n = 0; for (int i = a + 1; i < b; ++i) if (x[(size_t) i - 1] <= 0 && x[(size_t) i] > 0) ++n; return n; };
        juce::ignoreUnused (crossings);
        // the pitch, by how well the wave matches itself one period of the low note later against half of one
        auto same = [&] (const std::vector<float>& x, int a, double lag) { double p = 0, q = 0, s = 0; const int k = (int) std::lround (lag); for (int i = a; i < a + 6000; ++i) { p += (double) x[(size_t) i] * x[(size_t) (i + k)]; q += (double) x[(size_t) i] * x[(size_t) i]; s += (double) x[(size_t) (i + k)] * x[(size_t) (i + k)]; } return p / std::sqrt (q * s + 1.0e-12); };
        const double period = 48000.0 / 130.8128;
        const double on = Rig::rms (r.out[0], 4000, 20000), off = Rig::rms (r.out[0], 28000, 44000), u1 = Rig::rms (r.out[1], 4000, 20000), u2 = Rig::rms (r.out[1], 28000, 44000), low = same (r.out[2], 8000, period / 2), high = same (r.out[2], 32000, period / 2);
        CHECK (on > 0.02 && off < on * 0.01 && std::abs (u1 - u2) < u1 * 0.2 && low < 0.8 && high > 0.9, "the gate chops as deep as it is told, and steps can carry a tune (" + juce::String (off / on, 4) + ", " + juce::String (low, 2) + " " + juce::String (high, 2) + ")");
    }
    {
        // every dirt, on a chord in a layer and on the master: finite, in level, no DC, and not the clean sound
        juce::String wrong;
        for (int t = 0; t < Dirt::numTypes; ++t) for (float d : { 25.0f, 100.0f })
        {
            Rig r (2, true); for (auto& l : r.layers) { l->set (L::pASus, 100); l->set (L::pFType, 1); l->set (L::pFCut, 3000); }
            auto& a = *r.layers[0]; a.set (L::pDirt, (float) t); a.set (L::pFDrive, d);
            r.prepare(); r.run (1.0, 0);
            const double x = Rig::rms (r.out[0], 10000, 40000), y = Rig::rms (r.out[1], 10000, 40000); double dc = 0, diff = 0; for (int i = 10000; i < 40000; ++i) { dc += r.out[0][(size_t) i] / 30000.0; diff += std::pow (r.out[0][(size_t) i] / x - r.out[1][(size_t) i] / y, 2) / 30000.0; }
            std::printf ("    %-7s %3.0f%%  %+.1f dB  different %.2f\n", Dirt::names()[t].toRawUTF8(), d, 20 * std::log10 (x / y), diff);
            if (! r.finite || x > y * 4.5 || x < y * 0.35 || std::abs (dc) > 0.02 || diff < 0.002) wrong << Dirt::names()[t] << " " << d << " ";
        }
        CHECK (wrong.isEmpty(), "eight dirts, each on its own note " + wrong);
    }
    {
        // the master: everything off is nothing at all; everything on (every filter type) stays finite and in level; tape stops and starts
        Rig clean (2, true); clean.prepare(); clean.run (0.5, 0); bool same = true; for (size_t i = 0; i < clean.out[2].size(); ++i) same = same && std::abs (clean.out[2][i] - clean.out[0][i] - clean.out[1][i]) < 1.0e-6f;
        juce::String wrong;
        for (int f = 0; f < keys::filterTypes().size(); ++f)
        {
            Rig r (2, true); for (auto& l : r.layers) l->set (L::pASus, 100);
            auto& m = *r.master; for (int p : { (int) M::pDirtOn, (int) M::pFilterOn, (int) M::pTapeOn, (int) M::pGlueOn, (int) M::pPlayOn, (int) M::pRhythm + (int) R::On }) m.set (p, 1);
            m.set (M::pFType, (float) f); m.set (M::pFRes, 90); m.set (M::pDirtType, (float) (f % Dirt::numTypes)); m.set (M::pDrive, 90); m.set (M::pWarble, 100); m.set (M::pFlutter, 100); m.set (M::pAge, 100); m.set (M::pDrops, 100); m.set (M::pSqueeze, 100); m.set (M::pWeight, 100); m.set (M::pAnalog, 100);
            r.prepare(); r.run (1.0, 0); float pk = 0; for (float x : r.out[2]) pk = juce::jmax (pk, std::abs (x));
            if (! r.finite || pk > 6.0f || pk < 0.02f) wrong << keys::filterTypes()[f] << " " << pk << " ";
        }
        Rig t (1, true); t.layers[0]->set (L::pASus, 100); t.master->set (M::pTapeOn, 1); t.prepare(); t.run (0.5, 0); t.master->set (M::pStop, 1); t.run (1.5); t.master->set (M::pStop, 0); t.run (0.5);
        const double before = Rig::rms (t.out[1], 12000, 24000), stopped = Rig::rms (t.out[1], 80000, 95000), after = Rig::rms (t.out[1], 100000, 119000);
        CHECK (same && wrong.isEmpty() && stopped < before * 0.02 && after > before * 0.5, "the master section: silent when off, sane with all of it on, and the tape stops and starts (" + wrong + juce::String (stopped / before, 3) + " " + juce::String (after / before, 2) + ")");
        // playing: one voice, tuned down, for every layer
        Rig p (1, true); p.layers[0]->set (L::pASus, 100); p.master->set (M::pPlayOn, 1); p.master->set (M::pVMode, 2); p.master->set (M::pTune, -12); p.prepare(); p.run (0.5, 0);
        CHECK (p.buses.playing.mode == 1 && p.buses.playing.tune < -11 && p.finite, "the master says how the layers are played");
    }
    {
        // Motion's drawn steps: levels, length, repeats, five of them; following a rhythm; every filter and dirt sane
        auto run = [] (MotionBlock& m, double seconds, bool tone, RigBuses* bus = nullptr)
        {
            std::vector<float> y; juce::int64 t = 0; RigIo::bpm = 120.0; RigIo::ppq = -1.0; RigBuses::current = bus; m.prepare (48000.0, 64);
            for (int k = 0; k < (int) (seconds * 750.0); ++k)
            {
                juce::AudioBuffer<float> b (2, 64);
                for (int i = 0; i < 64; ++i, ++t) { const float x = tone ? 0.5f * std::sin (0.06f * (float) t) : 0.5f * (float) (t % 6000) / 6000.0f; b.setSample (0, i, x); b.setSample (1, i, x); }
                m.process (b, 64); y.insert (y.end(), b.getReadPointer (0), b.getReadPointer (0) + 64);
            }
            RigIo::bpm = 0; RigBuses::current = nullptr; return y;
        };
        auto lev = [] (const std::vector<float>& y, int step, int size = 6000) { double s = 0; for (int i = step * size + 1500; i < step * size + 4000; ++i) s += y[(size_t) i] * y[(size_t) i]; return std::sqrt (s / 2500.0) / 0.3535; };
        MotionBlock m; m.set (MotionBlock::pSmooth, 0); m.set (MotionBlock::pSteps, 5);
        const float want[] { 1, 0, 0.5f, 0, 0.8f }; for (int i = 0; i < 5; ++i) m.setLane (MotionBlock::Levels, i, want[i]);
        const auto y = run (m, 1.5, true); bool right = true; for (int k = 0; k < 11; ++k) right = right && std::abs (lev (y, k) - want[k % 5]) < 0.06;
        m.onChoiceChanged (MotionBlock::pPattern);
        CHECK (right && m.get (MotionBlock::pOwn) < 0.5f, "Motion plays the steps you draw, five of them round and round, until you pick a pattern again");
        MotionBlock q; q.set (MotionBlock::pDepth, 0); q.setLane (MotionBlock::Repeats, 0, 0.6f);     // 4x
        const auto z = run (q, 0.25, false); bool again = true; for (int i = 100; i < 1300; ++i) again = again && std::abs (z[(size_t) i] - z[(size_t) (i + 1500)]) < 0.002f && std::abs (z[(size_t) i] - z[(size_t) (i + 4500)]) < 0.002f;
        CHECK (again && std::abs (z[9000] - 0.25f) < 0.01f, "a step at 4x plays its first quarter four times; the next is itself");
        RigBuses bus; bus.prepare (64); auto& p = bus.patterns[4]; p.set = true; p.rate = 3; p.steps = 2; p.level[0] = 1; p.level[1] = 0;
        MotionBlock f; f.set (MotionBlock::pFollow, 5); f.set (MotionBlock::pSmooth, 0); const auto w = run (f, 1.0, true, &bus);
        CHECK (lev (w, 0) > 0.9 && lev (w, 4) < 0.02 && lev (w, 2) > 0.9, "Motion keeps step with the master's rhythm");
        juce::String wrong; for (int t = 0; t < 13; ++t) { MotionBlock a; a.set (MotionBlock::pFType, (float) t); a.set (MotionBlock::pFilter, 80); a.set (MotionBlock::pFRes, 95); a.set (MotionBlock::pFSrc, 3); for (int i = 0; i < 16; ++i) a.setLane (MotionBlock::Cutoffs, i, (float) (i % 5) / 4.0f); a.set (MotionBlock::pDirt, (float) (t % 8)); a.set (MotionBlock::pDirtAmt, 80); float pk = 0; bool fin = true; for (float x : run (a, 1.0, false)) { fin = fin && std::isfinite (x); pk = juce::jmax (pk, std::abs (x)); } if (! fin || pk > 5 || pk < 0.01f) wrong << t << ":" << pk << " "; }
        CHECK (wrong.isEmpty(), "Motion's thirteen filters and eight dirts stay sane " + wrong);
    }
    {
        CloudBlock c; c.set (CloudBlock::pMix, 100); c.prepare (48000.0, 64); double in = 0, held = 0, gone = 0, junk = 0; bool finite = true;
        for (int k = 0; k < 9000; ++k)
        {
            juce::AudioBuffer<float> b (2, 64); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < 64; ++i) b.setSample (ch, i, k < 1500 ? 0.3f * std::sin (0.05f * (float) (k * 64 + i)) : 0.0f);
            if (k == 1400) c.set (CloudBlock::pFreeze, 1); if (k == 4000) c.set (CloudBlock::pFreeze, 0);
            c.process (b, 64); for (int i = 0; i < 64; ++i) { const float x = b.getSample (0, i); finite = finite && std::isfinite (x) && std::abs (x) < 1.5f; (k < 1400 ? in : k > 3000 && k < 4000 ? held : k > 8800 ? gone : junk) += x * x; }
        }
        CHECK (finite && in > 1 && held > 1 && gone < 1.0e-3, "the cloud: grains, a held moment, and quiet after");
    }
    {
        // a wave cut from another sound: its harmonics, carried in the reference; anything else is refused
        const auto ref = LayerBlock::cutRef ("From: a pad", { { 1.0f, 0.5f, 0.0f, 0.25f }, { 0.1f, 1.0f } }); juce::String err;
        LayerBlock b; const bool loads = b.loadWave (ref, err); std::vector<double> h; if (loads) for (int k = 1; k <= 4; ++k) { double x = 0, y = 0; for (int i = 0; i < 2048; ++i) { x += b.wave()->frame (0)[i] * std::cos (6.283185307 * k * i / 2048); y += b.wave()->frame (0)[i] * std::sin (6.283185307 * k * i / 2048); } h.push_back (std::sqrt (x * x + y * y)); }
        LayerBlock c; c.fromState (b.toState());
        CHECK (loads && b.wave()->frames == 2 && std::abs (h[1] / h[0] - 0.5) < 0.03 && h[2] < 0.01 * h[0] && std::abs (h[3] / h[0] - 0.25) < 0.02 && c.waveRef() == ref && b.waveName() == "From  a pad", "a cut wave has the harmonics it was given");
        CHECK (! c.loadWave ("cut:x:999:1.a", err) && ! c.loadWave ("cut:x", err) && ! c.loadWave ("cut:x:4:rubbish", err) && c.waveRef() == ref, "and a broken one is refused");
    }
}

int kinTests();
void recordingTests (std::function<void (bool, const juce::String&)> check);
void rangeTests (std::function<void (bool, const juce::String&)> check);
static int runRangeTests() { int bad = 0; rangeTests ([&bad] (bool ok, const juce::String& what) { std::cout << (ok ? "ok:   " : "FAIL: ") << what << std::endl; bad += ! ok; }); return bad; }
static int runRecordingTests() { int bad = 0; recordingTests ([&bad] (bool ok, const juce::String& what) { std::cout << (ok ? "ok:   " : "FAIL: ") << what << std::endl; bad += ! ok; }); return bad; }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; std::setvbuf (stdout, nullptr, _IOLBF, 4096);
    if (argc > 1 && juce::String (argv[1]) == "--kin") return kinTests();
    if (argc > 2 && juce::String (argv[1]) == "--listen")
    {
        // what is heard in each sound of a folder
        SoundFolder::home() = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("listen.json"); SoundFolder::home().deleteFile(); auto& f = SoundFolder::get(); const auto t0 = juce::Time::getMillisecondCounterHiRes(); f.choose (juce::File (juce::String::fromUTF8 (argv[2]))); f.wait (600000);
        for (auto& e : f.all()) std::cout << RecordingFacts::kindNames()[e.facts.kind].paddedRight (' ', 7) << e.facts.about().paddedRight (' ', 26) << juce::String (juce::roundToInt (e.facts.bright)).paddedRight (' ', 7) << juce::String (e.facts.seconds, 2).paddedRight (' ', 8) << e.name << std::endl;
        std::cout << f.count() << " sounds in " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) * 0.001, 1) << " s" << std::endl; return 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "--judge")
    {
        // what the dice's ears make of some files
        for (int i = 2; i < argc; ++i) { juce::String err; const auto r = Recording::find (juce::File::getCurrentWorkingDirectory().getChildFile (argv[i]).getFullPathName(), err); if (r == nullptr) continue; const auto t = judge::Traits::of (r->data.getReadPointer (0), r->data.getReadPointer (1), r->data.getNumSamples(), r->rate); std::cout << juce::String (judge::score (t, judge::Job::Beat), 0) << " / " << juce::String (judge::score (t, judge::Job::Held), 0) << "  " << t.text() << "  " << r->name << std::endl; }
        return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "--recordings") return runRecordingTests();
    if (argc > 1 && juce::String (argv[1]) == "--range") return runRangeTests();
    failures += runRangeTests(); failures += kinTests(); failures += runRecordingTests();
    checkRhythm();
    if (argc > 1 && juce::String (argv[1]) == "--rhythm") return failures == 0 ? 0 : 1;
    // keep the tests' settings away from the real Rigsmith.ini
    if (false)
    {
        Engine e; e.prepare (48000.0, 256);
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
        for (auto& n : e.getRoot().nodes) std::printf ("node %s\n", n->getName().toRawUTF8());
        for (int k = 0; k < 30; ++k) { buf.clear(); e.process (buf, midi); if (k % 5 == 0) std::printf ("silence %d mag %g\n", k, buf.getMagnitude (0, 256)); }
        for (int k = 0; k < 30; ++k) { for (int i = 0; i < 256; ++i) { buf.setSample (0, i, 0.1f); buf.setSample (1, i, 0.1f); } e.process (buf, midi); if (k % 5 == 0) std::printf ("dc %d mag %g s100 %g\n", k, buf.getMagnitude (0, 256), buf.getSample (0, 100)); }
        return 0;
    }
    const auto testDir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("rigsmith-tests");
    testDir.deleteRecursively();
    testDir.createDirectory();
    const auto iniPath = testDir.getChildFile ("Rigsmith.ini");
   #if JUCE_WINDOWS
    _putenv_s ("RIGSMITH_INI", iniPath.getFullPathName().toRawUTF8());
   #else
    setenv ("RIGSMITH_INI", iniPath.getFullPathName().toRawUTF8(), 1);
   #endif
    const juce::File models (argc > 1 ? argv[1] : "");
    const auto model = models.getChildFile ("wavenet_a1_standard.nam");
    for (int a = 2; a < argc; ++a)
    {
        if (juce::String (argv[a]) == "--bench") return runBench (models);
        if (juce::String (argv[a]) == "--audit") return runAudit (models);
        if (juce::String (argv[a]) == "--knobs") return auditKnobs (true);
        if (juce::String (argv[a]) == "--calibrate-amps") return runCalibrateAmps();
        if (juce::String (argv[a]) == "--designed")
        {
            // every designed sound to <dir>/<Category> - <Name>.wav (for listening)
            const juce::File dir (argv[a + 1]);
            dir.createDirectory();
            for (auto& e : keys::banks())
            {
                if (e.designed < 0 || ! e.sample) continue;
                juce::AudioBuffer<float> b; double rate = 0;
                if (! keys::readBankAudio (e, b, rate)) continue;
                auto f = dir.getChildFile (juce::File::createLegalFileName (e.category + " - " + e.name + ".wav"));
                f.deleteFile();
                juce::WavAudioFormat wav;
                std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), rate, 2, 16, {}, 0));
                if (w != nullptr) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
            }
            return 0;
        }
        if (juce::String (argv[a]) == "--keysdemo") return runKeysDemo (juce::File (argv[a + 1]), argv[a + 2]);
        if (juce::String (argv[a]) == "--calibrate-keys") return runCalibrateKeys (juce::File (argv[a + 1]));
        if (juce::String (argv[a]) == "--keys") { const auto bad = checkKeysLibrary (true); std::printf ("%s\n", bad.toRawUTF8()); return bad.isEmpty() ? 0 : 1; }
        if (juce::String (argv[a]) == "--amps") return runAmpReport();
        if (juce::String (argv[a]) == "--tubes") return runTubeReport();
        if (juce::String (argv[a]) == "--fit") return rig::runFit (juce::File (argv[a + 1]), a + 2 < argc ? juce::String (argv[a + 2]).getIntValue() : 40);
        if (juce::String (argv[a]) == "--rigrender") return runRigRender (juce::File (argv[a + 1]), juce::File (argv[a + 2]), juce::String (argv[a + 3]).getIntValue(), a + 4 < argc ? juce::String (argv[a + 4]).getIntValue() : -1);
        if (juce::String (argv[a]) == "--tuberender") return runTubeRender (juce::File (argv[a + 1]), juce::File (argv[a + 2]), juce::String (argv[a + 3]).getIntValue(), a + 4 < argc ? juce::String (argv[a + 4]).getIntValue() : -1);
        if (juce::String (argv[a]) == "--tubealias") return runTubeAlias (juce::String (argv[a + 1]).getIntValue(), (float) juce::String (argv[a + 2]).getDoubleValue());
        if (juce::String (argv[a]) == "--tuberesp") return runTubeResponse (juce::String (argv[a + 1]).getIntValue(), (float) juce::String (argv[a + 2]).getDoubleValue(), (float) juce::String (argv[a + 3]).getDoubleValue());
        if (juce::String (argv[a]) == "--tubedebug") return runTubeDebug (juce::String (argv[a + 1]).getIntValue(), (float) juce::String (argv[a + 2]).getDoubleValue(), (float) juce::String (argv[a + 3]).getDoubleValue());
        if (juce::String (argv[a]) == "--calibrate") return runCalibrate (models);
    }

    for (double sr : { 48000.0, 44100.0, 96000.0 })
    {
        std::printf ("--- %.0f Hz\n", sr);
        Engine e;
        e.prepare (sr, 256);

        auto* nam = namAt (e, 1);
        CHECK (nam != nullptr, "default rig has a NAM block");
        juce::String err;
        const bool loaded = nam->loadModel (model, err);
        if (! loaded) std::printf ("      %s\n", err.toRawUTF8());
        CHECK (loaded, "loads a .nam model");
        CHECK (nam->getInfo().resampling == (sr != 48000.0), "resamples only when rates differ");

        bool finite = false;
        float peak = runNoise (e, 200, 256, &finite);
        CHECK (finite && peak > 1.0e-4f, "single chain produces finite, non-silent audio");

        // host block bigger than prepared block
        {
            juce::AudioBuffer<float> big (2, 1000);
            big.clear();
            big.setSample (0, 0, 0.5f);
            juce::MidiBuffer m;
            e.process (big, m);
            CHECK (std::isfinite (big.getMagnitude (0, 0, 1000)), "oversized host block is chunked safely");
        }

        // wrap amp in a 3-way split, put another model in path B, try every mode
        auto* split = e.wrapInSplit (nam->id, 3);
        CHECK (split != nullptr && split->branches.size() == 3, "wrap in 3-way split");
        auto nam2 = std::make_unique<NamBlock>();
        CHECK (nam2->loadModel (models.getChildFile ("lstm.nam"), err), "loads an LSTM model");
        e.insert (std::move (nam2), *split->branches[1]->chain, 0);
        e.insert (e.createNode (NodeType::Comp), *split->branches[2]->chain, 0);

        for (int m = 0; m < 5; ++m)
        {
            split->setMode ((SplitMode) m);
            peak = runNoise (e, 60, 256, &finite);
            CHECK (finite && peak > 1.0e-4f, ("split mode " + splitModeName ((SplitMode) m) + " is finite and audible").toRawUTF8());
        }

        split->setMode (SplitMode::Split);
        split->setLevel (0, 0.7f, true);
        float sum = 0;
        for (auto& b : split->branches) sum += b->level.load();
        CHECK (std::abs (sum - 1.0f) < 1.0e-3f, "Split mode keeps levels at 100%");

        // nested split inside path C
        e.addSplit (*split->branches[2]->chain, -1, 2);
        peak = runNoise (e, 30, 256, &finite);
        CHECK (finite, "nested split is finite");

        // scenes
        e.setScene (1);
        nam = dynamic_cast<NamBlock*> (split->branches[0]->chain->nodes[0].get());
        nam->bypassed = true;
        e.storeScene();
        e.setScene (0);
        CHECK (! nam->bypassed.load(), "scene A restores bypass state");
        e.setScene (1);
        CHECK (nam->bypassed.load(), "scene B recalls its own bypass state");

        // state round trip
        const auto state = e.getState (true);
        if (argc > 2 && sr == 48000.0)
            if (auto xml = e.getState (false).createXml())
                xml->writeTo (juce::File (argv[2]));
        Engine e2;
        e2.prepare (sr, 256);
        e2.setState (state, true);
        const auto again = e2.getState (true);
        CHECK (state.getChildWithName ("Node").isEquivalentTo (again.getChildWithName ("Node")), "state round-trips exactly");
        peak = runNoise (e2, 30, 256, &finite);
        CHECK (finite && peak > 1.0e-4f, "restored rig makes sound");

        // structural edits
        auto* added = e.insert (e.createNode (NodeType::Eq), e.getRoot(), 0);
        CHECK (e.move (added->id, *split->branches[1]->chain, 0), "move block into a path");
        CHECK (! e.canDropInto (split->id, *split->branches[0]->chain), "can't drop a split into itself");
        auto* dup = e.duplicate (added->id);
        CHECK (dup != nullptr && dup->id != added->id, "duplicate gets a new id");
        e.removeBranch (*split, 2);
        CHECK (split->branches.size() == 2, "remove path");
        e.unwrapSplit (*split);
        runNoise (e, 10, 256, &finite);
        CHECK (finite, "unwrap split keeps running");
    }

    // every built-in effect at every choice setting: finite, and not silent
    {
        std::printf ("--- built-in effects\n");
        const NodeType all[] = { NodeType::Gate, NodeType::Comp, NodeType::Limiter, NodeType::Expander, NodeType::Transient,
                                 NodeType::Swell, NodeType::Overdrive, NodeType::Fuzz, NodeType::Boost, NodeType::Crusher,
                                 NodeType::Eq, NodeType::Wah, NodeType::Dimension, NodeType::Hold, NodeType::Ghost, NodeType::Chorus, NodeType::Flanger, NodeType::Phaser,
                                 NodeType::Tremolo, NodeType::Vibe, NodeType::Rotary, NodeType::Delay, NodeType::Reverb,
                                 NodeType::Pitch, NodeType::Gain, NodeType::Ir };
        for (auto t : all)
        {
            Engine e;
            e.prepare (48000.0, 256);
            e.limiterOn = false;
            auto& root = e.getRoot();
            while (! root.nodes.empty()) e.remove (root.nodes[0]->id);
            auto* n = e.insert (e.createNode (t), root, 0);
            auto* b = dynamic_cast<Block*> (n);
            bool allOk = b != nullptr;
            int choiceIdx = -1, numChoices = 1;
            for (int i = 0; b != nullptr && i < b->numParams(); ++i)
                if (b->getSpecs()[(size_t) i].isChoice()) { choiceIdx = i; numChoices = b->getSpecs()[(size_t) i].choices.size(); }
            for (int c = 0; c < numChoices && allOk; ++c)
            {
                if (choiceIdx >= 0) b->set (choiceIdx, (float) c);
                bool finite = false;
                const float pk = runNoise (e, 120, 256, &finite);
                allOk = finite && pk > 1.0e-4f && pk < 50.0f;
                if (! allOk) std::printf ("      choice %d peak %f finite %d\n", c, pk, (int) finite);
            }
            // visuals must be finite too
            for (double hz : { 30.0, 440.0, 8000.0 }) allOk = allOk && std::isfinite (b->responseDb (hz));
            for (float db : { -80.0f, -20.0f, 0.0f }) allOk = allOk && std::isfinite (b->transferDb (db));
            allOk = allOk && std::isfinite (b->shape (0.5f));
            CHECK (allOk, (n->getName() + " runs cleanly").toRawUTF8());
        }
    }

    if (argc > 3)
    {
        Engine e;
        e.prepare (48000.0, 256);
        auto& root = e.getRoot();
        while (! root.nodes.empty()) e.remove (root.nodes[0]->id);
        for (auto t : { NodeType::Gate, NodeType::Comp, NodeType::Overdrive, NodeType::Nam, NodeType::Eq, NodeType::Phaser, NodeType::Delay, NodeType::Reverb })
            e.insert (e.createNode (t), root, -1);
        juce::String err;
        dynamic_cast<NamBlock*> (root.nodes[3].get())->loadModel (models.getChildFile ("lstm.nam"), err);
        auto* eq = dynamic_cast<EqBlock*> (root.nodes[4].get());
        eq->set (EqBlock::pHpf, 90.0f); eq->set (EqBlock::pMid, -4.5f); eq->set (EqBlock::pHigh, 3.0f); eq->set (EqBlock::pLpf, 9000.0f);
        dynamic_cast<DelayBlock*> (root.nodes[6].get())->set (DelayBlock::pMode, 2.0f);
        root.nodes[2]->autoGain = true;
        if (auto xml = e.getState (false).createXml()) xml->writeTo (juce::File (argv[3]));
    }

    // DSP sanity: echoes land on time, reverb decays at about its RT60, octave up doubles pitch
    {
        auto render = [] (Block& b, std::vector<float>& in, int len)
        {
            b.prepare (48000.0, 256);
            std::vector<float> out ((size_t) len);
            juce::AudioBuffer<float> buf (2, 256);
            for (int off = 0; off < len; off += 256)
            {
                for (int i = 0; i < 256; ++i) { const float x = off + i < (int) in.size() ? in[(size_t) (off + i)] : 0.0f; buf.setSample (0, i, x); buf.setSample (1, i, x); }
                b.process (buf, 256);
                for (int i = 0; i < 256 && off + i < len; ++i) out[(size_t) (off + i)] = buf.getSample (0, i);
            }
            return out;
        };

        DelayBlock d;
        d.set (DelayBlock::pMod, 0.0f); d.set (DelayBlock::pMix, 50.0f); d.set (DelayBlock::pLowCut, 20.0f); d.set (DelayBlock::pHighCut, 20000.0f);
        std::vector<float> imp (1, 1.0f);
        auto out = render (d, imp, 48000);
        int peakAt = 0; float pk = 0;
        for (int i = 100; i < 48000; ++i) if (std::abs (out[(size_t) i]) > pk) { pk = std::abs (out[(size_t) i]); peakAt = i; }
        CHECK (std::abs (peakAt - 12000) < 8, "a new delay is in notes: an eighth at 120 is 250 ms");
        d.set (DelayBlock::pSync, 1.0f); out = render (d, imp, 48000); pk = 0;
        for (int i = 100; i < 48000; ++i) if (std::abs (out[(size_t) i]) > pk) { pk = std::abs (out[(size_t) i]); peakAt = i; }
        CHECK (std::abs (peakAt - 19200) < 8, "and in milliseconds when asked: 400 ms");
        { auto old = d.toState(); old.removeProperty ("p_sync", nullptr); DelayBlock e2; e2.fromState (old); CHECK (e2.getChoice (DelayBlock::pSync) == 1, "a rig from before notes keeps its milliseconds"); }

        ReverbBlock rv;
        rv.set (ReverbBlock::pMix, 100.0f); rv.set (ReverbBlock::pDecay, 2.0f); rv.set (ReverbBlock::pPredelay, 0.0f); rv.set (ReverbBlock::pMod, 0.0f);
        std::vector<float> noise (4800);
        juce::Random rnd (3);
        for (auto& x : noise) x = rnd.nextFloat() * 2.0f - 1.0f;
        out = render (rv, noise, 48000 * 3);
        auto rms = [&out] (int a, int b) { double s = 0; for (int i = a; i < b; ++i) s += out[(size_t) i] * out[(size_t) i]; return 10.0 * std::log10 (s / (b - a) + 1e-20); };
        const double early = rms (4800, 9600), late = rms (4800 + 48000, 9600 + 48000);   // 1 s later
        std::printf ("      reverb 1 s decay %.1f dB (RT60 2 s -> about 30 dB)\n", early - late);
        CHECK (early - late > 18.0 && early - late < 45.0, "reverb decays at about its RT60");

        PitchBlock pb;
        pb.set (PitchBlock::pMode, 1.0f); pb.set (PitchBlock::pMix, 100.0f); pb.set (PitchBlock::pTone, 20000.0f);
        std::vector<float> sine (48000);
        for (int i = 0; i < 48000; ++i) sine[(size_t) i] = 0.5f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * i / 48000.0f);
        out = render (pb, sine, 48000);
        // dominant frequency by DFT scan around the expected peak
        auto power = [&out] (float hz)
        {
            double re = 0, im = 0;
            for (int i = 8000; i < 48000; ++i) { const double w = 2.0 * juce::MathConstants<double>::pi * hz * i / 48000.0; re += out[(size_t) i] * std::cos (w); im += out[(size_t) i] * std::sin (w); }
            return re * re + im * im;
        };
        float bestHz = 0; double bestP = 0;
        for (float hz = 150.0f; hz < 700.0f; hz += 1.0f) if (const double pw = power (hz); pw > bestP) { bestP = pw; bestHz = hz; }
        std::printf ("      octave up of 220 Hz peaks at %.0f Hz\n", bestHz);
        CHECK (std::abs (bestHz - 440.0f) < 4.0f, "octave up doubles the pitch");
    }

    // parameter display: dB always one decimal, skew only when asked for
    {
        GateBlock g;
        CHECK (g.formatValue (0) == "-58.0 dB", "gate threshold reads -58.0 dB");
        CHECK (! g.getSpecs()[0].hasCentre, "gate threshold knob is linear across -90..0 dB");
        NamBlock nb;
        CHECK (nb.formatValue (0, 3.14159f) == "+3.1 dB", "dB values round to one decimal");
    }

    // sends and returns: a series send stops the signal, its return brings it back elsewhere
    {
        Engine e;
        e.prepare (48000.0, 256);
        e.limiterOn = false;
        auto& root = e.getRoot();
        while (! root.nodes.empty()) e.remove (root.nodes[0]->id);
        bool finite;
        const float dry = runNoise (e, 20, 256, &finite);
        auto* s = dynamic_cast<SendBlock*> (e.insert (e.createNode (NodeType::Send), root, 0));
        s->set (SendBlock::pThru, 0.0f);
        const float stopped = runNoise (e, 20, 256, &finite);
        auto* r = dynamic_cast<ReturnBlock*> (e.insert (e.createNode (NodeType::Return), root, 1));
        r->set (ReturnBlock::pMode, 1.0f);
        const float back = runNoise (e, 20, 256, &finite);
        std::printf ("      send/return: dry %.3f, stopped %.4f, returned %.3f\n", dry, stopped, back);
        CHECK (stopped < 1.0e-6f && std::abs (back - dry) < 0.01f && ! r->late.load(), "send / return: a series loop sends and comes back");
        r->set (ReturnBlock::pBus, 1.0f);
        CHECK (runNoise (e, 10, 256, &finite) < 1.0e-6f, "send / return: another bus is silent");
        // the return first, the send after: it hears the chunk before, and says so
        r->set (ReturnBlock::pBus, 0.0f);
        e.remove (r->id);
        auto* r2 = dynamic_cast<ReturnBlock*> (e.insert (e.createNode (NodeType::Return), root, 0));
        runNoise (e, 10, 256, &finite);
        CHECK (r2->late.load(), "send / return: a return before its send is a chunk late");
    }

    // A/B Compare: one path heard at a time, matched to A's loudness; a blind test shuffles them
    {
        Engine e;
        e.prepare (48000.0, 256);
        e.limiterOn = false;
        auto& root = e.getRoot();
        while (! root.nodes.empty()) e.remove (root.nodes[0]->id);
        auto* g = e.insert (e.createNode (NodeType::Gain), root, 0);
        auto* split = e.wrapInSplit (g->id, 2);
        CHECK (split != nullptr, "compare: split made");
        if (split != nullptr)
        {
            dynamic_cast<GainBlock*> (e.insert (e.createNode (NodeType::Gain), *split->branches[1]->chain, 0))->set (0, 9.0f);
            split->setMode (SplitMode::Compare);
            bool finite;
            split->listen = 0;
            runNoise (e, 600, 256, &finite);
            const float a = runNoise (e, 100, 256, &finite);
            split->listen = 1;
            runNoise (e, 20, 256, &finite);
            const float b = runNoise (e, 100, 256, &finite);
            std::printf ("      compare: A peak %.3f, B peak %.3f, B trimmed %.1f dB\n", a, b, split->branches[1]->matchDb.load());
            CHECK (std::abs (split->branches[1]->matchDb.load() + 9.0f) < 1.0f, "compare: learns the +9 dB path's trim");
            CHECK (std::abs (gainToDb (b) - gainToDb (a)) < 2.5f, "compare: both paths heard at the same loudness");
            split->matchLevels = false;
            runNoise (e, 20, 256, &finite);
            const float b2 = runNoise (e, 100, 256, &finite);
            CHECK (gainToDb (b2) - gainToDb (a) > 6.0f, "compare: matching off plays the path as it is");
            split->startBlind();
            CHECK (split->blind.load() && split->listen.load() == split->pathOfLetter (0)
                   && split->pathOfLetter (0) != split->pathOfLetter (1), "compare: a blind test hides the paths behind letters");
            const auto state = split->toState();
            Split s2; s2.fromState (state);
            CHECK (s2.getMode() == SplitMode::Compare && ! s2.blind.load() && ! s2.matchLevels.load(), "compare: mode and matching are saved, never a blind test");
        }
    }

    // the Tube Amp: real circuit behaviour, measured
    {
        const double sr = 48000.0;
        auto sine = [sr] (TubeAmpBlock& a, float amp, float hz, int seconds)
        {
            a.prepare (sr, 128);
            juce::AudioBuffer<float> buf (2, 128);
            std::vector<float> out;
            for (int k = 0; k < (int) (sr * seconds) / 128; ++k)
            {
                for (int i = 0; i < 128; ++i)
                {
                    const float v = amp * std::sin (juce::MathConstants<float>::twoPi * hz * (float) (k * 128 + i) / (float) sr);
                    buf.setSample (0, i, v); buf.setSample (1, i, v);
                }
                a.process (buf, 128);
                for (int i = 0; i < 128; ++i) out.push_back (buf.getSample (0, i));
            }
            return out;
        };
        auto bandDb = [sr] (const std::vector<float>& x, float hz)
        {
            double re = 0, im = 0;
            const size_t start = x.size() / 2;
            for (size_t i = start; i < x.size(); ++i)
            {
                const double ph = juce::MathConstants<double>::twoPi * hz * (double) i / sr;
                re += x[i] * std::cos (ph); im += x[i] * std::sin (ph);
            }
            return 20.0 * std::log10 (std::sqrt (re * re + im * im) / (double) (x.size() - start) + 1.0e-12);
        };
        int plexi = 0;
        for (int m = 0; m < (int) TubeAmpBlock::models().size(); ++m) if (TubeAmpBlock::models()[(size_t) m].name.contains ("Plexi")) plexi = m;
        auto make = [plexi] { auto a = std::make_unique<TubeAmpBlock>(); a->set (TubeAmpBlock::pModel, (float) plexi); a->onChoiceChanged (TubeAmpBlock::pModel); a->set (TubeAmpBlock::pMatchIn, 0.0f); return a; };

        {   // the supply sags under a loud note and recovers
            auto a = make();
            a->set (TubeAmpBlock::pMaster, 9.0f);
            a->prepare (sr, 128);
            const float idle = a->supplyVolts();
            sine (*a, 0.5f, 110.0f, 1);
            // (sine() prepares again: run the loud part without it)
            juce::AudioBuffer<float> buf (2, 128);
            for (int k = 0; k < 200; ++k)
            {
                for (int i = 0; i < 128; ++i) { const float v = 0.5f * std::sin ((float) (k * 128 + i) * 0.0144f); buf.setSample (0, i, v); buf.setSample (1, i, v); }
                a->process (buf, 128);
            }
            const float loaded = a->supplyVolts();
            std::printf ("      tube amp B+: idle %.0f V, flat out %.0f V\n", idle, loaded);
            CHECK (idle > 380.0f && idle < 500.0f && idle - loaded > 8.0f, "tube amp: the supply sags under load");
        }
        {   // presence lifts the top, depth the bottom (they take feedback away there)
            auto a = make(); a->set (TubeAmpBlock::pGain, 2.0f); a->set (TubeAmpBlock::pMaster, 3.0f);
            a->set (TubeAmpBlock::pPresence, 0.0f); const double p0 = bandDb (sine (*a, 0.05f, 5000.0f, 1), 5000.0f);
            a->set (TubeAmpBlock::pPresence, 10.0f); const double p1 = bandDb (sine (*a, 0.05f, 5000.0f, 1), 5000.0f);
            a->set (TubeAmpBlock::pPresence, 5.0f);
            a->set (TubeAmpBlock::pDepth, 0.0f); const double d0 = bandDb (sine (*a, 0.05f, 70.0f, 1), 70.0f);
            a->set (TubeAmpBlock::pDepth, 10.0f); const double d1 = bandDb (sine (*a, 0.05f, 70.0f, 1), 70.0f);
            std::printf ("      tube amp presence +%.1f dB at 5 kHz, depth +%.1f dB at 70 Hz\n", p1 - p0, d1 - d0);
            CHECK (p1 - p0 > 2.0 && d1 - d0 > 2.0, "tube amp: presence and depth work through the feedback");
        }
        {   // turned up, a push-pull amp's distortion grows and stays mostly odd
            auto a = make(); a->set (TubeAmpBlock::pGain, 1.0f); a->set (TubeAmpBlock::pMaster, 2.0f);
            const auto clean = sine (*a, 0.05f, 220.0f, 1);
            a->set (TubeAmpBlock::pGain, 10.0f); a->set (TubeAmpBlock::pMaster, 10.0f);
            const auto hot = sine (*a, 0.3f, 220.0f, 1);
            const double c3 = bandDb (clean, 660.0f) - bandDb (clean, 220.0f), h3 = bandDb (hot, 660.0f) - bandDb (hot, 220.0f);
            std::printf ("      tube amp 3rd harmonic: %.1f dB clean, %.1f dB cranked\n", c3, h3);
            CHECK (h3 - c3 > 15.0, "tube amp: cranking it distorts");
        }
        {   // every amp, every page's settings at extremes: finite, no runaway
            bool ok = true;
            for (int m = 0; m < (int) TubeAmpBlock::models().size() && ok; ++m)
                for (float v : { 0.0f, 1.0f })
                {
                    TubeAmpBlock a; a.set (TubeAmpBlock::pModel, (float) m); a.onChoiceChanged (TubeAmpBlock::pModel);
                    for (int p = TubeAmpBlock::pGain; p < TubeAmpBlock::numTubeParams; ++p)
                        if (p != TubeAmpBlock::pLevel) a.set (p, a.getSpecs()[(size_t) p].fromProportion (v));
                    const auto y = sine (a, 0.8f, 82.0f, 1);
                    for (auto s : y) if (! std::isfinite (s) || std::abs (s) > 8.0f) { ok = false; break; }
                    if (! ok) std::printf ("      %s at %s blew up\n", TubeAmpBlock::models()[(size_t) m].name.toRawUTF8(), v > 0.5f ? "max" : "min");
                }
            CHECK (ok, "tube amp: every amp at every extreme stays finite");
        }
    }

    // gain compensation: learns a fixed level match, holds it, re-learns after edits
    {
        Engine e;
        e.prepare (48000.0, 256);
        e.limiterOn = false;
        auto& root = e.getRoot();
        while (! root.nodes.empty()) e.remove (root.nodes[0]->id);
        auto* g = dynamic_cast<GainBlock*> (e.insert (e.createNode (NodeType::Gain), root, 0));
        g->set (0, 12.0f);
        g->autoGain = true;
        g->relearn = true;
        bool finite;
        runNoise (e, 400, 256, &finite);
        CHECK (std::abs (g->autoGainDb.load() + 12.0f) < 0.5f, "gain compensation matches a +12 dB boost");
        CHECK (g->autoGainProgress.load() >= 1.0f, "gain compensation finishes learning");
        std::printf ("      compensation %.1f dB\n", g->autoGainDb.load());
        const float held = g->autoGainDb.load();
        runNoise (e, 200, 256, &finite, 0.02f);   // playing softer must not move it (no pumping)
        CHECK (std::abs (g->autoGainDb.load() - held) < 0.01f, "gain compensation holds while playing dynamics change");
        g->set (0, 6.0f);                         // an edit re-learns
        runNoise (e, 400, 256, &finite);
        CHECK (std::abs (g->autoGainDb.load() + 6.0f) < 0.5f, "gain compensation re-learns after a settings change");

        // saved with the preset, restored without re-learning
        auto v = g->toState();
        auto rebuilt = e.createFromState (v);
        CHECK (rebuilt != nullptr && std::abs (rebuilt->autoGainDb.load() + 6.0f) < 0.5f && ! rebuilt->relearn.load(), "gain compensation is stored in presets");

        // replace keeps id, bypass and auto gain
        g->bypassed = true;
        const auto id = g->id;
        auto* r = e.replace (id, e.createNode (NodeType::Chorus));
        CHECK (r != nullptr && r->id == id && r->bypassed.load() && r->autoGain.load(), "replace keeps id, bypass and auto gain");

        // undo / redo
        CHECK (e.undo() && dynamic_cast<GainBlock*> (e.findNode (id)) != nullptr, "undo brings back the replaced block");
        CHECK (e.redo() && dynamic_cast<ChorusBlock*> (e.findNode (id)) != nullptr, "redo replaces it again");
        e.insert (e.createNode (NodeType::Delay), e.getRoot(), -1);
        const auto delayId = e.getRoot().nodes.back()->id;
        CHECK (e.swap (id, delayId) && e.getRoot().nodes[0]->id == delayId, "swap exchanges two blocks");
        const int before = (int) e.getRoot().nodes.size();
        e.remove (delayId);
        CHECK (e.undo() && (int) e.getRoot().nodes.size() == before, "undo restores a removed block");
    }

    // Keysmith's banks: tables and instruments, built in
    {
        const auto& b = keys::banks();
        int tables = 0, samples = 0;
        for (auto& e : b) (e.sample ? samples : tables)++;
        CHECK (tables >= 50 && samples >= 20, "the banks: " + juce::String (tables) + " wavetables, " + juce::String (samples) + " instruments");
        SynthBlock syn;
        CHECK (syn.loadBankTable ("Instruments/Cello", 1) && syn.tableName (1) == "Cello" && syn.tableFor (1)->frames > 4 && syn.tableName (0) != "Cello",
               "a bank table on oscillator B only (" + syn.tableName (1) + ")");
        auto st = syn.toState();
        SynthBlock back; back.fromState (st);
        CHECK (back.tableName (1) == "Cello", "...and it's saved with the block");
        SamplerBlock smp;
        CHECK (smp.loadBankSample ("Strings/Cellos") && smp.currentSample() != nullptr && smp.currentSample()->data.getNumSamples() > 32000
               && juce::roundToInt (smp.get (SamplerBlock::pRoot)) == 60, "a bank instrument in the Sampler, its root set (Cellos at C4 = 60)");
    }

    // Keysmith's engine: every patch plays a note (wavetables, samples, both), nothing blows up
    {
        Engine e; e.prepare (48000.0, 256);
        juce::String silent, broken;
        for (int pi = 0; pi < Engine::getKeysPatchNames().size(); ++pi)
        {
            e.loadKeysPatch (pi);
            double sum = 0; bool finite = true;
            // (a second: the slowest pads take that long to come in)
            for (int blk = 0; blk < 200; ++blk)
            {
                juce::AudioBuffer<float> buf (2, 256); buf.clear();
                juce::MidiBuffer midi;
                if (blk == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
                if (blk == 170) midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
                e.process (buf, midi);
                for (int i = 0; i < 256; ++i) { const float x = buf.getSample (0, i); if (! std::isfinite (x)) finite = false; sum += (double) x * x; }
            }
            if (! finite) broken << Engine::getKeysPatchNames()[pi] << " ";
            else if (std::sqrt (sum / (200.0 * 256)) < 0.0005) silent << Engine::getKeysPatchNames()[pi] << " ";
        }
        CHECK (silent.isEmpty() && broken.isEmpty(), "every Keysmith patch sounds (silent: " + silent + ", broken: " + broken + ")");
        // the synthesis engines: every one plays a held chord - sound, no NaN, no clipping - and switching engines
        // keeps the filter and envelopes
        {
            juce::String quiet, wild;
            for (int eng = 0; eng < EngineBlock::numEngines; ++eng)
            {
                EngineBlock blk;
                blk.set (EngineBlock::pEngine, (float) eng);
                blk.onChoiceChanged (EngineBlock::pEngine);
                blk.set (EngineBlock::pFType, 5.0f);   // filter off: the engine as it is
                blk.prepare (48000.0, 256);
                double sum = 0; float pk = 0; bool finite = true;
                for (int b = 0; b < 300; ++b)
                {
                    juce::AudioBuffer<float> buf (2, 256); buf.clear();
                    juce::MidiBuffer midi;
                    if (b == 0) for (int nn : { 48, 55, 60 }) midi.addEvent (juce::MidiMessage::noteOn (1, nn, (juce::uint8) 100), 0);
                    if (b == 200) for (int nn : { 48, 55, 60 }) midi.addEvent (juce::MidiMessage::noteOff (1, nn), 0);
                    RigMidi::events = &midi;
                    blk.process (buf, 256);
                    RigMidi::events = nullptr;
                    for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) { const float x = buf.getSample (c, i); finite = finite && std::isfinite (x); pk = juce::jmax (pk, std::abs (x)); sum += x * x; }
                }
                const auto name = EngineBlock::engineNames()[eng];
                const double rms = std::sqrt (sum / (300.0 * 512.0));
                std::printf ("    %-20s rms %.4f peak %.3f\n", name.toRawUTF8(), rms, pk);
                if (! finite || pk > 2.0f) wild << name << " ";     // (three voices whose phases are random every time)
                else if (rms < 0.002) quiet << name << " ";
            }
            CHECK (quiet.isEmpty() && wild.isEmpty(), "all " + juce::String (EngineBlock::numEngines) + " synthesis engines play (silent: " + quiet + "; broken or clipping: " + wild + ")");
            EngineBlock blk;
            blk.set (EngineBlock::pCut, 700.0f);
            blk.set (EngineBlock::pEngine, (float) EngineBlock::Modal);
            blk.onChoiceChanged (EngineBlock::pEngine);
            CHECK (blk.getBase (EngineBlock::pCut) == 700.0f && blk.getParamName (EngineBlock::pE1) == "Material",
                   "switching engines keeps the filter; the knobs take the engine's names");
        }

        // Synsmith's layer: every modelled object, set ringing every way, plays, stays finite and dies away; and a
        // layer hears the one that drives it
        {
            juce::String quiet, wild, hangs;
            for (int kind = 0; kind < ModelVoice::numKinds; ++kind)
                for (int ex = 0; ex < ModelVoice::numExciters; ++ex)
                    for (float morph : { 0.0f, 100.0f })
                    {
                        LayerBlock blk;
                        blk.set (LayerBlock::pSource, 1); blk.set (LayerBlock::pKind, (float) kind); blk.set (LayerBlock::pExciter, (float) ex); blk.set (LayerBlock::pMorph, morph);
                        blk.set (LayerBlock::pChaos, 80); blk.set (LayerBlock::pForce, 100); blk.set (LayerBlock::pRing, 2); blk.set (LayerBlock::pModBy, 2); blk.set (LayerBlock::pFType, 5);
                        blk.prepare (48000.0, 64);
                        RigBuses buses; buses.prepare (64); RigBuses::current = &buses;
                        double sum = 0, tail = 0; float pk = 0; bool finite = true;
                        for (int b = 0; b < 3750; ++b)
                        {
                            for (int i = 0; i < 64; ++i) buses.layers[1][(size_t) i] = b < 750 ? 0.4f * std::sin (0.021f * (float) (b * 64 + i)) : 0.0f;
                            juce::AudioBuffer<float> buf (2, 64); buf.clear();
                            juce::MidiBuffer midi;
                            if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 110), 0);
                            if (b == 750) midi.addEvent (juce::MidiMessage::noteOff (1, 45), 0);
                            RigMidi::events = &midi; blk.process (buf, 64); RigMidi::events = nullptr;
                            for (int i = 0; i < 64; ++i) { const float x = buf.getSample (0, i); finite = finite && std::isfinite (x); pk = juce::jmax (pk, std::abs (x)); (b < 750 ? sum : tail) += b < 750 || b > 3000 ? x * x : 0.0f; }
                        }
                        RigBuses::current = nullptr;
                        const auto name = ModelVoice::kindNames()[kind] + "/" + ModelVoice::exciterNames()[ex] + (morph > 0 ? "+ " : " ");
                        if (! finite || pk > 2.0f) wild << name;
                        else if (std::sqrt (sum / 48000.0) < 0.004) quiet << name;
                        if (std::sqrt (tail / 48000.0) > 0.0005) hangs << name;
                    }
            CHECK (quiet.isEmpty() && wild.isEmpty() && hangs.isEmpty(), "six kinds of modelled object, rung five ways, both ends (silent: " + quiet + "; broken: " + wild + "; never stopping: " + hangs + ")");
        }

        // the library: every recipe builds as written (sources, knobs, effects, LFO routes), plays, doesn't clip
        const auto libraryProblems = checkKeysLibrary (false);
        CHECK (libraryProblems.isEmpty(), "Keysmith's library: " + juce::String (Engine::getKeysPatchNames().size()) + " patches, all as written and in level ("
               + libraryProblems.substring (0, 600) + ")");
        // the dice never touch the tuning
        SynthBlock syn;
        syn.set (SynthBlock::pSemiA, 7.0f); syn.set (SynthBlock::pFineB, -12.0f); syn.set (SynthBlock::pTranspose, -5.0f);
        syn.set (SynthBlock::oscParam (0, SynthBlock::oRoot), 48.0f);
        juce::Random rng (3);
        for (int k = 0; k < 20; ++k) syn.randomise (rng, 1.0f);
        CHECK (syn.getBase (SynthBlock::pSemiA) == 7.0f && syn.getBase (SynthBlock::pFineB) == -12.0f && syn.getBase (SynthBlock::pTranspose) == -5.0f
               && syn.getBase (SynthBlock::oscParam (0, SynthBlock::oRoot)) == 48.0f, "randomising Keysmith leaves every tuning knob alone");
        // a sample on oscillator B, a wavetable on A: both kept with the patch
        SynthBlock two;
        CHECK (two.loadBankSample ("Strings/Violins", 1) && two.isSampleOsc (1) && ! two.isSampleOsc (0), "oscillator B a sample, A a wavetable");
        SynthBlock back; back.fromState (two.toState());
        CHECK (back.isSampleOsc (1) && back.sampleFor (1) != nullptr && back.sampleFor (1)->name == "Violins", "...and saved that way");
    }

    // the designed sources (v0.33): every table builds and every sound renders - finite, audible, a sane length
    {
        int tables = 0, sounds = 0;
        juce::String bad;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (auto& e : keys::banks())
        {
            if (e.designed < 0) continue;
            if (! e.sample)
            {
                ++tables;
                SynthBlock sy;
                if (! sy.loadBankTable (e.ref(), 0)) bad << e.ref() << " ";
                continue;
            }
            ++sounds;
            juce::AudioBuffer<float> b; double rate = 0;
            const bool ok = keys::readBankAudio (e, b, rate);
            bool finite = ok;
            if (ok) for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) finite = finite && std::isfinite (b.getSample (c, i));
            const float pk = ok ? b.getMagnitude (0, b.getNumSamples()) : 0.0f;
            if (! finite || pk < 0.5f || b.getNumSamples() < 2400 || b.getNumSamples() > 48000 * 12) bad << e.ref() << " ";
        }
        std::printf ("    %d designed tables, %d designed sounds in %.1f s\n", tables, sounds, (juce::Time::getMillisecondCounterHiRes() - t0) * 0.001);
        CHECK (bad.isEmpty() && tables >= 90 && sounds >= 90, "the designed sources: " + juce::String (tables) + " wavetables and " + juce::String (sounds) + " sounds, all made in code (bad: " + bad + ")");
    }

    // Motion (v0.32, after VAST): an old rig's Motion sounds as it did; every IR builds; echoes and space leave
    // tails; every order and filter type stays finite and in level
    {
        auto run = [] (MotionBlock& m, int blocks, int burstBlocks, float& tailRms, float& peak, bool& finite)
        {
            m.prepare (48000.0, 256);
            double sum = 0; peak = 0; finite = true; int tailN = 0;
            juce::Random rng (5);
            for (int b = 0; b < blocks; ++b)
            {
                juce::AudioBuffer<float> buf (2, 256);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) buf.setSample (c, i, b < burstBlocks ? (rng.nextFloat() - 0.5f) * 0.5f : 0.0f);
                m.process (buf, 256);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i)
                {
                    const float x = buf.getSample (c, i);
                    finite = finite && std::isfinite (x);
                    peak = juce::jmax (peak, std::abs (x));
                    if (b >= burstBlocks + 4) { sum += x * x; ++tailN; }
                }
                if (b == burstBlocks) juce::Thread::sleep (1);
            }
            tailRms = tailN > 0 ? (float) std::sqrt (sum / tailN) : 0.0f;
        };
        {
            MotionBlock m;
            float tailRms, pk; bool fin;
            run (m, 40, 10, tailRms, pk, fin);
            CHECK (fin && tailRms < 1.0e-6f && pk < 0.5f, "Motion as it was: a gate, no tail of its own (echoes and space start off)");
        }
        {
            juce::String bad;
            for (int ir = 0; ir < MotionBlock::irNames().size(); ++ir)
            {
                const auto b = MotionBlock::makeImpulse (ir, 1.0f, 0.5f, false, 120.0, 48000.0);
                double e = 0; bool fin = true;
                for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) { const float x = b.getSample (c, i); fin = fin && std::isfinite (x); e += x * x; }
                if (! fin || e < 1.0e-4 || b.getNumSamples() < 4800) bad << MotionBlock::irNames()[ir] << " ";
            }
            CHECK (bad.isEmpty(), "Motion's " + juce::String (MotionBlock::irNames().size()) + " impulse responses all build (bad: " + bad + ")");
        }
        {
            MotionBlock m;
            m.set (MotionBlock::pDepth, 0.0f);
            m.set (MotionBlock::pD1Mix, 50.0f); m.set (MotionBlock::pD1Time, 2.0f);   // 1/16 at 120: 125 ms
            float tailRms, pk; bool fin;
            run (m, 60, 4, tailRms, pk, fin);
            CHECK (fin && tailRms > 1.0e-3f && pk < 1.5f, "Motion's echoes ring on after the sound stops (tail rms " + juce::String (tailRms, 4) + ")");
        }
        {
            MotionBlock m;
            m.set (MotionBlock::pDepth, 0.0f);
            m.set (MotionBlock::pIr, 2.0f);
            m.set (MotionBlock::pIrMix, 60.0f);
            m.prepare (48000.0, 256);
            // the worker builds the IR: give it a moment (it is swapped in without a click)
            juce::AudioBuffer<float> warm (2, 256);
            for (int k = 0; k < 100; ++k) { warm.clear(); m.process (warm, 256); juce::Thread::sleep (10); }
            float tailRms = 0, pk = 0; bool fin = true;
            double sum = 0; int nTail = 0;
            juce::Random rng (9);
            for (int b = 0; b < 120; ++b)
            {
                juce::AudioBuffer<float> buf (2, 256);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) buf.setSample (c, i, b < 8 ? (rng.nextFloat() - 0.5f) * 0.5f : 0.0f);
                m.process (buf, 256);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i)
                {
                    const float x = buf.getSample (c, i);
                    fin = fin && std::isfinite (x); pk = juce::jmax (pk, std::abs (x));
                    if (b >= 20) { sum += x * x; ++nTail; }
                }
            }
            tailRms = (float) std::sqrt (sum / juce::jmax (1, nTail));
            CHECK (fin && tailRms > 1.0e-4f && pk < 2.0f, "Motion's space (a convolution hall) leaves a tail (rms " + juce::String (tailRms, 5) + ", peak " + juce::String (pk, 2) + ")");
        }
        {
            juce::String bad;
            for (int order = 0; order < MotionBlock::orderNames().size(); ++order)
                for (int ft = 0; ft < 4; ++ft)
                {
                    MotionBlock m;
                    m.set (MotionBlock::pOrder, (float) order); m.set (MotionBlock::pFType, (float) ft);
                    m.set (MotionBlock::pFilter, 70.0f); m.set (MotionBlock::pFRes, 90.0f);
                    m.set (MotionBlock::pD1Mix, 40.0f); m.set (MotionBlock::pD2Mix, 40.0f); m.set (MotionBlock::pD2Fb, 90.0f);
                    m.set (MotionBlock::pPump, 60.0f); m.set (MotionBlock::pGlue, 80.0f); m.set (MotionBlock::pWidth, 180.0f);
                    m.set (MotionBlock::pLow, 6.0f); m.set (MotionBlock::pHigh, -6.0f); m.set (MotionBlock::pPattern, (float) ((order * 3 + ft) % MotionBlock::patternNames().size()));
                    float tailRms, pk; bool fin;
                    run (m, 80, 40, tailRms, pk, fin);
                    if (! fin || pk > 4.0f) bad << order << "/" << ft << " ";
                }
            CHECK (bad.isEmpty(), "Motion: every order and filter type, pushed hard, stays finite and in level (bad: " + bad + ")");
        }
        MotionBlock a; a.set (MotionBlock::pIr, 9.0f); a.set (MotionBlock::pD2Time, 7.0f); a.set (MotionBlock::pPattern, 3.0f);
        MotionBlock b; b.fromState (a.toState());
        CHECK (b.getChoice (MotionBlock::pIr) == 9 && b.getChoice (MotionBlock::pD2Time) == 7 && b.getChoice (MotionBlock::pPattern) == 3, "Motion's settings are saved");
    }

    // a removed block is gone from the sound too: with every block removed, the rig passes the signal straight through
    {
        Engine e; e.prepare (48000.0, 256);
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
        auto runSine = [&] (int blocks)
        {
            double diff = 0;
            for (int b = 0; b < blocks; ++b)
            {
                for (int i = 0; i < 256; ++i) { const float x = 0.2f * std::sin ((float) (b * 256 + i) * 0.05f); buf.setSample (0, i, x); buf.setSample (1, i, x); }
                juce::AudioBuffer<float> dry (buf);
                e.process (buf, midi);
                if (b >= blocks / 2) for (int i = 0; i < 256; ++i) diff = juce::jmax (diff, (double) std::abs (buf.getSample (0, i) - dry.getSample (0, i)));
            }
            return diff;
        };
        e.insert (e.createNode (NodeType::Fuzz), e.getRoot(), 0);
        e.insert (e.createNode (NodeType::Delay), e.getRoot(), -1);
        runSine (40);
        while (! e.getRoot().nodes.empty()) e.remove (e.getRoot().nodes.front()->id);
        const double left = runSine (120);
        std::printf ("  (all removed: %.6f from the dry signal)\n", left);
        CHECK (e.getRoot().nodes.empty() && left < 1.0e-3, "with every block removed, nothing of them is heard (" + juce::String (left, 5) + ")");
    }

    // block presets
    {
        Engine e;
        e.prepare (48000.0, 256);
        auto* d = dynamic_cast<DelayBlock*> (e.insert (e.createNode (NodeType::Delay), e.getRoot(), -1));
        d->set (DelayBlock::pTime, 333.0f); d->set (DelayBlock::pSync, 1.0f);
        d->set (DelayBlock::pMode, 2.0f);
        const auto id = d->id;
        CHECK (e.saveBlockPreset (*d, "Test Slapback"), "saves a block preset");
        d->set (DelayBlock::pTime, 900.0f); d->set (DelayBlock::pSync, 1.0f);
        auto presets = e.getBlockPresets (*d);
        juce::File f;
        for (auto& p : presets) if (p.getFileNameWithoutExtension() == "Test Slapback") f = p;
        auto* loaded = dynamic_cast<DelayBlock*> (e.loadBlockPreset (id, f));
        CHECK (loaded != nullptr && loaded->id == id && std::abs (loaded->get (DelayBlock::pTime) - 333.0f) < 0.01f
               && loaded->getChoice (DelayBlock::pMode) == 2, "loads a block preset in place");
        auto* init = dynamic_cast<DelayBlock*> (e.initBlock (id));
        CHECK (init != nullptr && std::abs (init->get (DelayBlock::pTime) - 400.0f) < 0.01f, "init resets a block to defaults");
        f.deleteFile();

        // Init is the first entry when stepping presets
        e.stepPreset (-1);
        e.stepPreset (1);
        CHECK (e.presetFile == juce::File() || e.getPresetFiles().size() > 0, "preset stepping includes Init");
        e.loadDefaultRig();
        CHECK (e.isInit(), "Init rig is recognised");
    }

    // randomiser
    {
        Engine e;
        e.prepare (48000.0, 256);
        e.setPaths ("modelPaths", juce::FileSearchPath (models.getFullPathName()));
        Randomiser rz (e);
        rz.random().setSeed (42);

        // lock a reverb: it must survive every randomised rig
        auto* rv = dynamic_cast<ReverbBlock*> (e.insert (e.createNode (NodeType::Reverb), e.getRoot(), -1));
        rv->set (ReverbBlock::pDecay, 7.7f);
        rv->locked = true;
        const auto lockedId = rv->id;

        bool allFinite = true, allOk = true, sawSplit = false, sawModel = false;
        for (int i = 0; i < 12; ++i)
        {
            rz.randomiseRig();
            auto* kept = dynamic_cast<ReverbBlock*> (e.findNode (lockedId));
            if (kept == nullptr || std::abs (kept->get (ReverbBlock::pDecay) - 7.7f) > 0.01f) allOk = false;
            visitNodes (e.getRoot(), [&] (Node& n)
            {
                if (n.getType() == NodeType::Split) sawSplit = true;
                if (auto* nb = dynamic_cast<NamBlock*> (&n); nb != nullptr && nb->getInfo().loaded) sawModel = true;
            });
            bool finite = false;
            runNoise (e, 40, 256, &finite);
            allFinite &= finite;
        }
        CHECK (allOk, "locked block survives randomising the rig");
        CHECK (allFinite, "random rigs produce finite audio");
        CHECK (sawModel, "random rigs load NAM models from the model folders");
        CHECK (sawSplit, "random rigs sometimes split into parallel amps");

        // randomise one block's settings within its musical range, and mutate gently
        auto* d = dynamic_cast<DelayBlock*> (e.insert (e.createNode (NodeType::Delay), e.getRoot(), -1));
        rz.randomiseSettings (*d, 1.0f);
        const float t = d->get (DelayBlock::pTime), mix = d->get (DelayBlock::pMix);
        CHECK (t >= 120.0f && t <= 800.0f && mix >= 15.0f && mix <= 40.0f, "randomised settings stay in musical ranges");
        rz.randomiseSettings (*d, 0.1f);
        CHECK (std::abs (d->get (DelayBlock::pTime) - t) < 400.0f, "mutate makes a small change");
        auto* nb = dynamic_cast<NamBlock*> (e.insert (e.createNode (NodeType::Nam), e.getRoot(), -1));
        const float outBefore = nb->get (NamBlock::pOutput);
        rz.randomiseSettings (*nb, 1.0f);
        CHECK (nb->get (NamBlock::pOutput) == outBefore, "levels are never randomised");

        // randomise type keeps the category
        const auto did = d->id;
        auto* swapped = rz.randomiseType (did);
        CHECK (swapped != nullptr && Randomiser::categoryOf (*swapped) == Category::Delay && swapped->id == did, "random block of the same category");
        auto* amp = rz.randomiseType (nb->id);
        CHECK (amp != nullptr && dynamic_cast<NamBlock*> (amp) != nullptr && dynamic_cast<NamBlock*> (amp)->getInfo().loaded, "random amp loads a model");

        rz.reshuffleBlocks();
        rz.randomiseAllSettings (0.3f);
        bool finite = false;
        runNoise (e, 40, 256, &finite);
        if (! (finite && e.findNode (lockedId) != nullptr))
        {
            std::printf ("      finite %d locked %d\n", (int) finite, (int) (e.findNode (lockedId) != nullptr));
            visitNodes (e.getRoot(), [&] (Node& n)
            {
                if (dynamic_cast<Block*> (&n) == nullptr && dynamic_cast<NamBlock*> (&n) == nullptr) return;
                const bool was = n.bypassed; n.bypassed = true;
                e.prepare (48000.0, 256);
                bool f2 = false; runNoise (e, 40, 256, &f2);
                std::printf ("      without %s: finite %d\n", n.getName().toRawUTF8(), (int) f2);
                n.bypassed = was;
            });
            e.prepare (48000.0, 256);
            { bool f2 = false; runNoise (e, 40, 256, &f2); std::printf ("      after re-prepare: finite %d\n", (int) f2); }
            visitNodes (e.getRoot(), [&] (Node& n)
            {
                std::printf ("      %s%s\n", n.getName().toRawUTF8(), n.bypassed ? " (off)" : "");
                if (auto* bl = dynamic_cast<Block*> (&n))
                    for (int k = 0; k < bl->numParams(); ++k) std::printf ("         %s = %g\n", bl->getParamName (k).toRawUTF8(), bl->getBase (k));
            });
        }
        CHECK (finite && e.findNode (lockedId) != nullptr, "reshuffle and mutate all keep the rig working");
        CHECK (e.undo(), "randomising can be undone");
    }

    // categories
    {
        juce::PluginDescription d;
        d.name = "ValhallaVintageVerb"; d.category = "Fx";
        CHECK (categoriseDescription (d) == Category::Reverb, "categorises a reverb by name");
        d.name = "Mystery"; d.category = "Fx|Delay";
        CHECK (categoriseDescription (d) == Category::Delay, "categorises by declared VST3 category");
    }

    // tuner: 110 Hz sine should read A
    {
        Tuner t;
        t.prepare (48000.0);
        std::vector<float> s (4096);
        for (size_t i = 0; i < s.size(); ++i) s[i] = 0.3f * std::sin (2.0f * juce::MathConstants<float>::pi * 110.0f * (float) i / 48000.0f);
        t.push (s.data(), (int) s.size());
        const auto r = t.analyse();
        CHECK (r.valid && r.note == "A" && std::abs (r.cents) < 5.0f, "tuner detects A2");
        std::printf ("      %.2f Hz %s %+.1f c\n", r.frequency, r.note.toRawUTF8(), r.cents);
    }

    // v0.4: tuner block, I/O stage, brickwall limiter
    {
        Engine e;
        e.prepare (48000.0, 256);
        auto* t = dynamic_cast<TunerBlock*> (e.insert (e.createNode (NodeType::Tuner), e.getRoot(), 0));
        CHECK (t != nullptr, "tuner is a block you can add");
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        double ph = 0;
        auto sine = [&] (float hz, float amp)
        {
            for (int i = 0; i < 256; ++i)
            {
                const float x = amp * (float) std::sin (ph);
                ph += 2.0 * juce::MathConstants<double>::pi * hz / 48000.0;
                buf.setSample (0, i, x); buf.setSample (1, i, x);
            }
            e.process (buf, midi);
        };
        for (int b = 0; b < 20; ++b) sine (82.41f, 0.3f);
        const auto r = t->getReading();
        CHECK (r.valid && r.note == "E" && std::abs (r.cents) < 5.0f, "tuner block reads low E");
        std::printf ("      %.2f Hz %s%d %+.1f c  card: %s\n", r.frequency, r.note.toRawUTF8(), r.octave, r.cents, t->getDetail().toRawUTF8());
        t->set (TunerBlock::pMute, 1.0f);
        for (int b = 0; b < 8; ++b) sine (82.41f, 0.3f);
        for (int b = 0; b < 60; ++b) { buf.clear(); e.process (buf, midi); }   // let the cab after it ring out
        for (int b = 0; b < 8; ++b) sine (82.41f, 0.3f);
        CHECK (buf.getMagnitude (0, 0, 256) < 1.0e-4f, "tuner mute silences the output");
        e.remove (t->id);

        // brickwall: +12 dB into a -6 dB ceiling never gets past it
        e.limiterOn = true;
        e.limiterCeilingDb = -6.0f;
        e.outputGainDb = 12.0f;
        float peak = 0;
        for (int b = 0; b < 40; ++b) { sine (440.0f, 0.8f); peak = juce::jmax (peak, buf.getMagnitude (0, 0, 256), buf.getMagnitude (1, 0, 256)); }
        CHECK (peak <= dbToGain (-6.0f) + 1.0e-5f, "brickwall limiter holds the ceiling");
        const float gr = e.limiterGrDb.exchange (0.0f);
        CHECK (gr < -6.0f, "limiter reports gain reduction");
        std::printf ("      peak %.2f dBFS, GR %.1f dB\n", gainToDb (peak), gr);
        CHECK (e.outMeter.overs.exchange (0) > 0, "output counts overs hitting the limiter");

        // width 0 = mono, balance hard left = silent right
        e.outputGainDb = 0.0f; e.limiterCeilingDb = -0.3f;
        e.outputWidth = 0.0f;
        bool finite = false;
        juce::Random rnd (3);
        for (int b = 0; b < 10; ++b)
        {
            for (int i = 0; i < 256; ++i) { buf.setSample (0, i, rnd.nextFloat() * 0.2f - 0.1f); buf.setSample (1, i, rnd.nextFloat() * 0.2f - 0.1f); }
            e.inputMode = Engine::InputStereo;
            e.process (buf, midi);
        }
        float diff = 0;
        for (int i = 0; i < 256; ++i) diff = juce::jmax (diff, std::abs (buf.getSample (0, i) - buf.getSample (1, i)));
        CHECK (diff < 1.0e-5f, "width 0% folds the output to mono");
        e.outputWidth = 100.0f; e.outputPan = -1.0f;
        runNoise (e, 10, 256, &finite);
        juce::AudioBuffer<float> b2 (2, 256);
        for (int i = 0; i < 256; ++i) { b2.setSample (0, i, 0.1f); b2.setSample (1, i, 0.1f); }
        e.process (b2, midi);
        CHECK (b2.getMagnitude (1, 0, 256) < 1.0e-4f && b2.getMagnitude (0, 0, 256) > 0.01f, "output balance hard left");
        e.outputPan = 0.0f;
        e.inputPhase = true;
        visitNodes (e.getRoot(), [] (Node& n) { n.bypassed = true; });   // DC doesn't pass a cabinet
        for (int k = 0; k < 12; ++k) { for (int i = 0; i < 256; ++i) { b2.setSample (0, i, 0.1f); b2.setSample (1, i, 0.1f); } e.process (b2, midi); }
        CHECK (b2.getSample (0, 100) < 0.0f, "input polarity flip");

        // session state round trip
        e.limiterCeilingDb = -3.5f; e.outputWidth = 150.0f; e.inputPan = 0.25f;
        auto st = e.getState (true);
        Engine e2; e2.prepare (48000.0, 256); e2.setState (st, true);
        CHECK (std::abs (e2.limiterCeilingDb.load() + 3.5f) < 1e-4f && std::abs (e2.outputWidth.load() - 150.0f) < 1e-3f
               && e2.inputPhase.load() && std::abs (e2.inputPan.load() - 0.25f) < 1e-4f, "I/O settings saved with the session");

        // randomising the rig keeps tuners
        auto* t2 = e.insert (e.createNode (NodeType::Tuner), e.getRoot(), 0);
        const auto tid = t2->id;
        Randomiser rz (e);
        rz.randomiseRig();
        CHECK (e.findNode (tid) != nullptr, "random rig keeps the tuner");
        CHECK (rz.randomiseType (tid) == nullptr, "a tuner isn't swapped for another block");
    }

    //==========================================================================
    std::printf ("--- v0.5: Rigsmith.ini, randomise ticks, starting points\n");
    {
        // the ini format itself
        IniFile a (testDir.getChildFile ("t.ini"));
        a.header = { "hello" };
        a.set ("General", "Name", "Rig = smith");
        a.setList ("NAM Folders", "Folder", { "C:\\Amps", "D:\\More Amps" });
        a.setBool ("Window", "FullScreen", true);
        IniFile b (testDir.getChildFile ("t.ini"));
        CHECK (b.get ("general", "name") == "Rig = smith", "ini keeps values containing '=' (case-insensitive lookup)");
        CHECK (b.getList ("NAM Folders") == juce::StringArray ({ "C:\\Amps", "D:\\More Amps" }), "ini numbered lists round trip");
        CHECK (b.getBool ("Window", "FullScreen", false), "ini booleans");
        CHECK (testDir.getChildFile ("t.ini").loadFileAsString().startsWith ("; hello"), "ini has its comment header");
        b.set ("General", "Other", "x");
        a.set ("General", "Third", "y");   // a's copy is stale: it must re-read before writing
        IniFile c (testDir.getChildFile ("t.ini"));
        CHECK (c.get ("General", "Other") == "x" && c.get ("General", "Third") == "y", "two writers don't undo each other");

        // created on first run, with startup scans off once a scan has happened
        {
            Engine e;
            CHECK (iniPath.existsAsFile(), "Rigsmith.ini is created when it isn't found");
            CHECK (e.ini.has ("Plug-ins", "ScanOnStartup") && ! e.getSetting ("scanOnStartup", true), "scan on startup defaults to off");
            CHECK (e.shouldScanOnStartup(), "...but the very first run scans");
            e.markPluginsScanned();
            CHECK (! e.shouldScanOnStartup(), "no startup scan once one has been done");
            e.setSetting ("scanOnStartup", true);
            CHECK (e.shouldScanOnStartup(), "ticking 'scan on startup' turns it back on");
            e.setSetting ("scanOnStartup", false);
        }

        // a library: two amps and two cabs
        const auto lib = testDir.getChildFile ("Library");
        lib.getChildFile ("Amps").createDirectory();
        lib.getChildFile ("Cabs").createDirectory();
        model.copyFileTo (lib.getChildFile ("Amps/1 Clean Amp.nam"));
        model.copyFileTo (lib.getChildFile ("Amps/2 Lead Amp.nam"));
        model.copyFileTo (lib.getChildFile ("Amps/3 Audio Repair.nam"));
        for (auto name : { "1 Greenback.wav", "2 V30.wav" })
        {
            juce::AudioBuffer<float> ir (1, 256);
            ir.clear();
            ir.setSample (0, 0, 1.0f);
            ir.setSample (0, 9, 0.3f);
            juce::WavAudioFormat wav;
            auto out = lib.getChildFile ("Cabs").getChildFile (name).createOutputStream();
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (out.release(), 48000.0, 1, 24, {}, 0)))
                w->writeFromAudioSampleBuffer (ir, 0, 256);
        }
        const auto excludedAmp = lib.getChildFile ("Amps/3 Audio Repair.nam");
        {
            Engine e;
            e.setPaths ("modelPaths", juce::FileSearchPath (lib.getChildFile ("Amps").getFullPathName()));
            e.setPaths ("irPaths", juce::FileSearchPath (lib.getChildFile ("Cabs").getFullPathName()));
            e.setRandomExcluded (juce::Array<juce::File> { excludedAmp }, true);
            e.setIntSetting ("inspectorHeight", 412);
        }
        const auto iniText = iniPath.loadFileAsString();
        CHECK (iniText.contains ("[NAM Folders]") && iniText.contains (lib.getChildFile ("Amps").getFullPathName()), "folders are written to the ini");
        CHECK (iniText.contains ("[Randomise - excluded NAM models]") && iniText.contains ("3 Audio Repair.nam"), "randomise exclusions are written to the ini");

        Engine e;   // a fresh start reads it all back
        e.prepare (48000.0, 256);
        CHECK (e.getPaths ("modelPaths").getRawString (0) == lib.getChildFile ("Amps").getFullPathName(), "model folders come back on startup");
        CHECK (e.isRandomExcluded (excludedAmp) && ! e.isRandomExcluded (lib.getChildFile ("Amps/1 Clean Amp.nam")), "exclusions come back on startup");
        CHECK (e.getIntSetting ("inspectorHeight", 0) == 412, "window preferences come back on startup");
        CHECK (e.numRandomExcluded (0) == 1 && e.numRandomExcluded (1) == 0, "exclusion counts");

        // the dice never pick an unticked model
        {
            Randomiser rz (e);
            bool pickedExcluded = false, pickedOthers = false;
            for (int i = 0; i < 12; ++i)
            {
                rz.randomiseRig();
                visitNodes (e.getRoot(), [&] (Node& n)
                {
                    if (auto* nb = dynamic_cast<NamBlock*> (&n))
                    {
                        if (nb->getFile() == excludedAmp) pickedExcluded = true;
                        else if (nb->getFile().existsAsFile()) pickedOthers = true;
                    }
                });
            }
            CHECK (! pickedExcluded && pickedOthers, "randomise skips unticked models");
            e.setRandomExcluded (juce::Array<juce::File> { excludedAmp }, false);
            CHECK (! e.isRandomExcluded (excludedAmp), "ticking it again lets the dice pick it");
            e.setRandomExcluded (juce::Array<juce::File> { excludedAmp }, true);
        }

        // built-in effects can be left out of the dice too
        {
            e.setRandomExcluded (juce::Array<NodeType> { NodeType::Reverb, NodeType::Chorus, NodeType::Gate }, true);
            CHECK (e.isRandomExcluded (NodeType::Reverb) && ! e.isRandomExcluded (NodeType::Delay), "built-in effect exclusions");
            CHECK (iniPath.loadFileAsString().contains ("[Randomise - excluded built-in effects]")
                   && iniPath.loadFileAsString().contains ("=reverb"), "built-in exclusions are written to the ini");
            Randomiser rz (e);
            rz.options.usePlugins = false;
            bool found = false;
            for (int i = 0; i < 25; ++i)
            {
                rz.randomiseRig();
                visitNodes (e.getRoot(), [&] (Node& n)
                {
                    const auto t = n.getType();
                    found |= t == NodeType::Reverb || t == NodeType::Chorus || t == NodeType::Gate;
                });
            }
            CHECK (! found, "randomise never adds unticked built-in effects");
            e.setRandomExcluded (juce::Array<NodeType> { NodeType::Reverb, NodeType::Chorus, NodeType::Gate }, false);
            CHECK (e.numRandomExcluded (3) == 0, "ticking them again");
        }

        // portable: settings move next to the exe and back
        {
            const auto elsewhere = testDir.getChildFile ("portable/Rigsmith.ini");
            CHECK (e.moveSettingsTo (elsewhere) && elsewhere.existsAsFile()
                   && e.isRandomExcluded (excludedAmp) && e.ini.getFile() == elsewhere, "settings move to a new file and keep everything");
            CHECK (e.moveSettingsTo (iniPath) && e.ini.getFile() == iniPath, "and back");
        }

        // starting points
        e.loadFactory (0);
        e.loadFactory (1);
        std::vector<NodeType> got;
        for (auto& n : e.getRoot().nodes) got.push_back (n->getType());
        const std::vector<NodeType> classic { NodeType::Gate, NodeType::Overdrive, NodeType::Nam, NodeType::Ir,
                                              NodeType::Chorus, NodeType::Delay, NodeType::Reverb };
        CHECK (got == classic, "Classic Rig: gate, drive, amp, cab, chorus, delay, reverb");
        auto* amp = dynamic_cast<NamBlock*> (e.getRoot().nodes[2].get());
        auto* cab = dynamic_cast<IrBlock*> (e.getRoot().nodes[3].get());
        CHECK (amp != nullptr && amp->getFile() == lib.getChildFile ("Amps/1 Clean Amp.nam"), "Classic Rig loads the first amp in the library");
        CHECK (cab != nullptr && cab->getFile().getFileName() == "1 Greenback.wav", "...and the first cab");
        CHECK (e.presetName == "Classic Rig" && e.getFactoryIndex() == 1 && ! e.dirty, "Classic Rig is a clean, named starting point");
        bool finite = false;
        const float pk = runNoise (e, 60, 256, &finite);
        CHECK (finite && pk > 1.0e-4f, "Classic Rig makes sound");

        e.loadFactory (2);
        auto* split = e.getRoot().nodes.size() == 6 ? dynamic_cast<Split*> (e.getRoot().nodes[2].get()) : nullptr;
        CHECK (split != nullptr && split->branches.size() == 2 && split->getMode() == SplitMode::Parallel, "Dual Amp Rig splits into two parallel paths");
        if (split != nullptr && split->branches.size() == 2)
        {
            auto* a0 = dynamic_cast<NamBlock*> (split->branches[0]->chain->nodes[0].get());
            auto* a1 = dynamic_cast<NamBlock*> (split->branches[1]->chain->nodes[0].get());
            auto* c0 = dynamic_cast<IrBlock*> (split->branches[0]->chain->nodes[1].get());
            auto* c1 = dynamic_cast<IrBlock*> (split->branches[1]->chain->nodes[1].get());
            CHECK (a0 && a1 && c0 && c1, "each path is NAM -> IR");
            if (a0 && a1 && c0 && c1)
            {
                CHECK (a0->getFile() == lib.getChildFile ("Amps/1 Clean Amp.nam") && a1->getFile() == lib.getChildFile ("Amps/2 Lead Amp.nam"),
                       "it keeps the loaded amp and adds the next one in the folder");
                CHECK (c0->getFile() != c1->getFile() && c1->getFile().existsAsFile(), "two different cabs");
            }
        }
        CHECK (e.getRoot().nodes.back()->getType() == NodeType::Reverb, "Dual Amp Rig ends with the reverb");
        CHECK (runNoise (e, 60, 256, &finite) > 1.0e-4f && finite, "Dual Amp Rig makes sound");

        // scenes: A clean (no drive), B crunch (drive, no chorus), D dry
        auto* drive = e.getRoot().nodes[1].get();
        auto* chorus = e.getRoot().nodes[3].get();
        CHECK (drive->bypassed.load() && ! chorus->bypassed.load() && e.sceneNames[0] == "Clean", "scene A is Clean");
        e.setScene (1);
        CHECK (! drive->bypassed.load() && chorus->bypassed.load() && e.sceneNames[1] == "Crunch", "scene B is Crunch");
        e.setScene (3);
        CHECK (drive->bypassed.load() && e.getRoot().nodes.back()->bypassed.load(), "scene D is Dry");

        // Page Up / Down walks Init -> Classic -> Dual -> your presets
        e.loadFactory (0);
        e.stepPreset (1);
        CHECK (e.presetName == "Classic Rig", "next after Init is Classic Rig");
        e.stepPreset (1);
        CHECK (e.presetName == "Dual Amp Rig", "then Dual Amp Rig");
        e.stepPreset (-2);
        CHECK (e.isInit(), "and back to Init");
    }
    //==========================================================================
    std::printf ("--- v0.6: gear types, amp + cab, TONE3000\n");
    {
        const auto lib = testDir.getChildFile ("Gear");
        auto put = [&] (const juce::String& rel) { auto f = lib.getChildFile (rel); f.getParentDirectory().createDirectory(); model.copyFileTo (f); return f; };
        const auto head = put ("Amps/Plexi head.nam");
        const auto full = put ("Full Rigs/JCM800 amp + cab.nam");
        const auto pedal = put ("Pedals/Klon boost.nam");
        CHECK (classifyFile (head) == Gear::AmpHead && classifyFile (full) == Gear::AmpCab && classifyFile (pedal) == Gear::Pedal,
               "models sorted by folder and file names (head, amp + cab, pedal)");
        CHECK (classifyFile (model) == Gear::Unknown, "a model with no clues stays uncategorised");

        // the model's own metadata wins over names
        auto meta = lib.getChildFile ("Misc/thing.nam");
        meta.getParentDirectory().createDirectory();
        meta.replaceWithText (R"({"version":"0.5.4","metadata":{"gear_type":"amp_cab","name":"x"},"architecture":"LSTM"})");
        CHECK (classifyFile (meta) == Gear::AmpCab, "NAM metadata gear_type amp_cab means Amp + Cab");
        CHECK (gearFromNamMetadata ("pedal") == Gear::Pedal && gearFromNamMetadata ("studio") == Gear::Outboard
               && gearFromNamMetadata ("pedal_amp") == Gear::AmpHead, "NAM gear types map to TONE3000's");

        // a TONE3000 sidecar wins over everything
        ToneInfo ti; ti.valid = true; ti.id = 5; ti.title = "Big Room"; ti.gear = "space"; ti.format = "ir"; ti.creator = "someone";
        const auto spaceIr = lib.getChildFile ("Downloads/hall.wav");
        spaceIr.getParentDirectory().createDirectory();
        testDir.getChildFile ("Library/Cabs/1 Greenback.wav").copyFileTo (spaceIr);
        ti.write (spaceIr.getParentDirectory());
        CHECK (classifyFile (spaceIr) == Gear::Space, "a TONE3000 sidecar sets the type");
        CHECK (classifyFile (testDir.getChildFile ("Library/Cabs/1 Greenback.wav")) == Gear::Cab, "IRs default to cabinets");
        const auto roomIr = lib.getChildFile ("Rooms/studio A.wav");
        roomIr.getParentDirectory().createDirectory();
        testDir.getChildFile ("Library/Cabs/1 Greenback.wav").copyFileTo (roomIr);
        CHECK (classifyFile (roomIr) == Gear::Space, "IRs in a Rooms folder are spaces");

        // an Amp + Cab model switches the following cab IR off; an amp head doesn't
        Engine e;
        e.prepare (48000.0, 256);
        e.loadFactory (0);
        // (the default rig has the Tube Amp: a NAM block in its place)
        e.remove (e.getRoot().nodes[1]->id);
        auto* nam = dynamic_cast<NamBlock*> (e.insert (e.createNode (NodeType::Nam), e.getRoot(), 1));
        auto* ir = dynamic_cast<IrBlock*> (e.getRoot().nodes[2].get());
        juce::String err;
        ir->loadIr (testDir.getChildFile ("Library/Cabs/1 Greenback.wav"), err);
        nam->loadModel (full, err);
        e.updateAutoSkips();
        CHECK (nam->getGear() == Gear::AmpCab && ir->autoSkipped.load() && ! ir->bypassed.load(), "cab IR turns itself off after an Amp + Cab model");
        CHECK (ir->getDetail().contains ("amp includes a cab"), "...and says why");
        nam->loadModel (head, err);
        e.updateAutoSkips();
        CHECK (! ir->autoSkipped.load(), "back on with an amp head");
        nam->loadModel (full, err);
        ir->skipAfterFullRig = false;
        e.updateAutoSkips();
        CHECK (! ir->autoSkipped.load(), "unless that's turned off for the IR");
        ir->skipAfterFullRig = true;
        e.updateAutoSkips();
        // audio: with the IR auto-off, the output equals the rig without the IR
        bool finite = false;
        CHECK (runNoise (e, 40, 256, &finite) > 1.0e-4f && finite, "Amp + Cab rig makes sound");
        auto st = e.getState (false);
        Engine e2; e2.prepare (48000.0, 256); e2.setState (st, false);
        auto* ir2 = dynamic_cast<IrBlock*> (e2.getRoot().nodes[2].get());
        CHECK (ir2 != nullptr && ir2->skipAfterFullRig.load() && ir2->autoSkipped.load(), "IR auto-off survives a preset round trip");
        CHECK (dynamic_cast<NamBlock*> (e2.getRoot().nodes[1].get())->getCategory() == Category::Amp, "an Amp + Cab model is an amp");
        nam->loadModel (pedal, err);
        CHECK (nam->getCategory() == Category::Drive, "a NAM pedal capture counts as a drive");

        // the dice: amps from amp captures only; amp + cab gets no IR; pedals can be drives
        e.setPaths ("modelPaths", juce::FileSearchPath (lib.getFullPathName()));
        e.setPaths ("irPaths", juce::FileSearchPath (testDir.getChildFile ("Library/Cabs").getFullPathName()));
        Randomiser rz (e);
        rz.options.usePlugins = false;
        bool pedalAsAmp = false, cabAfterFullRig = false, pedalAsDrive = false;
        for (int i = 0; i < 400 && (i < 40 || ! pedalAsDrive); ++i)   // a matter of chance: keep rolling until it happens
        {
            rz.randomiseRig();
            std::function<void (Chain&)> scan = [&] (Chain& c)
            {
                for (size_t k = 0; k < c.nodes.size(); ++k)
                {
                    if (auto* nb = dynamic_cast<NamBlock*> (c.nodes[k].get()))
                    {
                        const bool nextIsIr = k + 1 < c.nodes.size() && dynamic_cast<IrBlock*> (c.nodes[k + 1].get()) != nullptr;
                        if (nb->getGear() == Gear::Pedal) { if (nextIsIr) pedalAsAmp = true; else pedalAsDrive = true; }
                        if (nb->getGear() == Gear::AmpCab && nextIsIr) cabAfterFullRig = true;
                    }
                    if (auto* sp = dynamic_cast<Split*> (c.nodes[k].get()))
                        for (auto& b : sp->branches) scan (*b->chain);
                }
            };
            scan (e.getRoot());
        }
        CHECK (! pedalAsAmp, "the dice never use a pedal capture as the amp");
        CHECK (! cabAfterFullRig, "the dice don't add a cab IR after an Amp + Cab model");
        CHECK (pedalAsDrive, "the dice sometimes use a NAM pedal capture as the drive");

        // TONE3000: sign in + pick a tone (browser simulated) -> download -> categorised in the library
        MockTone3000 mock;
        model.loadFileAsData (mock.modelBytes);
        CHECK (mock.start(), "mock TONE3000 server starts");
        e.ini.set ("TONE3000", "ApiOrigin", mock.origin());
        e.ini.set ("TONE3000", "PublishableKey", "t3k_pub_test");
        t3k::Client client (e);
        CHECK (! client.isConnected(), "not signed in to start with");

        juce::URL opened;
        client.openBrowser = [&] (const juce::URL& u)
        {
            opened = u;
            // the "browser": TONE3000 redirects back to Rigsmith's loopback address
            const auto params = u.getParameterNames(), values = u.getParameterValues();
            const auto redirect = values[params.indexOf ("redirect_uri")], state = values[params.indexOf ("state")];
            juce::Thread::launch ([redirect, state]
            {
                juce::URL back (redirect + "?code=CODE1&state=" + state + "&tone_id=42");
                back.createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs (3000));
            });
        };
        int pickedTone = -1;
        juce::String flowError = "pending";
        client.startFlow ("select_tone", "nam", {}, [&] (int id, juce::String error) { pickedTone = id; flowError = error; });
        for (int i = 0; i < 300 && flowError == "pending"; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        const auto names = opened.getParameterNames(), vals = opened.getParameterValues();
        CHECK (vals[names.indexOf ("client_id")] == "t3k_pub_test" && vals[names.indexOf ("code_challenge_method")] == "S256"
               && vals[names.indexOf ("prompt")] == "select_tone" && vals[names.indexOf ("architecture")] == "2"
               && vals[names.indexOf ("redirect_uri")].startsWith ("http://127.0.0.1:"), "authorize URL: PKCE, select_tone, A2, loopback redirect");
        CHECK (flowError.isEmpty() && pickedTone == 42, "picking a tone on TONE3000 comes back to Rigsmith");
        CHECK (client.isConnected() && client.userName == "Guitar Ist", "signed in, with the user's name");
        CHECK (mock.lastTokenBody.contains ("code_verifier="), "the code is exchanged with the PKCE verifier");
        CHECK (iniPath.getSiblingFile ("tone3000.dat").existsAsFile()
               && ! iniPath.getSiblingFile ("tone3000.dat").loadFileAsString().contains ("AT1"), "the sign-in is stored, not in plain text");

        auto pump = [] (const std::function<bool()>& doneYet) { for (int i = 0; i < 500 && ! doneYet(); ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (10); };
        t3k::Tone got; juce::String terr = "pending";
        client.getTone (42, [&] (t3k::Tone t, juce::String er) { got = t; terr = er; });
        pump ([&] { return terr != "pending"; });
        CHECK (terr.isEmpty() && got.title == "Plexi Crunch" && got.getGear() == Gear::AmpCab && got.creator == "tonemaker", "tone details");

        juce::Array<t3k::Model> models; juce::String merr = "pending";
        client.listModels (42, [&] (juce::Array<t3k::Model> m, juce::String er) { models = m; merr = er; });
        pump ([&] { return merr != "pending"; });
        CHECK (merr.isEmpty() && models.size() == 1 && models[0].name == "Crunch 5" && models[0].extension() == ".nam", "the tone's A2 models");

        juce::File downloaded; juce::String derr = "pending";
        client.download (got, models[0], [&] (juce::File f, juce::String er) { downloaded = f; derr = er; });
        pump ([&] { return derr != "pending"; });
        CHECK (derr.isEmpty() && downloaded.existsAsFile() && downloaded.getSize() == (juce::int64) mock.modelBytes.getSize(), "model downloaded with the sign-in");
        CHECK (client.libraryFolder() == juce::File (e.getPaths ("modelPaths").getRawString (0)).getChildFile ("TONE3000"),
               "downloads go to a TONE3000 folder inside the first NAM folder");
        CHECK (downloaded.isAChildOf (client.libraryFolder()) && downloaded.getParentDirectory().getParentDirectory().getFileName() == "Amp + Cab",
               "saved in <NAM folder>/TONE3000/Amp + Cab/<tone>");
        CHECK (classifyFile (downloaded) == Gear::AmpCab, "and categorised as Amp + Cab in the library");
        bool inPaths = false;
        auto mp = e.getPaths ("modelPaths");
        for (int i = 0; i < mp.getNumPaths(); ++i)
            inPaths |= client.libraryFolder().isAChildOf (mp.getRawString (i)) || juce::File (mp.getRawString (i)) == client.libraryFolder();
        CHECK (inPaths && mp.getNumPaths() == 1, "already inside the model folders: nothing added");
        NamBlock fromT3k;
        CHECK (fromT3k.loadModel (downloaded, err) && fromT3k.getName() == "Plexi Crunch" && fromT3k.getDetail() == "by tonemaker",
               "the block shows the tone's title and creator (the capture names no gear)");

        juce::Array<t3k::Tone> favs; juce::String ferr = "pending";
        client.listTones ("favorited", 1, [&] (juce::Array<t3k::Tone> t, juce::String er) { favs = t; ferr = er; });
        pump ([&] { return ferr != "pending"; });
        CHECK (ferr.isEmpty() && favs.size() == 1 && client.isInLibrary (favs[0]), "favourites list (and it knows it's downloaded)");

        client.signOut();
        CHECK (! client.isConnected() && ! iniPath.getSiblingFile ("tone3000.dat").existsAsFile(), "sign out forgets the sign-in");
        client.libraryFolder().getChildFile ("Amp + Cab").deleteRecursively();
    }
    testDir.deleteRecursively();

    //==========================================================================
    std::printf ("--- v0.7: captures grouped by gear, capture knob, dice icons\n");
    {
        // what a .nam says about itself, at the start (A1) or after the weights (A2)
        const auto dir = testDir.getChildFile ("Captures");
        dir.createDirectory();
        juce::String big;
        for (int i = 0; i < 30000; ++i) big << "0.123456,";
        const auto tailMeta = dir.getChildFile ("tail.nam");
        tailMeta.replaceWithText (R"({"version":"0.7.0","architecture":"SlimmableContainer","config":{"submodels":[{"model":{"metadata":{"name":"inner"}}}]},"weights":[)"
                                  + big + R"(0],"sample_rate":48000,"metadata":{"gear_make":"Darkglass Alpha Omega Ultra","gear_model":"Darkglass Alpha Omega Ultra","tone_type":"metal","gear_type":"pedal","t3k_id":413653,"name":"Omega - Omega-BITE G3","modeled_by":"leenykeany","t3k_gear":"pedal"}})");
        const auto ci = readCaptureInfo (tailMeta);
        CHECK (ci.name == "Omega - Omega-BITE G3" && ci.toneType == "metal" && ci.t3kId == 413653 && ci.modeledBy == "leenykeany",
               "metadata after the weights is found (A2), not a sub-model's");
        CHECK (ci.gearTitle() == "Darkglass Alpha Omega Ultra", "make and model the same: the name isn't said twice");
        CHECK (classifyFile (tailMeta) == Gear::Pedal, "gear_type at the end of the file sets the type");
        CHECK (readCaptureInfo (models.getChildFile ("wavenet.nam")).gearTitle() == "Darkglass Electronics Microtubes 900 v2",
               "different make and model are joined");
        CHECK (toneTypeName ("hi_gain") == "Hi-gain" && toneTypeName ("2000s") == "2000s" && toneTypeName ("metal") == "Metal", "tone type names");

        // a small library: one amp with three captures (two folders), a pedal with two, one plain file
        auto writeCapture = [&] (const juce::String& rel, const juce::String& make, const juce::String& type,
                                 const juce::String& tone, const juce::String& name)
        {
            auto v = juce::JSON::parse (models.getChildFile ("wavenet.nam"));
            auto* meta = v.getProperty ("metadata", {}).getDynamicObject();
            meta->setProperty ("gear_make", make);
            meta->setProperty ("gear_model", make);
            meta->setProperty ("gear_type", type);
            meta->setProperty ("tone_type", tone);
            meta->setProperty ("name", name);
            meta->setProperty ("modeled_by", "tester");
            auto f = dir.getChildFile ("Lib").getChildFile (rel);
            f.getParentDirectory().createDirectory();
            f.replaceWithText (juce::JSON::toString (v, true));
            return f;
        };
        const juce::String jcm ("Marshall JCM800 Zakk Wyle Signature");
        const auto lead = writeCapture ("Pack A/jcm 3.nam", jcm, "amp", "2000s", "JCM - Lead");
        const auto clean = writeCapture ("Pack A/jcm 1.nam", jcm, "amp", "clean", "JCM - Clean");
        const auto crunch = writeCapture ("Pack B/zw crunch.nam", jcm, "amp", "2000s", "JCM - Crunch");
        const auto g3 = writeCapture ("Pedals/omega g3.nam", "Darkglass Alpha Omega Ultra", "pedal", "metal", "Omega - Omega-BITE G3");
        const auto g5 = writeCapture ("Pedals/omega g5.nam", "Darkglass Alpha Omega Ultra", "pedal", "metal", "Omega - Omega-BITE G5");
        const auto plain = dir.getChildFile ("Lib/Amps/plain head.nam");
        plain.getParentDirectory().createDirectory();
        model.copyFileTo (plain);

        Engine e;
        e.prepare (48000.0, 256);
        e.setPaths ("modelPaths", juce::FileSearchPath (dir.getChildFile ("Lib").getFullPathName()));
        const auto& set = e.captures.get (false);
        CHECK (set.files.size() == 6 && set.groups.size() == 3, "6 files, 3 pieces of gear");
        auto amp = e.captures.groupFor (crunch);
        CHECK (amp != nullptr && amp->title == jcm && amp->size() == 3 && amp->gear == Gear::AmpHead, "one amp head, three captures from two folders");
        CHECK (amp != nullptr && amp->files[0] == clean && amp->files[1] == crunch && amp->files[2] == lead, "captures ordered by name");
        CHECK (amp != nullptr && amp->shortLabels == juce::StringArray ({ "Clean", "Crunch", "Lead" }), "knob labels drop the shared part");
        CHECK (amp != nullptr && amp->toneTypes.size() == 2 && amp->creatorText() == "tester", "tone types and creator collected");
        auto pedal = e.captures.groupFor (g5);
        CHECK (pedal != nullptr && pedal->size() == 2 && pedal->gear == Gear::Pedal
               && pedal->shortLabels == juce::StringArray ({ "G3", "G5" }), "the pedal's captures, labelled G3 and G5");
        CHECK (set.groups.front()->gear == Gear::AmpHead && set.groups.back()->gear == Gear::Pedal, "groups sorted by type: amps first");
        auto single = e.captures.groupFor (plain);
        CHECK (single != nullptr && single->size() == 1, "a file without metadata stands alone");
        const auto outside = testDir.getChildFile ("Elsewhere/x.nam");
        outside.getParentDirectory().createDirectory();
        lead.copyFileTo (outside);
        CHECK (e.captures.groupFor (outside) != nullptr, "a file outside the library still gets a group (its folder)");

        // the block shows the gear, the capture is the detail
        NamBlock nb;
        juce::String err;
        nb.prepare (48000.0, 256);
        CHECK (nb.loadModel (crunch, err), "loads a grouped capture");
        CHECK (nb.getName() == jcm && nb.getCaptureName() == "JCM - Crunch", "block name is the gear, detail the capture");
        CHECK (nb.getInfo().toneType == "2000s" && nb.getInfo().modeledBy == "tester", "tone type and creator on the block");

        // the cache survives a restart
        saveCaptureCache();
        CHECK (testDir.getChildFile ("Rigsmith.captures").existsAsFile(), "Rigsmith.captures written next to the ini");

        // dice: every piece of gear gets a fair chance, excluded captures never come up
        e.setRandomExcluded (juce::Array<juce::File> { lead }, true);
        Randomiser rz (e);
        rz.options.usePlugins = false;
        auto* slot = e.insert (std::make_unique<NamBlock>(), e.getRoot(), 0);
        auto id = slot->id;
        int jcmPicks = 0, plainPicks = 0, leadPicks = 0, pedalPicks = 0;
        for (int i = 0; i < 60; ++i)
        {
            auto* r = rz.randomiseType (id);
            if (r == nullptr) continue;
            id = r->id;
            auto* n = dynamic_cast<NamBlock*> (r);
            if (n == nullptr) continue;
            const auto f = n->getFile();
            if (amp->files.contains (f)) ++jcmPicks;
            if (f == plain) ++plainPicks;
            if (f == lead) ++leadPicks;
            if (pedal->files.contains (f)) ++pedalPicks;
        }
        CHECK (leadPicks == 0, "a capture left out of the dice is never picked");
        CHECK (jcmPicks > 8 && plainPicks > 8, "the amp with several captures and the single one both come up");
        CHECK (pedalPicks == 0, "a pedal capture isn't rolled as the amp");
    }

    //==========================================================================
    std::printf ("--- v0.8: where things are saved\n");
    {
        Engine e;
        const auto nam = testDir.getChildFile ("Where/NAM"), irs = testDir.getChildFile ("Where/IRs");
        nam.createDirectory(); irs.createDirectory();
        e.setPaths ("modelPaths", juce::FileSearchPath (nam.getFullPathName()));
        e.setPaths ("irPaths", juce::FileSearchPath (irs.getFullPathName()));
        CHECK (! e.hasCustomDownloadFolder() && e.getDownloadFolder (false) == nam.getChildFile ("TONE3000")
               && e.getDownloadFolder (true) == irs.getChildFile ("TONE3000"), "TONE3000 downloads go inside the NAM / IR folders");
        e.setFolder ("downloadFolder", testDir.getChildFile ("Where/Downloads"));
        CHECK (e.hasCustomDownloadFolder() && e.getDownloadFolder (true) == testDir.getChildFile ("Where/Downloads"), "or a folder of your choosing");
        e.setFolder ("downloadFolder", {});
        CHECK (! e.hasCustomDownloadFolder(), "and back to the NAM / IR folders");

        e.setFolder ("presetFolder", nam.getChildFile ("Presets"));
        e.setFolder ("blockPresetFolder", nam.getChildFile ("Block Presets"));
        CHECK (e.getPresetFolder() == nam.getChildFile ("Presets"), "rig presets can live with the NAM models");
        auto* comp = e.insert (e.createNode (NodeType::Comp), e.getRoot(), 0);
        CHECK (e.saveBlockPreset (*comp, "Squash") && nam.getChildFile ("Block Presets").findChildFiles (juce::File::findFiles, true, "*.rbp").size() == 1,
               "block presets are saved in the chosen folder");
        Engine e2;
        CHECK (e2.getBlockPresetRoot() == nam.getChildFile ("Block Presets") && e2.getPresetFolder() == nam.getChildFile ("Presets"),
               "preset folders come back on startup (Rigsmith.ini)");

        // an older download in Documents\Rigsmith\TONE3000 is still recognised
        t3k::Client client (e);
        t3k::Tone t; t.id = 777; t.title = "Old Tone"; t.creator = "x"; t.gear = "amp"; t.format = "nam";
        const auto oldFolder = t3k::Client::legacyLibraryFolder().getChildFile ("Amp head").getChildFile ("Old Tone - x [777]");
        ToneInfo ti; ti.valid = true; ti.id = 777; ti.title = "Old Tone"; ti.gear = "amp"; ti.format = "nam";
        ti.write (oldFolder);
        CHECK (client.isInLibrary (t) && client.folderFor (t) == oldFolder, "tones downloaded to the old place still count as downloaded");
        oldFolder.deleteRecursively();
        CHECK (client.folderFor (t).isAChildOf (nam.getChildFile ("TONE3000")), "new downloads go to the NAM folder");
    }

    //==========================================================================
    std::printf ("--- v0.9: capture sweep, Gain, trims and meters, safe scanning\n");
    {
        // render the same input through a block (fresh state each time)
        auto render = [] (Block& b, int blocks, float amp = 0.25f)
        {
            b.prepare (48000.0, 256);
            juce::Random rnd (7);
            juce::AudioBuffer<float> buf (2, 256);
            std::vector<float> out;
            for (int k = 0; k < blocks; ++k)
            {
                for (int i = 0; i < 256; ++i)
                {
                    // a guitar-ish signal: a decaying sine plus a little noise
                    const float x = amp * (std::sin ((float) (k * 256 + i) * 0.031f) * std::exp (-(float) (k * 256 + i) / 30000.0f)
                                           + (rnd.nextFloat() - 0.5f) * 0.05f);
                    buf.setSample (0, i, x); buf.setSample (1, i, x);
                }
                b.process (buf, 256);
                for (int i = 0; i < 256; ++i) out.push_back (buf.getSample (0, i));
            }
            return out;
        };
        auto rmsDb = [] (const std::vector<float>& y)
        {
            double s = 0; for (size_t i = y.size() / 4; i < y.size(); ++i) s += (double) y[i] * y[i];
            return 10.0 * std::log10 (s / (double) (y.size() - y.size() / 4) + 1.0e-12);
        };

        const auto a1 = models.getChildFile ("wavenet_a1_standard.nam"), lstm = models.getChildFile ("lstm.nam"),
                   a2 = models.getChildFile ("A2.nam");
        juce::String err;
        for (auto f : { a1, a2 })
        {
            NamBlock t;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            t.loadModel (f, err);
            std::printf ("      loading %s (with its gain curve): %.0f ms\n", f.getFileName().toRawUTF8(),
                         juce::Time::getMillisecondCounterHiRes() - t0);
        }

        // the sweep: halfway between two captures is half of each
        const juce::Array<juce::File> pair { a1, lstm };
        NamBlock at0, at1, half;
        CHECK (at0.loadCaptures (pair, 0.0f, err) && at1.loadCaptures (pair, 1.0f, err) && half.loadCaptures (pair, 0.5f, err),
               "loads two captures to sweep between");
        CHECK (half.getNumCaptures() == 2 && std::abs (half.getCapturePosition() - 0.5f) < 1.0e-4f, "position 0.5 of 2 captures");
        for (auto* nb : { &at0, &at1, &half }) nb->set (NamBlock::pMatch, 0.0f);   // the morph itself, without the level match
        const auto y0 = render (at0, 40), y1 = render (at1, 40), yh = render (half, 40);
        float worst = 0, level = 0;
        for (size_t i = 0; i < yh.size(); ++i) { worst = juce::jmax (worst, std::abs (yh[i] - 0.5f * (y0[i] + y1[i]))); level = juce::jmax (level, std::abs (yh[i])); }
        CHECK (level > 1.0e-3f && worst < 1.0e-3f * juce::jmax (1.0f, level), "halfway is an even blend of the two captures (a morph, not a switch)");
        CHECK (half.formatValue (NamBlock::pCapture).contains ("50%"), "the knob reads as a blend");

        // sweeping while playing stays finite and click-free (no jumps bigger than the signal itself)
        {
            NamBlock sweep;
            sweep.loadCaptures (pair, 0.0f, err);
            sweep.prepare (48000.0, 128);
            juce::AudioBuffer<float> buf (2, 128);
            float prev = 0, maxJump = 0, peak = 0;
            bool finite = true;
            for (int k = 0; k < 400; ++k)
            {
                sweep.setCapturePosition ((float) k / 399.0f);
                for (int i = 0; i < 128; ++i) { const float x = 0.2f * std::sin ((float) (k * 128 + i) * 0.02f); buf.setSample (0, i, x); buf.setSample (1, i, x); }
                sweep.process (buf, 128);
                for (int i = 0; i < 128; ++i)
                {
                    const float y = buf.getSample (0, i);
                    finite &= std::isfinite (y);
                    if (k > 4) maxJump = juce::jmax (maxJump, std::abs (y - prev));
                    peak = juce::jmax (peak, std::abs (y));
                    prev = y;
                }
            }
            CHECK (finite && peak > 1.0e-3f && maxJump < peak * 0.5f, "a full sweep while playing: no clicks");
        }

        // edit the list: reorder, drop one, keep the knob on the same capture
        NamBlock list;
        list.loadCaptures ({ a1, lstm, a2 }, 1.0f, err);
        CHECK (list.getNumCaptures() == 3 && list.getFile() == lstm, "three captures, on the second");
        list.loadCaptures ({ lstm, a1 }, 0.0f, err);
        CHECK (list.getNumCaptures() == 2 && list.getCaptureFiles()[0] == lstm && list.getFile() == lstm, "reordered and trimmed, same capture");

        // saved with the rig, fractions and all
        list.setCapturePosition (0.25f);
        NamBlock back;
        back.fromState (list.toState());
        CHECK (back.getCaptureFiles() == list.getCaptureFiles() && std::abs (back.getCapturePosition() - 0.25f) < 1.0e-3f,
               "the sweep and its position are saved with the rig");

        // Gain: much more drive, much less of a volume jump than turning the input up
        NamBlock g5, g10, hot;
        g5.loadModel (a1, err); g10.loadModel (a1, err); hot.loadModel (a1, err);
        g10.set (NamBlock::pGain, 10.0f);
        hot.set (NamBlock::pInput, 24.0f);
        CHECK (std::abs (g5.getGainCompensationDb()) < 1.0e-3f && g10.getGainDb() > 23.0f, "Gain 5 is as captured, 10 is +24 dB of drive");
        const double l5 = rmsDb (render (g5, 60)), l10 = rmsDb (render (g10, 60)), lHot = rmsDb (render (hot, 60));
        std::printf ("      Gain 5: %.1f dB, Gain 10: %.1f dB, Input +24: %.1f dB\n", l5, l10, lHot);
        CHECK (l10 - l5 < 7.6 && l10 - l5 > -3.0, "turning Gain up adds drive, the level only rises a little");
        NamBlock g0;
        g0.loadModel (a1, err);
        g0.set (NamBlock::pGain, 0.0f);
        const double l0 = rmsDb (render (g0, 60));
        std::printf ("      Gain 0: %.1f dB (compensation %+.1f dB)\n", l0, g0.getGainCompensationDb());
        CHECK (g0.getGainCompensationDb() >= 0.0f && l0 > l5 - 7.6, "turned down, it cleans up without vanishing (the measured curve)");
        {
            // a clean, linear "amp": the curve has to hold the level up when Gain goes down
            NamBlock lin;
            lin.loadModel (models.getChildFile ("lstm.nam"), err);
            lin.set (NamBlock::pGain, 0.0f);
            CHECK (lin.getGainCompensationDb() >= 0.0f, "never quieter than the capture itself would be");
        }

        // trims and meters on any block
        auto gainBlock = std::make_unique<GainBlock>();
        auto& gb = *gainBlock;
        const auto plain = render (gb, 20);
        gb.outTrimDb = -6.0f;
        const auto trimmed = render (gb, 20);
        CHECK (std::abs ((rmsDb (trimmed) - rmsDb (plain)) + 6.0) < 0.2, "the OUT handle trims the block's output");
        CHECK (gb.peakIn.exchange (0.0f) > 0.0f && gb.peakOut.exchange (0.0f) > 0.0f, "in / out levels are metered");
        auto saved = gb.toState();
        GainBlock gb2;
        gb2.fromState (saved);
        CHECK (std::abs (gb2.outTrimDb.load() + 6.0f) < 1.0e-4f, "trims are saved with the rig");

        // the engine loads a gear's captures ready to sweep
        Engine e;
        e.setPaths ("modelPaths", juce::FileSearchPath (testDir.getChildFile ("Captures/Lib").getFullPathName()));
        NamBlock gear;
        const auto crunch = testDir.getChildFile ("Captures/Lib/Pack B/zw crunch.nam");
        CHECK (e.loadGear (gear, crunch, err) && gear.getNumCaptures() == 3 && gear.getFile() == crunch,
               "loading one capture brings its gear's other captures into the sweep, on the one chosen");

        // plug-in scanning in this process: what's being scanned is written down first, then cleared
        {
            juce::VST3PluginFormat vst3;
            const auto notAPlugin = testDir.getChildFile ("Fake.vst3");
            notAPlugin.replaceWithText ("not a plug-in");
            juce::StringArray skipped, log;
            ScanPolicy policy;
            policy.isSkipped = [&] (const juce::String& f) { return skipped.contains (f); };
            policy.onStarting = [&] (const juce::String& f) { log.add ("start " + f); };
            policy.onFinished = [&] { log.add ("done"); };
            InProcessScanner sc (policy);
            juce::OwnedArray<juce::PluginDescription> found;
            CHECK (sc.findPluginTypesFor (vst3, found, notAPlugin.getFullPathName()) && found.isEmpty()
                   && log.size() == 2 && log[0].endsWith ("Fake.vst3") && log[1] == "done",
                   "an in-process scan writes the plug-in down before touching it and clears it after");
            skipped.add (notAPlugin.getFullPathName());
            log.clear();
            CHECK (! sc.findPluginTypesFor (vst3, found, notAPlugin.getFullPathName()) && log.isEmpty(),
                   "a plug-in that crashed before is not scanned again");
            log.clear();
            CHECK (sc.findPluginTypesFor (vst3, found, "C:\\VST3\\Rigsmith.vst3") && log.isEmpty(), "Rigsmith is never loaded by a scan");
        }
        {
            // in the DAW: the plug-in being scanned is in Rigsmith.ini until it's done, so a crash is found next start
            Engine pedal;
            pedal.setupPluginScanning (false);
            const auto victim = testDir.getChildFile ("Crashy.vst3").getFullPathName();
            {
                IniFile direct (testDir.getChildFile ("Rigsmith.ini"));
                direct.set ("Plug-ins", "Scanning", victim);   // as if the DAW died mid-scan
            }
            Engine next;
            next.setupPluginScanning (false);
            CHECK (next.getSkippedPlugins().contains (victim) && next.takeScanCrashNotice() == victim,
                   "a crash during an in-DAW scan is found on the next start and that plug-in is skipped from then on");
            next.clearSkippedPlugins();
            CHECK (next.getSkippedPlugins().isEmpty(), "and can be tried again from the menu");
        }
        {
            juce::AudioPluginFormatManager fm;
            addPluginFormats (fm);
            bool names = fm.getNumFormats() > 0;
            for (auto* f : fm.getFormats()) names &= ! f->fileMightContainThisPluginType ("C:\\Program Files\\Common Files\\VST3\\Rigsmith.vst3");
            CHECK (names, "Rigsmith.vst3 is never even looked at by a scan");
        }
        CHECK (isRigsmithPlugin ("C:\\Program Files\\Common Files\\VST3\\Rigsmith.vst3")
               && ! isRigsmithPlugin ("C:\\Program Files\\Common Files\\VST3\\ValhallaRoom.vst3"), "Rigsmith never scans itself");
    }

    //==========================================================================
    std::printf ("--- v0.10: IR sweeps, adding captures, folders\n");
    {
        juce::String err;
        // two IRs: a plain impulse and a two-tap one
        const auto dir = testDir.getChildFile ("IrSweep");
        dir.createDirectory();
        auto writeIr = [&] (const juce::String& name, int tap)
        {
            juce::AudioBuffer<float> ir (1, 256);
            ir.clear();
            ir.setSample (0, 0, 1.0f);
            if (tap > 0) ir.setSample (0, tap, 0.8f);
            juce::WavAudioFormat wav;
            const auto f = dir.getChildFile (name);
            auto out = f.createOutputStream();
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (out.release(), 48000.0, 1, 24, {}, 0)))
                w->writeFromAudioSampleBuffer (ir, 0, 256);
            return f;
        };
        const auto irA = writeIr ("A close.wav", 0), irB = writeIr ("B room.wav", 40);

        auto render = [] (IrBlock& b)
        {
            b.prepare (48000.0, 256);
            juce::AudioBuffer<float> buf (2, 256);
            // let the convolvers load their IRs (they do it in the background)
            for (int i = 0; i < 40; ++i) { buf.clear(); b.process (buf, 256); juce::Thread::sleep (10); }
            std::vector<float> out;
            juce::Random rnd (3);
            for (int k = 0; k < 20; ++k)
            {
                for (int i = 0; i < 256; ++i) { const float x = (rnd.nextFloat() - 0.5f) * 0.5f; buf.setSample (0, i, x); buf.setSample (1, i, x); }
                b.process (buf, 256);
                for (int i = 0; i < 256; ++i) out.push_back (buf.getSample (0, i));
            }
            return out;
        };
        const juce::Array<juce::File> pair { irA, irB };
        IrBlock a0, a1, half;
        CHECK (a0.loadCaptures (pair, 0.0f, err) && a1.loadCaptures (pair, 1.0f, err) && half.loadCaptures (pair, 0.5f, err),
               "an IR block takes several IRs");
        const auto y0 = render (a0), y1 = render (a1), yh = render (half);
        float worst = 0, level = 0, diff = 0;
        for (size_t i = 0; i < yh.size(); ++i)
        {
            worst = juce::jmax (worst, std::abs (yh[i] - 0.5f * (y0[i] + y1[i])));
            level = juce::jmax (level, std::abs (yh[i]));
            diff = juce::jmax (diff, std::abs (y0[i] - y1[i]));
        }
        CHECK (level > 1.0e-3f && diff > 1.0e-3f && worst < 2.0e-3f * juce::jmax (1.0f, level), "halfway between two IRs is an even blend");
        CHECK (half.formatValue (IrBlock::pCapture).contains ("50%") && half.getNumCaptures() == 2, "and the knob reads as a blend");
        IrBlock back;
        back.fromState (half.toState());
        CHECK (back.getCaptureFiles() == pair && std::abs (back.getCapturePosition() - 0.5f) < 1.0e-3f, "an IR sweep is saved with the rig");

        // adding captures: new ones go on the end, the knob stays put, nothing twice, only the right kind
        Engine e;
        const auto a1nam = models.getChildFile ("wavenet_a1_standard.nam"), lstm = models.getChildFile ("lstm.nam");
        NamBlock amp;
        amp.loadCaptures ({ a1nam }, 0.0f, err);
        CHECK (e.addCaptures (amp, { lstm, a1nam, irA }, err) && amp.getCaptureFiles() == juce::Array<juce::File> ({ a1nam, lstm })
               && amp.getFile() == a1nam, "adding captures from other gear: appended, no duplicates, the knob stays on its capture");
        IrBlock cab;
        cab.loadCaptures ({ irA }, 0.0f, err);
        CHECK (e.addCaptures (cab, { irB }, err) && cab.getNumCaptures() == 2, "IRs can be added to an IR sweep");

        // a whole folder: every capture in it, in name order
        const auto folder = Engine::capturesInFolder (dir, true);
        CHECK (folder.size() == 2 && folder[0] == irA && folder[1] == irB, "a folder brings all its IRs, in order");
        const auto lib = Engine::capturesInFolder (testDir.getChildFile ("Captures/Lib"), false);
        CHECK (lib.size() == 6, "and all its .nam captures, sub-folders included");
    }

    //==========================================================================
    std::printf ("--- v0.11: modulation, the new gate\n");
    {
        auto feed = [] (Engine& e, int blocks, std::function<float (int)> sig)
        {
            juce::AudioBuffer<float> buf (2, 256);
            juce::MidiBuffer midi;
            static int t = 0;
            for (int b = 0; b < blocks; ++b)
            {
                for (int i = 0; i < 256; ++i) { const float x = sig (t++); buf.setSample (0, i, x); buf.setSample (1, i, x); }
                e.process (buf, midi);
            }
        };

        // a knob's own value vs what the sound uses
        {
            GainBlock g;
            const int p = 0;
            const float base = g.getBase (p);
            g.modulate (p, 0.25f);
            CHECK (g.get (p) != base && g.getBase (p) == base && g.isModulated (p), "modulation moves the sound, not the knob");
            g.set (p, g.getSpecs()[0].min);
            CHECK (g.getBase (p) == g.getSpecs()[0].min && g.get (p) != g.getBase (p), "turning a modulated knob keeps the modulation on top");
            g.unmodulate (p);
            CHECK (g.get (p) == g.getBase (p) && ! g.isModulated (p), "removing it puts the sound back on the knob");
            CHECK ((float) g.toState().getProperty ("p_" + g.getSpecs()[0].id) == g.getBase (p), "presets save the knob, not the modulated value");
        }

        Engine e;
        e.prepare (48000.0, 256);
        auto* eq = dynamic_cast<Block*> (e.insert (e.createNode (NodeType::Eq), e.getRoot(), 0));
        const int mid = EqBlock::pMid;
        {
            // LFO 1 (sine, 1 Hz) on the EQ's mid
            auto& lfo = e.mods.source (0);
            lfo.set (LfoMod::pRate, 5.0f);
            e.addModRoute (0, eq->id, mid, 0.5f);
            float lo = 1e9f, hi = -1e9f;
            for (int k = 0; k < 60; ++k)
            {
                feed (e, 2, [] (int) { return 0.0f; });
                lo = juce::jmin (lo, eq->get (mid)); hi = juce::jmax (hi, eq->get (mid));
            }
            CHECK (hi - lo > 10.0f && eq->getBase (mid) == 0.0f, "an LFO sweeps a block's knob while the knob stays put");
            CHECK (e.mods.routesTo (eq->id, mid).size() == 1 && e.mods.reach (eq->id, mid).getLength() > 0.99f, "the route is listed, with its reach");
            e.addModRoute (0, eq->id, mid, 0.2f);
            CHECK (e.mods.routes.size() == 1 && std::abs (e.mods.routes[0].amount - 0.2f) < 1e-6f, "dropping the same source again just changes the amount");

            // saved with the preset, and back
            const auto state = e.getState (false);
            e.removeModRoute (0);
            CHECK (e.mods.routes.empty() && eq->get (mid) == eq->getBase (mid), "removing a route returns the knob to normal");
            lfo.set (LfoMod::pRate, 1.0f);
            const auto eqId = eq->id;   // (the block itself goes)
            e.setState (state, false);
            auto* eq2 = dynamic_cast<Block*> (e.findNode (eqId));
            CHECK (eq2 != nullptr && e.mods.routes.size() == 1 && e.mods.routes[0].target == eq2->id
                   && std::abs (e.mods.source (0).getBase (LfoMod::pRate) - 5.0f) < 1e-4f, "routes and source settings are saved with the preset");
            eq = eq2;
        }
        {
            // an envelope speeding up an LFO: modulators modulate each other
            auto& env = e.mods.source (3);
            env.set (EnvMod::pAttack, 0.0f);
            env.set (EnvMod::pSustain, 100.0f);
            env.set (EnvMod::pThreshold, -40.0f);
            auto& lfo2 = e.mods.source (1);
            e.addModRoute (3, ModMatrix::targetFor (1), LfoMod::pRate, 0.6f);
            feed (e, 40, [] (int) { return 0.0f; });
            const float quiet = lfo2.get (LfoMod::pRate);
            feed (e, 40, [] (int t) { return 0.5f * std::sin (t * 0.05f); });
            const float playing = lfo2.get (LfoMod::pRate);
            CHECK (playing > quiet * 3.0f && std::abs (lfo2.getBase (LfoMod::pRate) - quiet) < 1.0e-3f, "playing opens the envelope, which speeds up the LFO");
            CHECK (env.value() > 0.9f, "the envelope sustains while the note rings");
            feed (e, 200, [] (int) { return 0.0f; });
            CHECK (env.value() < 0.05f, "and releases when it stops");
            CHECK (e.describeModTarget (ModMatrix::targetFor (1), LfoMod::pRate) == "LFO 2 > Rate", "routes describe where they go");
        }
        {
            // the sequencer steps through its values in time
            auto& seq = dynamic_cast<SeqMod&> (e.mods.source (6));
            seq.set (SeqMod::pSteps, 4.0f);
            seq.set (SeqMod::pSync, 0.0f);   // free, 8 steps a second
            seq.set (SeqMod::pRate, 8.0f);
            for (int i = 0; i < 4; ++i) seq.set (SeqMod::pStep1 + i, (float) i / 3.0f);
            e.addModRoute (6, eq->id, EqBlock::pLow, 0.5f);
            std::set<int> seen;
            for (int k = 0; k < 60; ++k) { feed (e, 1, [] (int) { return 0.0f; }); seen.insert (juce::roundToInt (seq.value() * 3.0f)); }
            CHECK (seen.size() == 4, "the sequencer plays all its steps");
        }
        {
            // the input level, and the pitch you play
            auto& lvl = e.mods.source (7);
            feed (e, 40, [] (int t) { return 0.3f * std::sin (t * 0.02f); });
            const float loud = lvl.value();
            feed (e, 300, [] (int t) { return 0.003f * std::sin (t * 0.02f); });
            CHECK (loud > 0.6f && lvl.value() < 0.2f, "LEVEL follows how hard you play");
            e.mods.watching = true;
            for (int k = 0; k < 20; ++k)
            {
                feed (e, 4, [] (int t) { return 0.4f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) t / 48000.0f); });
                e.mods.analysePitch();
            }
            CHECK (std::abs (e.mods.pitchHz.load() - 220.0f) < 3.0f, "PITCH hears the note (220 Hz)");
            auto& pm = dynamic_cast<PitchMod&> (e.mods.source (8));
            const float expect = std::log (220.0f / pm.get (PitchMod::pLow)) / std::log (pm.get (PitchMod::pHigh) / pm.get (PitchMod::pLow));
            CHECK (std::abs (pm.value() - expect) < 0.05f, "and maps it between its low and high notes");
            e.mods.watching = false;
        }
        {
            // a block that's deleted takes its routes with it
            const auto id = eq->id;
            e.remove (id);
            for (int k = 0; k < 60; ++k) juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            bool any = false;
            for (auto& r : e.mods.routes) any |= r.target == id;
            CHECK (! any, "routes to a deleted block are dropped");
        }

        // the gate: Basic and Advanced
        {
            GateBlock gate;
            CHECK (gate.panelOrder().size() == 5, "Basic: Model, View, Threshold, Release, Range");
            gate.set (GateBlock::pView, 1.0f);
            const auto adv = gate.panelOrder().size();
            gate.set (GateBlock::pBands, 1.0f);
            CHECK (adv > 10 && gate.panelOrder().size() == adv + 2, "Advanced shows the rest, and Dual adds the high band's range and crossover");
            gate.set (GateBlock::pBands, 0.0f);

            gate.prepare (48000.0, 256);
            juce::AudioBuffer<float> buf (2, 256);
            auto run = [&] (float amp, int blocks, const float* key = nullptr)
            {
                float pk = 0;
                for (int b = 0; b < blocks; ++b)
                {
                    for (int i = 0; i < 256; ++i) { const float x = amp * std::sin ((float) i * 0.3f); buf.setSample (0, i, x); buf.setSample (1, i, x); }
                    RigKey::data = key; RigKey::length = key != nullptr ? 256 : 0;
                    gate.process (buf, 256);
                    RigKey::data = nullptr; RigKey::length = 0;
                    if (b >= blocks - 5) pk = juce::jmax (pk, buf.getMagnitude (0, 0, 256));
                }
                return pk;
            };
            CHECK (run (0.0005f, 40) < 0.0001f, "quiet hiss is gated");
            CHECK (run (0.3f, 20) > 0.25f, "playing opens it");

            // keyed from the rig's input: a loud signal stays shut while the guitar is silent
            gate.set (GateBlock::pKey, 1.0f);
            std::vector<float> silent (256, 0.0f), loud (256, 0.5f);
            CHECK (run (0.3f, 150, silent.data()) < 0.01f, "keyed from the rig input: closed while the guitar is silent");
            CHECK (run (0.3f, 20, loud.data()) > 0.25f, "open while it plays");
            gate.set (GateBlock::pKey, 0.0f);

            gate.set (GateBlock::pLookahead, 5.0f);
            run (0.3f, 1);
            CHECK (gate.getLatency() == 240, "lookahead is reported as latency (5 ms at 48k)");
            gate.set (GateBlock::pLookahead, 0.0f);
            run (0.3f, 1);
        }
        {
            // dual band: the highs shut further than the lows
            GateBlock gate;
            gate.set (GateBlock::pView, 1.0f);
            gate.set (GateBlock::pBands, 1.0f);
            gate.set (GateBlock::pRange, -6.0f);
            gate.set (GateBlock::pHighRange, -60.0f);
            gate.set (GateBlock::pCrossover, 1000.0f);
            gate.prepare (48000.0, 256);
            auto level = [&] (float hz)
            {
                juce::AudioBuffer<float> buf (2, 256);
                float pk = 0;
                int t = 0;
                for (int b = 0; b < 80; ++b)
                {
                    for (int i = 0; i < 256; ++i, ++t)
                    {
                        const float x = 0.0005f * std::sin (juce::MathConstants<float>::twoPi * hz * (float) t / 48000.0f);
                        buf.setSample (0, i, x); buf.setSample (1, i, x);
                    }
                    gate.process (buf, 256);
                    if (b > 60) pk = juce::jmax (pk, buf.getMagnitude (0, 0, 256));
                }
                return gainToDb (pk / 0.0005f);
            };
            const float lowDb = level (100.0f), highDb = level (8000.0f);
            CHECK (lowDb > -9.0f && lowDb < -3.0f && highDb < -40.0f, "dual band: closed, the lows drop by their range, the highs by theirs");
        }
    }

    //==========================================================================
    std::printf ("--- v0.11.1: factory presets, splits\n");
    {
        Engine e;
        e.prepare (48000.0, 256);
        int types = 0, presets = 0;
        juce::StringArray bad;
        for (auto& [group, list] : builtInGroups())
            for (auto t : list)
            {
                auto n = e.createNode (t);
                auto* b = dynamic_cast<Block*> (n.get());
                if (b == nullptr || t == NodeType::Tuner || t == NodeType::Analyzer) continue;
                const auto& fp = factoryPresets (t);
                ++types;
                if (fp.size() < 5) bad.add (builtInShortName (t) + ": only " + juce::String ((int) fp.size()));
                for (auto& p : fp)
                {
                    ++presets;
                    for (auto& [pid, v] : p.values)
                    {
                        const int i = b->indexOf (pid);
                        if (i < 0) { bad.add (builtInShortName (t) + " / " + p.name + ": no parameter '" + pid + "'"); continue; }
                        const auto& sp = b->getSpecs()[(size_t) i];
                        if (v < sp.min || v > sp.max) bad.add (builtInShortName (t) + " / " + p.name + ": " + pid + " out of range");
                    }
                }
            }
        for (auto& b : bad) std::printf ("    %s\n", b.toRawUTF8());
        CHECK (bad.isEmpty() && types >= 20 && presets >= 150, "every built-in has at least 5 factory presets, all valid");

        auto* delay = dynamic_cast<Block*> (e.insert (e.createNode (NodeType::Delay), e.getRoot(), 0));
        e.addModRoute (0, delay->id, delay->indexOf ("mix"), 0.3f);
        CHECK (e.applyFactoryPreset (delay->id, 0) && std::abs (delay->getBase (delay->indexOf ("time")) - 110.0f) < 0.01f
               && e.findNode (delay->id) == delay && e.mods.routes.size() == 1, "a factory preset changes the block in place, keeping its modulation");
        const auto delayId = delay->id;
        const int timeParam = delay->indexOf ("time");
        e.undo();
        auto* undone = dynamic_cast<Block*> (e.findNode (delayId));
        CHECK (undone != nullptr && std::abs (undone->getBase (timeParam) - 400.0f) < 0.01f, "and undoes");

        // split here: the block on path A (or on both), nothing else added
        auto* amp = e.insert (e.createNode (NodeType::Gain), e.getRoot(), 0);
        const auto ampId = amp->id;
        auto* s = e.wrapInSplit (ampId, 2);
        CHECK (s != nullptr && s->branches.size() == 2 && s->branches[0]->chain->nodes.size() == 1
               && s->branches[0]->chain->nodes[0]->id == ampId && s->branches[1]->chain->nodes.empty(), "split here keeps the block on path A, B empty");
        auto* g2 = e.insert (e.createNode (NodeType::Gain), e.getRoot(), 0);
        auto* s2 = e.wrapInSplit (g2->id, 2, true);
        CHECK (s2 != nullptr && s2->branches[1]->chain->nodes.size() == 1 && s2->branches[1]->chain->nodes[0]->id != g2->id
               && s2->branches[1]->chain->nodes[0]->getType() == NodeType::Gain, "or copies it onto both paths");
    }

    //==========================================================================
    std::printf ("--- v0.11.2: the dice and slow plug-ins\n");
    {
        Engine e;
        e.prepare (48000.0, 256);
        juce::PluginDescription d;
        d.name = "NoSuchPlugin";
        d.pluginFormatName = "VST3";
        d.fileOrIdentifier = testDir.getChildFile ("NoSuch.vst3").getFullPathName();
        d.uniqueId = 1234;
        CHECK (e.getPluginLoadMs (d) == -1 && ! e.isDiceSafe (d), "a plug-in that has never loaded isn't used by the dice");
        juce::String err;
        auto n = e.createPlugin (d, err);
        CHECK (n == nullptr && e.getPluginLoadMs (d) == -2 && ! e.isDiceSafe (d), "one that failed to load isn't either");
        CHECK (e.ini.get ("Plug-ins", "Loading").isEmpty(), "the 'loading' note is cleared once it returns");
        e.ini.set ("Plug-ins", "Loading", d.createIdentifierString() + "|NoSuchPlugin");
        e.setupPluginScanning (true);
        CHECK (e.getPluginLoadMs (d) == -3 && e.takeLoadHangNotice() == "NoSuchPlugin", "one that never finished loading is remembered at the next start");
        e.ini.set ("Plug-in load times", d.createIdentifierString(), "120");
        CHECK (e.isDiceSafe (d), "one that loaded quickly is fair game");
        Randomiser r (e);
        CHECK (! r.options.usePlugins, "the dice don't use plug-ins unless asked");
    }

    //==========================================================================
    std::printf ("--- v0.11.3: loading plug-ins through the format wrapper\n");
    {
        // a format that creates its "plug-in" synchronously, like VST3 does
        struct FakeFormat final : juce::AudioPluginFormat
        {
            juce::String getName() const override { return "VST3"; }
            void findAllTypesForFile (juce::OwnedArray<juce::PluginDescription>&, const juce::String&) override {}
            bool fileMightContainThisPluginType (const juce::String&) override { return true; }
            juce::String getNameOfPluginFromIdentifier (const juce::String& f) override { return f; }
            bool pluginNeedsRescanning (const juce::PluginDescription&) override { return false; }
            bool doesPluginStillExist (const juce::PluginDescription&) override { return true; }
            bool canScanForPlugins() const override { return true; }
            bool isTrivialToScan() const override { return true; }
            juce::StringArray searchPathsForPlugins (const juce::FileSearchPath&, bool, bool) override { return {}; }
            juce::FileSearchPath getDefaultLocationsToSearch() override { return {}; }
            bool requiresUnblockedMessageThreadDuringCreation (const juce::PluginDescription&) const override { return false; }
            void createPluginInstance (const juce::PluginDescription&, double, int, PluginCreationCallback cb) override
            {
                ++created;
                cb (nullptr, "made synchronously");
            }
            int created = 0;
        };
        auto fake = std::make_unique<FakeFormat>();
        auto* raw = fake.get();
        auto wrapped = withoutRigsmith (std::move (fake));
        juce::PluginDescription d;
        d.name = "Fake";
        d.pluginFormatName = "VST3";
        d.fileOrIdentifier = "C:\\VST3\\Fake.vst3";
        juce::String err;
        std::atomic<bool> done { false };
        std::thread guard ([&done] { for (int i = 0; i < 100 && ! done; ++i) std::this_thread::sleep_for (std::chrono::milliseconds (50));
                                     if (! done) { std::printf ("FAIL: loading a plug-in on the message thread deadlocked\n"); std::fflush (stdout); std::_Exit (2); } });
        auto inst = wrapped->createInstanceFromDescription (d, 48000.0, 256, err);   // on the message thread, as Rigsmith does
        done = true;
        guard.join();
        CHECK (raw->created == 1 && err == "made synchronously", "loading a plug-in on the message thread returns (no deadlock)");
    }

    //==========================================================================
    std::printf ("--- v0.12: pedal models\n");
    {
        auto levelOf = [] (PedalBlock& pb, float amp, float hz)
        {
            pb.prepare (48000.0, 512);
            juce::AudioBuffer<float> buf (2, 512);
            double sIn = 0, sOut = 0;
            int t = 0;
            bool finite = true;
            for (int blk = 0; blk < 60; ++blk)
            {
                for (int i = 0; i < 512; ++i, ++t)
                {
                    const float ph = std::fmod ((float) t * hz / 48000.0f, 1.0f);
                    const float x = amp * (2.0f * ph - 1.0f) * 0.7f + amp * 0.3f * std::sin ((float) t * 0.003f);
                    buf.setSample (0, i, x); buf.setSample (1, i, x);
                    if (blk >= 20) sIn += x * x;
                }
                pb.process (buf, 512);
                for (int i = 0; i < 512; ++i)
                {
                    const float y = buf.getSample (0, i);
                    finite &= std::isfinite (y);
                    if (blk >= 20) sOut += y * y;
                }
            }
            return finite ? (float) (10.0 * std::log10 ((sOut + 1e-20) / (sIn + 1e-20))) : 999.0f;
        };
        bool allOk = true;
        for (auto type : { NodeType::Overdrive, NodeType::Distortion })
        {
            const auto& ms = type == NodeType::Overdrive ? PedalBlock::overdriveModels() : PedalBlock::distortionModels();
            for (int mi = 0; mi < (int) ms.size(); ++mi)
                for (int v = 0; v < juce::jmax (1, ms[(size_t) mi].voices.size()); ++v)
                {
                    std::unique_ptr<PedalBlock> pb (type == NodeType::Overdrive ? (PedalBlock*) new OverdriveBlock() : (PedalBlock*) new DistortionBlock());
                    pb->calibrated = false;   // as in a rig saved by 0.12: the level it had then
                    pb->set (PedalBlock::pModel, (float) mi);
                    pb->set (PedalBlock::pVoice, (float) v);
                    const float db = levelOf (*pb, 0.2f, 110.0f);
                    pb->set (PedalBlock::pDrive, 10.0f);
                    const float dbMax = levelOf (*pb, 0.2f, 110.0f);
                    pb->set (PedalBlock::pDrive, 0.0f);
                    const float dbMin = levelOf (*pb, 0.2f, 110.0f);
                    std::printf ("    %-34s %-14s  drive 0: %6.1f  5: %6.1f  10: %6.1f dB\n", ms[(size_t) mi].name.toRawUTF8(),
                                 ms[(size_t) mi].voices[v].toRawUTF8(), dbMin, db, dbMax);
                    allOk &= std::abs (db) < 3.0f && std::abs (dbMax) < 10.0f && dbMin > -26.0f && dbMin < 6.0f;
                }
        }
        CHECK (allOk, "pedals in rigs saved by 0.12 keep the level they had (within a few dB of unity at drive 5)");
        DistortionBlock d;
        d.set (PedalBlock::pModel, 1.0f);
        CHECK (d.getParamName (PedalBlock::pDrive) == "Distortion" && d.getParamName (PedalBlock::pTone) == "Filter"
               && d.getChoiceNames (PedalBlock::pVoice)[1] == "Turbo RAT", "models name their own knobs and switch");
    }

    std::printf ("--- v0.12: polyphonic tuner\n");
    {
        auto strum = [] (PolyTuner& pt, const std::vector<float>& detune, const std::vector<bool>& play)
        {
            const int midi[] { 40, 45, 50, 55, 59, 64 };
            std::vector<float> buf (480);
            juce::Random rng (7);
            std::vector<float> ph (24, 0.0f);
            for (int b = 0; b < 120; ++b)   // 1.2 s
            {
                for (int i = 0; i < 480; ++i)
                {
                    const float t = (float) (b * 480 + i) / 48000.0f;
                    float x = 0.0f;
                    for (int s = 0; s < 6; ++s)
                    {
                        if (! play[(size_t) s]) continue;
                        const float f = 440.0f * std::pow (2.0f, ((float) midi[s] - 69.0f + detune[(size_t) s] / 100.0f) / 12.0f);
                        for (int h = 1; h <= 6; ++h)
                            x += 0.05f / (float) h * std::exp (-t * 1.5f) * std::sin (juce::MathConstants<float>::twoPi * f * (float) h * t + (float) (s * 7 + h));
                    }
                    buf[(size_t) i] = x + (rng.nextFloat() - 0.5f) * 0.001f;
                }
                pt.push (buf.data(), 480);
            }
            return pt.analyse();
        };
        PolyTuner pt;
        pt.prepare (48000.0);
        const std::vector<float> detune { -10.0f, 5.0f, 0.0f, -3.0f, 8.0f, -20.0f };
        auto r = strum (pt, detune, { true, true, true, true, true, true });
        bool all = r.strings.size() == 6 && r.strummed;
        float worst = 0.0f;
        for (size_t s = 0; s < r.strings.size(); ++s)
        {
            std::printf ("    %-3s heard %d  %+6.2f cents (true %+5.1f)\n", r.strings[s].note.toRawUTF8(), (int) r.strings[s].heard, r.strings[s].cents, detune[s]);
            all &= r.strings[s].heard;
            worst = juce::jmax (worst, std::abs (r.strings[s].cents - detune[s]));
        }
        CHECK (all && worst < 2.0f, "strumming all six strings: each one is heard and read to within 2 cents");
        PolyTuner one;
        one.prepare (48000.0);
        auto r1 = strum (one, detune, { false, false, false, true, false, false });
        CHECK (r1.strings[3].heard && std::abs (r1.strings[3].cents + 3.0f) < 2.0f && ! r1.strummed, "one string: only that one (no strum)");
    }

    std::printf ("--- v0.12.1: famous-unit models for the built-in effects\n");
    {
        Engine e;
        juce::StringArray bad;
        int total = 0, types = 0;
        for (auto& [group, list] : builtInGroups())
            for (auto t : list)
            {
                const auto& ms = fxModelsFor (t);
                if (ms.empty()) continue;
                ++types;
                auto n = e.createNode (t);
                auto* b = dynamic_cast<Block*> (n.get());
                if (b == nullptr || ! b->hasModels()) { bad.add (builtInShortName (t) + ": no model parameter"); continue; }
                for (int mi = 0; mi < (int) ms.size(); ++mi)
                {
                    ++total;
                    const auto& m = ms[(size_t) mi];
                    for (auto& [pid, v] : m.stock)
                    {
                        const int i = b->indexOf (pid);
                        if (i < 0) bad.add (m.title() + ": no '" + pid + "'");
                        else if (v < b->getSpecs()[(size_t) i].min || v > b->getSpecs()[(size_t) i].max) bad.add (m.title() + ": " + pid + " out of range");
                    }
                    for (auto& h : m.hide) if (b->indexOf (h) < 0) bad.add (m.title() + ": hides unknown '" + h + "'");
                    for (auto& [pid, l] : m.labels) if (b->indexOf (pid) < 0) bad.add (m.title() + ": labels unknown '" + pid + "'");
                    b->set (b->getModelParam(), (float) mi);
                    b->onChoiceChanged (b->getModelParam());
                    // runs, and stays finite
                    b->prepare (48000.0, 256);
                    juce::AudioBuffer<float> buf (2, 256);
                    bool finite = true;
                    for (int k = 0; k < 20; ++k)
                    {
                        for (int i = 0; i < 256; ++i) { const float x = 0.2f * std::sin ((float) (k * 256 + i) * 0.05f); buf.setSample (0, i, x); buf.setSample (1, i, x); }
                        b->process (buf, 256);
                        for (int i = 0; i < 256; ++i) finite &= std::isfinite (buf.getSample (0, i));
                    }
                    if (! finite) bad.add (m.title() + ": not finite");
                    if (mi > 0)
                    {
                        const auto order = b->panelOrder();
                        if (order.empty() || order[0] != b->getModelParam()) bad.add (m.title() + ": model selector not first");
                        for (int i : order) if (m.hide.contains (b->getSpecs()[(size_t) i].id)) bad.add (m.title() + ": shows a hidden knob");
                    }
                }
            }
        for (auto& x : bad) std::printf ("    %s\n", x.toRawUTF8());
        std::printf ("    %d models across %d blocks\n", total, types);
        CHECK (bad.isEmpty() && types >= 15 && total >= 100, "every modelled block's models are valid, run, and show only their own knobs");
        ChorusBlock c;
        c.set (c.getModelParam(), 2.0f);   // CE-2
        c.onChoiceChanged (c.getModelParam());
        CHECK (c.getModelTitle() == "Classic" && std::abs (c.getBase (c.indexOf ("delay")) - 12.0f) < 0.01f
               && c.getParamName (c.indexOf ("depth")) == "Depth", "picking a model sets its stock settings");
        CompBlock d;
        d.set (d.getModelParam(), 1.0f);
        CHECK (d.getParamName (d.indexOf ("threshold")) == "Sensitivity", "and names the knobs as the real unit does");
    }

    std::printf ("--- v0.13: levels, cabinet, bass\n");
    {
        CHECK (checkLevels() == 0, "every block, model, pedal voice and cabinet comes out at its target level against a played guitar or bass");

        // the filter watcher took 11 values into room for 8 (it wrote past its end)
        ChangeWatch w;
        CHECK (w.changed ({ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 }) && ! w.changed ({ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 })
               && w.changed ({ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13 }) && sizeof (w.last) / sizeof (float) >= 12, "the filter watcher holds every value it's given");

        CabBlock cab;
        cab.prepare (48000.0, 256);
        cab.set (CabBlock::pCab, 6.0f);   // 4x12 V30
        const float mid = cab.responseDb (1000.0);
        CHECK (cab.responseDb (30.0) < mid - 12.0f && cab.responseDb (12000.0) < mid - 18.0f, "a guitar cab rolls off below its resonance and above the cone's reach");
        cab.set (CabBlock::pPosition, 0.0f);
        const float capBright = cab.responseDb (4000.0) - cab.responseDb (400.0);
        cab.set (CabBlock::pPosition, 100.0f);
        const float edgeBright = cab.responseDb (4000.0) - cab.responseDb (400.0);
        CHECK (capBright > edgeBright + 5.0f, "the mic is bright on the dust cap and dark at the cone's edge");
        cab.set (CabBlock::pPosition, 30.0f);
        cab.set (CabBlock::pMic, 2.0f);   // ribbon
        cab.set (CabBlock::pDistance, 0.0f);
        const float close = cab.responseDb (100.0) - cab.responseDb (1000.0);
        cab.set (CabBlock::pDistance, 100.0f);
        CHECK (close > cab.responseDb (100.0) - cab.responseDb (1000.0) + 4.0f, "a ribbon up close gains bass (proximity), and loses it pulled back");
        CabBlock bassCab;
        bassCab.set (CabBlock::pCab, (float) CabBlock::firstBassCab());
        CHECK (bassCab.cab().bass && bassCab.responseDb (55.0) - bassCab.responseDb (500.0) > cab.responseDb (55.0) - cab.responseDb (500.0) + 6.0f,
               "bass cabs reach an octave lower than guitar cabs");
        bool cabFinite = true;
        {
            juce::AudioBuffer<float> buf (2, 256);
            cab.set (CabBlock::pRoom, 40.0f);
            for (int k = 0; k < 40; ++k)
            {
                for (int i = 0; i < 256; ++i) { const float x = 0.3f * std::sin ((float) (k * 256 + i) * 0.03f); buf.setSample (0, i, x); buf.setSample (1, i, x); }
                cab.set (CabBlock::pPosition, (float) (k * 2));   // the mic moving while it plays
                cab.process (buf, 256);
                for (int i = 0; i < 256; ++i) cabFinite &= std::isfinite (buf.getSample (0, i)) && std::abs (buf.getSample (0, i)) < 4.0f;
            }
        }
        CHECK (cabFinite, "the cabinet stays stable while the mic is dragged");
        const auto cabState = cab.toState();
        CabBlock cab2;
        cab2.fromState (cabState);
        CHECK (cab2.getChoice (CabBlock::pCab) == 6 && cab2.getChoice (CabBlock::pMic) == 2 && std::abs (cab2.getBase (CabBlock::pRoom) - 40.0f) < 0.01f,
               "and saves with the rig");

        // bass drives keep the bottom end under the grit
        auto toneLevel = [] (PedalBlock& pb, float hz)
        {
            pb.prepare (48000.0, 512);
            juce::AudioBuffer<float> buf (2, 512);
            double sIn = 0, sOut = 0; int t = 0;
            for (int blk = 0; blk < 60; ++blk)
            {
                for (int i = 0; i < 512; ++i, ++t)
                {
                    const float x = 0.1f * std::sin (juce::MathConstants<float>::twoPi * hz * (float) t / 48000.0f);
                    buf.setSample (0, i, x); buf.setSample (1, i, x);
                    if (blk >= 20) sIn += x * x;
                }
                pb.process (buf, 512);
                if (blk >= 20) for (int i = 0; i < 512; ++i) sOut += buf.getSample (0, i) * buf.getSample (0, i);
            }
            return (float) (10.0 * std::log10 ((sOut + 1e-20) / (sIn + 1e-20)));
        };
        bool lowsKept = true;
        for (int m = 0; m < (int) PedalBlock::bassModels().size(); ++m)
        {
            BassDriveBlock bd;
            bd.set (PedalBlock::pModel, (float) m); bd.onChoiceChanged (PedalBlock::pModel);
            const float low = toneLevel (bd, 45.0f);
            std::printf ("    %-26s 45 Hz: %+5.1f dB\n", PedalBlock::bassModels()[(size_t) m].name.toRawUTF8(), low);
            lowsKept &= low > -6.0f && low < 12.0f;
        }
        CHECK (lowsKept, "every bass drive passes a low E's fundamental at a solid level");
        OverdriveBlock ts;
        CHECK (toneLevel (ts, 45.0f) < -8.0f, "(a Tube Screamer, by contrast, thins it out)");
        BassDriveBlock b3k;
        b3k.set (PedalBlock::pModel, 1.0f); b3k.onChoiceChanged (PedalBlock::pModel);
        CHECK (b3k.getParamName (PedalBlock::pVoice) == "Grunt" && b3k.getChoiceNames (PedalBlock::pVoice).size() == 3
               && b3k.getBase (PedalBlock::pBlend) > 20.0f, "a bass drive has its own switch and starts with clean blend");

        // the bass rigs are all built in and make sound straight away
        Engine e;
        e.prepare (48000.0, 256);
        const int wasInstrument = e.getIntSetting ("instrument", 0), wasTuning = e.getIntSetting ("tunerTuning", 0);
        bool rigsOk = true;
        for (int rig = 3; rig <= 4; ++rig)
        {
            e.loadFactory (rig);
            juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
            double out = 0; bool finite = true;
            for (int k = 0; k < 200; ++k)
            {
                for (int i = 0; i < 256; ++i) { const float x = 0.2f * std::sin ((float) (k * 256 + i) * juce::MathConstants<float>::twoPi * 55.0f / 48000.0f); buf.setSample (0, i, x); buf.setSample (1, i, x); }
                e.process (buf, midi);
                for (int i = 0; i < 256; ++i) { finite &= std::isfinite (buf.getSample (0, i)); if (k > 100) out += buf.getSample (0, i) * buf.getSample (0, i); }
            }
            const double db = 10.0 * std::log10 (out / (99.0 * 256.0) + 1e-20) - 10.0 * std::log10 (0.02);
            std::printf ("    %-16s A1 through it: %+5.1f dB\n", Engine::getFactoryNames()[rig].toRawUTF8(), db);
            rigsOk &= finite && db > -9.0 && db < 9.0 && e.sceneNames[1] == "Grit";
            e.setScene (2);   // Fuzz
            for (int k = 0; k < 50; ++k) { buf.clear(); e.process (buf, midi); for (int i = 0; i < 256; ++i) finite &= std::isfinite (buf.getSample (0, i)); }
            rigsOk &= finite;
        }
        CHECK (rigsOk, "Bass Rig and Bass Bi-Amp Rig load, play at a sensible level and have their scenes");

        e.setBass (true);
        auto bassNode = e.createNode (NodeType::Cab);
        const bool bassTuner = PolyTuner::tunings()[(size_t) e.getIntSetting ("tunerTuning", 0)].name.startsWith ("Bass");
        e.setBass (false);
        auto guitarNode = e.createNode (NodeType::Cab);
        CHECK (bassTuner && dynamic_cast<CabBlock&> (*bassNode).cab().bass && ! dynamic_cast<CabBlock&> (*guitarNode).cab().bass
               && PolyTuner::tunings()[(size_t) e.getIntSetting ("tunerTuning", 0)].name.startsWith ("Standard"),
               "Bass mode: the tuner and new cabinets follow the instrument, and back");
        e.setIntSetting ("instrument", wasInstrument);
        e.setIntSetting ("tunerTuning", wasTuning);

        // a 5-string bass, strummed: B0 is 31 Hz
        int five = 0;
        for (int i = 0; i < (int) PolyTuner::tunings().size(); ++i) if (PolyTuner::tunings()[(size_t) i].name.startsWith ("5-string")) five = i;
        PolyTuner pt;
        pt.prepare (48000.0);
        pt.tuning = five;
        const auto& midi = PolyTuner::tunings()[(size_t) five].midi;
        const std::vector<float> detune { 6.0f, -8.0f, 0.0f, 4.0f, -5.0f };
        std::vector<float> buf (480);
        for (int b = 0; b < 160; ++b)
        {
            for (int i = 0; i < 480; ++i)
            {
                const float t = (float) (b * 480 + i) / 48000.0f;
                float x = 0.0f;
                for (size_t s = 0; s < midi.size(); ++s)
                {
                    const float f = 440.0f * std::pow (2.0f, ((float) midi[s] - 69.0f + detune[s] / 100.0f) / 12.0f);
                    for (int h = 1; h <= 6; ++h)
                        x += 0.05f / (float) h * std::exp (-t * 1.0f) * std::sin (juce::MathConstants<float>::twoPi * f * (float) h * t + (float) ((int) s * 7 + h));
                }
                buf[(size_t) i] = x;
            }
            pt.push (buf.data(), 480);
        }
        const auto r = pt.analyse();
        float worst = 0.0f; bool heard = r.strings.size() == 5;
        for (size_t s = 0; s < r.strings.size(); ++s)
        {
            std::printf ("    %-3s heard %d  %+6.2f cents (true %+5.1f)\n", r.strings[s].note.toRawUTF8(), (int) r.strings[s].heard, r.strings[s].cents, detune[s]);
            heard &= r.strings[s].heard;
            worst = juce::jmax (worst, std::abs (r.strings[s].cents - detune[s]));
        }
        CHECK (heard && worst < 3.0f, "poly tuner: a strummed 5-string bass, every string within 3 cents");
    }

    std::printf ("--- v0.14: amp, delay\n");
    {
        // the passive tone stack: a mid scoop at noon, and each knob does its job
        const auto& ms = AmpBlock::models();
        int bassman = 0;
        for (int i = 0; i < (int) ms.size(); ++i) if (ms[(size_t) i].aka.contains ("Bassman")) bassman = i;
        const auto parts = ms[(size_t) bassman].c.parts;
        auto mag = [&] (double hz, double t, double m, double l) { return 20.0 * std::log10 (ToneStack::magnitude (parts, hz, t, m, l)); };
        CHECK (mag (700, .5, .5, .5) < mag (100, .5, .5, .5) - 3 && mag (700, .5, .5, .5) < mag (4000, .5, .5, .5) - 3, "the Bassman tone stack scoops the mids at noon");
        CHECK (mag (5000, 1, .5, .5) > mag (5000, 0, .5, .5) + 6, "...Treble raises the highs");
        CHECK (mag (80, .5, .5, 1) > mag (80, .5, .5, 0) + 6, "...Bass raises the lows");
        CHECK (mag (700, .5, 1, .5) > mag (700, .5, 0, .5) + 3, "...Middle raises the mids");
        std::printf ("      100 Hz %.1f, 700 Hz %.1f, 4 kHz %.1f dB\n", mag (100, .5, .5, .5), mag (700, .5, .5, .5), mag (4000, .5, .5, .5));
        // the digital filter matches the circuit
        ToneStack ts;
        ts.design (parts, 192000.0, 0.7, 0.4, 0.6);
        bool close = true;
        for (double hz : { 100.0, 1000.0, 5000.0 })
        {
            ts.reset();
            double pk = 0;
            for (int i = 0; i < 192000; ++i)
            {
                const float y = ts.process ((float) std::sin (juce::MathConstants<double>::twoPi * hz * i / 192000.0));
                if (i > 96000) pk = juce::jmax (pk, (double) std::abs (y));
            }
            const double want = ToneStack::magnitude (parts, hz, 0.7, 0.4, 0.6);
            if (std::abs (20.0 * std::log10 (pk / want)) > 0.5) { close = false; std::printf ("      %.0f Hz: %.2f vs %.2f\n", hz, pk, want); }
        }
        CHECK (close, "the digital tone stack matches the circuit within 0.5 dB");

        // distortion: a clean amp is clean and a high-gain one isn't
        auto thdOf = [] (AmpBlock& a)
        {
            const double sr = 48000.0;
            a.prepare (sr, 256);
            juce::AudioBuffer<float> buf (2, 256);
            std::vector<float> out;
            for (int off = 0; off < 48000; off += 256)
            {
                for (int i = 0; i < 256; ++i) { const float x = 0.2f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * (off + i) / sr); buf.setSample (0, i, x); buf.setSample (1, i, x); }
                a.process (buf, 256);
                for (int i = 0; i < 256; ++i) out.push_back (buf.getSample (0, i));
            }
            double h[6] {};
            for (int k = 1; k <= 5; ++k)
            {
                double re = 0, im = 0;
                for (int i = 24000; i < 48000; ++i) { const double ph = juce::MathConstants<double>::twoPi * 220.0 * k * i / sr; re += out[(size_t) i] * std::cos (ph); im += out[(size_t) i] * std::sin (ph); }
                h[k] = std::sqrt (re * re + im * im);
            }
            return 100.0 * std::sqrt (h[2] * h[2] + h[3] * h[3] + h[4] * h[4] + h[5] * h[5]) / juce::jmax (1.0e-9, h[1]);
        };
        auto ampNamed = [&] (const char* n)
        {
            auto a = std::make_unique<AmpBlock>();
            for (int i = 0; i < (int) ms.size(); ++i) if (ms[(size_t) i].aka.contains (n)) { a->set (AmpBlock::pModel, (float) i); a->onChoiceChanged (AmpBlock::pModel); break; }
            return a;
        };
        auto twin = ampNamed ("Twin"); auto hg = ampNamed ("5150 /"); auto jc = ampNamed ("JC-120");
        const double tTwin = thdOf (*twin), tHg = thdOf (*hg), tJc = thdOf (*jc);
        std::printf ("      THD: Twin %.1f%%, JC-120 %.2f%%, 5150 %.0f%%\n", tTwin, tJc, tHg);
        CHECK (tTwin < 3.0 && tJc < 0.5, "the Twin and JC-120 are clean at their stock settings");
        CHECK (tHg > 25.0, "the 5150 isn't");
        twin->set (AmpBlock::pGain, 10.0f);
        CHECK (thdOf (*twin) > tTwin * 1.5, "turning a Twin up breaks it up");
        CHECK (twin->getLatency() > 0 && twin->getLatency() < 16, "the amp reports its (small) oversampling latency");

        // presets start from the model's own settings
        Engine e; e.prepare (48000.0, 256);
        auto* a = dynamic_cast<AmpBlock*> (e.insert (e.createNode (NodeType::Amp), e.getRoot(), 0));
        const auto& presets = factoryPresets (NodeType::Amp);
        int recto = -1;
        for (int i = 0; i < (int) presets.size(); ++i) if (presets[(size_t) i].name.startsWith ("Heavy")) recto = i;
        e.applyFactoryPreset (a->id, recto);
        CHECK (a->model().aka.contains ("Rectifier") && std::abs (a->get (AmpBlock::pMaster) - 5.0f) < 0.01f && std::abs (a->get (AmpBlock::pSag) - 7.0f) < 0.01f,
               "an amp preset picks its amp, takes the amp's stock settings and then its own");
        CHECK (a->getName() == "Heavy" && a->getDetail().contains ("Modern"), "the card names the amp and its switch");
        bool sectioned = false;
        for (auto& [first, heading] : a->getChoiceSections (AmpBlock::pModel)) if (heading == "High gain") sectioned = true;
        CHECK (sectioned, "the amp list is grouped (Clean, Crunch, High gain, Bass)");

        // a bass rig makes a bass amp
        Engine eb; eb.prepare (48000.0, 256); eb.setBass (true);
        auto ba = eb.createNode (NodeType::Amp);
        CHECK (dynamic_cast<AmpBlock*> (ba.get())->isBassModel(), "in bass mode a new amp is a bass amp");
    }
    {
        // the delay: ping-pong starts left and crosses right; Spread is its width; the tone controls shape the first repeat
        auto echoes = [] (float spread, float lowcut, float& firstL, float& firstR, float& secondR)
        {
            DelayBlock d;
            d.set (DelayBlock::pMode, 2.0f); d.set (DelayBlock::pTime, 100.0f); d.set (DelayBlock::pSync, 1.0f); d.set (DelayBlock::pFeedback, 50.0f);
            d.set (DelayBlock::pMix, 100.0f); d.set (DelayBlock::pMod, 0.0f); d.set (DelayBlock::pSpread, spread);
            d.set (DelayBlock::pLowCut, lowcut); d.set (DelayBlock::pHighCut, 20000.0f);
            d.prepare (48000.0, 256);
            juce::AudioBuffer<float> buf (2, 256);
            std::vector<float> L, R;
            for (int off = 0; off < 48000; off += 256)
            {
                buf.clear();
                if (off < 960) for (int i = 0; i < 256 && off + i < 960; ++i) { const float x = (float) std::sin (juce::MathConstants<double>::twoPi * 120.0 * (off + i) / 48000.0) * 0.5f; buf.setSample (0, i, x); buf.setSample (1, i, x); }
                d.process (buf, 256);
                for (int i = 0; i < 256; ++i) { L.push_back (buf.getSample (0, i)); R.push_back (buf.getSample (1, i)); }
            }
            auto pk = [] (const std::vector<float>& v, int from, int to) { float p = 0; for (int i = from; i < to; ++i) p = juce::jmax (p, std::abs (v[(size_t) i])); return p; };
            firstL = pk (L, 4800, 5800); firstR = pk (R, 4800, 5800); secondR = pk (R, 9600, 10600);
        };
        float l1, r1, r2, l1b, r1b, r2b, l1c, r1c, r2c;
        echoes (100.0f, 20.0f, l1, r1, r2);
        echoes (0.0f, 20.0f, l1b, r1b, r2b);
        echoes (100.0f, 800.0f, l1c, r1c, r2c);
        CHECK (l1 > 0.05f && r1 < l1 * 0.05f && r2 > 0.02f, "ping-pong: the first repeat is on the left, the second on the right");
        CHECK (std::abs (l1b - r1b) < l1b * 0.05f, "Spread 0: ping-pong repeats in the middle");
        CHECK (l1c < l1 * 0.6f, "Low Cut shapes the first repeat, not just the feedback");
        DelayBlock d;
        d.set (DelayBlock::pMode, 0.0f);
        bool spreadHidden = true;
        for (int k : d.panelOrder()) if (k == DelayBlock::pSpread) spreadHidden = false;
        d.set (DelayBlock::pMode, 2.0f);
        bool spreadShown = false;
        for (int k : d.panelOrder()) if (k == DelayBlock::pSpread) spreadShown = true;
        CHECK (spreadHidden && spreadShown, "Spread shows only in Ping-Pong and Dual, where it does something");
    }
    {
        // split paths with their own input and output: a guitar on input 1, a mic on input 3 to Out 3/4
        Engine e; e.prepare (48000.0, 256);
        e.getRoot().nodes.clear();
        auto split = std::make_unique<Split>();
        split->setMode (SplitMode::Parallel);
        split->branches.push_back (split->makeBranch());
        split->branches.push_back (split->makeBranch());
        split->branches[1]->input = 3;    // Input 3
        split->branches[1]->output = 1;   // Out 3/4 only
        auto* sp = split.get();
        e.getRoot().nodes.push_back (std::move (split));
        e.prepare (48000.0, 256);
        juce::AudioBuffer<float> main (2, 256), ins (4, 256), outs (6, 256);
        juce::MidiBuffer midi;
        double mainSum = 0, mainMic = 0, auxSum = 0, auxGuitar = 0;
        for (int k = 0; k < 40; ++k)
        {
            for (int i = 0; i < 256; ++i)
            {
                const int t = k * 256 + i;
                const float guitar = 0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * 110.0 * t / 48000.0);
                const float mic = 0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * 1000.0 * t / 48000.0);
                ins.setSample (0, i, guitar); ins.setSample (1, i, guitar); ins.setSample (2, i, mic); ins.setSample (3, i, 0.0f);
                main.setSample (0, i, guitar); main.setSample (1, i, guitar);
            }
            outs.clear();
            const float* ip[4] = { ins.getReadPointer (0), ins.getReadPointer (1), ins.getReadPointer (2), ins.getReadPointer (3) };
            float* op[6] = { outs.getWritePointer (0), outs.getWritePointer (1), outs.getWritePointer (2), outs.getWritePointer (3), outs.getWritePointer (4), outs.getWritePointer (5) };
            Engine::IoChannels io { ip, 4, op, 6 };
            e.process (main, midi, &io);
            if (k < 10) continue;
            for (int i = 0; i < 256; ++i)
            {
                const int t = k * 256 + i;
                const double g = std::sin (juce::MathConstants<double>::twoPi * 110.0 * t / 48000.0), m = std::sin (juce::MathConstants<double>::twoPi * 1000.0 * t / 48000.0);
                mainSum += main.getSample (0, i) * (double) main.getSample (0, i); mainMic += main.getSample (0, i) * m;
                auxSum += outs.getSample (0, i) * (double) outs.getSample (0, i); auxGuitar += outs.getSample (0, i) * g;
            }
        }
        CHECK (auxSum > 1.0 && std::abs (auxGuitar) < std::sqrt (auxSum) * 2.0, "a path on Input 3 sends that input to Out 3/4");
        CHECK (mainSum > 1.0 && std::abs (mainMic) < std::sqrt (mainSum) * 2.0, "...and not into the main mix");
        auto st = e.getState (false);
        Engine e2; e2.prepare (48000.0, 256); e2.setState (st, false);
        auto* sp2 = dynamic_cast<Split*> (e2.getRoot().nodes[0].get());
        CHECK (sp2 != nullptr && sp2->branches[1]->input.load() == 3 && sp2->branches[1]->output.load() == 1, "a path's input and output are saved with the rig");
        juce::ignoreUnused (sp);
        // without the channels (a plain stereo host) the path is silent, not garbage
        main.clear();
        e.process (main, midi);
        CHECK (std::isfinite (main.getMagnitude (0, 0, 256)), "without extra channels a path on Input 3 is just quiet");
    }
    {
        // the vocal tools on a sung (sine) note
        auto sing = [] (Block& blk, float hz, std::vector<float>& outL, std::vector<float>& outR)
        {
            blk.prepare (48000.0, 256);
            juce::AudioBuffer<float> buf (2, 256);
            outL.clear(); outR.clear();
            for (int off = 0; off < 96000; off += 256)
            {
                for (int i = 0; i < 256; ++i) { const float x = 0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * hz * (off + i) / 48000.0); buf.setSample (0, i, x); buf.setSample (1, i, x); }
                blk.process (buf, 256);
                for (int i = 0; i < 256; ++i) { outL.push_back (buf.getSample (0, i)); outR.push_back (buf.getSample (1, i)); }
            }
        };
        auto energyAt = [] (const std::vector<float>& v, double hz)
        {
            double re = 0, im = 0;
            for (size_t i = 48000; i < v.size(); ++i) { const double ph = juce::MathConstants<double>::twoPi * hz * (double) i / 48000.0; re += v[i] * std::cos (ph); im += v[i] * std::sin (ph); }
            return std::sqrt (re * re + im * im) / (double) (v.size() - 48000);
        };
        std::vector<float> L, R;
        PitchCorrectBlock pc;
        pc.set (PitchCorrectBlock::pSpeed, 5.0f);
        sing (pc, 448.0f, L, R);   // A4, 31 cents sharp
        std::printf ("      pitch correct: %.3f at 440 Hz, %.3f at 448 Hz (heard %.2f)\n", energyAt (L, 440.0), energyAt (L, 448.0), pc.heardMidi.load());
        CHECK (energyAt (L, 440.0) > energyAt (L, 448.0) * 3.0, "Pitch Correct pulls a sharp A back to 440 Hz");
        HarmonizerBlock hm;   // C major, a 3rd above
        sing (hm, 261.63f, L, R);
        std::printf ("      harmonizer: E %.3f, Eb %.3f\n", energyAt (L, 329.63), energyAt (L, 311.13));
        CHECK (energyAt (L, 329.63) > 0.02 && energyAt (L, 329.63) > energyAt (L, 311.13) * 3.0, "the Harmonizer adds a major third above C in C major");
        hm.set (HarmonizerBlock::pKey, 0.0f); hm.set (HarmonizerBlock::pScale, 2.0f);   // C minor
        sing (hm, 261.63f, L, R);
        CHECK (energyAt (L, 311.13) > energyAt (L, 329.63) * 3.0, "...and a minor third in C minor");
        DeEsserBlock de;
        de.set (DeEsserBlock::pThreshold, -40.0f);
        sing (de, 7500.0f, L, R);
        CHECK (energyAt (L, 7500.0) < 0.15 * 0.6, "the De-Esser takes a loud 7.5 kHz 's' down");
        AcousticBodyBlock ab;
        sing (ab, 196.0f, L, R);
        bool finite = true; for (auto x : L) if (! std::isfinite (x)) finite = false;
        CHECK (finite && energyAt (L, 196.0) > 0.03, "the Acoustic Sim passes a note");
        ab.set (AcousticBodyBlock::pBody, 5.0f);   // 12-string: the octave strings
        sing (ab, 196.0f, L, R);
        CHECK (energyAt (L, 392.0) > 0.01, "...the 12-string adds the octave");
    }
    {
        // the new starting rigs: each loads and plays, on one input or two
        for (int idx = 5; idx <= 9; ++idx)
        {
            Engine e; e.prepare (48000.0, 256);
            e.loadFactory (idx);
            juce::AudioBuffer<float> main (2, 256), ins (2, 256), outs (6, 256);
            juce::MidiBuffer midi;
            bool finite = true; float peak = 0;
            for (int k = 0; k < 120; ++k)
            {
                for (int i = 0; i < 256; ++i)
                {
                    const int t = k * 256 + i;
                    const float g = 0.2f * (float) std::sin (juce::MathConstants<double>::twoPi * 196.0 * t / 48000.0) * (float) std::exp (-(t % 24000) / 9000.0);
                    const float v = 0.15f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * t / 48000.0);
                    ins.setSample (0, i, g); ins.setSample (1, i, v);
                    main.setSample (0, i, g); main.setSample (1, i, v);
                }
                outs.clear();
                const float* ip[2] = { ins.getReadPointer (0), ins.getReadPointer (1) };
                float* op[6] = { outs.getWritePointer (0), outs.getWritePointer (1), outs.getWritePointer (2), outs.getWritePointer (3), outs.getWritePointer (4), outs.getWritePointer (5) };
                Engine::IoChannels io { ip, 2, op, 6 };
                e.process (main, midi, &io);
                for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < 256; ++i) { const float y = main.getSample (ch, i); if (! std::isfinite (y)) finite = false; peak = juce::jmax (peak, std::abs (y)); }
            }
            const auto name = Engine::getFactoryNames()[idx];
            std::printf ("      %s: peak %.2f\n", name.toRawUTF8(), peak);
            CHECK (finite && peak > 0.02f && peak < 1.01f, ("starting rig plays: " + name).toRawUTF8());
        }
    }
    {
        // every knob a panel shows changes the sound (every block, model and mode)
        CHECK (auditKnobs (false) == 0, "every visible knob on every block, model and mode does something");
    }

    // every setting the dice can reach must stay finite, on every block type
    {
        for (auto type : { NodeType::Cab, NodeType::BassDrive, NodeType::Overdrive, NodeType::Distortion })
        {
            Engine e; e.prepare (48000.0, 256);
            Randomiser rz (e);
            auto* n = e.insert (e.createNode (type), e.getRoot(), -1);
            bool ok = true; int bad = -1;
            for (int i = 0; i < 150 && ok; ++i)
            {
                rz.randomiseSettings (*n, 1.0f);
                bool finite = false;
                runNoise (e, 6, 256, &finite);
                if (! finite) { ok = false; bad = i; }
            }
            if (! ok) if (auto* b = dynamic_cast<Block*> (n))
                for (int k = 0; k < b->numParams(); ++k) std::printf ("      %s = %g\n", b->getParamName (k).toRawUTF8(), b->getBase (k));
            CHECK (ok, ("randomised " + n->getName() + " stays finite").toRawUTF8());
            juce::ignoreUnused (bad);
        }
    }

    std::printf (failures == 0 ? "\nALL TESTS PASSED\n" : "\n%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
