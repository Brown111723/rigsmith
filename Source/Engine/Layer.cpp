#include "Layer.h"
#include "Dsp.h"
#include <map>
#include <mutex>

namespace rig
{
namespace
{
constexpr float tau = juce::MathConstants<float>::twoPi;
ParamSpec pct (const char* id, const char* name, float def, float lo, float hi) { return P (id, name, 0.0f, 100.0f, def, "%").rand (lo, hi); }
ParamSpec bi (const char* id, const char* name, float def, float lo, float hi) { return P (id, name, -100.0f, 100.0f, def, "%").rand (lo, hi); }
ParamSpec ms (const char* id, const char* name, float def, float lo, float hi) { return P (id, name, 0.1f, 30000.0f, def, "ms").mid (700.0f).rand (lo, hi); }

std::vector<ParamSpec> layerSpecs()
{
    std::vector<ParamSpec> s;
    auto a = [&s] (ParamSpec p) { s.push_back (std::move (p)); };
    a (Choice ("source", "Source", { "Wave", "Model", "Sample" }, 0));
    a (pct ("pos", "Position", 0.0f, 0.0f, 100.0f));
    a (bi ("bendw", "Bend", 0.0f, -45.0f, 45.0f));
    a (pct ("fold", "Fold", 0.0f, 0.0f, 55.0f));
    a (pct ("harm", "Harmonics", 0.0f, 0.0f, 50.0f));
    a (P ("unison", "Unison", 1.0f, 8.0f, 1.0f).dec (0).rand (1.0f, 7.0f));
    a (pct ("detune", "Detune", 20.0f, 4.0f, 45.0f));
    a (pct ("spread", "Spread", 60.0f, 30.0f, 100.0f));
    a (pct ("noise", "Noise", 0.0f, 0.0f, 25.0f));
    a (bi ("patha", "Path start", 0.0f, -50.0f, 50.0f));
    a (bi ("pathb", "Path 2", 0.0f, -50.0f, 60.0f));
    a (bi ("pathc", "Path 3", 0.0f, -50.0f, 70.0f));
    a (bi ("pathd", "Path end", 0.0f, -60.0f, 80.0f));
    a (P ("patht", "Path time", 0.05f, 120.0f, 4.0f, "s").mid (6.0f).dec (2).rand (0.3f, 24.0f));
    a (Choice ("pathm", "Then", { "Hold", "Loop", "Back" }, 0));
    a (Choice ("kind", "Object", ModelVoice::kindNames(), 0));
    a (pct ("morph", "Morph", 0.0f, 0.0f, 100.0f));
    a (P ("size", "Size", 0.0f, 100.0f, 40.0f).rand (5.0f, 100.0f));
    a (P ("material", "Material", 0.0f, 100.0f, 86.0f).rand (12.0f, 100.0f));
    a (pct ("stiff", "Stiffness", 50.0f, 20.0f, 80.0f));
    a (P ("ring", "Ring", 0.05f, 60.0f, 6.0f, "s").mid (6.0f).dec (2).rand (0.6f, 30.0f));
    a (pct ("body", "Body", 15.0f, 0.0f, 80.0f));
    a (pct ("force", "Force", 60.0f, 25.0f, 95.0f));
    a (pct ("rough", "Roughness", 25.0f, 0.0f, 80.0f));
    a (pct ("chaos", "Chaos", 8.0f, 0.0f, 60.0f));
    a (Choice ("exciter", "Strike", ModelVoice::exciterNames(), 0));
    a (pct ("place", "Place", 18.0f, 5.0f, 50.0f));
    a (pct ("earl", "Left ear", 30.0f, 5.0f, 45.0f));
    a (pct ("earr", "Right ear", 74.0f, 55.0f, 95.0f));
    a (ms ("attack", "Attack", 3.0f, 0.5f, 3000.0f));
    a (ms ("decay", "Decay", 900.0f, 80.0f, 6000.0f));
    a (pct ("sustain", "Sustain", 80.0f, 20.0f, 100.0f));
    a (ms ("release", "Release", 500.0f, 80.0f, 8000.0f));
    a (pct ("velocity", "Velocity", 60.0f, 60.0f, 60.0f).fixed());
    a (P ("pan", "Pan", -100.0f, 100.0f, 0.0f).dec (0).rand (-35.0f, 35.0f));
    a (P ("width", "Width", 0.0f, 200.0f, 100.0f, "%").rand (60.0f, 170.0f));
    a (pct ("punch", "Punch", 0.0f, 0.0f, 70.0f));
    a (bi ("curve", "Curve", 0.0f, -60.0f, 60.0f));
    a (Choice ("ftype", "Filter", keys::filterTypes(), 1));
    a (P ("cutoff", "Cutoff", 20.0f, 20000.0f, 16000.0f, "Hz").mid (900.0f).rand (150.0f, 7000.0f));
    a (pct ("res", "Resonance", 10.0f, 0.0f, 60.0f));
    a (pct ("fdrive", "Drive", 0.0f, 0.0f, 60.0f));
    a (Choice ("dirt", "Dirt", Dirt::names(), 0));
    a (bi ("fenv", "Envelope", 0.0f, -20.0f, 70.0f));
    a (bi ("keytrack", "Key follow", 30.0f, 0.0f, 80.0f));
    a (ms ("matk", "Filter attack", 5.0f, 0.5f, 4000.0f));
    a (ms ("mdec", "Filter decay", 1200.0f, 80.0f, 8000.0f));
    a (pct ("msus", "Filter sustain", 30.0f, 0.0f, 90.0f));
    a (ms ("mrel", "Filter release", 800.0f, 80.0f, 8000.0f));
    a (P ("tune", "Tune", -36.0f, 36.0f, 0.0f, "st").dec (2).fixed());
    a (pct ("drift", "Analog", 12.0f, 0.0f, 45.0f));
    a (P ("low", "Range low", 20.0f, 20000.0f, 20.0f, "Hz").mid (640.0f).fixed());
    a (P ("high", "Range high", 20.0f, 20000.0f, 20000.0f, "Hz").mid (640.0f).fixed());
    a (Choice ("modby", "Modulated by", { "Nothing", "Layer 1", "Layer 2", "Layer 3", "Layer 4", "Track A", "Track B" }, 0));
    a (pct ("modamt", "Amount", 25.0f, 5.0f, 60.0f));
    a (P ("voices", "Voices", 1.0f, 16.0f, 8.0f).dec (0).fixed());
    a (Choice ("vmode", "Play", { "Poly", "Mono", "Legato" }, 0));
    a (P ("glide", "Glide", 0.0f, 5000.0f, 0.0f, "ms").mid (300.0f).fixed());
    a (P ("bend", "Bend range", 0.0f, 24.0f, 2.0f, "st").dec (0).fixed());
    a (P ("level", "Level", -48.0f, 6.0f, -6.0f, "dB").mid (-10.0f).fixed());
    addRhythmSpecs (s, false);
    a (Choice ("smode", "Plays", { "Whole", "Loop", "Stretch", "Grains", "Slices" }, 0));
    a (pct ("sstart", "Start", 0.0f, 0.0f, 0.0f).fixed());
    a (pct ("send", "End", 100.0f, 100.0f, 100.0f).fixed());
    a (pct ("spos", "Sample position", 0.0f, 0.0f, 80.0f));
    a (P ("sgrain", "Grain size", 5.0f, 600.0f, 90.0f, "ms").mid (90.0f).rand (25.0f, 320.0f));
    a (pct ("sscatter", "Scatter", 0.0f, 0.0f, 60.0f));
    a (P ("sdensity", "Density", 1.0f, 24.0f, 8.0f).rand (3.0f, 18.0f));
    a (P ("sspeed", "Speed", 0.0f, 200.0f, 100.0f, "%").rand (0.0f, 120.0f));
    a (pct ("srev", "Reverse", 0.0f, 0.0f, 60.0f));
    a (pct ("swave", "Into a wave", 0.0f, 0.0f, 50.0f));
    a (pct ("skeys", "Keys", 100.0f, 100.0f, 100.0f).fixed());
    a (pct ("octdown", "Octave below", 0.0f, 0.0f, 55.0f)); a (pct ("octup", "Octave above", 0.0f, 0.0f, 40.0f));
    jassert ((int) s.size() == LayerBlock::numLayerParams);
    return s;
}
}

LayerBlock::LayerBlock() : NoteBlock (NodeType::Layer, layerSpecs())
{
    pFilter = pFType; pCutoff = pFCut; pRes = pFRes; pDrive = pFDrive; pKeyTrack = pFKey; pFilterEnv = pFEnv;
    pAttack = pAAtk; pDecay = pADec; pSustain = pASus; pRelease = pARel; pVel = pAVel;
    pModA = pEAtk; pModD = pEDec; pModS = pESus; pModR = pERel;
    pVoices = pVVoices; pMode = pVMode; pGlide = pVGlide; pBend = pVBend; pLevel = pVLevel;
    groups = { { "Timbre", { pSource, pPos, pBendW, pFold, pHarm, pUni, pDet, pSpread, pOctDown, pOctUp, pNoise, pKind, pMorph, pSize, pMat, pStiff, pRing, pBody, pForce, pRough, pChaos } },
               { "Amplitude", { pVLevel, pPan, pWidth, pAVel, pPunch, pCurve, pAAtk, pADec, pASus, pARel } },
               { "Frequency", { pFType, pFCut, pFRes, pFDrive, pDirt, pFEnv, pFKey, pTune, pVGlide, pDrift, pLow, pHigh, pEAtk, pEDec, pESus, pERel } },
               { "Rhythm", { pRhythm + RhythmIds::Steps, pRhythm + RhythmIds::Swing, pRhythm + RhythmIds::Depth, pRhythm + RhythmIds::Length, pRhythm + RhythmIds::Shape, pRhythm + RhythmIds::Chance } },
               { "Layer", { pModBy, pModAmt, pVVoices, pVMode, pVBend } } };
    juce::String err;
    loadWave ("Basic shapes/Basic Shapes", err);
}

//==============================================================================
const std::vector<LayerBlock::WaveInfo>& LayerBlock::waves()
{
    static const std::vector<WaveInfo> all = []
    {
        std::vector<WaveInfo> v;
        for (auto& n : Wavetable::factoryNames()) v.push_back ({ "Basic shapes", n, "Basic shapes/" + n });
        for (auto& b : keys::banks()) if (! b.sample) v.push_back ({ b.category, b.name, b.ref() });
        return v;
    }();
    return all;
}

juce::String LayerBlock::drawnRef (const std::vector<float>& c)
{
    juce::MemoryBlock m;
    const int n = 128;
    for (int i = 0; i < n; ++i)
    {
        const float v = c.empty() ? 0.0f : c[(size_t) ((size_t) i * c.size() / (size_t) n)];
        const auto b = (juce::int8) juce::jlimit (-127, 127, juce::roundToInt (v * 127.0f));
        m.append (&b, 1);
    }
    return "draw:" + m.toBase64Encoding();
}

juce::String LayerBlock::cutRef (const juce::String& name, const std::vector<std::vector<float>>& moments)
{
    // a byte each: 0 is nothing, then half a dB a step
    juce::MemoryBlock m;
    size_t harmonics = 0;
    for (auto& f : moments) harmonics = juce::jmax (harmonics, juce::jmin ((size_t) 256, f.size()));
    for (auto& f : moments)
    {
        float top = 1.0e-9f; for (auto a : f) top = juce::jmax (top, std::abs (a));
        for (size_t h = 0; h < harmonics; ++h)
        {
            const float db = h < f.size() ? 20.0f * std::log10 (std::abs (f[h]) / top + 1.0e-9f) : -200.0f;
            const auto b = (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (255.0f + db * 2.0f));
            m.append (&b, 1);
        }
    }
    return "cut:" + name.replaceCharacter (':', ' ').trim() + ":" + juce::String ((int) harmonics) + ":" + m.toBase64Encoding();
}

static std::shared_ptr<const Wavetable> readCut (const juce::String& ref)
{
    const auto t = juce::StringArray::fromTokens (ref, ":", "");
    juce::MemoryBlock m;
    const int harmonics = t.size() == 4 ? t[2].getIntValue() : 0;
    if (harmonics < 1 || harmonics > 256 || ! m.fromBase64Encoding (t[3])) return nullptr;
    const int frames = (int) m.getSize() / harmonics;
    if (frames < 1 || frames > 256) return nullptr;
    // phases that spread the peaks out, the first few harmonics nearly together so a low note still has a front to it
    std::vector<float> table (2048); for (int i = 0; i < 2048; ++i) table[(size_t) i] = std::sin (tau * (float) i / 2048.0f);
    std::vector<std::vector<float>> out ((size_t) frames, std::vector<float> (2048, 0.0f));
    for (int f = 0; f < frames; ++f)
        for (int h = 1; h <= harmonics; ++h)
        {
            const int b = (juce::uint8) m[(size_t) (f * harmonics + h - 1)];
            if (b == 0) continue;
            const float a = std::pow (10.0f, (float) (b - 255) / 40.0f);
            const int ph = h < 4 ? 0 : (int) ((juce::int64) h * h * 1024 / harmonics) & 2047;
            for (int i = 0; i < 2048; ++i) out[(size_t) f][(size_t) i] += a * table[(size_t) ((i * h + ph) & 2047)];
        }
    return Wavetable::fromFrames (t[1], out);
}

std::shared_ptr<const Wavetable> LayerBlock::findWave (const juce::String& ref, juce::String& error)
{
    if (ref.startsWith ("cut:"))
    {
        auto t = readCut (ref);
        if (t == nullptr) error = "That wave can't be read";
        return t;
    }
    if (ref.startsWith ("draw:"))
    {
        juce::MemoryBlock m;
        if (! m.fromBase64Encoding (ref.substring (5)) || m.getSize() < 16) { error = "That drawing can't be read"; return nullptr; }
        const int n = (int) m.getSize();
        std::vector<float> c ((size_t) 2048);
        for (int i = 0; i < 2048; ++i)
        {
            const float x = (float) i / 2048.0f * (float) n;
            const int k = (int) x; const float f = x - (float) k;
            const auto at = [&] (int j) { return (float) (juce::int8) m[(size_t) (j % n)] / 127.0f; };
            c[(size_t) i] = at (k) + (at (k + 1) - at (k)) * (0.5f - 0.5f * std::cos (f * tau * 0.5f));
        }
        // a table out of one drawing: from a pure tone into it, then on, squeezed and folded
        std::vector<std::vector<float>> frames;
        for (int f = 0; f < 9; ++f)
        {
            std::vector<float> o (2048);
            const float in = juce::jmin (1.0f, (float) f / 4.0f), on = juce::jmax (0.0f, (float) (f - 4) / 4.0f);
            for (int i = 0; i < 2048; ++i)
            {
                const float ph = (float) i / 2048.0f, w = std::fmod (ph * (1.0f + on), 1.0f);
                const float d = c[(size_t) (int) (w * 2047.0f)];
                const float y = std::sin (tau * ph) * (1.0f - in) + d * in;
                o[(size_t) i] = on > 0.0f ? std::sin (y * (1.0f + 2.4f * on)) : y;
            }
            frames.push_back (std::move (o));
        }
        return Wavetable::fromFrames ("My drawing", frames);
    }
    if (ref.startsWith ("Basic shapes/"))
    {
        const int i = Wavetable::factoryNames().indexOf (ref.substring (13));
        if (i >= 0) return Wavetable::factory()[(size_t) i];
        error = "No wave called " + ref;
        return nullptr;
    }
    if (auto* e = keys::findBank (ref); e != nullptr && ! e->sample) return keys::bankTable (*e);
    if (juce::File::isAbsolutePath (ref) && juce::File (ref).existsAsFile()) return Wavetable::fromFile (juce::File (ref), error);
    error = "No wave called " + ref;
    return nullptr;
}

bool LayerBlock::loadWave (const juce::String& ref, juce::String& error)
{
    auto t = findWave (ref, error);
    if (t == nullptr) return false;
    keep.push_back (t);
    table.store (t.get());
    waveIs = ref;
    touched();
    return true;
}

juce::String LayerBlock::waveName() const
{
    if (waveIs.startsWith ("draw:")) return "My drawing";
    if (waveIs.startsWith ("cut:")) return waveIs.substring (4).upToFirstOccurrenceOf (":", false, false);
    if (juce::File::isAbsolutePath (waveIs)) return juce::File (waveIs).getFileNameWithoutExtension();
    return waveIs.fromLastOccurrenceOf ("/", false, false);
}

bool LayerBlock::loadSample (const juce::String& path, juce::String& error)
{
    auto r = Recording::find (path, error);
    sampleIs = path;
    tape.store (r.get());
    // (the last few stay until long after any note has moved on)
    if (r != nullptr) { tapes.push_back (r); if (tapes.size() > 6) tapes.erase (tapes.begin()); }
    touched();
    return r != nullptr;
}
bool LayerBlock::useSample (const juce::String& path, juce::String& error)
{
    if (! loadSample (path, error)) return false;
    const auto& f = recording()->facts; const double whole = recording()->data.getNumSamples() / recording()->rate;
    set (pSource, 2.0f); set (pSStart, (float) (100.0 * f.begin / whole)); set (pSEnd, f.loop > 0 ? (float) juce::jmin (100.0, 100.0 * (f.begin + f.loop) / whole) : 100.0f);
    set (pSPos, 0.0f); set (pSScatter, 0.0f); set (pSSpeed, 100.0f); set (pSRev, 0.0f); set (pSWave, 0.0f); set (pSGrain, 90.0f); set (pSDensity, 8.0f);
    const bool timed = f.kind == RecordingFacts::Loop || f.kind == RecordingFacts::Pulse;
    set (pSMode, (float) (timed ? (int) Stretched : f.kind == RecordingFacts::Hit ? (int) Whole : (int) Looped)); set (pSKeys, timed && f.root < 0 ? 0.0f : 100.0f);
    touched();
    return true;
}
juce::String LayerBlock::sampleName() const { return sampleIs.isEmpty() ? juce::String ("No sample") : sampleIs.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false).upToLastOccurrenceOf (".", false, false); }

bool LayerBlock::useOwn (const juce::String& line)
{
    if (line.isEmpty() || ! loadOwn (line)) return false; set (pSource, 1); set (pKind, 0); set (pMorph, 0); set (pSize, 50); set (pMat, 100.0f * 6.0f / 7.0f); set (pStiff, 50); set (pRing, own()->ring); set (pBody, 0); set (pForce, 72); set (pRough, 24); set (pChaos, 0); set (pExciter, ModelVoice::Hammer); set (pPlace, 20); set (pEarL, 30); set (pEarR, 74); touched(); return true;
}

juce::ValueTree LayerBlock::toState() const
{
    auto v = Block::toState();
    v.setProperty ("wave", waveIs, nullptr);
    if (sampleIs.isNotEmpty()) v.setProperty ("sample", sampleIs, nullptr);
    if (ownIs.isNotEmpty()) v.setProperty ("own", ownIs, nullptr);
    return v;
}

void LayerBlock::fromState (const juce::ValueTree& v)
{
    Block::fromState (v);
    // (before 0.43 unison was for waves alone: anything else goes on sounding as it did)
    if (! v.hasProperty ("p_octdown") && getChoice (pSource) != 0) set (pUni, 1.0f);
    juce::String err; loadOwn (v.getProperty ("own").toString());
    if (const auto w = v.getProperty ("wave").toString(); w.isNotEmpty()) loadWave (w, err);
    if (const auto p = v.getProperty ("sample").toString(); p != sampleIs || (p.isNotEmpty() && tape.load() == nullptr)) { if (p.isNotEmpty()) loadSample (p, err); else { sampleIs = {}; tape.store (nullptr); } }
}

juce::String LayerBlock::formatValue (int i, float v) const
{
    if (i == pMat)
    {
        const auto& n = ModelVoice::materialNames();
        return n[juce::jlimit (0, n.size() - 1, juce::roundToInt (v * 0.01f * (float) (n.size() - 1)))];
    }
    if (i == pSize)
    {
        const float m = 0.05f * std::pow (1000.0f, v * 0.01f);   // 5 cm to 50 m
        return m < 1.0f ? juce::String (juce::roundToInt (m * 100.0f)) + " cm" : m < 10.0f ? juce::String (m, 1) + " m" : juce::String (juce::roundToInt (m)) + " m";
    }
    if (i == pSSpeed && v < 0.5f) return "Frozen";
    if (i == pSDensity) return juce::String (juce::roundToInt (v));
    if (i == pSKeys && v < 0.5f) return "As it is";
    if (i == pPan) return std::abs (v) < 0.5f ? juce::String ("Centre") : juce::String (juce::roundToInt (std::abs (v))) + (v < 0 ? " L" : " R");
    const auto& s = getSpecs()[(size_t) i];
    if (s.unit == "ms" && i != pVGlide)
        return v < 10.0f ? juce::String (v, 1) + " ms" : v < 1000.0f ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000.0f, v < 10000.0f ? 2 : 1) + " s";
    if (s.min == -100.0f && s.unit == "%" && v > 0.5f) return "+" + juce::String (juce::roundToInt (v)) + "%";
    if (i == pTune) return std::abs (v - std::round (v)) < 0.005f ? (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " st" : (v > 0 ? "+" : "") + juce::String (v, 2) + " st";
    return Block::formatValue (i, v);
}

void LayerBlock::randomise (juce::Random& rng, float amount)
{
    Block::randomise (rng, amount);
    if (isSample() && recording() == nullptr) set (pSource, 0.0f);
    if (getBase (pModBy) > 4.5f) set (pModBy, 0.0f);   // which track to listen to is never left to chance
}

ModelVoice::Settings LayerBlock::modelSettings() const noexcept
{
    ModelVoice::Settings s;
    s.kind = getChoice (pKind); s.exciter = getChoice (pExciter);
    s.morph = get (pMorph) * 0.01f; s.size = get (pSize) * 0.01f; s.material = get (pMat) * 0.01f; s.stiff = get (pStiff) * 0.01f;
    s.ring = get (pRing); s.body = get (pBody) * 0.01f; s.force = get (pForce) * 0.01f; s.rough = get (pRough) * 0.01f; s.chaos = get (pChaos) * 0.01f;
    s.own = own(); s.place = get (pPlace) * 0.01f; s.earL = get (pEarL) * 0.01f; s.earR = get (pEarR) * 0.01f;
    return s;
}

float LayerBlock::pathAt (double t) const noexcept
{
    const float T = juce::jmax (0.05f, get (pPathTime));
    double x = t / T;
    const int m = getChoice (pPathMode);
    if (m == 0) x = juce::jmin (1.0, x);
    else if (m == 1) x -= std::floor (x);
    else { x = std::fmod (x, 2.0); if (x > 1.0) x = 2.0 - x; }
    const float p[4] { get (pPathA), get (pPathB), get (pPathC), get (pPathD) };
    const float y = (float) x * 3.0f;
    const int k = juce::jlimit (0, 2, (int) y);
    const float f = y - (float) k;
    const float a = p[juce::jmax (0, k - 1)], b = p[k], c = p[k + 1], d = p[juce::jmin (3, k + 2)];
    const float off = b + 0.5f * f * (c - a + f * (2.0f * a - 5.0f * b + 4.0f * c - d + f * (3.0f * (b - c) + d - a)));
    return juce::jlimit (0.0f, 1.0f, (get (pPos) + off) * 0.01f);
}

//==============================================================================
void LayerBlock::prepareImpl (double sr, int block)
{
    NoteBlock::prepareImpl (sr, block);
    for (auto& v : lv) v.model.prepare (sr);
    for (auto& v : octave) v.model.prepare (sr); octaveOn.fill (false); crowd.prepare (sr); crowded = false;
    { juce::Random q (77); for (auto& v : lv) { v.lean = q.nextFloat() * 2 - 1; v.lean2 = q.nextFloat() * 2 - 1; } }
    numKeys = numStruck = 0;
    for (auto& a : hp) for (auto& f : a) f.reset();
    for (auto& a : lp) for (auto& f : a) f.reset();
    gainL = gainR = 0;
}

void LayerBlock::startVoice (Voice& v, bool fresh) noexcept
{
    auto& e = lv[(size_t) (&v - voices.data())];
    e.seed = ++notes * 2654435761u + 1u;
    e.t = 0;
    e.releasedAt = -1.0f;
    if (fresh)
    {
        for (auto& d : e.dirt) d.reset();
        for (auto& p : e.ph) p = 0.5 + 0.5 * e.rnd();
        e.ph[0] = 0.0;
        for (int i = 0; i < 8; ++i) e.wander[(size_t) i] = e.wanderTo[(size_t) i] = e.rnd();
        e.pitchDrift = e.pitchTo = 0.6f * e.rnd(); e.cutDrift = 0;
        e.driftLeft = 0;
    }
    if (isModel()) e.model.start (440.0, v.velocity, fresh, e.seed);
    if (isSample()) startTape (e, v.note);
    // its octaves start with it (one turned up later starts then)
    for (int o = 0; o < 2; ++o)
    {
        const size_t k = (size_t) (&v - voices.data()) + (size_t) (o * maxVoices); octaveOn[k] = octaveLevel (o == 1) > 0.0f; if (! octaveOn[k]) continue;
        auto& q = octave[k]; q.seed = e.seed + 77u + (juce::uint32) o; q.t = 0; q.releasedAt = -1.0f; if (fresh) { for (auto& p : q.ph) p = 0.0; q.wander.fill (0); }
        if (isModel()) q.model.start (440.0, v.velocity, fresh, q.seed); if (isSample()) startTape (q, v.note);
    }
}

float LayerBlock::octaveLevel (bool up) const noexcept { const float x = juce::jmin (1.0f, get (up ? pOctUp : pOctDown) * 0.01f + (up ? playing.up : playing.down)); return x < 0.004f ? 0.0f : x * (0.35f + 0.65f * x); }

//------------------------------------------------------------------------------
void LayerBlock::startTape (LVoice& e, int note) noexcept
{
    const auto* t = tape.load(); for (auto& g : e.grains) g.len = 0;
    e.until = 0; e.last = -1; e.over = t == nullptr; e.fade = 0; e.wavePh = 0; if (t == nullptr) return;
    const int n = t->data.getNumSamples(); const auto [a, b] = region(); const double lo = a * (n - 1), hi = b * (n - 1), len = hi - lo;
    const float pos = get (pSPos) * 0.01f, loose = get (pSScatter) * 0.01f; const int mode = getChoice (pSMode);
    e.from = (int) lo; e.to = (int) hi;
    e.back = (mode == Whole || mode == Looped || mode == Slices) && 0.5f + 0.5f * e.rnd() < get (pSRev) * 0.01f;
    if (mode == Slices)
    {
        // C1 is the first; every key after it the next, round again past the last
        int first = -1, count = 0; const auto& s = t->facts.slices;
        for (int i = 0; i < (int) s.size(); ++i) if (s[(size_t) i] >= lo - 1 && s[(size_t) i] < hi - 64) { if (first < 0) first = i; ++count; }
        if (count > 0)
        {
            int k = note - 36 + juce::roundToInt (pos * (float) (count - 1)); if (0.5f + 0.5f * e.rnd() < loose) k += (int) (std::abs (e.rnd()) * (float) count);
            k = first + ((k % count) + count) % count; e.from = s[(size_t) k]; e.to = k + 1 < first + count ? s[(size_t) k + 1] : (int) hi;
        }
        e.at = e.back ? e.to : e.from; return;
    }
    // Scatter, where nothing is in grains: no two notes begin in quite the same place
    const double off = juce::jlimit (0.0, 0.98, (double) pos + (mode == Grains ? 0.0 : (double) loose * 0.12 * std::abs (e.rnd())));
    e.at = e.back ? hi - off * len : lo + off * len;
}

void LayerBlock::renderTape (LVoice& e, double note, double hz, int octaves, float* l, float* r, int n) noexcept
{
    const auto* t = tape.load(); if (t == nullptr) return;
    const int total = t->data.getNumSamples(); const float* sl = t->data.getReadPointer (0); const float* sr = t->data.getReadPointer (1);
    const int mode = getChoice (pSMode); const auto [ra, rb] = region(); const double lo = ra * (total - 1), hi = rb * (total - 1), len = juce::jmax (32.0, hi - lo);
    // how far from its own pitch: by the keys (as much as they are let), and by the tuning, always
    const double root = t->facts.home(), keys = mode == Slices ? 0.0 : get (pSKeys) * 0.01, bent = get (pTune) + playing.tune + hand + bend + (wasStriking ? 0.0f : stepPitch) + 12.0 * octaves;
    const double played = note - bent; const float ratio = (float) (std::exp2 (juce::jlimit (-60.0, 60.0, (played - root) * keys + bent) / 12.0)), inc = ratio * (float) (t->rate / sampleRate);
    auto read = [total] (const float* d, double p) noexcept
    {
        const int i = (int) std::floor (p); if (i < 1 || i >= total - 2) return 0.0f; const float f = (float) (p - i), a = d[i - 1], b = d[i], c = d[i + 1], z = d[i + 2];
        return b + 0.5f * f * (c - a + f * (2.0f * a - 5.0f * b + 4.0f * c - z + f * (3.0f * (b - c) + z - a)));
    };
    const float into = get (pSWave) * 0.01f, dry = std::sqrt (1.0f - into) * 1.15f; const float up = 1.0f / (0.002f * (float) sampleRate);

    if (mode == Whole || mode == Looped || mode == Slices)
    {
        const double from = mode == Slices ? e.from : lo, to = mode == Slices ? e.to : hi, span = juce::jmax (16.0, to - from); const bool loops = mode == Looped;
        const bool timed = t->facts.bpm > 0;        // (a loop with a tempo keeps its length to the sample)
        const double join = loops ? juce::jmin ((timed ? 0.002 : 0.04) * t->rate, span * 0.25) : 0.0, out = juce::jmin (0.004 * t->rate * juce::jmax (1.0f, ratio), span * 0.5);
        for (int i = 0; i < n && ! e.over; ++i)
        {
            const double gone = e.back ? to - e.at : e.at - from, left = span - gone;
            float g = 1, a = read (sl, e.at), b = read (sr, e.at);
            if (loops)
            {
                // the end melts into the beginning: of a loop in time, into the moment before it; of anything else, into its first moments
                if (left < join) { const float k = (float) juce::jlimit (0.0, 1.0, 1.0 - left / join); const double lap = timed ? 0.0 : join, q = e.back ? to + left - lap : from - left + lap; const double other = juce::jlimit (1.0, (double) total - 3.0, q); const float in = std::sqrt (k), ou = std::sqrt (1.0f - k); a = a * ou + read (sl, other) * in; b = b * ou + read (sr, other) * in; }
                if (left <= 0) e.at += (e.back ? 1.0 : -1.0) * (timed ? span : span - join);
            }
            else { if (left < out) g = (float) juce::jmax (0.0, left / out); if (left <= 0) e.over = true; }
            e.fade = juce::jmin (1.0f, e.fade + up); g *= e.fade * dry; l[i] += a * g; r[i] += b * g;
            e.at += e.back ? -inc : inc;
        }
    }
    else
    {
        const bool cloud = mode == Grains; const double song = RigIo::bpm > 0.0 ? RigIo::bpm : (double) bpmIfFree.load (std::memory_order_relaxed);
        // stretched, something with a tempo of its own keeps the song's
        const double pace = get (pSSpeed) * 0.01 * t->rate / sampleRate * (! cloud && t->facts.bpm > 0 ? song / t->facts.bpm : 1.0);
        const float ms = get (pSGrain), loose = get (pSScatter) * 0.01f, spread = get (pSpread) * 0.01f, rev = get (pSRev) * 0.01f; const int glen = juce::jlimit (32, (int) (sampleRate * 0.6), (int) (ms * 0.001 * sampleRate));
        const double many = cloud ? (double) juce::jlimit (1.0f, 24.0f, get (pSDensity)) : 2.0; const float level = dry * (cloud ? 0.85f / std::sqrt ((float) juce::jmax (1.5, many * 0.6)) : 1.0f);
        static const std::array<float, 1025> hann = [] { std::array<float, 1025> h {}; for (int i = 0; i <= 1024; ++i) h[(size_t) i] = 0.5f - 0.5f * std::cos (tau * (float) i / 1024.0f); return h; }();
        for (int i = 0; i < n; ++i)
        {
            if (e.until <= 0)
            {
                e.until += glen / many * (cloud ? 1.0 + (0.35 + 0.4 * loose) * e.rnd() : 1.0);
                int k = -1; for (int q = 0; q < (int) e.grains.size(); ++q) if (e.grains[(size_t) q].len == 0) { k = q; break; }
                if (k >= 0)
                {
                    auto& g = e.grains[(size_t) k]; const bool back = 0.5f + 0.5f * e.rnd() < rev; double p = e.at + (cloud ? loose * e.rnd() * len * 0.35 : loose * e.rnd() * 0.02 * t->rate);
                    if (! cloud && e.last >= 0 && ! back && e.grains[(size_t) e.last].len > 0 && e.grains[(size_t) e.last].inc > 0)
                    {
                        // slide it to where it lines up with the one that is sounding, so the two add up and don't cancel
                        const double cont = e.grains[(size_t) e.last].pos; const float* m = t->mono.data(); const int reach = (int) (0.011 * t->rate), c0 = (int) cont; float best = -1.0e9f; int by = 0;
                        const int stride = juce::jmax (2, (int) (t->rate / 6500.0)), base = (int) p;
                        for (int d = -reach; d <= reach; d += 3)
                        {
                            const int q = base + d; if (q < 1 || q + 56 * stride >= total || c0 < 1 || c0 + 56 * stride >= total) continue;
                            float s = 0, pw = 1.0e-6f; for (int j = 0; j < 56; ++j) { const float y = m[q + j * stride]; s += y * m[c0 + j * stride]; pw += y * y; }
                            if (const float v = s / std::sqrt (pw); v > best) { best = v; by = d; }
                        }
                        p += by;
                    }
                    if (cloud) { p = lo + std::fmod (std::fmod (p - lo, len) + len, len); }
                    g.pos = back ? p + glen * (double) inc : p; g.inc = back ? -inc : inc; g.age = 0; g.len = glen; const float side = cloud ? spread * e.rnd() : 0.0f; g.l = std::sqrt (1.0f - side) ; g.r = std::sqrt (1.0f + side); e.last = k;
                }
            }
            float a = 0, b = 0;
            for (auto& g : e.grains) if (g.len > 0)
            {
                const float x = (float) g.age / (float) g.len, w = hann[(size_t) (x * 1024.0f)]; a += read (sl, g.pos) * w * g.l; b += read (sr, g.pos) * w * g.r; g.pos += g.inc; if (++g.age >= g.len) g.len = 0;
            }
            e.fade = juce::jmin (1.0f, e.fade + up); l[i] += a * level; r[i] += b * level;
            e.until -= 1.0; e.at += pace; if (e.at >= hi) e.at -= len; if (e.at < lo) e.at = lo;
        }
    }

    // into a wave: the same moment of it, held still, on any note
    const float where = (float) (juce::jlimit (0.0, (double) total, e.at) / juce::jmax (1, total));
    if (into > 0.004f && t->wave != nullptr && ! e.over)
    {
        const double step = hz / sampleRate; const int mip = juce::jmin (Wavetable::numMips - 1, Wavetable::mipFor (hz, sampleRate)); const float g = std::sqrt (into) * 0.55f;
        const auto wave = t->wave->at (where, mip); for (int i = 0; i < n; ++i) { e.wavePh += step; if (e.wavePh >= 1.0) e.wavePh -= 1.0; const float y = wave (e.wavePh); l[i] += y * g; r[i] += y * g; }
    }
    if (octaves == 0) livePos.store (where, std::memory_order_relaxed);
}

void LayerBlock::beginChunk() noexcept
{
    ms = modelSettings();
    if (RigBuses::current != nullptr) { playing = RigBuses::current->playing; hand += (RigBuses::current->hand - hand) * 0.35f; }
    analog = juce::jmin (1.0f, (get (pDrift) + playing.analog) * 0.01f);
    drive = nullptr;
    const int by = getChoice (pModBy);
    if (by > 0 && RigBuses::current != nullptr && by - 1 != slot.load (std::memory_order_relaxed))
    {
        auto& t = by > 4 ? RigBuses::current->heard[(size_t) (by - 5)] : RigBuses::current->layers[(size_t) (by - 1)];
        drive = t.data(); driveLen = (int) t.size();
    }
    const float curve = get (pCurve) * 0.01f;
    for (auto& v : voices) v.amp.curve = curve;
    rhythm.begin (*this, pRhythm, slot.load (std::memory_order_relaxed), sampleRate, (double) bpmIfFree.load (std::memory_order_relaxed));
    const bool striking = rhythm.on && rhythm.strike;
    if (striking && ! wasStriking) for (int i = 0; i < numKeys; ++i) noteOff (keys[(size_t) i].note);     // the steps play them from here
    if (! striking && wasStriking) letGo();
    wasStriking = striking;
    if (! rhythm.on) stepPitch = 0;
    liveStep.store (rhythm.on && (numKeys > 0 || RigIo::ppq >= 0.0) ? rhythm.liveIndex() : -1, std::memory_order_relaxed);
}

void LayerBlock::renderSource (LVoice& e, int octaves, double note, float* l, float* r, int n) noexcept
{
    note += 12.0 * octaves; const float drift = analog; const double hz = 440.0 * std::exp2 ((note - 69.0) / 12.0);
    // the layer that drives this one, where the voice loop has got to in the chunk
    static const float none[32] {};
    const float* dr = nullptr;
    if (drive != nullptr) dr = sliceAt + n <= driveLen ? drive + sliceAt : none;
    const float amt = get (pModAmt) * 0.01f;

    if (isModel())
    {
        auto s = ms;
        if (s.exciter != ModelVoice::Layer && dr != nullptr) s.chaos = juce::jmin (1.0f, s.chaos);
        float scaled[32];
        if (dr != nullptr) for (int i = 0; i < n; ++i) scaled[i] = dr[i] * (0.4f + 2.6f * amt);
        e.model.render (s, juce::jlimit (12.0, sampleRate * 0.4, hz), dr != nullptr ? scaled : (s.exciter == ModelVoice::Layer ? none : nullptr), l, r, n);
        // driven but not set ringing by it: the other layer shakes it (ring modulation)
        if (dr != nullptr && s.exciter != ModelVoice::Layer)
            for (int i = 0; i < n; ++i) { const float g = 1.0f - amt * 0.6f + dr[i] * amt * 3.0f; l[i] *= g; r[i] *= g; }
        if (octaves == 0) livePos.store (get (pMorph) * 0.01f, std::memory_order_relaxed);
    }
    else if (isSample())
    {
        renderTape (e, note, hz, octaves, l, r, n);
        if (dr != nullptr) for (int i = 0; i < n; ++i) { const float g = 1.0f - amt * 0.6f + dr[i] * amt * 3.0f; l[i] *= g; r[i] *= g; }
    }
    else if (const auto* t = table.load())
    {
        const int u = octaves != 0 ? 1 : juce::jlimit (1, 8, juce::jmax (playing.unison, juce::roundToInt (get (pUni))));
        const float pos = pathAt (e.t), det = juce::jmax (get (pUni) > 1.5f ? get (pDet) * 0.01f : 0.0f, playing.unison > 1 ? playing.detune : 0.0f), spread = get (pSpread) * 0.01f;
        const float bendW = get (pBendW) * 0.01f, fold = get (pFold) * 0.01f, harm = get (pHarm) * 0.01f;
        const float foldG = 1.0f + fold * fold * 9.0f, foldMix = juce::jmin (1.0f, fold * 6.0f);
        const float h = 1.0f + harm * 7.0f; const int h0 = (int) h; const float hf = h - (float) h0;
        const float bp = 0.5f + 0.46f * bendW;                    // where the middle of the cycle falls
        const float norm = 0.62f / std::sqrt ((float) u) * (u == 1 ? 1.0f : 1.12f);
        const float pm = dr != nullptr ? amt * amt * 3.0f + amt * 0.2f : 0.0f;
        for (int k = 0; k < u; ++k)
        {
            const float place = u == 1 ? 0.0f : 2.0f * (float) k / (float) (u - 1) - 1.0f;   // -1..1
            const float cents = place * det * det * 100.0f * (k % 2 == 0 ? 1.0f : 0.93f) + e.wander[(size_t) k] * drift * 9.0f;
            const double f = hz * std::exp2 ((double) cents / 1200.0), inc = f / sampleRate;
            const int mip = juce::jmin (Wavetable::numMips - 1, Wavetable::mipFor (f * (h0 > 1 || hf > 0.02f ? (float) (h0 + 1) : 1.0f), sampleRate) + (fold > 0.25f || std::abs (bendW) > 0.4f ? 1 : 0));
            const float side = ((k * 5) % juce::jmax (1, u)) / (float) juce::jmax (1, u - 1) * 2.0f - 1.0f;
            const float pan = u == 1 ? 0.0f : side * spread;
            const float gl = norm * std::sqrt (0.5f * (1.0f - pan)) * 1.414f, gr = norm * std::sqrt (0.5f * (1.0f + pan)) * 1.414f;
            double& ph = e.ph[(size_t) k];
            const auto wave = t->at (pos, mip);
            for (int i = 0; i < n; ++i)
            {
                ph += inc; if (ph >= 1.0) ph -= 1.0;
                double p = ph;
                if (pm > 0.0f) { p += (double) (dr[i] * pm); p -= std::floor (p); }
                if (std::abs (bendW) > 0.004f) p = p < bp ? 0.5 * p / bp : 0.5 + 0.5 * (p - bp) / (1.0 - bp);
                float y;
                if (harm > 0.003f)
                {
                    const double p1 = p * h0, p2 = p * (h0 + 1);
                    y = wave (p1 - std::floor (p1)) * (1.0f - hf) + wave (p2 - std::floor (p2)) * hf;
                    y = y * 0.75f + 0.4f * wave (p);
                }
                else y = wave (p);
                if (foldMix > 0.0f) y += (std::sin (y * foldG * 1.4f) - y) * foldMix;
                l[i] += y * gl; r[i] += y * gr;
            }
        }
        if (octaves == 0) livePos.store (pos, std::memory_order_relaxed);
    }
}

void LayerBlock::renderVoice (Voice& v, int vi, float* l, float* r, int n) noexcept
{
    auto& e = lv[(size_t) vi];
    const float drift = analog;
    if ((e.driftLeft -= n) <= 0) { e.driftLeft = (int) (sampleRate * (0.25 + 0.5 * std::abs (e.rnd()))); e.pitchTo = e.rnd(); for (auto& w : e.wanderTo) w = e.rnd(); }
    const float ease = (float) (1.0 - std::exp (-n / (0.5 * sampleRate)));
    e.pitchDrift += (e.pitchTo - e.pitchDrift) * ease;
    for (int i = 0; i < 8; ++i) e.wander[(size_t) i] += (e.wanderTo[(size_t) i] - e.wander[(size_t) i]) * ease;
    const double note = v.pitch + get (pTune) + playing.tune + hand + bend + (wasStriking ? 0.0f : stepPitch) + drift * drift * 0.7f * e.pitchDrift;
    if (v.amp.stage == keys::Env::Release && e.releasedAt < 0) { e.releasedAt = (float) e.t; e.model.stop(); for (int o : { vi, vi + maxVoices }) octave[(size_t) o].model.stop(); }

    // the octave below and the one above, each a note of its own
    float weight = 1.0f;
    for (int o = 0; o < 2; ++o)
    {
        const float g = octaveLevel (o == 1); const size_t k = (size_t) (vi + o * maxVoices); if (g <= 0.0f) { octaveOn[k] = false; continue; }
        auto& q = octave[k];
        if (! octaveOn[k]) { octaveOn[k] = true; q.t = e.t; q.seed = e.seed + 77u; for (auto& p : q.ph) p = 0; if (isModel()) { q.model.start (440.0, v.velocity, true, q.seed); if (e.releasedAt >= 0) q.model.stop(); } if (isSample()) startTape (q, v.note); }
        float a[32] {}, b[32] {}; const int m = juce::jmin (32, n); q.pitchDrift = e.pitchDrift; renderSource (q, o == 0 ? -1 : 1, note, a, b, m); q.t = e.t + n / sampleRate;
        // (the one below keeps to the middle)
        for (int i = 0; i < m; ++i) { const float mid = 0.5f * (a[i] + b[i]); l[i] += g * (o == 0 ? mid : a[i]); r[i] += g * (o == 0 ? mid : b[i]); } weight += 0.45f * g * g;
    }
    renderSource (e, 0, note, l, r, n);
    if (weight > 1.001f) { const float g = 1.0f / std::sqrt (weight); for (int i = 0; i < n; ++i) { l[i] *= g; r[i] *= g; } }
    if (const float nz = get (pNoise) * 0.01f; nz > 0.002f && ! isModel())
        for (int i = 0; i < n; ++i) { const float a = e.rnd(), b = e.rnd(); l[i] += a * nz * nz * 0.5f; r[i] += b * nz * nz * 0.5f; }

    // dirt, on each note by itself
    if (const int type = getChoice (pDirt); type > 0)
        if (const float d = get (pFDrive) * 0.01f; d > 0.001f)
            for (int i = 0; i < n; ++i) { l[i] = e.dirt[0].process (type, l[i], d, (float) sampleRate); r[i] = e.dirt[1].process (type, r[i], d, (float) sampleRate); }
    // analog: a little weight on the peaks, more on some voices than others
    if (analog > 0.02f)
    {
        const float g = 1.0f + analog * (0.5f + 0.25f * e.lean), k = analog * 0.8f;
        for (int i = 0; i < n; ++i) { l[i] += (dsp::fastTanh (l[i] * g + 0.06f * analog) - 0.06f * analog - l[i]) * k; r[i] += (dsp::fastTanh (r[i] * g + 0.06f * analog) - 0.06f * analog - r[i]) * k; }
    }

    // punch: the first moments lean forward
    if (const float punch = get (pPunch) * 0.01f; punch > 0.004f && e.t < 0.25)
    {
        const float g0 = 1.0f + punch * 2.2f * (float) std::exp (-e.t / 0.028), g1 = 1.0f + punch * 2.2f * (float) std::exp (-(e.t + n / sampleRate) / 0.028);
        for (int i = 0; i < n; ++i) { const float g = g0 + (g1 - g0) * (float) i / (float) n; l[i] = dsp::fastTanh (l[i] * g); r[i] = dsp::fastTanh (r[i] * g); }
    }
    e.t += n / sampleRate;
    if (v.age >= newestAge())
    {
        liveTime.store ((float) e.t, std::memory_order_relaxed);
        liveRelease.store (e.releasedAt, std::memory_order_relaxed);
    }
}

//==============================================================================
void LayerBlock::letGo() noexcept { for (int i = 0; i < numStruck; ++i) noteOff (struck[(size_t) i]); numStruck = 0; }

void LayerBlock::strikeStep (const RhythmPlayer::Now& w) noexcept
{
    letGo();
    if (w.level < 0.02f) return;
    for (int i = 0; i < numKeys; ++i)
    {
        const int note = juce::jlimit (0, 127, keys[(size_t) i].note + w.pitch);
        noteOn (note, juce::jlimit (0.02f, 1.0f, keys[(size_t) i].vel * w.level));
        if (numStruck < (int) struck.size()) struck[(size_t) numStruck++] = note;
    }
}

void LayerBlock::keyDown (int note, float vel) noexcept
{
    const bool first = numKeys == 0;
    for (int i = 0; i < numKeys; ++i) if (keys[(size_t) i].note == note) { keys[(size_t) i] = keys[(size_t) --numKeys]; break; }
    if (numKeys < (int) keys.size()) keys[(size_t) numKeys++] = { note, vel };
    if (first) rhythm.firstKey();
    if (! (rhythm.on && rhythm.strike)) { noteOn (note, vel); return; }
    // a key a little late for its step still catches it (one that starts the pattern gets its step from stretch)
    const auto w = rhythm.now();
    if (rhythm.begun())
        if (w.x < 0.4f && w.level >= 0.02f && ! rhythm.past())
        {
            const int k = juce::jlimit (0, 127, note + w.pitch);
            noteOn (k, juce::jlimit (0.02f, 1.0f, vel * w.level));
            if (numStruck < (int) struck.size()) struck[(size_t) numStruck++] = k;
        }
}

void LayerBlock::keyUp (int note) noexcept
{
    for (int i = 0; i < numKeys; ++i) if (keys[(size_t) i].note == note) { keys[(size_t) i] = keys[(size_t) --numKeys]; break; }
    if (! (rhythm.on && rhythm.strike)) { noteOff (note); return; }
    noteOff (note);
    if (numKeys == 0) letGo();
}

void LayerBlock::stretch (int from, int n) noexcept
{
    if (! rhythm.on) { render (mixL.data() + from, mixR.data() + from, n); rhythm.advance (n); return; }
    while (n > 0)
    {
        const bool fresh = rhythm.entered();
        const auto w = rhythm.now();
        if (rhythm.strike)
        {
            if (fresh) strikeStep (w);
            else if (numStruck > 0 && rhythm.past()) letGo();
        }
        else if (w.level > 0.02f) stepPitch = (float) w.pitch;     // (a rest keeps the pitch: what still rings doesn't jump)
        const int m = rhythm.until (n);
        render (mixL.data() + from, mixR.data() + from, m);
        if (! rhythm.strike) rhythm.gate (mixL.data() + from, mixR.data() + from, m);
        rhythm.advance (m);
        from += m; n -= m;
    }
}

void LayerBlock::doRange (float* l, float* r, int n) noexcept
{
    const float lo = get (pLow), hi = get (pHigh);
    const double sr = sampleRate;
    static const float k[2] { 1.848f, 0.765f };      // fourth order, flat
    if (lo > 21.0f)
    {
        const float g = (float) std::tan (juce::MathConstants<double>::pi * juce::jmin (0.45 * sr, (double) lo) / sr);
        for (int s = 0; s < 2; ++s) for (int i = 0; i < n; ++i) { l[i] = hp[s][0].process (l[i], g, k[s], 2); r[i] = hp[s][1].process (r[i], g, k[s], 2); }
    }
    if (hi < 19900.0f)
    {
        const float g = (float) std::tan (juce::MathConstants<double>::pi * juce::jmin (0.45 * sr, (double) hi) / sr);
        for (int s = 0; s < 2; ++s) for (int i = 0; i < n; ++i) { l[i] = lp[s][0].process (l[i], g, k[s], 0); r[i] = lp[s][1].process (r[i], g, k[s], 0); }
    }
}

void LayerBlock::output (juce::AudioBuffer<float>& buffer, int n) noexcept
{
    float* l = mixL.data(); float* r = mixR.data();
    if (! anyActive()) { liveTime.store (-1.0f, std::memory_order_relaxed); }
    // unison for what isn't a wave (a wave has its own)
    if (const int u = juce::jmax (playing.unison, juce::roundToInt (get (pUni))); getChoice (pSource) != 0 && u > 1)
    {
        if (! crowded) crowd.reset(); crowded = true; const float d = juce::jmax (get (pUni) > 1.5f ? get (pDet) * 0.01f : 0.0f, playing.unison > 1 ? playing.detune : 0.0f);
        crowd.process (l, r, n, juce::jmin (8, u), 3.0f + 60.0f * d * d + 12.0f * d, get (pSpread) * 0.01f);
    }
    else crowded = false;
    doRange (l, r, n);

    // width, place, level
    const float w = get (pWidth) * 0.01f, pan = get (pPan) * 0.01f;
    const float lvl = get (pVLevel) <= -47.9f ? 0.0f : dbToGain (get (pVLevel)) * blend.load (std::memory_order_relaxed);
    const float tl = lvl * juce::jmin (1.0f, 1.0f - pan), tr = lvl * juce::jmin (1.0f, 1.0f + pan);
    const float gs = 1.0f - std::exp (-1.0f / (0.004f * (float) sampleRate));
    float* tapOut = nullptr;
    if (RigBuses::current != nullptr)
    {
        auto& t = RigBuses::current->layers[(size_t) juce::jlimit (0, 3, slot.load (std::memory_order_relaxed))];
        if ((int) t.size() >= n) tapOut = t.data();
    }
    float pk = 0;
    auto* dl = buffer.getWritePointer (0); auto* dr = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int i = 0; i < n; ++i)
    {
        const float m = 0.5f * (l[i] + r[i]), s = 0.5f * (l[i] - r[i]) * w;
        if (tapOut != nullptr) tapOut[i] = m;            // the others hear it before its level: turned down, it still drives them
        gainL += (tl - gainL) * gs; gainR += (tr - gainR) * gs;
        const float a = (m + s) * gainL, b = (m - s) * gainR;
        dl[i] += a; if (dr != nullptr) dr[i] += b;
        pk = juce::jmax (pk, std::abs (a), std::abs (b));
    }
    liveOut.store (juce::jmax (pk, liveOut.load (std::memory_order_relaxed) * (float) std::exp (-n / (0.15 * sampleRate))), std::memory_order_relaxed);
}
} // namespace rig
