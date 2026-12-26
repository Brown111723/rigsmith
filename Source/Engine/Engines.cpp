#include "Engines.h"
#include "Dsp.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace rig
{
namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;
constexpr float pif = juce::MathConstants<float>::pi;

struct EngineInfo
{
    const char* name;
    const char* blurb;
    std::array<const char*, 8> labels;
    std::array<float, 8> stock;
    bool unison;
};

const EngineInfo engines[] {
    { "Virtual Analog", "Saw, square and triangle with sync, PWM, a sub and drift: the classic analogue voice",
      { "Shape", "Pulse Width", "Sub", "Sync", "Noise", "Drift", "Saturate", "Ring" }, { 0, 50, 0, 0, 0, 15, 0, 0 }, true },
    { "FM", "Four operators in eight algorithms, with feedback and a decaying index: bells, basses, metal, keys",
      { "Algorithm", "Ratio B", "Ratio C", "Ratio D", "Depth", "Feedback", "Index Decay", "Detune" }, { 0, 25, 15, 30, 35, 0, 40, 0 }, true },
    { "Phase Distortion", "Casio CZ-style: a sine bent into saws, pulses and resonant sweeps",
      { "Wave", "Distortion", "Resonance", "Line 2 Detune", "Line 2", "Ring", "Noise", "Sub" }, { 0, 60, 30, 10, 0, 0, 0, 0 }, true },
    { "Additive", "Up to 48 partials: tilt, odd / even, stretch into bells, combs and shimmer",
      { "Partials", "Tilt", "Odd / Even", "Stretch", "Comb", "Shimmer", "Spread", "Formant" }, { 60, 45, 50, 0, 0, 0, 40, 0 }, false },
    { "Wavefolder", "West Coast: a sine folded over itself, frequency-modulated, through a low-pass gate",
      { "Timbre", "Symmetry", "Mod Ratio", "Mod Index", "Gate", "Core", "Sub", "Noise" }, { 35, 50, 25, 0, 40, 0, 0, 0 }, true },
    { "String", "A waveguide string, plucked, struck or bowed: guitars, harps, sitars, bowed metal",
      { "Position", "Sustain", "Brightness", "Stiffness", "Body", "Bow", "Second String", "Excite" }, { 25, 70, 60, 0, 30, 0, 0, 30 }, false },
    { "Modal", "Tuned resonators struck by a mallet: bars, glass, bells, plates, gongs, skins",
      { "Material", "Decay", "Brightness", "Inharmonic", "Hardness", "Damping", "Position", "Spread" }, { 30, 50, 55, 0, 50, 40, 30, 30 }, false },
    { "Tube", "A blown waveguide: breathy flutes, overblown drones, growling horns",
      { "Breath", "Turbulence", "Reed", "Overblow", "Damping", "Vibrato", "Growl", "Brightness" }, { 60, 25, 30, 0, 40, 20, 0, 50 }, false },
    { "Formant", "Voices from a buzzing throat and vowel filters: choirs, chants, whispers",
      { "Vowel", "Throat", "Choir", "Breath", "Vibrato", "Vowel Motion", "Brightness", "Whisper" }, { 0, 50, 40, 15, 30, 0, 50, 0 }, false },
    { "Noise / Resonator", "Coloured noise ringing a bank of tuned resonators: wind, steam, metal air, ghosts",
      { "Colour", "Resonance", "Focus", "Stretch", "Crackle", "Grain", "Pitch Track", "Width" }, { 40, 60, 50, 0, 0, 0, 100, 50 }, false },
    { "Ring / AM", "A carrier times a modulator: ring, AM and feedback AM, clangorous and alien",
      { "Ratio", "Mod Shape", "Ring / AM", "Feedback", "Carrier Shape", "Beat", "Fold", "Sub" }, { 30, 0, 0, 0, 0, 0, 0, 0 }, true },
    { "Linear Arithmetic", "A sampled attack (a hit, a clang, a breath) on a synthesised sustain",
      { "Attack Sound", "Attack Level", "Attack Tracking", "Sustain Shape", "Sustain Level", "Crossfade", "Detune", "Noise" }, { 0, 70, 50, 20, 60, 30, 10, 0 }, true },
    { "Wave Terrain", "An orbit traced across a surface: shifting, alien, never-quite-repeating tones",
      { "Terrain", "Radius", "Centre X", "Centre Y", "Ellipse", "Orbit Drift", "Fold", "Rotation" }, { 0, 50, 50, 50, 0, 20, 0, 0 }, true },
    { "Scanned", "A ring of springs set moving by a hammer and read out at pitch: slowly morphing tones",
      { "Tension", "Damping", "Centering", "Hammer", "Re-strike", "Mass", "Nonlinear", "Scan Path" }, { 50, 30, 20, 40, 0, 0, 0, 0 }, false },
    { "Vector", "Four waves on a plane (sine, saw, square, digital), moved by X / Y and an orbit",
      { "X", "Y", "Orbit", "Orbit Rate", "Detune", "Digital", "Sub", "Noise" }, { 30, 30, 0, 20, 0, 40, 0, 0 }, true },
};
static_assert (sizeof (engines) / sizeof (engines[0]) == EngineBlock::numEngines);

// FM: the ratios a "Ratio" knob steps through
const float fmRatios[] { 0.5f, 1.0f, 1.414f, 2.0f, 2.5f, 2.76f, 3.0f, 3.5f, 4.0f, 5.0f, 5.4f, 6.0f, 7.0f, 8.0f, 9.0f, 11.0f, 13.0f };
float fmRatio (float pct) { return fmRatios[juce::jlimit (0, (int) std::size (fmRatios) - 1, (int) (pct * 0.01f * (float) std::size (fmRatios)))]; }

// modal materials: partial ratios and how each decays relative to the fundamental
struct Material { float ratio[12]; float decay[12]; };
const Material materials[] {
    { { 1, 2.756f, 5.404f, 8.933f, 13.34f, 18.64f, 24.81f, 31.87f, 39.81f, 48.6f, 58.3f, 68.9f }, { 1, .7f, .5f, .35f, .25f, .18f, .13f, .1f, .08f, .06f, .05f, .04f } },  // bar
    { { 1, 3.99f, 9.15f, 15.8f, 24.1f, 34.0f, 45.6f, 1.003f, 4.01f, 9.2f, 15.9f, 24.2f }, { 1, .6f, .35f, .2f, .12f, .08f, .05f, .9f, .55f, .3f, .18f, .1f } },            // marimba
    { { 1, 2.32f, 4.25f, 6.63f, 9.38f, 12.4f, 15.6f, 19.1f, 22.8f, 26.7f, 30.8f, 35.1f }, { 1, .95f, .9f, .85f, .8f, .75f, .7f, .65f, .6f, .55f, .5f, .45f } },        // glass
    { { .5f, 1, 1.2f, 1.5f, 2, 2.5f, 3, 4.2f, 5.4f, 6.8f, 8.1f, 9.7f }, { 1.4f, 1, .8f, .75f, .6f, .5f, .45f, .35f, .3f, .25f, .2f, .15f } },                     // bell
    { { 1, 1.59f, 2.14f, 2.3f, 2.65f, 2.92f, 3.16f, 3.5f, 3.6f, 4.07f, 4.15f, 4.6f }, { 1, .9f, .85f, .8f, .78f, .74f, .7f, .66f, .62f, .6f, .56f, .52f } },          // plate
    { { 1, 1.5f, 1.98f, 2.44f, 2.9f, 3.33f, 3.78f, 4.2f, 4.65f, 5.1f, 5.6f, 6.1f }, { 1.5f, 1.4f, 1.3f, 1.25f, 1.2f, 1.1f, 1, .95f, .9f, .85f, .8f, .75f } },            // gong
    { { 1, 1.59f, 2.14f, 2.65f, 3.16f, 3.65f, 4.06f, 4.6f, 5.13f, 5.4f, 5.93f, 6.2f }, { 1, .5f, .35f, .25f, .2f, .15f, .12f, .1f, .08f, .07f, .06f, .05f } },        // skin
    { { 1, 6.27f, 17.55f, 34.39f, 56.84f, 84.91f, 2.0f, 12.5f, 35.1f, 68.8f, 113.7f, 169.8f }, { 1, .3f, .12f, .06f, .03f, .02f, .5f, .15f, .06f, .03f, .015f, .01f } },  // tine
};
constexpr int numMaterials = (int) std::size (materials);

inline float blep (double t, double dt) noexcept
{
    if (t < dt) { const double x = t / dt; return (float) (x + x - x * x - 1.0); }
    if (t > 1.0 - dt) { const double x = (t - 1.0) / dt; return (float) (x * x + x + x + 1.0); }
    return 0.0f;
}
inline float sawBL (double p, double dt) noexcept { return (float) (2.0 * p - 1.0) - blep (p, dt); }
inline float squareBL (double p, double dt, double pw) noexcept
{
    double p2 = p + (1.0 - pw); if (p2 >= 1.0) p2 -= 1.0;
    return (p < pw ? 1.0f : -1.0f) + blep (p, dt) - blep (p2, dt);
}
inline double wrap (double p) noexcept { return p - std::floor (p); }
inline float fsin (double p) noexcept { return (float) std::sin (twoPi * p); }
inline float fold (float x) noexcept { return std::sin (x * pif * 0.5f); }
}

//==============================================================================
static std::vector<ParamSpec> engineSpecs()
{
    std::vector<ParamSpec> s;
    juce::StringArray names;
    for (auto& e : engines) names.add (e.name);
    s.push_back (Choice ("engine", "Engine", names, 0));
    for (int k = 0; k < 8; ++k)
        s.push_back (P ("e" + juce::String (k + 1), engines[0].labels[(size_t) k], 0.0f, 100.0f, engines[0].stock[(size_t) k], "%").rand (0.0f, 100.0f));
    s.push_back (P ("tune", "Tune", -36.0f, 36.0f, 0.0f, "st").dec (0).fixed());
    s.push_back (P ("fine", "Fine", -100.0f, 100.0f, 0.0f, "ct").dec (0).rand (-8.0f, 8.0f));
    s.push_back (P ("unison", "Unison", 1.0f, 7.0f, 1.0f).dec (0).rand (1.0f, 5.0f));
    s.push_back (P ("detune", "Detune", 0.0f, 100.0f, 20.0f, "%").rand (5.0f, 50.0f));
    s.push_back (P ("width", "Width", 0.0f, 100.0f, 50.0f, "%").rand (20.0f, 100.0f));
    s.push_back (P ("envmorph", "Env 2 > Knob 1", -100.0f, 100.0f, 0.0f, "%").rand (-40.0f, 60.0f));
    addNoteCommon (s);
    addNoteVoicing (s);
    return s;
}

EngineBlock::EngineBlock() : NoteBlock (NodeType::Engine, engineSpecs())
{
    pFilter = pFType; pCutoff = pCut; pRes = pReso; pDrive = pFDrive; pKeyTrack = pKey; pFilterEnv = pFEnv;
    pAttack = pAAtk; pDecay = pADec; pSustain = pASus; pRelease = pARel; pVel = pAVel;
    pModA = pMAtk; pModD = pMDec; pModS = pMSus; pModR = pMRel;
    pVoices = pVoiceCount; pMode = pVMode; pGlide = pGlideMs; pBend = pBendRange; pLevel = pOutLevel;
    groups = {
        { "ENGINE", { pEngine, pE1, pE2, pE3, pE4, pE5, pE6, pE7, pE8 } },
        { "PITCH / STACK", { pTune, pFine, pUnison, pDetune, pWidth, pEnvMorph } },
        { "FILTER", { pFType, pCut, pReso, pFDrive, pKey, pFEnv } },
        { "AMP", { pAAtk, pADec, pASus, pARel, pAVel } },
        { "ENV 2", { pMAtk, pMDec, pMSus, pMRel } },
        { "VOICE", { pVMode, pVoiceCount, pGlideMs, pBendRange, pOutLevel } } };
}

const juce::StringArray& EngineBlock::engineNames()
{
    static const juce::StringArray n = [] { juce::StringArray a; for (auto& e : engines) a.add (e.name); return a; }();
    return n;
}
juce::String EngineBlock::engineBlurb (int i) { return engines[juce::jlimit (0, numEngines - 1, i)].blurb; }
const std::array<const char*, 8>& EngineBlock::engineLabels (int i) { return engines[juce::jlimit (0, numEngines - 1, i)].labels; }
bool EngineBlock::engineHasUnison (int i) { return engines[juce::jlimit (0, numEngines - 1, i)].unison; }

juce::String EngineBlock::getParamName (int i) const
{
    if (i >= pE1 && i <= pE8) return engineLabels (getChoice (pEngine))[(size_t) (i - pE1)];
    if (i == pEnvMorph) return juce::String ("Env 2 > ") + engineLabels (getChoice (pEngine))[0];
    return Block::getParamName (i);
}

std::vector<int> EngineBlock::panelOrder() const
{
    std::vector<int> o;
    for (int i = 0; i < numParams(); ++i)
    {
        if ((i == pUnison || i == pDetune) && ! engineHasUnison (getChoice (pEngine))) continue;
        o.push_back (i);
    }
    return o;
}

juce::String EngineBlock::formatValue (int i, float v) const
{
    const int eng = getChoice (pEngine);
    if (eng == FM && i == pE1) return "Algorithm " + juce::String (juce::jlimit (1, 8, 1 + (int) (v * 0.08f)));
    if (eng == FM && i >= pE2 && i <= pE4) return juce::String (fmRatio (v), 2) + "x";
    if (eng == Modal && i == pE1)
    {
        static const char* mats[] { "Bar", "Marimba", "Glass", "Bell", "Plate", "Gong", "Skin", "Tine" };
        return mats[juce::jlimit (0, numMaterials - 1, (int) (v * 0.01f * numMaterials))];
    }
    if (eng == Formant && i == pE1)
    {
        static const char* vow[] { "A", "E", "I", "O", "U" };
        return vow[juce::jlimit (0, 4, (int) std::round (v * 0.04f))];
    }
    if (eng == LinearArithmetic && i == pE1)
    {
        const auto& a = attacks();
        return a.empty() ? juce::String ("-") : a[(size_t) juce::jlimit (0, (int) a.size() - 1, (int) (v * 0.01f * (float) a.size()))]->name;
    }
    if (eng == Additive && i == pE1) return juce::String (juce::jlimit (1, 48, 1 + (int) (v * 0.47f))) + " partials";
    return Block::formatValue (i, v);
}

void EngineBlock::onChoiceChanged (int param)
{
    // a new engine starts from its own settings for the eight knobs; the voice, filter and envelopes stay
    if (param == pEngine)
    {
        const auto& st = engines[(size_t) juce::jlimit (0, numEngines - 1, getChoice (pEngine))].stock;
        for (int k = 0; k < 8; ++k) set (pE1 + k, st[(size_t) k]);
    }
    Block::onChoiceChanged (param);
}

void EngineBlock::randomise (juce::Random& rng, float amount)
{
    // the dice keep the engine (rolling it is the browser's job, or a layer's own engine dice): its knobs, the
    // filter and envelopes move
    const int keep = getChoice (pEngine);
    Block::randomise (rng, amount);
    set (pEngine, (float) keep);
}

//==============================================================================
const std::vector<std::shared_ptr<const EngineBlock::Attack>>& EngineBlock::attacks()
{
    // the attacks Linear Arithmetic can start with, decoded from the banks once
    static const std::vector<std::shared_ptr<const Attack>> list = []
    {
        std::vector<std::shared_ptr<const Attack>> out;
        for (auto* ref : { "Designed/Anvil", "Designed/Impact", "Designed/Kalimba", "Designed/Glitch", "Designed/Metal Scrape",
                           "Designed/Steam Hiss", "Designed/Metal Chug", "Designed/Clean Guitar", "Percussion/Brake Drum",
                           "Scoring/Metal Pluck", "Mallets/Marimba", "Keys/Upright Piano", "Strings/Violins Pizzicato",
                           "Brass/Trumpet Staccato", "Percussion/Timpani", "Designed/Sub Drop" })
        {
            const auto* e = keys::findBank (ref);
            if (e == nullptr || ! e->sample) continue;
            juce::FlacAudioFormat flac;
            std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (e->data, e->size, false), true));
            if (r == nullptr) continue;
            auto a = std::make_shared<Attack>();
            a->name = juce::String (ref).fromFirstOccurrenceOf ("/", false, false);
            a->rate = r->sampleRate;
            a->root = e->root;
            const int len = (int) juce::jmin ((juce::int64) (r->sampleRate * 1.5), r->lengthInSamples);
            juce::AudioBuffer<float> buf (1, len);
            r->read (&buf, 0, len, 0, true, false);
            a->data.assign (buf.getReadPointer (0), buf.getReadPointer (0) + len);
            // fade the tail out (the sustain takes over)
            const int fadeLen = juce::jmin (len / 2, (int) (r->sampleRate * 0.3));
            for (int i = 0; i < fadeLen; ++i) a->data[(size_t) (len - 1 - i)] *= (float) i / (float) fadeLen;
            out.push_back (a);
        }
        return out;
    }();
    return list;
}

void EngineBlock::prepareImpl (double sr, int block)
{
    NoteBlock::prepareImpl (sr, block);
    attacks();   // decoded here, never on the audio thread
    for (auto& v : ev)
    {
        v.line.assign (8192, 0.0f);
        v.seed = (juce::uint32) juce::Random::getSystemRandom().nextInt();
    }
}

void EngineBlock::beginChunk() noexcept
{
    engineNow = getChoice (pEngine);
    for (int k = 0; k < 8; ++k) e[k] = get (pE1 + k) * 0.01f;
    tuneNow = get (pTune) + get (pFine) * 0.01f;
    uniNow = engineHasUnison (engineNow) ? get (pUnison) : 1.0f;
    detNow = get (pDetune) * 0.01f;
    widthNow = get (pWidth) * 0.01f;
    envMorphNow = get (pEnvMorph) * 0.01f;
    const auto& a = attacks();
    attackNow = a.empty() ? nullptr : a[(size_t) juce::jlimit (0, (int) a.size() - 1, (int) (e[0] * (float) a.size()))].get();
}

double EngineBlock::freqOf (const Voice& v) const noexcept
{
    return 440.0 * std::exp2 ((v.pitch + tuneNow + bend - 69.0) / 12.0);
}

void EngineBlock::startVoice (Voice& v, bool fresh) noexcept
{
    auto& x = ev[(size_t) (&v - voices.data())];
    if (! fresh) return;   // legato: the engine keeps going at the new pitch
    x.t = 0.0;
    x.excite = true;
    x.attackPos = 0.0;
    for (auto& p : x.ph) p = (double) (x.noise() * 0.5f + 0.5f);
    std::fill (std::begin (x.z), std::end (x.z), 0.0f);
    std::fill (std::begin (x.out), std::end (x.out), 0.0f);
    x.lp = x.lp2 = x.ap = x.dc = 0.0f;
    x.drift = x.driftTarget = 0.0f;
    std::fill (std::begin (x.my1), std::end (x.my1), 0.0f);
    std::fill (std::begin (x.my2), std::end (x.my2), 0.0f);
    std::fill (std::begin (x.pos), std::end (x.pos), 0.0f);
    std::fill (std::begin (x.vel), std::end (x.vel), 0.0f);
    x.partials = 0;
    x.modes = 0;
    for (auto& f : v.fl) f.reset();
    for (auto& f : v.fl2) f.reset();
}

//==============================================================================
void EngineBlock::renderVoice (Voice& v, int vi, float* l, float* r, int n) noexcept
{
    auto& x = ev[(size_t) vi];
    const double f = freqOf (v);
    const double sr = sampleRate;
    // Env 2 moves knob 1 (the engine's main colour)
    const float morph = juce::jlimit (0.0f, 1.0f, e[0] + envMorphNow * v.mod.level);
    const float vel = v.velocity;
    float k[8];
    std::copy (std::begin (e), std::end (e), k);
    k[0] = morph;
    // the voice's place in the stereo field (each note a little different when wide)
    const float pan = (x.noise() * 0.0f) + ((float) ((vi * 37) % 11) / 10.0f - 0.5f) * widthNow * 0.6f;
    const float gl = std::sqrt (0.5f - pan * 0.5f), gr = std::sqrt (0.5f + pan * 0.5f);
    auto emit = [&] (int i, float s) { l[i] += s * gl; r[i] += s * gr; };

    switch (engineNow)
    {
        case VirtualAnalog: case PhaseDistortion: case Wavefolder: case Ring: case WaveTerrain: case Vector: case LinearArithmetic:
            renderOsc (v, x, f, l, r, n);
            break;

        case FM:
        {
            const int alg = juce::jlimit (0, 7, (int) (k[0] * 8.0f));
            const double rB = fmRatio (k[1] * 100.0f), rC = fmRatio (k[2] * 100.0f), rD = fmRatio (k[3] * 100.0f);
            const float depth = k[4] * k[4] * 9.0f * (0.4f + 0.6f * vel), fb = k[5] * 1.2f;
            const float dt = (float) (1.0 / sr);
            const double det = 1.0 + k[7] * 0.004;
            for (int i = 0; i < n; ++i)
            {
                // the modulators' index dies away (bells, plucks) as Index Decay asks
                const float idx = depth * (1.0f - k[6] + k[6] * std::exp (-(float) x.t / (0.04f + 2.5f * (1.0f - k[6]) * (1.0f - k[6]))));
                x.t += dt;
                auto op = [&] (int o, double ratio, float pm) { x.ph[o] = wrap (x.ph[o] + f * ratio / sr); return (float) std::sin (twoPi * x.ph[o] + pm); };
                const float d = op (3, rD * det, fb * x.out[3]);
                x.out[3] = 0.5f * (x.out[3] + d);
                float s = 0.0f;
                switch (alg)
                {
                    case 0: { const float c = op (2, rC, idx * d); const float b = op (1, rB, idx * c); s = op (0, 1.0, idx * b); break; }
                    case 1: { const float c = op (2, rC, 0.0f); const float b = op (1, rB, idx * (c + d) * 0.7f); s = op (0, 1.0, idx * b); break; }
                    case 2: { const float c = op (2, rC, idx * d); const float b = op (1, rB, 0.0f); s = op (0, 1.0, idx * (b + c) * 0.7f); break; }
                    case 3: { const float c = op (2, rC, 0.0f); const float b = op (1, rB, 0.0f); s = op (0, 1.0, idx * (b + c + d) * 0.5f); break; }
                    case 4: { const float b = op (1, rB, 0.0f); const float c = op (2, rC, idx * d); s = (op (0, 1.0, idx * b) + c) * 0.6f; break; }
                    case 5: { s = (op (0, 1.0, idx * d) + op (1, rB, idx * d) + op (2, rC, idx * d)) * 0.4f; break; }
                    case 6: { const float b = op (1, rB, 0.0f); s = (op (0, 1.0, idx * b) + op (2, rC, 0.0f) * 0.5f + d * 0.3f) * 0.55f; break; }
                    default: { s = (op (0, 1.0, 0.0f) + op (1, rB, 0.0f) * 0.6f + op (2, rC, 0.0f) * 0.4f + d * 0.3f) * 0.45f; break; }
                }
                emit (i, s * 0.6f);
            }
            break;
        }

        case Additive:
        {
            const int want = juce::jlimit (1, 48, 1 + (int) (k[0] * 47.0f));
            // phasors set up (or re-tuned) once per chunk
            const float tilt = 0.3f + k[1] * 2.2f, oddEven = (k[2] - 0.5f) * 2.0f, stretch = k[3] * k[3] * 0.02f;
            const float comb = k[4], shimmer = k[5], spread = k[6], formant = k[7];
            float amps[48];
            float total = 0.0f;
            for (int p = 0; p < want; ++p)
            {
                const int h = p + 1;
                double fh = f * h * (1.0 + stretch * h * h);
                if (fh > sr * 0.45) { amps[p] = 0.0f; continue; }
                float a = 1.0f / std::pow ((float) h, tilt);
                if (h > 1) a *= (h % 2 == 1) ? (1.0f + juce::jmin (0.0f, oddEven)) : (1.0f - juce::jmax (0.0f, oddEven));
                if (comb > 0.01f) a *= 0.5f + 0.5f * std::cos ((float) h * comb * 2.5f + (float) x.t * 0.7f);
                if (formant > 0.01f) { const float fc = 300.0f + formant * 3000.0f; a *= 1.0f + 3.0f * std::exp (-std::pow (std::log ((float) fh / fc), 2.0f) * 4.0f); }
                if (shimmer > 0.01f) a *= 1.0f - shimmer * 0.5f * (0.5f + 0.5f * x.noise());
                amps[p] = a;
                total += a;
                const double w = twoPi * fh / sr;
                x.cr[p] = (float) std::cos (w);
                x.ci[p] = (float) std::sin (w);
                if (p >= x.partials) { x.re[p] = std::cos ((float) (p * 1.7)); x.im[p] = std::sin ((float) (p * 1.7)); }
            }
            x.partials = want;
            const float norm = total > 0.0f ? 0.6f / std::sqrt (total * 0.7f + 0.3f) : 0.0f;
            for (int p = 0; p < want; ++p)
            {
                // keep the phasors on the unit circle
                const float m = 1.0f / std::sqrt (x.re[p] * x.re[p] + x.im[p] * x.im[p] + 1.0e-12f);
                x.re[p] *= m; x.im[p] *= m;
            }
            for (int i = 0; i < n; ++i)
            {
                float sl = 0.0f, sr2 = 0.0f;
                for (int p = 0; p < want; ++p)
                {
                    const float re = x.re[p] * x.cr[p] - x.im[p] * x.ci[p];
                    x.im[p] = x.re[p] * x.ci[p] + x.im[p] * x.cr[p];
                    x.re[p] = re;
                    const float s = x.im[p] * amps[p];
                    const float side = (p % 2 == 0 ? 1.0f : -1.0f) * spread * 0.7f;
                    sl += s * (1.0f - side); sr2 += s * (1.0f + side);
                }
                l[i] += sl * norm * gl * 1.4f; r[i] += sr2 * norm * gr * 1.4f;
            }
            x.t += n / sr;
            break;
        }

        case String:
        {
            // a waveguide: the excitation (a burst shaped by Position and Brightness) circulating through a loss
            // filter and a dispersion all-pass; Bow keeps feeding it
            const double len = juce::jlimit (4.0, 8000.0, sr / f - 0.5 - k[3] * 1.5);
            const float sustain = 0.9f + 0.0995f * std::pow (k[1], 0.4f);
            const float bright = 0.2f + k[2] * 0.79f;
            const float apc = -k[3] * 0.7f;
            if (x.excite)
            {
                x.excite = false;
                const int L = (int) len;
                const int posTap = juce::jmax (1, (int) (L * (0.05f + k[0] * 0.45f)));
                float lp = 0.0f;
                for (int i = 0; i < L; ++i)
                {
                    float s = x.noise() * (1.0f - k[7]) + (i < L / 8 ? 1.0f : 0.0f) * k[7] * 2.0f;
                    lp += (0.15f + bright * 0.8f) * (s - lp);
                    x.line[(size_t) ((x.at - L + i) & 8191)] = lp * (0.5f + 0.5f * vel);
                }
                for (int i = 0; i < L; ++i)   // the pluck position: a comb on the excitation
                    x.line[(size_t) ((x.at - L + i) & 8191)] -= x.line[(size_t) ((x.at - L + (i + posTap) % L) & 8191)] * 0.5f;
            }
            const double len2 = len * (1.0 + k[6] * 0.006);
            for (int i = 0; i < n; ++i)
            {
                auto read = [&] (double d) { const double rp = (double) x.at - d; const int i0 = (int) std::floor (rp); const float fr = (float) (rp - i0);
                                             const float a = x.line[(size_t) (i0 & 8191)], b = x.line[(size_t) ((i0 + 1) & 8191)]; return a + (b - a) * fr; };
                float y = read (len);
                if (k[6] > 0.01f) y = 0.65f * y + 0.35f * read (len2);
                x.lp += bright * (y - x.lp);
                float s = x.lp * sustain;
                const float a = apc * s + x.ap; x.ap = s - apc * a; s = a;   // stiffness
                if (k[5] > 0.01f) s += x.noise() * k[5] * 0.012f * (1.0f + std::sin ((float) x.t * 31.0f) * 0.2f);
                x.line[(size_t) (x.at & 8191)] = s;
                x.at = (x.at + 1) & 8191;
                x.t += 1.0 / sr;
                // a body: two resonances under the string
                float out = y;
                if (k[4] > 0.01f)
                {
                    x.z[0] += 0.02f * (y - x.z[0]);
                    x.z[1] += 0.002f * (y - x.z[1]);
                    out += k[4] * (x.z[0] * 3.0f + x.z[1] * 5.0f);
                }
                emit (i, out * 0.9f);
            }
            break;
        }

        case Modal:
        {
            const float mat = k[0] * (float) (numMaterials - 1);
            const int m0 = (int) mat, m1 = juce::jmin (numMaterials - 1, m0 + 1);
            const float mf = mat - (float) m0;
            const float decay = 0.05f + k[1] * k[1] * 9.0f;
            const float bright = k[2], inh = k[3] * 0.25f, hard = k[4], damp = k[5], posn = 0.05f + k[6] * 0.9f;
            if (x.excite || x.modes == 0)
            {
                x.modes = 12;
                for (int p = 0; p < 12; ++p)
                {
                    const float ratio = materials[m0].ratio[p] * (1.0f - mf) + materials[m1].ratio[p] * mf;
                    const float dec = materials[m0].decay[p] * (1.0f - mf) + materials[m1].decay[p] * mf;
                    const double fm = f * ratio * (1.0 + inh * p * 0.08);
                    if (fm > sr * 0.45) { x.mg[p] = 0.0f; x.mc[p] = 0.0f; x.mr[p] = 0.0f; continue; }
                    const float t60 = decay * dec * std::pow (1.0f - damp * 0.95f, (float) p * 0.5f);
                    x.mr[p] = std::exp (-6.9f / (t60 * (float) sr));
                    x.mc[p] = 2.0f * x.mr[p] * (float) std::cos (twoPi * fm / sr);
                    x.mg[p] = std::abs (std::sin ((float) (p + 1) * pif * posn)) * std::pow (0.35f + bright * 0.65f, (float) p) * (1.0f - x.mr[p]) * 3.0f;
                }
            }
            for (int i = 0; i < n; ++i)
            {
                float exc = 0.0f;
                if (x.excite)
                {
                    // the mallet: a short pulse, sharper as Hardness rises
                    const int width = juce::jmax (1, (int) ((1.0f - hard) * 0.004f * (float) sr));
                    x.z[0] = (float) width;
                    x.excite = false;
                }
                if (x.z[0] > 0.0f) { exc = (0.5f + 0.5f * vel) * (1.0f + x.noise() * hard * 0.5f) / std::sqrt (juce::jmax (1.0f, x.z[0] * 0.1f)); x.z[0] -= 1.0f; }
                float s = 0.0f, side = 0.0f;
                for (int p = 0; p < x.modes; ++p)
                {
                    const float y = x.mc[p] * x.my1[p] - x.mr[p] * x.mr[p] * x.my2[p] + exc * x.mg[p];
                    x.my2[p] = x.my1[p]; x.my1[p] = y;
                    s += y;
                    side += (p % 2 == 0 ? y : -y);
                }
                const float sp = k[7] * 0.5f;
                l[i] += (s + side * sp) * gl * 2.5f; r[i] += (s - side * sp) * gr * 2.5f;
            }
            break;
        }

        case Tube:
        {
            // breath through a jet into a bore (a waveguide half the period long)
            const double bore = juce::jlimit (4.0, 8000.0, sr / f * (k[3] > 0.5f ? 0.5 : 1.0));
            const float breath = 0.3f + k[0] * 0.9f, turb = k[1] * 0.3f, reed = k[2], damp = 0.2f + (1.0f - k[4]) * 0.7f;
            const float vib = k[5] * 0.03f, growl = k[6], bright = 0.1f + k[7] * 0.85f;
            for (int i = 0; i < n; ++i)
            {
                x.t += 1.0 / sr;
                const float vibr = 1.0f + vib * std::sin ((float) x.t * 32.0f * juce::jmin (1.0f, (float) x.t * 2.0f));
                const float pres = breath * juce::jmin (1.0f, (float) x.t * 30.0f) * vibr * (1.0f + turb * x.noise())
                                   * (1.0f + growl * 0.5f * std::sin ((float) (twoPi * f * 0.5 * x.t)));
                const double d = bore;
                const double rp = (double) x.at - d;
                const int i0 = (int) std::floor (rp);
                const float fr = (float) (rp - i0);
                const float b = x.line[(size_t) (i0 & 8191)] + (x.line[(size_t) ((i0 + 1) & 8191)] - x.line[(size_t) (i0 & 8191)]) * fr;
                const float jet = pres - 0.5f * b;
                const float nl = reed > 0.5f ? juce::jlimit (-1.0f, 1.0f, jet * (1.0f + reed * 3.0f)) : jet - jet * jet * jet * (0.5f + reed);
                x.lp += damp * ((nl + 0.45f * b) - x.lp);
                x.dc += 0.002f * (x.lp - x.dc);
                x.line[(size_t) (x.at & 8191)] = juce::jlimit (-1.5f, 1.5f, x.lp - x.dc);
                x.at = (x.at + 1) & 8191;
                x.lp2 += bright * (b - x.lp2);
                emit (i, x.lp2 * 2.8f);
            }
            break;
        }

        case Formant:
        {
            // a buzzing throat (and breath) into four formant filters, the vowel moved by knob 1 and Vowel Motion
            static const float vowels[5][4] { { 800, 1150, 2900, 3900 }, { 400, 1600, 2700, 3300 }, { 300, 2300, 3000, 3700 },
                                              { 450, 800, 2830, 3800 }, { 325, 700, 2530, 3500 } };
            static const float gains[4] { 1.0f, 0.5f, 0.25f, 0.12f };
            const float shift = 0.7f + k[1] * 0.6f, breath = k[3], whisper = k[7];
            const float vib = k[4] * 0.012f, motion = k[5], bw = 0.06f + (1.0f - k[6]) * 0.12f;
            const int choir = 1 + (int) (k[2] * 3.0f);
            float vw = k[0] * 4.0f + motion * 2.0f * std::sin ((float) x.t * (0.3f + motion * 1.5f));
            vw = juce::jlimit (0.0f, 4.0f, vw);
            const int a = (int) vw, b = juce::jmin (4, a + 1);
            const float t = vw - (float) a;
            float fq[4], gc[4];
            for (int q = 0; q < 4; ++q)
            {
                fq[q] = (vowels[a][q] * (1.0f - t) + vowels[b][q] * t) * shift;
                gc[q] = (float) std::tan (juce::MathConstants<double>::pi * juce::jmin ((double) fq[q], sr * 0.45) / sr);
            }
            for (int i = 0; i < n; ++i)
            {
                x.t += 1.0 / sr;
                float src = 0.0f;
                for (int c = 0; c < choir; ++c)
                {
                    const double fc = f * (1.0 + vib * std::sin ((float) x.t * (31.0f + (float) c * 3.7f) + (float) c) + (double) c * 0.0045 * (c % 2 ? 1 : -1));
                    x.ph[c] = wrap (x.ph[c] + fc / sr);
                    src += (sawBL (x.ph[c], fc / sr)) / (float) choir;
                }
                x.lp += 0.3f * (src - x.lp);   // a softer glottis
                const float exc = x.lp * (1.0f - whisper) + x.noise() * (breath * 0.3f + whisper * 0.8f);
                float s = 0.0f;
                for (int q = 0; q < 4; ++q)
                {
                    // a band-pass state-variable filter per formant (state in z)
                    float& s1 = x.z[q * 2]; float& s2 = x.z[q * 2 + 1];
                    const float g = gc[q], kq = bw * 4.0f;
                    const float hp = (exc - (kq + g) * s1 - s2) / (1.0f + g * (kq + g));
                    const float bp = g * hp + s1; s1 = g * hp + bp;
                    const float lp = g * bp + s2; s2 = g * bp + lp;
                    s += bp * gains[q];
                }
                emit (i, s * 1.6f);
            }
            break;
        }

        case Noise:
        {
            // coloured noise ringing six resonators (at the note's harmonics when tracking, else a fixed chord)
            const float colour = k[0], mix = k[1], q = 0.002f + (1.0f - k[2]) * 0.05f, stretch = k[3] * 0.3f;
            const float crackle = k[4], grain = k[5], track = k[6], wid = k[7];
            const double base = f * track + 220.0 * (1.0 - track);
            float rc[6], rcos[6], rg[6];
            for (int p = 0; p < 6; ++p)
            {
                const double fp = juce::jmin (sr * 0.45, base * (p + 1) * (1.0 + stretch * p));
                rc[p] = 1.0f - q * (float) (p + 1) * 0.5f;
                rcos[p] = 2.0f * rc[p] * (float) std::cos (twoPi * fp / sr);
                rg[p] = (1.0f - rc[p]) * 2.0f * (float) std::sin (twoPi * fp / sr) + 1.0e-4f;   // unity at the peak
            }
            for (int i = 0; i < n; ++i)
            {
                float w = x.noise();
                // white -> pink -> brown
                x.lp += (0.02f + (1.0f - colour) * 0.9f) * (w - x.lp);
                float nz = x.lp * (1.0f + colour * 3.0f);
                if (crackle > 0.01f && (x.noise() * 0.5f + 0.5f) < crackle * 0.004f) nz += x.noise() * 6.0f * crackle;
                if (grain > 0.01f) { x.t += 1.0 / sr; nz *= (std::sin ((float) x.t * (6.0f + grain * 60.0f)) > 0.3f - grain * 0.6f) ? 1.0f : 0.15f; }
                float rs = 0.0f, side = 0.0f;
                for (int p = 0; p < 6; ++p)
                {
                    const float y = rcos[p] * x.z[p * 2] - rc[p] * rc[p] * x.z[p * 2 + 1] + nz * rg[p];
                    x.z[p * 2 + 1] = x.z[p * 2]; x.z[p * 2] = y;
                    rs += y / (float) (p + 1);
                    side += (p % 2 ? -y : y) / (float) (p + 1);
                }
                const float s = nz * 0.25f * (1.0f - mix) + rs * mix * 1.5f;
                l[i] += (s + side * wid * 0.4f) * gl; r[i] += (s - side * wid * 0.4f) * gr;
            }
            break;
        }

        case Scanned:
        {
            // a ring of 32 masses on springs, moved a little every 8 samples; the sound is the ring read out at pitch
            const float tension = 0.02f + k[0] * 0.25f, dampS = 0.0005f + k[1] * 0.02f, centre = k[2] * 0.02f;
            const float hammer = 0.05f + k[3] * 0.45f, restrike = k[4], massVar = k[5], nonlin = k[6];
            const bool skip = k[7] > 0.5f;
            if (x.excite)
            {
                x.excite = false;
                for (int m = 0; m < 32; ++m)
                {
                    const float d = std::abs ((float) m / 32.0f - 0.5f) / hammer;
                    x.pos[m] += (d < 1.0f ? (1.0f - d * d) : 0.0f) * (0.5f + 0.5f * vel);
                }
            }
            for (int i = 0; i < n; ++i)
            {
                if ((x.at++ & 7) == 0)
                {
                    float acc[32];
                    for (int m = 0; m < 32; ++m)
                    {
                        const float lft = x.pos[(m + 31) & 31], rgt = x.pos[(m + 1) & 31];
                        float force = tension * (lft + rgt - 2.0f * x.pos[m]) - centre * x.pos[m];
                        if (nonlin > 0.01f) force -= nonlin * 0.2f * x.pos[m] * x.pos[m] * x.pos[m];
                        acc[m] = force / (1.0f + massVar * (float) (m % 5) * 0.4f);
                    }
                    for (int m = 0; m < 32; ++m)
                    {
                        x.vel[m] = (x.vel[m] + acc[m]) * (1.0f - dampS);
                        x.pos[m] += x.vel[m];
                    }
                    if (restrike > 0.01f) x.pos[(int) ((x.noise() * 0.5f + 0.5f) * 31.0f)] += x.noise() * restrike * 0.02f;
                }
                x.ph[0] = wrap (x.ph[0] + f / sr);
                double sp = x.ph[0] * 32.0;
                if (skip) sp = wrap (x.ph[0] * 2.0) * 32.0;   // a figure-eight path (an octave up, hollow)
                const int m0 = (int) sp & 31, m1 = (m0 + 1) & 31;
                const float fr = (float) (sp - std::floor (sp));
                const float s = x.pos[m0] + (x.pos[m1] - x.pos[m0]) * fr;
                x.dc += 0.001f * (s - x.dc);
                emit (i, (s - x.dc) * 2.0f);
            }
            break;
        }
        default: break;
    }
}

//==============================================================================
// the oscillator engines, which stack unison voices
void EngineBlock::renderOsc (Voice& v, EVoice& x, double f, float* l, float* r, int n) noexcept
{
    const double sr = sampleRate;
    const int uni = juce::jlimit (1, 7, (int) std::round (uniNow));
    const float morph = juce::jlimit (0.0f, 1.0f, e[0] + envMorphNow * v.mod.level);
    float k[8];
    std::copy (std::begin (e), std::end (e), k);
    k[0] = morph;
    const float uniNorm = 1.0f / std::sqrt ((float) uni);
    // drift: a slow random walk per voice (Virtual Analog)
    if (engineNow == VirtualAnalog && k[5] > 0.01f)
    {
        if ((x.noise() * 0.5f + 0.5f) < 0.02f) x.driftTarget = x.noise() * k[5] * 0.15f;
        x.drift += 0.05f * (x.driftTarget - x.drift);
    }
    for (int u = 0; u < uni; ++u)
    {
        const float spreadU = uni > 1 ? ((float) u / (float) (uni - 1) - 0.5f) : 0.0f;
        const double fu = f * std::exp2 ((spreadU * detNow * 0.5 + (engineNow == VirtualAnalog ? x.drift : 0.0f)) / 12.0);
        const double dt = fu / sr;
        const float pan = spreadU * widthNow * 1.6f;
        const float gl = std::sqrt (juce::jlimit (0.0f, 1.0f, 0.5f - pan * 0.5f)) * uniNorm;
        const float gr = std::sqrt (juce::jlimit (0.0f, 1.0f, 0.5f + pan * 0.5f)) * uniNorm;
        double& ph = x.ph[u];
        for (int i = 0; i < n; ++i)
        {
            ph += dt;
            const bool wrapped = ph >= 1.0;
            if (wrapped) ph -= 1.0;
            float s = 0.0f;
            switch (engineNow)
            {
                case VirtualAnalog:
                {
                    // shape: saw (0) -> square (0.5) -> triangle (1); sync: a slave at a higher ratio reset by the master
                    const double pw = 0.5 + k[1] * 0.0 + (k[1] - 0.5) * 0.9;
                    double sp = ph;
                    double sdt = dt;
                    if (k[3] > 0.01f)
                    {
                        const double ratio = 1.0 + k[3] * 4.0;
                        sp = wrap (ph * ratio);
                        sdt = dt * ratio;
                    }
                    const float saw = sawBL (sp, sdt), sq = squareBL (sp, sdt, juce::jlimit (0.05, 0.95, pw));
                    const float tri = 1.0f - 4.0f * std::abs ((float) sp - 0.5f);
                    s = k[0] < 0.5f ? saw + (sq - saw) * (k[0] * 2.0f) : sq + (tri - sq) * ((k[0] - 0.5f) * 2.0f);
                    if (u == 0 && k[2] > 0.01f) { x.ph[7] = wrap (x.ph[7] + dt * 0.5); s += k[2] * squareBL (x.ph[7], dt * 0.5, 0.5) * 0.7f; }
                    if (k[4] > 0.01f) s += x.noise() * k[4] * 0.5f;
                    if (k[7] > 0.01f) s *= 1.0f - k[7] + k[7] * fsin (wrap (ph * 2.0 + 0.25)) * 1.5f;
                    if (k[6] > 0.01f) s = std::tanh (s * (1.0f + k[6] * 5.0f)) / std::tanh (1.0f + k[6] * 5.0f);
                    break;
                }
                case PhaseDistortion:
                {
                    // the CZ's trick: a cosine read through a bent phase
                    const float wsel = k[0] * 5.0f;
                    const float d = 0.5f - 0.49f * k[1];
                    const float p = (float) ph;
                    auto bent = [d] (float q) { return q < d ? 0.5f * q / d : 0.5f + 0.5f * (q - d) / (1.0f - d); };
                    float w[6];
                    w[0] = -std::cos (2.0f * pif * bent (p));                                            // saw
                    { const float q = p < 0.5f ? bent (p * 2.0f) * 0.5f : 0.5f + bent ((p - 0.5f) * 2.0f) * 0.5f; w[1] = -std::cos (2.0f * pif * q); }   // square
                    w[2] = p < 1.0f - k[1] * 0.9f ? -std::cos (2.0f * pif * p / juce::jmax (0.1f, 1.0f - k[1] * 0.9f)) : -1.0f;   // pulse
                    { const float reso = 1.0f + k[2] * 14.0f; w[3] = (1.0f - p) * -std::cos (2.0f * pif * p * reso) * 1.2f; }          // resonant saw
                    { const float reso = 1.0f + k[2] * 14.0f; const float win = 1.0f - std::abs (p * 2.0f - 1.0f); w[4] = win * -std::cos (2.0f * pif * p * reso) * 1.3f; }   // resonant triangle
                    { const float reso = 1.0f + k[2] * 14.0f; const float win = juce::jmin (1.0f, (1.0f - p) * 4.0f); w[5] = win * -std::cos (2.0f * pif * p * reso); }    // resonant trapezoid
                    const int a = juce::jmin (4, (int) wsel); const float t = wsel - (float) a;
                    s = w[a] * (1.0f - t) + w[a + 1] * t;
                    if (k[4] > 0.01f)
                    {
                        // line 2: the same wave detuned, mixed or ring-modulated
                        x.ph[6] = wrap (x.ph[6] + dt * (1.0 + k[3] * 0.02));
                        const float l2 = -std::cos (2.0f * pif * bent ((float) x.ph[6]));
                        s = s * (1.0f - k[4] * 0.5f) + l2 * k[4] * 0.5f;
                        if (k[5] > 0.01f) s = s * (1.0f - k[5]) + s * l2 * k[5] * 1.5f;
                    }
                    if (k[6] > 0.01f) s += x.noise() * k[6] * 0.4f;
                    if (u == 0 && k[7] > 0.01f) { x.ph[7] = wrap (x.ph[7] + dt * 0.5); s += k[7] * fsin (x.ph[7]) * 0.7f; }
                    break;
                }
                case Wavefolder:
                {
                    // a sine (or triangle) core, frequency-modulated, folded; then the low-pass gate
                    const double mr = 0.5 + k[2] * 7.5;
                    x.ph[6] = wrap (x.ph[6] + dt * mr);
                    const float fm = std::sin ((float) (twoPi * x.ph[6])) * k[3] * k[3] * 4.0f;
                    const float core = (1.0f - k[5]) * std::sin ((float) (twoPi * ph) + fm) + k[5] * (1.0f - 4.0f * std::abs (std::fmod ((float) ph + fm * 0.159f + 10.0f, 1.0f) - 0.5f));
                    const float g = 1.0f + k[0] * 9.0f;
                    s = fold (fold (core * g + (k[1] - 0.5f) * 2.0f));
                    if (u == 0 && k[6] > 0.01f) { x.ph[7] = wrap (x.ph[7] + dt * 0.5); s += k[6] * fsin (x.ph[7]) * 0.6f; }
                    if (k[7] > 0.01f) s += x.noise() * k[7] * 0.3f;
                    if (u == 0 && k[4] > 0.01f)
                    {
                        // the vactrol: a low pass that opens with the note's level and closes as it dies
                        const float lev = v.amp.level;
                        const float cut = 1.0f - std::exp (-2.0f * pif * (80.0f + 12000.0f * lev * lev) / (float) sr);
                        x.lp2 += cut * (s - x.lp2);
                        s = s * (1.0f - k[4]) + x.lp2 * k[4];
                    }
                    break;
                }
                case Ring:
                {
                    const double ratio = 0.25 + k[0] * 7.75;
                    x.ph[6 + (u & 1)] = wrap (x.ph[6 + (u & 1)] + dt * ratio * (1.0 + k[5] * 0.01));
                    const double mp = x.ph[6 + (u & 1)];
                    const float mod = (1.0f - k[1]) * std::sin ((float) (twoPi * mp) + x.out[0] * k[3] * 3.0f) + k[1] * (2.0f * (float) mp - 1.0f);
                    const float car = (1.0f - k[4]) * std::sin ((float) (twoPi * ph)) + k[4] * sawBL (ph, dt);
                    const float ringv = car * mod, am = car * (0.5f + 0.5f * mod);
                    s = ringv * (1.0f - k[2]) + am * k[2];
                    x.out[0] = s;
                    if (k[6] > 0.01f) s = fold (s * (1.0f + k[6] * 6.0f));
                    if (u == 0 && k[7] > 0.01f) { x.ph[5] = wrap (x.ph[5] + dt * 0.5); s += k[7] * fsin (x.ph[5]) * 0.6f; }
                    break;
                }
                case WaveTerrain:
                {
                    const float rad = 0.1f + k[1] * 0.9f, ell = 1.0f + k[4] * 2.0f;
                    const float drift = (float) x.t * (0.05f + k[5] * 0.6f);
                    const float cx = (k[2] - 0.5f) * 2.0f + std::sin (drift) * k[5] * 0.5f, cy = (k[3] - 0.5f) * 2.0f + std::cos (drift * 0.7f) * k[5] * 0.5f;
                    const float rot = (float) x.t * k[7] * 2.0f;
                    const float a = (float) (twoPi * ph);
                    float px = std::cos (a) * rad, py = std::sin (a * ell) * rad;
                    const float qx = px * std::cos (rot) - py * std::sin (rot), qy = px * std::sin (rot) + py * std::cos (rot);
                    px = qx + cx; py = qy + cy;
                    const int terr = juce::jlimit (0, 3, (int) (k[0] * 4.0f));
                    switch (terr)
                    {
                        case 0: s = std::sin (px * 3.0f) * std::cos (py * 2.0f); break;
                        case 1: s = (px * px - py * py) * 0.6f; break;
                        case 2: s = std::sin (px * py * 5.0f); break;
                        default: s = std::sin (std::sqrt (px * px + py * py) * 8.0f) * std::cos (px * 2.0f); break;
                    }
                    if (k[6] > 0.01f) s = fold (s * (1.0f + k[6] * 6.0f));
                    break;
                }
                case Vector:
                {
                    const float orb = k[2] * 0.5f;
                    const float ang = (float) x.t * (0.1f + k[3] * 4.0f);
                    const float X = juce::jlimit (0.0f, 1.0f, k[0] + std::cos (ang) * orb), Y = juce::jlimit (0.0f, 1.0f, k[1] + std::sin (ang) * orb);
                    const double pu = wrap (ph + k[4] * 0.0);
                    const float wa = fsin (pu), wb = sawBL (pu, dt), wc = squareBL (pu, dt, 0.5);
                    const float wd = std::sin ((float) (twoPi * pu) + std::sin ((float) (twoPi * pu * 3.0)) * (1.0f + k[5] * 4.0f));
                    s = (wa * (1.0f - X) + wb * X) * (1.0f - Y) + (wc * (1.0f - X) + wd * X) * Y;
                    if (u == 0 && k[6] > 0.01f) { x.ph[7] = wrap (x.ph[7] + dt * 0.5); s += k[6] * fsin (x.ph[7]) * 0.6f; }
                    if (k[7] > 0.01f) s += x.noise() * k[7] * 0.4f;
                    break;
                }
                case LinearArithmetic:
                {
                    // the sustain: a saw-to-square shape that takes over from the attack sample
                    const float shape = k[3];
                    const float saw = sawBL (ph, dt), sq = squareBL (ph, dt, 0.5);
                    const float tone = saw + (sq - saw) * shape;
                    const float fadeIn = juce::jmin (1.0f, (float) x.t / (0.02f + k[5] * 0.6f));
                    s = tone * k[4] * fadeIn;
                    if (u == 0 && attackNow != nullptr && ! attackNow->data.empty())
                    {
                        const auto& d = attackNow->data;
                        // the attack plays at its own pitch, or follows the keys (Attack Tracking)
                        const double ratio = std::exp2 (k[2] * (v.pitch - attackNow->root) / 12.0) * attackNow->rate / sr;
                        if (x.attackPos < (double) d.size() - 1)
                        {
                            const int i0 = (int) x.attackPos; const float fr = (float) (x.attackPos - i0);
                            s += (d[(size_t) i0] + (d[(size_t) i0 + 1] - d[(size_t) i0]) * fr) * k[1] * 1.5f;
                            x.attackPos += ratio;
                        }
                    }
                    if (k[7] > 0.01f) s += x.noise() * k[7] * 0.3f;
                    break;
                }
                default: break;
            }
            l[i] += s * gl * 0.7f;
            r[i] += s * gr * 0.7f;
        }
    }
    x.t += n / sr;
}

} // namespace rig
