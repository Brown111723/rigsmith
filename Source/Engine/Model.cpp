#include "Model.h"
#include <juce_dsp/juce_dsp.h>
#if JUCE_INTEL
 #include <xmmintrin.h>
#endif

namespace rig
{
namespace
{
constexpr float pi = juce::MathConstants<float>::pi, tau = juce::MathConstants<float>::twoPi;
inline float mix (float a, float b, float x) noexcept { return a + (b - a) * x; }
inline float clip01 (float x) noexcept { return juce::jlimit (0.0f, 1.0f, x); }
inline float soft (float x) noexcept { return x / std::sqrt (1.0f + x * x); }

/** Materials along the knob: how long it rings (against steel) and how fast the highs die. */
struct Mat { const char* name; float ring, damp, bright; };
const Mat mats[] { { "Flesh", 0.03f, 2.6f, 0.25f }, { "Wood", 0.10f, 1.7f, 0.45f }, { "Bone", 0.20f, 1.1f, 0.65f }, { "Stone", 0.34f, 0.8f, 0.7f },
                   { "Glass", 0.62f, 0.42f, 0.95f }, { "Bronze", 0.95f, 0.34f, 0.8f }, { "Steel", 1.0f, 0.22f, 1.0f }, { "Void", 1.7f, 0.03f, 1.1f } };
constexpr int numMats = 8;

Mat material (float x) noexcept
{
    const float p = clip01 (x) * (numMats - 1);
    const int i = juce::jmin ((int) p, numMats - 2);
    const float f = p - (float) i;
    const auto& a = mats[i]; const auto& b = mats[i + 1];
    return { a.name, std::exp (mix (std::log (a.ring), std::log (b.ring), f)), std::exp (mix (std::log (a.damp), std::log (b.damp), f)), mix (a.bright, b.bright, f) };
}

/** The modes of the twelve objects, as ratios to their lowest. */
struct Tables
{
    float r[ModelVoice::numKinds][2][ModelVoice::maxModes];
    Tables()
    {
        constexpr int N = ModelVoice::maxModes;
        auto sorted = [] (std::vector<float> v, float* out)
        {
            std::sort (v.begin(), v.end());
            const float f = v.front();
            // no two modes on top of each other
            std::vector<float> keep;
            for (float x : v) if (keep.empty() || x / keep.back() > 1.008f) keep.push_back (x);
            for (int i = 0; i < N; ++i) out[i] = (i < (int) keep.size() ? keep[(size_t) i] : keep.back() * (1.0f + 0.021f * (float) (i - (int) keep.size() + 1))) / f;
        };
        // a free bar: (2k+3)^2, with its twisting modes between
        { std::vector<float> v; for (int k = 0; k < 30; ++k) v.push_back (std::pow ((2 * k + 3) / 3.0f, 2.0f)); for (int k = 1; k < 26; ++k) v.push_back (1.86f * (float) k + 0.31f); sorted (v, r[0][0]); }
        // a sheet, free edges, 1.62 by 1
        { std::vector<float> v; for (int m = 1; m < 14; ++m) for (int n = 1; n < 12; ++n) v.push_back ((float) (m * m) / 2.62f + (float) (n * n)); sorted (v, r[0][1]); }
        // a bell: hum, prime, tierce, quint, nominal...
        { std::vector<float> v { 0.5f, 1.0f, 1.2f, 1.5f, 2.0f, 2.5f, 2.61f, 3.0f, 3.76f, 4.17f, 4.98f, 5.43f, 6.29f, 6.8f, 7.61f, 8.2f, 9.3f, 10.1f, 11.0f, 12.2f, 13.4f, 14.6f, 15.9f, 17.2f, 18.6f, 20.1f, 21.6f, 23.2f, 24.9f, 26.6f, 28.4f, 30.3f, 32.2f, 34.2f, 36.3f, 38.4f, 40.6f, 42.9f, 45.2f, 47.6f, 50.1f, 52.6f, 55.2f, 57.9f, 60.6f, 63.4f, 66.3f, 69.2f }; sorted (v, r[1][0]); }
        // a tam-tam: a crowd
        { std::vector<float> v; float x = 1.0f; for (int k = 0; k < N; ++k) { v.push_back (x); x += 0.36f + 0.22f * std::sin ((float) k * 2.7f) + 0.004f * (float) k; } sorted (v, r[1][1]); }
        // strings are waveguides; these are for the picture
        for (int k = 0; k < N; ++k) { r[2][0][k] = (float) (k + 1); r[2][1][k] = (float) (k + 1) * std::sqrt (1.0f + 0.004f * (float) ((k + 1) * (k + 1))); }
        // a tuned drum (the air pulls it nearly harmonic), and a bare membrane (Bessel zeros)
        { std::vector<float> v { 1.0f, 1.5f, 1.98f, 2.44f, 2.9f, 3.36f, 3.81f, 1.34f, 1.94f, 2.52f, 3.08f, 3.63f, 2.2f, 2.78f, 3.3f, 4.27f, 4.72f, 5.2f, 5.7f, 6.2f, 6.7f, 7.3f, 7.9f, 8.6f, 9.3f, 10.0f, 10.8f, 11.7f, 12.6f, 13.6f, 14.7f, 15.8f, 17.0f, 18.2f, 19.5f, 20.9f, 22.4f, 24.0f, 25.7f, 27.5f, 29.4f, 31.4f, 33.5f, 35.7f, 38.0f, 40.4f, 42.9f, 45.5f }; sorted (v, r[3][0]); }
        { std::vector<float> v { 1.0f, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f, 3.6f, 3.652f, 4.06f, 4.154f, 4.601f, 4.832f, 5.131f, 5.412f, 5.54f, 5.98f, 6.153f, 6.209f, 6.53f, 6.746f, 7.07f, 7.33f, 7.468f, 7.86f, 8.0f, 8.3f, 8.65f, 9.0f, 9.24f, 9.6f, 9.97f, 10.3f, 10.7f, 11.1f, 11.5f, 11.9f, 12.4f, 12.9f, 13.4f, 13.9f, 14.5f, 15.1f, 15.7f, 16.4f, 17.1f, 17.9f }; sorted (v, r[3][1]); }
        for (int k = 0; k < N; ++k) { r[4][0][k] = (float) (2 * k + 1); r[4][1][k] = (float) (k + 1) * 1.02f; }
        // a coil spring: evenly spaced low down, then crowding towards its cutoff; a chain: every link its own note
        { std::vector<float> v; for (int k = 1; k <= N; ++k) v.push_back (60.0f * std::sin (0.5f * pi * std::pow ((float) k / (float) (N + 2), 0.92f)) / 60.0f * 38.0f); sorted (v, r[5][0]); }
        { std::vector<float> v; float x = 1.0f; juce::Random q (41); for (int k = 0; k < N; ++k) { v.push_back (x); x *= 1.028f + 0.09f * q.nextFloat(); } sorted (v, r[5][1]); }
    }
};
const Tables& tables() { static const Tables t; return t; }
struct Logs
{
    float r[ModelVoice::numKinds][2][ModelVoice::maxModes];
    Logs() { const auto& T = tables(); for (int k = 0; k < ModelVoice::numKinds; ++k) for (int e = 0; e < 2; ++e) for (int i = 0; i < ModelVoice::maxModes; ++i) r[k][e][i] = std::log (T.r[k][e][i]); }
};
const Logs& logs() { static const Logs l; return l; }
}

const juce::StringArray& ModelVoice::kindNames() { static const juce::StringArray n { "Bars and plates", "Bells and gongs", "Strings and cables", "Skins", "Pipes and throats", "Springs and chains" }; return n; }
std::pair<const char*, const char*> ModelVoice::ends (int k)
{
    static const std::pair<const char*, const char*> e[] { { "Girder", "Sheet" }, { "Bell", "Gong" }, { "String", "Cable" }, { "Drum", "Membrane" }, { "Pipe", "Throat" }, { "Spring", "Chain" } };
    return e[juce::jlimit (0, numKinds - 1, k)];
}
const juce::StringArray& ModelVoice::exciterNames() { static const juce::StringArray n { "Hammer", "Pick", "Bow", "Breath", "Layer" }; return n; }
const juce::StringArray& ModelVoice::materialNames() { static const juce::StringArray n = [] { juce::StringArray s; for (auto& m : mats) s.add (m.name); return s; }(); return n; }

int ModelVoice::modeRatios (const Settings& s, float* out, int n) noexcept
{
    const auto& T = tables();
    n = juce::jmin (n, maxModes);
    if (s.own != nullptr) { n = juce::jmin (n, s.own->count); const float b = std::exp2 ((s.stiff - 0.5f) * 1.1f); for (int i = 0; i < n; ++i) out[i] = std::exp (mix (s.own->logRatio[(size_t) i], s.own->tuned[(size_t) i], clip01 (s.morph)) * b); return n; }
    const float bend = std::exp2 ((s.stiff - 0.5f) * 1.1f);
    for (int i = 0; i < n; ++i)
        out[i] = std::pow (std::exp (mix (std::log (T.r[s.kind][0][i]), std::log (T.r[s.kind][1][i]), clip01 (s.morph))), bend);
    return n;
}

void ModelVoice::prepare (double r)
{
    sr = r;
    tables(); logs();
    line.assign ((size_t) juce::nextPowerOfTwo ((int) (sr / 7.0)), 0.0f);
    line2.assign (line.size(), 0.0f);
    reset();
}

void ModelVoice::reset() noexcept
{
    re.fill (0); im.fill (0);
    std::fill (line.begin(), line.end(), 0.0f);
    std::fill (line2.begin(), line2.end(), 0.0f);
    for (auto& a : ap) a[0] = a[1] = 0.0f;
    for (auto& b : bz) for (auto& c : b) c[0] = c[1] = 0.0f;
    lp1 = dcX = dcY = exLp = exLp2 = contEnv = loud = bloom = reedLp = tailLp = hpL = hpR = 0.0f;
    lenNow = 0.0f;
    designed = false;
    held = false;
    hitLeft = 0;
    bounce = 0;
}

void ModelVoice::start (double, float velocity, bool fresh, juce::uint32 sd) noexcept
{
    if (fresh) reset();
    seed = sd | 1u;
    if (fresh) for (int i = 0; i < maxModes; ++i) { split[(size_t) i] = 0.0008f + 0.0021f * rnd01(); wob[(size_t) i] = rnd(); }
    vel = velocity;
    t = 0;
    hitLeft = -1;          // struck on the next sample, with the knobs as they are then
    held = true;
    slip = 1.0;
    gustLeft = 0;
    bounce = 0;
}

namespace
{
/** cos and sin of 0..pi, good to a millionth: plain sums, so a whole bank goes at once. */
inline void turn (float x, float& c, float& s) noexcept
{
    const float y = x - 0.5f * pi, z = y * y;       // -pi/2..pi/2: cos x = -sin y, sin x = cos y
    c = -y * (1.0f + z * (-1.6666667e-1f + z * (8.3333310e-3f + z * (-1.9840874e-4f + z * (2.7525562e-6f - z * 2.3889859e-8f)))));
    s = 1.0f + z * (-0.5f + z * (4.1666667e-2f + z * (-1.3888889e-3f + z * (2.4801587e-5f + z * (-2.7557319e-7f + z * 2.0876757e-9f)))));
}
}

void ModelVoice::design (const Settings& s, double hz) noexcept
{
    const float sag = s.own == nullptr && s.kind == Skin ? 1.0f + 0.55f * (0.35f + s.morph) * juce::jmin (1.0f, loud * 1.6f) : 1.0f;    // struck hard, a skin starts sharp
    auto near = [] (float a, float b) { return std::abs (a - b) < 2.0e-4f; };
    const bool still = designed && s.kind == made.kind && s.own == made.own && near (s.morph, made.morph) && near (s.size, made.size) && near (s.stiff, made.stiff) && near (s.material, made.material)
                       && near (s.place, made.place) && near (s.earL, made.earL) && near (s.earR, made.earR) && near (s.chaos, made.chaos) && std::abs (s.ring - made.ring) < 0.002f * made.ring;
    const float step = tau / (float) sr;
    if (designed && s.kind == made.kind && s.own == made.own)
    {
        // a moving knob is followed every other time (1.3 ms): nobody hears the difference
        const float want = (float) hz * sag * std::exp (-refLog), off = std::abs (want / madeBase - 1.0f);
        const bool far = off > 0.004f;
        if (! (still && ! far) && --wait > 0) return;
        if (still && ! far)
        {
            if (std::abs (want - base) < 1.0e-5f * base) return;
            base = want;
            for (int k = 0; k < partials; ++k) { float c, q; turn (juce::jmin (pi, fr[(size_t) k] * want * step), c, q); cc[(size_t) k] = rr[(size_t) k] * c; ss[(size_t) k] = rr[(size_t) k] * q; }
            return;
        }
    }
    wait = 2; made = s;
    // which mode sounds as the note: a bigger thing has more of itself below it
    const auto& T = logs();
    const float bend = std::exp2 ((s.stiff - 0.5f) * 1.1f);
    const auto m = material (s.material);
    const float big = clip01 (s.size);
    float deep = big * (s.kind == Bell ? 5.0f : s.kind == Coil ? 7.0f : 4.0f);
    // it settles on whole modes (in tune) and slides between them
    { const float f = std::floor (deep), x = clip01 ((deep - f - 0.25f) * 2.0f); deep = f + x * x * (3.0f - 2.0f * x); }
    const auto* own = s.own; const int all = own != nullptr ? own->count : maxModes;
    // your own: at its own size the note is its main one; bigger, more of it lies below
    if (own != nullptr) { const float want = juce::jlimit (0.0f, (float) (all - 1), (float) own->main + (big - 0.5f) * 8.0f), f = std::floor (want), x = clip01 ((want - f - 0.25f) * 2.0f); deep = f + x * x * (3.0f - 2.0f * x); }
    auto ratio = [&] (int i) { if (own != nullptr) return mix (own->logRatio[(size_t) i], own->tuned[(size_t) i], clip01 (s.morph)) * bend; return mix (T.r[s.kind][0][i], T.r[s.kind][1][i], clip01 (s.morph)) * bend; };       // (all in logs)
    const int di = (int) deep;
    refLog = mix (ratio (di), ratio (juce::jmin (di + 1, all - 1)), deep - (float) di);
    base = madeBase = (float) hz * sag * std::exp (-refLog);
    const float nyq = (float) sr * 0.46f, baseLog = std::log (base / 220.0f);
    const float t60 = juce::jmax (0.02f, s.ring * m.ring), placeAt = pi * juce::jlimit (0.03f, 0.97f, s.place), lean1 = -0.55f + 0.46f * m.bright;
    partials = 0;
    float energy = 0.0f;
    for (int i = 0; i < all; ++i)
    {
        const float rl = ratio (i), up = rl - refLog, r = std::exp (rl), f = base * r;
        const float w = (float) i + 1.5f;
        const float place = std::sin (w * placeAt);
        const float eL = std::sin (pi * w * s.earL + 0.4f), eR = std::sin (pi * w * s.earR + 0.4f);
        const float wide = juce::jmin (1.0f, f / 700.0f);      // the lows stay in the middle
        const float mid = 0.72f;
        const float tilt = own != nullptr ? (own->level[(size_t) i] + 0.004f) * 1.4f * std::exp (juce::jlimit (-3.0f, 3.0f, up) * 0.5f * (m.bright - 1.0f)) : std::exp (up * (up < 0.0f ? lean1 + 0.55f : lean1));
        // the highs die sooner, by material; a big thing holds its lows
        const float ti = own != nullptr ? juce::jmax (0.01f, s.ring * m.ring * own->lasts[(size_t) i] / (1.0f + juce::jmax (0.0f, m.damp - 0.24f) * std::exp (0.9f * (baseLog + rl)))) : t60 / (1.0f + m.damp * std::exp (0.9f * (baseLog + rl))) * (1.0f + 0.7f * big * juce::jmin (1.0f, 90.0f / juce::jmax (20.0f, f)));
        const float R = std::exp (-6.91f / (ti * (float) sr)), build = std::sqrt (juce::jmax (1.0e-7f, 1.0f - R));
        for (int tw = 0; tw < 2; ++tw)
        {
            const size_t k = (size_t) (i * 2 + tw);
            fr[k] = r * (1.0f + (tw == 0 ? -0.5f : 0.5f) * split[(size_t) i] * (1.0f + 6.0f * s.chaos));
            const float ff = base * fr[k];
            if (ff >= nyq || ff < 9.0f) { rr[k] = cc[k] = ss[k] = 0.0f; gin[k] = gk[k] = gl[k] = gr[k] = 0.0f; continue; }
            float c, q; turn (step * ff, c, q);
            rr[k] = R; cc[k] = R * c; ss[k] = R * q;
            const float lean = 0.16f * wob[(size_t) i] * (tw == 0 ? 1.0f : -1.0f);
            gl[k] = tilt * mix (mid, eL * (tw == 0 ? 1.0f : 0.75f), wide) * (1.0f + lean);
            gr[k] = tilt * mix (mid, eR * (tw == 0 ? 0.75f : 1.0f), wide) * (1.0f - lean);
            // what keeps pushing at it builds up in proportion to its ring: even that out
            gk[k] = own != nullptr ? 0.55f + 0.45f * std::abs (place) : place * 0.9f + 0.1f;
            gin[k] = gk[k] * build;
            energy += gl[k] * gl[k];
        }
        partials = (i + 1) * 2;
        if (f > nyq) break;
    }
    const float norm = 1.0f / std::sqrt (juce::jmax (0.2f, energy * 0.5f));
    for (int k = 0; k < partials; ++k) { gl[(size_t) k] *= norm; gr[(size_t) k] *= norm; }
    // silence what fell off the end (and fill up the last four)
    for (int k = partials; k < P; ++k) { re[(size_t) k] = im[(size_t) k] = cc[(size_t) k] = ss[(size_t) k] = gin[(size_t) k] = gk[(size_t) k] = gl[(size_t) k] = gr[(size_t) k] = 0.0f; }
    designed = true;
}

float ModelVoice::excite (const Settings& s, double hz, const float* drive, int i, bool guide, float& strike) noexcept
{
    float x = 0.0f;
    const float hard = clip01 (s.force * (0.45f + 0.75f * vel));
    const bool cont = s.exciter == Bow || s.exciter == Breath || s.exciter == Layer;
    if (hitLeft < 0)
    {
        // the blow: harder is shorter (brighter), a bigger thing takes a slower one
        const float ms = s.exciter == Pick ? 0.08f + 0.5f * (1.0f - hard) : (0.16f + 5.5f * (1.0f - hard) * (1.0f - hard)) * (0.5f + 0.9f * s.size);
        hitLen = juce::jmax (4, (int) (ms * 0.001f * (float) sr));
        hitLeft = cont ? 0 : hitLen;
        hitAmp = (0.3f + 0.9f * hard) * (guide ? (s.exciter == Pick ? 1.9f : 1.0f) : 1.9f / (float) hitLen);
        // loose things land more than once
        bounce = cont ? 0.0f : clip01 ((s.kind == Coil ? 0.35f + 0.65f * s.morph : 0.0f) + s.chaos * 1.1f - 0.45f);
        untilBounce = (0.09 + 0.16 * s.size) * sr;
    }
    if (hitLeft > 0)
    {
        const float p = 1.0f - (float) hitLeft / (float) hitLen;
        const float shape = s.exciter == Pick ? (p < 0.75f ? p / 0.75f : (1.0f - p) * 4.0f - 1.0f * (1.0f - p)) : 0.5f - 0.5f * std::cos (tau * p);
        strike += hitAmp * shape * (1.0f - s.rough * 0.6f + s.rough * 2.6f * rnd());
        --hitLeft;
    }
    else if (bounce > 0.04f && ! cont && (untilBounce -= 1.0) <= 0.0)
    {
        // it lands again, a little sooner and softer each time (links and loose plates)
        hitLeft = hitLen;
        hitAmp *= 0.55f + 0.3f * bounce;
        bounce *= 0.86f;
        untilBounce = (0.02 + 0.13 * bounce * (0.5 + rnd01())) * (0.5 + s.size) * sr;
    }
    if (cont)
    {
        const float to = held ? 1.0f : 0.0f;
        contEnv += (to - contEnv) * (float) ((held ? 9.0 : 16.0) / sr);
        if (contEnv < 1.0e-4f && ! held) return x;
        if (--gustLeft <= 0) { gustLeft = (int) (sr * (0.05 + 0.5 * rnd01())); gustTo = rnd01(); }
        gust += (gustTo - gust) * (float) (7.0 / sr);
        const float push = contEnv * (1.0f - 0.75f * s.chaos * gust) * (0.25f + 0.95f * hard);
        if (s.exciter == Bow)
        {
            // stick and slip: a jerk each time the hair lets go, irregular as it gets rougher
            slip += hz * (double) slipJit / sr;
            float j = 0.0f;
            if (slip >= 1.0)
            {
                slip -= 1.0;
                slipJit = 1.0f + s.chaos * s.chaos * 0.8f * rnd() + 0.004f * rnd();
                j = 26.0f * (1.0f - 0.45f * s.rough * rnd01());
            }
            const float raw = j * push + rnd() * push * (0.10f + 1.5f * s.rough);
            const float a = clip01 (0.03f + 0.42f * hard * hard);
            exLp += a * (raw - exLp); exLp2 += a * (exLp - exLp2);
            x += exLp2 * (guide ? 0.05f * std::sqrt (440.0f / (float) hz) : 0.30f);
        }
        else if (s.exciter == Breath)
        {
            const float a = clip01 (0.015f + 0.30f * hard);
            exLp += a * (rnd() - exLp); exLp2 += (0.35f + 0.5f * s.rough) * (exLp - exLp2);
            x += (exLp2 * 2.6f + (rnd01() < 0.0004f * s.rough ? 3.0f * rnd() : 0.0f)) * push * (guide ? 0.22f : 1.1f);
        }
        else if (drive != nullptr)
        {
            const float d = drive[i] * (0.5f + 2.5f * hard);
            x += (s.rough > 0.02f ? mix (d, soft (d * (1.0f + 9.0f * s.rough)), s.rough) : d) * contEnv * (guide ? 0.25f : 0.5f);
        }
    }
    return x;
}

void ModelVoice::render (const Settings& s, double hz, const float* drive, float* l, float* r, int n) noexcept
{
    n = juce::jmin (n, 32);
    float outL[32] {}, outR[32] {};
    if (s.own == nullptr && (s.kind == Wire || s.kind == Pipe)) renderGuide (s, hz, drive, outL, outR, n);
    else
    {
        design (s, hz);
        const int N = partials, half = juce::jmin (N, 16);
        const float gong = s.own != nullptr ? 0.0f : (s.kind == Bell ? s.morph : s.kind == Bar ? 0.55f * s.morph : 0.0f) * s.force;
        const float links = s.own != nullptr ? 0.0f : s.kind == Coil ? s.morph : 0.0f;
        float* __restrict rp = re.data(); float* __restrict ip = im.data();
        const float* __restrict c = cc.data(); const float* __restrict si = ss.data();
        const float* __restrict g = gin.data(); const float* __restrict gs = gk.data(); const float* __restrict wl = gl.data(); const float* __restrict wr = gr.data();
        for (int i = 0; i < n; ++i)
        {
            float hit = 0.0f;
            float x = excite (s, hz, drive, i, false, hit);
            // what rings loudly knocks against what it touches
            const float knock = s.chaos * 0.9f + links * 0.8f;
            if (knock > 0.05f)
            {
                const float lim = 0.62f - 0.5f * juce::jmin (1.0f, knock);
                const float over = std::abs (bloom) - lim;
                if (over > 0.0f) x += juce::jmin (0.5f, over) * (0.6f + 1.2f * s.rough) * rnd() * knock;
            }
            float a = 0.0f, b = 0.0f, low = 0.0f;
           #if JUCE_INTEL
            // four at a time (compilers won't split a sum by themselves)
            {
                const __m128 vx = _mm_set1_ps (x), vh = _mm_set1_ps (hit); __m128 sa = _mm_setzero_ps(), sb = sa;
                for (int k = 0; k < N; k += 4)
                {
                    const __m128 R0 = _mm_loadu_ps (rp + k), I0 = _mm_loadu_ps (ip + k), C = _mm_loadu_ps (c + k), S = _mm_loadu_ps (si + k);
                    const __m128 q = _mm_add_ps (_mm_sub_ps (_mm_mul_ps (R0, C), _mm_mul_ps (I0, S)), _mm_add_ps (_mm_mul_ps (vx, _mm_loadu_ps (g + k)), _mm_mul_ps (vh, _mm_loadu_ps (gs + k))));
                    const __m128 w = _mm_add_ps (_mm_mul_ps (R0, S), _mm_mul_ps (I0, C));
                    _mm_storeu_ps (rp + k, q); _mm_storeu_ps (ip + k, w);
                    sa = _mm_add_ps (sa, _mm_mul_ps (w, _mm_loadu_ps (wl + k))); sb = _mm_add_ps (sb, _mm_mul_ps (w, _mm_loadu_ps (wr + k)));
                }
                alignas (16) float A[4], B[4]; _mm_storeu_ps (A, sa); _mm_storeu_ps (B, sb); a = A[0] + A[1] + A[2] + A[3]; b = B[0] + B[1] + B[2] + B[3];
            }
           #else
            for (int k = 0; k < N; ++k)
            {
                const float q = rp[k] * c[k] - ip[k] * si[k] + x * g[k] + hit * gs[k];
                const float w = rp[k] * si[k] + ip[k] * c[k];
                rp[k] = q; ip[k] = w;
                a += w * wl[k]; b += w * wr[k];
            }
           #endif
            if (gong > 0.02f)
            {
                // the crash: loud low modes push energy up into the high ones, a moment later
                for (int k = 0; k < half; ++k) low += ip[k] * wl[k];
                const float up = juce::jlimit (-1.5f, 1.5f, low * std::abs (low) * low) * gong * 11.0f;
                for (int k = half; k < N; ++k) rp[k] += up * g[k];
            }
            bloom = a + b;
            loud += (std::abs (bloom) - loud) * (std::abs (bloom) > loud ? 0.01f : 0.00012f);
            outL[i] = a; outR[i] = b;
        }
    }
    // the body it stands on: four broad resonances, lower as it gets bigger
    if (s.body > 0.01f)
    {
        if (std::abs (s.body - bodyFor) > 0.004f || std::abs (s.size - bodySize) > 0.004f)
        {
            bodyFor = s.body; bodySize = s.size;
            static const float f0[4] { 58.0f, 131.0f, 287.0f, 610.0f }, q[4] { 9.0f, 7.0f, 6.0f, 5.0f };
            for (int k = 0; k < 4; ++k)
            {
                const float f = f0[k] * std::exp2 (1.1f - 2.0f * s.size), g0 = std::tan (pi * juce::jmin (0.4f, f / (float) sr)), kk = 1.0f / q[k];
                bodyA[k] = 1.0f / (1.0f + g0 * (g0 + kk)); bodyB[k] = g0; bodyG[k] = kk * (k == 0 ? 2.3f : 1.7f);
            }
        }
        for (int i = 0; i < n; ++i)
        {
            float* ch[2] { &outL[i], &outR[i] };
            for (int c = 0; c < 2; ++c)
            {
                float y = 0.0f;
                for (int k = 0; k < 4; ++k)
                {
                    auto& z = bz[k][c];
                    const float v3 = *ch[c] - z[1], v1 = bodyA[k] * (z[0] + bodyB[k] * v3), v2 = z[1] + bodyB[k] * v1;
                    z[0] = 2.0f * v1 - z[0]; z[1] = 2.0f * v2 - z[1];
                    y += v1 * bodyG[k];
                }
                *ch[c] = *ch[c] * (1.0f - 0.45f * s.body) + y * s.body * 1.5f;
            }
        }
    }
    const float h = tau * 18.0f / (float) sr;
    for (int i = 0; i < n; ++i)
    {
        // no rumble below hearing, no runaway above
        hpL += h * (outL[i] - hpL); hpR += h * (outR[i] - hpR);
        const float a = outL[i] - hpL, b = outR[i] - hpR;
        l[i] += 1.6f * soft (a * 0.72f);
        r[i] += 1.6f * soft (b * 0.72f);
    }
    t += n;
}

void ModelVoice::renderGuide (const Settings& s, double hz, const float* drive, float* l, float* r, int n) noexcept
{
    const auto m = material (s.material);
    const int mask = (int) line.size() - 1;
    if (mask < 64) return;
    auto tap = [&] (const std::vector<float>& d, int w, float back)
    {
        back = juce::jlimit (1.0f, (float) mask - 4.0f, back);
        const int i = (int) back; const float f = back - (float) i;
        const float a = d[(size_t) ((w - i) & mask)], b = d[(size_t) ((w - i - 1) & mask)];
        return a + (b - a) * f;
    };
    // three-point reading for the loop itself: a linear one would dull it
    auto loopTap = [&] (float back)
    {
        back = juce::jlimit (2.0f, (float) mask - 4.0f, back);
        const int i = (int) back; const float f = back - (float) i;
        const float y0 = line[(size_t) ((at - i + 1) & mask)], y1 = line[(size_t) ((at - i) & mask)], y2 = line[(size_t) ((at - i - 1) & mask)], y3 = line[(size_t) ((at - i - 2) & mask)];
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    };
    const float t60 = juce::jmax (0.03f, s.ring * m.ring);
    if (s.kind == Wire)
    {
        // the loop: a delay, the loss (material), the stiffness (all-passes: a cable's highs run ahead)
        const float stiff = clip01 (0.75f * s.morph + 0.9f * (s.stiff - 0.35f));
        const float apC = -0.62f * stiff;
        const int stages = 1 + (int) (7.0f * clip01 (0.3f + s.morph));
        const float loss = clip01 (0.02f + 0.30f * juce::jmin (1.0f, m.damp * 0.6f) + 0.16f * s.size * (1.0f - s.morph));
        const float lpDelay = loss / juce::jmax (0.05f, 1.0f - loss);
        const float apDelay = (float) stages * (1.0f - apC) / (1.0f + apC);
        const float tension = 1.0f + 0.012f * s.force * juce::jmin (1.0f, loud);
        const float period = (float) (sr / (hz * tension));
        // the all-passes hold up the lows for longer than one period on high notes: use fewer of their samples then
        const float want = period - lpDelay - juce::jmin (apDelay, period * 0.5f);
        const float useAp = apDelay <= period * 0.5f ? 1.0f : 0.0f;
        const float len = useAp > 0.5f ? want : period - lpDelay;
        if (lenNow <= 0.0f) lenNow = len;
        const float fb = std::pow (0.001f, (float) (1.0 / (hz * t60)));
        const float barrier = 0.9f - 0.78f * clip01 (s.chaos * 1.3f);
        const float place = juce::jlimit (0.03f, 0.5f, s.place <= 0.5f ? s.place : 1.0f - s.place);
        for (int i = 0; i < n; ++i)
        {
            lenNow += (len - lenNow) * 0.004f;
            float y = loopTap (lenNow);
            if (useAp > 0.5f)
                for (int k = 0; k < stages; ++k) { const float o = apC * y + ap[k][0]; ap[k][0] = y - apC * o; y = o; }
            lp1 += (1.0f - loss) * (y - lp1);
            y = lp1 * fb;
            float e = 0.0f;
            { const float c = excite (s, hz, drive, i, true, e); e += c; }
            // struck at a place: the comb of that place
            line2[(size_t) at] = e;
            y += 0.7f * (e - tap (line2, at, place * lenNow));
            // it slaps what it lies on
            if (s.chaos > 0.02f && y > barrier) { const float hit = y - barrier; y = barrier - hit * 0.5f + 0.25f * hit * rnd() * (1.0f + 2.0f * s.rough); bloom += hit; }
            y = juce::jlimit (-2.5f, 2.5f, y);
            // a slow leak keeps it centred
            const float dc = y - dcX + 0.9995f * dcY; dcX = y; dcY = dc; y = dc;
            line[(size_t) at] = y;
            loud += (std::abs (y) - loud) * (std::abs (y) > loud ? 0.02f : 0.0001f);
            bloom *= 0.985f;
            const float buzz = bloom * rnd() * 0.7f;
            l[i] += (y - 0.6f * tap (line, at, lenNow * juce::jlimit (0.02f, 0.98f, s.earL)) + buzz) * 2.0f;
            r[i] += (y - 0.6f * tap (line, at, lenNow * juce::jlimit (0.02f, 0.98f, s.earR)) - buzz * 0.4f) * 2.0f;
            at = (at + 1) & mask;
        }
        return;
    }
    // a pipe: air going up and down a bore, open or closed at the end; blown, it sings by itself
    const bool blown = s.exciter == Breath || s.exciter == Bow;
    const float hard = clip01 (s.force * (0.5f + 0.7f * vel));
    const float loss = clip01 (0.16f + 0.30f * juce::jmin (1.0f, m.damp * 0.5f) + 0.22f * s.size);
    const float period = (float) (sr / hz) * 0.5f;        // closed at one end: half the loop, turned over
    const float len = period - loss / juce::jmax (0.05f, 1.0f - loss);
    if (lenNow <= 0.0f) lenNow = len;
    const float fb = std::pow (0.001f, (float) (0.5 / (hz * t60))) * 0.995f;
    // the throat: three formants that wander
    static const float vow[4][3] { { 330, 900, 2400 }, { 620, 1100, 2500 }, { 420, 1900, 2600 }, { 300, 720, 2300 } };
    const float vp = clip01 (0.5f * s.stiff + 0.5f * gust * juce::jmin (1.0f, 0.3f + s.chaos)) * 3.0f;
    const int vi = juce::jmin (2, (int) vp);
    float gA[3], gB[3];
    for (int k = 0; k < 3; ++k)
    {
        const float f = mix (vow[vi][k], vow[vi + 1][k], vp - (float) vi) * std::exp2 (0.7f - 1.4f * s.size);
        gB[k] = std::tan (pi * juce::jmin (0.42f, f / (float) sr));
        gA[k] = 1.0f / (1.0f + gB[k] * (gB[k] + 0.16f));
    }
    for (int i = 0; i < n; ++i)
    {
        lenNow += (len - lenNow) * 0.004f;
        float e = 0.0f;
        { const float c = excite (s, hz, drive, i, true, e); e += c; }
        float ret = loopTap (lenNow);
        lp1 += (1.0f - loss) * (ret - lp1);
        ret = -fb * lp1;
        float y;
        if (blown)
        {
            // a reed: it shuts as the pressure behind it rises
            const float p = contEnv * (0.42f + 0.55f * hard) * (1.0f - 0.35f * s.chaos * gust) + e * (0.6f + 2.5f * s.rough);
            const float diff = ret - p;
            const float reed = juce::jlimit (-1.0f, 1.0f, 0.62f - (0.30f + 0.35f * s.stiff) * diff);
            y = p + diff * reed;
        }
        else y = ret + e * 1.3f;
        y = soft (y * 0.8f) * 1.25f;
        line[(size_t) at] = y;
        loud += (std::abs (y) - loud) * 0.002f;
        const float air = e * (blown ? 0.8f + s.rough : 0.15f);
        float a = y - tap (line, at, lenNow * juce::jlimit (0.02f, 0.98f, s.earL)) * 0.7f + air;
        float b = y - tap (line, at, lenNow * juce::jlimit (0.02f, 0.98f, s.earR)) * 0.7f + air;
        // out of the bore's DC
        const float dc = a + b - dcX + 0.996f * dcY; dcX = a + b; dcY = dc;
        const float mid = 0.5f * dc, side = 0.5f * (a - b);
        a = mid + side; b = mid - side;
        if (s.morph > 0.01f)
        {
            float ya = 0.0f;
            const float in = mid + 0.35f * std::abs (mid) + air;
            for (int k = 0; k < 3; ++k)
            {
                auto* z = ap[k];
                const float v3 = in - z[1], v1 = gA[k] * (z[0] + gB[k] * v3), v2 = z[1] + gB[k] * v1;
                z[0] = 2.0f * v1 - z[0]; z[1] = 2.0f * v2 - z[1];
                ya += v1 * (k == 0 ? 0.62f : k == 1 ? 0.5f : 0.36f);
            }
            a = mix (a, ya + side * 0.4f, s.morph); b = mix (b, ya - side * 0.4f, s.morph);
        }
        l[i] += a * 0.8f; r[i] += b * 0.8f;
        at = (at + 1) & mask;
    }
}
} // namespace rig
