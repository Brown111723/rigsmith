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
    a (Choice ("source", "Source", { "Wave", "Model" }, 0));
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
    a (pct ("pulse", "Pulse", 0.0f, 0.0f, 90.0f));
    a (Choice ("pulserate", "Pulse rate", LayerBlock::pulseRates(), 5));
    a (Choice ("ftype", "Filter", keys::filterTypes(), 1));
    a (P ("cutoff", "Cutoff", 20.0f, 20000.0f, 16000.0f, "Hz").mid (900.0f).rand (150.0f, 7000.0f));
    a (pct ("res", "Resonance", 10.0f, 0.0f, 60.0f));
    a (pct ("fdrive", "Drive", 0.0f, 0.0f, 60.0f));
    a (bi ("fenv", "Envelope", 0.0f, -20.0f, 70.0f));
    a (bi ("keytrack", "Key follow", 30.0f, 0.0f, 80.0f));
    a (ms ("matk", "Filter attack", 5.0f, 0.5f, 4000.0f));
    a (ms ("mdec", "Filter decay", 1200.0f, 80.0f, 8000.0f));
    a (pct ("msus", "Filter sustain", 30.0f, 0.0f, 90.0f));
    a (ms ("mrel", "Filter release", 800.0f, 80.0f, 8000.0f));
    a (P ("tune", "Tune", -36.0f, 36.0f, 0.0f, "st").dec (2).fixed());
    a (pct ("drift", "Drift", 12.0f, 0.0f, 45.0f));
    a (P ("low", "Range low", 20.0f, 20000.0f, 20.0f, "Hz").mid (640.0f).fixed());
    a (P ("high", "Range high", 20.0f, 20000.0f, 20000.0f, "Hz").mid (640.0f).fixed());
    a (pct ("cloud", "Cloud", 0.0f, 0.0f, 75.0f));
    a (P ("csize", "Grain size", 15.0f, 1500.0f, 260.0f, "ms").mid (220.0f).rand (40.0f, 900.0f));
    a (pct ("cscatter", "Scatter", 40.0f, 10.0f, 100.0f));
    a (P ("cpitch", "Cloud pitch", -24.0f, 24.0f, 0.0f, "st").dec (0).fixed());
    a (Toggle ("freeze", "Freeze", false));
    a (Choice ("modby", "Modulated by", { "Nothing", "Layer 1", "Layer 2", "Layer 3", "Layer 4" }, 0));
    a (pct ("modamt", "Amount", 25.0f, 5.0f, 60.0f));
    a (P ("voices", "Voices", 1.0f, 16.0f, 8.0f).dec (0).fixed());
    a (Choice ("vmode", "Play", { "Poly", "Mono", "Legato" }, 0));
    a (P ("glide", "Glide", 0.0f, 5000.0f, 0.0f, "ms").mid (300.0f).fixed());
    a (P ("bend", "Bend range", 0.0f, 24.0f, 2.0f, "st").dec (0).fixed());
    a (P ("level", "Level", -48.0f, 6.0f, -6.0f, "dB").mid (-10.0f).fixed());
    jassert ((int) s.size() == LayerBlock::numLayerParams);
    return s;
}
const double beatsOf[] { 4.0, 2.0, 1.5, 1.0, 0.75, 0.5, 1.0 / 3.0, 0.375, 0.25, 1.0 / 6.0, 0.125 };
}

const juce::StringArray& LayerBlock::pulseRates() { static const juce::StringArray r { "1/1", "1/2", "1/4.", "1/4", "1/8.", "1/8", "1/8T", "1/16.", "1/16", "1/16T", "1/32" }; return r; }
double LayerBlock::pulseBeats (int c) noexcept { return beatsOf[juce::jlimit (0, (int) std::size (beatsOf) - 1, c)]; }

LayerBlock::LayerBlock() : NoteBlock (NodeType::Layer, layerSpecs())
{
    pFilter = pFType; pCutoff = pFCut; pRes = pFRes; pDrive = pFDrive; pKeyTrack = pFKey; pFilterEnv = pFEnv;
    pAttack = pAAtk; pDecay = pADec; pSustain = pASus; pRelease = pARel; pVel = pAVel;
    pModA = pEAtk; pModD = pEDec; pModS = pESus; pModR = pERel;
    pVoices = pVVoices; pMode = pVMode; pGlide = pVGlide; pBend = pVBend; pLevel = pVLevel;
    groups = { { "Timbre", { pSource, pPos, pBendW, pFold, pHarm, pUni, pDet, pSpread, pNoise, pKind, pMorph, pSize, pMat, pStiff, pRing, pBody, pForce, pRough, pChaos } },
               { "Amplitude", { pVLevel, pPan, pWidth, pAVel, pPunch, pCurve, pPulse, pPulseRate, pAAtk, pADec, pASus, pARel } },
               { "Frequency", { pFType, pFCut, pFRes, pFDrive, pFEnv, pFKey, pTune, pVGlide, pDrift, pLow, pHigh, pEAtk, pEDec, pESus, pERel } },
               { "Layer", { pCloud, pCSize, pCScatter, pCPitch, pFreeze, pModBy, pModAmt, pVVoices, pVMode, pVBend } } };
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

std::shared_ptr<const Wavetable> LayerBlock::findWave (const juce::String& ref, juce::String& error)
{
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
    if (juce::File::isAbsolutePath (waveIs)) return juce::File (waveIs).getFileNameWithoutExtension();
    return waveIs.fromLastOccurrenceOf ("/", false, false);
}

juce::ValueTree LayerBlock::toState() const
{
    auto v = Block::toState();
    v.setProperty ("wave", waveIs, nullptr);
    return v;
}

void LayerBlock::fromState (const juce::ValueTree& v)
{
    Block::fromState (v);
    juce::String err;
    if (const auto w = v.getProperty ("wave").toString(); w.isNotEmpty()) loadWave (w, err);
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
    if (i == pPan) return std::abs (v) < 0.5f ? juce::String ("Centre") : juce::String (juce::roundToInt (std::abs (v))) + (v < 0 ? " L" : " R");
    const auto& s = getSpecs()[(size_t) i];
    if (s.unit == "ms" && i != pCSize && i != pVGlide)
        return v < 10.0f ? juce::String (v, 1) + " ms" : v < 1000.0f ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000.0f, v < 10000.0f ? 2 : 1) + " s";
    if (s.min == -100.0f && s.unit == "%" && v > 0.5f) return "+" + juce::String (juce::roundToInt (v)) + "%";
    if (i == pTune) return std::abs (v - std::round (v)) < 0.005f ? (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " st" : (v > 0 ? "+" : "") + juce::String (v, 2) + " st";
    return Block::formatValue (i, v);
}

void LayerBlock::randomise (juce::Random& rng, float amount)
{
    Block::randomise (rng, amount);
}

ModelVoice::Settings LayerBlock::modelSettings() const noexcept
{
    ModelVoice::Settings s;
    s.kind = getChoice (pKind); s.exciter = getChoice (pExciter);
    s.morph = get (pMorph) * 0.01f; s.size = get (pSize) * 0.01f; s.material = get (pMat) * 0.01f; s.stiff = get (pStiff) * 0.01f;
    s.ring = get (pRing); s.body = get (pBody) * 0.01f; s.force = get (pForce) * 0.01f; s.rough = get (pRough) * 0.01f; s.chaos = get (pChaos) * 0.01f;
    s.place = get (pPlace) * 0.01f; s.earL = get (pEarL) * 0.01f; s.earR = get (pEarR) * 0.01f;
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
    cloudL.assign ((size_t) (sr * 6.0), 0.0f);
    cloudR.assign (cloudL.size(), 0.0f);
    cloudAt = 0; quiet = 1 << 30; alive = 0;
    for (auto& g : grains) g.on = false;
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
        for (auto& p : e.ph) p = 0.5 + 0.5 * e.rnd();
        e.ph[0] = 0.0;
        for (int i = 0; i < 8; ++i) e.wander[(size_t) i] = e.wanderTo[(size_t) i] = e.rnd();
        e.pitchDrift = e.pitchTo = 0.6f * e.rnd(); e.cutDrift = 0;
        e.driftLeft = 0;
    }
    if (isModel()) e.model.start (440.0, v.velocity, fresh, e.seed);
}

void LayerBlock::beginChunk() noexcept
{
    ms = modelSettings();
    drive = nullptr;
    const int by = getChoice (pModBy);
    if (by > 0 && RigBuses::current != nullptr && by - 1 != slot.load (std::memory_order_relaxed))
    {
        auto& t = RigBuses::current->layers[(size_t) (by - 1)];
        drive = t.data(); driveLen = (int) t.size();
    }
    const float curve = get (pCurve) * 0.01f;
    for (auto& v : voices) v.amp.curve = curve;
}

void LayerBlock::renderVoice (Voice& v, int vi, float* l, float* r, int n) noexcept
{
    auto& e = lv[(size_t) vi];
    const float drift = get (pDrift) * 0.01f;
    if ((e.driftLeft -= n) <= 0) { e.driftLeft = (int) (sampleRate * (0.25 + 0.5 * std::abs (e.rnd()))); e.pitchTo = e.rnd(); for (auto& w : e.wanderTo) w = e.rnd(); }
    const float ease = (float) (1.0 - std::exp (-n / (0.5 * sampleRate)));
    e.pitchDrift += (e.pitchTo - e.pitchDrift) * ease;
    for (int i = 0; i < 8; ++i) e.wander[(size_t) i] += (e.wanderTo[(size_t) i] - e.wander[(size_t) i]) * ease;
    const double note = v.pitch + get (pTune) + bend + drift * drift * 0.7f * e.pitchDrift;
    const double hz = 440.0 * std::exp2 ((note - 69.0) / 12.0);
    if (v.amp.stage == keys::Env::Release && e.releasedAt < 0) { e.releasedAt = (float) e.t; e.model.stop(); }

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
        livePos.store (get (pMorph) * 0.01f, std::memory_order_relaxed);
    }
    else if (const auto* t = table.load())
    {
        const int u = juce::jlimit (1, 8, juce::roundToInt (get (pUni)));
        const float pos = pathAt (e.t), det = get (pDet) * 0.01f, spread = get (pSpread) * 0.01f;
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
                    y = t->read (p1 - std::floor (p1), pos, mip) * (1.0f - hf) + t->read (p2 - std::floor (p2), pos, mip) * hf;
                    y = y * 0.75f + 0.4f * t->read (p, pos, mip);
                }
                else y = t->read (p, pos, mip);
                if (foldMix > 0.0f) y += (std::sin (y * foldG * 1.4f) - y) * foldMix;
                l[i] += y * gl; r[i] += y * gr;
            }
        }
        livePos.store (pos, std::memory_order_relaxed);
    }
    if (const float nz = get (pNoise) * 0.01f; nz > 0.002f && ! isModel())
        for (int i = 0; i < n; ++i) { const float a = e.rnd(), b = e.rnd(); l[i] += a * nz * nz * 0.5f; r[i] += b * nz * nz * 0.5f; }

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

void LayerBlock::doCloud (float* l, float* r, int n) noexcept
{
    const float amt = get (pCloud) * 0.01f;
    const bool frozen = get (pFreeze) > 0.5f;
    const int size = (int) cloudL.size();
    if (size < 1000) return;
    if (amt < 0.004f && wetNow < 0.001f) { quiet = 1 << 30; wasFrozen = false; return; }
    float pk = 0;
    for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (l[i]), std::abs (r[i]));
    if (pk > 1.0e-4f) quiet = 0; else if (quiet < (1 << 29)) quiet += n;
    if (frozen && ! wasFrozen) frozenAt = cloudAt;
    wasFrozen = frozen;
    const bool any = anyActive();
    // frozen, it would sound for ever: it opens and closes with the notes
    const float to = any ? 1.0f : 0.0f;
    const float speed = any ? 0.004f : 1.0f - std::exp (-1.0f / juce::jmax (0.01f, get (pARel) * 0.001f * 0.3f * (float) sampleRate));
    const bool asleep = quiet > size && ! frozen;
    const float ms0 = get (pCSize), scatter = get (pCScatter) * 0.01f;
    const double step0 = std::exp2 (get (pCPitch) / 12.0);
    const double every = juce::jmax (40.0, ms0 * 0.001 * sampleRate / (5.0 + 5.0 * scatter));
    // a frozen cloud keeps the last second and a half; a living one the last few
    const double reach = (0.02 + scatter * (frozen ? 1.6 : 3.4)) * sampleRate;
    for (int i = 0; i < n; ++i)
    {
        if (! frozen)
        {
            cloudL[(size_t) cloudAt] = l[i]; cloudR[(size_t) cloudAt] = r[i];
            if (++cloudAt >= size) cloudAt = 0;
        }
        alive += (to - alive) * speed;
        wetNow += (amt - wetNow) * 0.0004f;
        if (! asleep && (untilGrain -= 1.0) <= 0.0)
        {
            untilGrain = every * (1.0 + 0.6 * scatter * (dice.nextDouble() * 2.0 - 1.0));
            for (auto& g : grains)
            {
                if (g.on) continue;
                g.on = true; g.age = 0;
                g.len = juce::jmax (64, (int) (ms0 * 0.001 * sampleRate * (1.0 + 0.5 * scatter * (dice.nextDouble() - 0.5))));
                const float odd = dice.nextFloat();
                g.step = step0 * (odd < 0.16f * scatter ? 2.0 : odd < 0.26f * scatter ? 0.5 : 1.0) * (1.0 + 0.004 * scatter * (dice.nextDouble() - 0.5));
                if (dice.nextFloat() < 0.4f * scatter) g.step = -g.step;
                double back = 32.0 + reach * dice.nextDouble();
                // never read past what has been written
                if (g.step > 0) back = juce::jmax (back, (g.step - (frozen ? 0.0 : 1.0)) * g.len + 32.0);
                else if (! frozen) back = juce::jmax (32.0, back);
                back = juce::jmin (back, (double) size - (double) g.len * 1.2 * (std::abs (g.step) + 1.0) - 64.0);
                g.at = (double) (frozen ? frozenAt : cloudAt) - juce::jmax (32.0, back);
                const float p = 0.5f + (dice.nextFloat() - 0.5f) * (0.3f + 0.7f * scatter);
                g.gl = std::sqrt (1.0f - p) * 0.62f; g.gr = std::sqrt (p) * 0.62f;
                break;
            }
        }
        float wl = 0, wr = 0;
        for (auto& g : grains)
        {
            if (! g.on) continue;
            const float x = (float) g.age / (float) g.len;
            const float w = 0.5f - 0.5f * std::cos (tau * x);
            double at = g.at; while (at < 0) at += size; while (at >= size) at -= size;
            const int a = (int) at, b = a + 1 < size ? a + 1 : 0;
            const float f = (float) (at - a);
            wl += w * g.gl * (cloudL[(size_t) a] + (cloudL[(size_t) b] - cloudL[(size_t) a]) * f);
            wr += w * g.gr * (cloudR[(size_t) a] + (cloudR[(size_t) b] - cloudR[(size_t) a]) * f);
            g.at = at + g.step;
            if (++g.age >= g.len) g.on = false;
        }
        const float wet = wetNow * (frozen ? alive : 1.0f), dry = 1.0f - 0.75f * wetNow * wetNow;
        l[i] = l[i] * dry + wl * wet; r[i] = r[i] * dry + wr * wet;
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
    // the pulse, on the song's beats
    const float depth = get (pPulse) * 0.01f;
    const double bpm = RigIo::bpm > 0.0 ? RigIo::bpm : (double) bpmIfFree.load (std::memory_order_relaxed);
    const double beats = pulseBeats (getChoice (pPulseRate)), perSample = bpm / 60.0 / sampleRate / beats;
    if (RigIo::ppq >= 0.0) pulsePos = (RigIo::ppq + RigIo::offset * bpm / 60.0 / sampleRate) / beats;
    if (depth > 0.004f)
        for (int i = 0; i < n; ++i)
        {
            pulsePos += perSample;
            const float x = (float) (pulsePos - std::floor (pulsePos));
            const float shape = (1.0f - x) * (1.0f - x) * 1.25f;
            const float want = 1.0f - depth * (1.0f - juce::jmin (1.0f, shape));
            pulseNow += (want - pulseNow) * (want > pulseNow ? 0.012f : 0.02f);
            l[i] *= pulseNow; r[i] *= pulseNow;
        }
    else { pulsePos += perSample * n; pulseNow = 1.0f; }

    doCloud (l, r, n);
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
