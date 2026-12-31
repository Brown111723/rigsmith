#include "Master.h"
#include "Dsp.h"

namespace rig
{
namespace
{
constexpr float tau = juce::MathConstants<float>::twoPi;
ParamSpec pc (const char* id, const char* n, float d, float a, float b) { return P (id, n, 0.0f, 100.0f, d, "%").rand (a, b); }
ParamSpec ms (const char* id, const char* n, float d, float a, float b) { return P (id, n, 0.1f, 30000.0f, d, "ms").mid (700.0f).rand (a, b); }
std::vector<ParamSpec> masterSpecs()
{
    std::vector<ParamSpec> s {
        Toggle ("dirton", "Dirt", false), Choice ("dirt", "Dirt type", Dirt::names(), 1), pc ("drive", "Drive", 35.0f, 10.0f, 80.0f), pc ("tone", "Tone", 60.0f, 25.0f, 90.0f), pc ("dirtmix", "Mix", 100.0f, 40.0f, 100.0f),
        P ("dirtout", "Level", -24.0f, 12.0f, 0.0f, "dB").fixed(),
        Toggle ("filteron", "Filter", false), Choice ("ftype", "Filter type", keys::filterTypes(), 10), P ("cutoff", "Cutoff", 20.0f, 20000.0f, 1200.0f, "Hz").mid (900.0f).rand (180.0f, 7000.0f), pc ("res", "Resonance", 25.0f, 0.0f, 65.0f),
        P ("fenv", "Envelope", -100.0f, 100.0f, 40.0f, "%").rand (-30.0f, 75.0f), P ("keytrack", "Key follow", -100.0f, 100.0f, 0.0f, "%").rand (0.0f, 80.0f),
        ms ("matk", "Filter attack", 5.0f, 0.5f, 5000.0f), ms ("mdec", "Filter decay", 900.0f, 80.0f, 8000.0f), pc ("msus", "Filter sustain", 40.0f, 0.0f, 90.0f), ms ("mrel", "Filter release", 900.0f, 80.0f, 8000.0f),
        Toggle ("tapeon", "Tape", false), pc ("warble", "Warble", 30.0f, 5.0f, 70.0f), pc ("flutter", "Flutter", 20.0f, 0.0f, 60.0f), pc ("age", "Age", 35.0f, 5.0f, 90.0f), pc ("hiss", "Hiss", 8.0f, 0.0f, 35.0f), pc ("drops", "Dropouts", 0.0f, 0.0f, 50.0f),
        Toggle ("stop", "Tape stop", false),
        Toggle ("glueon", "Glue", false), pc ("squeeze", "Squeeze", 40.0f, 10.0f, 80.0f), pc ("weight", "Weight", 20.0f, 0.0f, 60.0f), P ("mono", "Mono below", 20.0f, 500.0f, 110.0f, "Hz").mid (120.0f).dec (0).rand (60.0f, 200.0f),
        P ("width", "Width", 0.0f, 200.0f, 100.0f, "%").rand (80.0f, 160.0f), P ("out", "Level", -24.0f, 12.0f, 0.0f, "dB").fixed(),
        Toggle ("playon", "Playing", false), Choice ("vmode", "Voices", { "Layers' own", "Poly", "Mono", "Legato" }, 0), P ("glide", "Glide", 0.0f, 5000.0f, 0.0f, "ms").mid (300.0f).fixed(), pc ("analog", "Analog", 20.0f, 5.0f, 50.0f),
        P ("tune", "Tune", -24.0f, 24.0f, 0.0f, "st").dec (2).fixed() };
    addRhythmSpecs (s, true);
    for (auto& x : std::initializer_list<ParamSpec> { Toggle ("thickon", "Thicker", false), P ("unison", "Unison", 1.0f, 8.0f, 3.0f).dec (0).rand (2.0f, 5.0f), pc ("detune", "Detune", 22.0f, 10.0f, 40.0f), pc ("octdown", "Octave below", 0.0f, 0.0f, 45.0f), pc ("octup", "Octave above", 0.0f, 0.0f, 30.0f),
                                                      Toggle ("wideon", "Wide", false), pc ("dimension", "Dimension", 0.0f, 10.0f, 80.0f), pc ("dimsize", "Size", 40.0f, 15.0f, 80.0f) }) s.push_back (x);
    jassert ((int) s.size() == MasterBlock::numMasterParams);
    return s;
}
}

MasterBlock::MasterBlock() : Block (NodeType::Master, masterSpecs()) {}

std::vector<std::pair<juce::String, std::vector<int>>> MasterBlock::panelGroups() const
{
    using R = RhythmIds;
    return { { "Dirt", { pDrive, pTone, pDirtMix, pDirtOut } }, { "Filter", { pFCut, pFRes, pFEnv, pFKey } }, { "Tape", { pWarble, pFlutter, pAge, pHiss, pDrops } }, { "Glue", { pSqueeze, pWeight, pOut } }, { "Thicker", { pUnison, pDetune, pOctDown, pOctUp } }, { "Wide", { pWidth, pDim, pDimSize, pMono } },
             { "Playing", { pGlide, pAnalog, pTune } }, { "Rhythm", { pRhythm + R::Steps, pRhythm + R::Swing, pRhythm + R::Depth, pRhythm + R::Length, pRhythm + R::Shape, pRhythm + R::Chance } } };
}

void MasterBlock::fromState (const juce::ValueTree& v)
{
    Block::fromState (v);
    // (before 0.43 the width was part of the glue)
    if (! v.hasProperty ("p_wideon")) set (pWideOn, get (pGlueOn));
}

juce::String MasterBlock::formatValue (int i, float v) const
{
    const auto& s = getSpecs()[(size_t) i];
    if (s.unit == "ms" && i != pGlide) return v < 10.0f ? juce::String (v, 1) + " ms" : v < 1000.0f ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000.0f, v < 10000.0f ? 2 : 1) + " s";
    if (i == pTune) return (v > 0 ? "+" : "") + (std::abs (v - std::round (v)) < 0.005f ? juce::String (juce::roundToInt (v)) : juce::String (v, 2)) + " st";
    if (s.min == -100.0f && v > 0.5f) return "+" + juce::String (juce::roundToInt (v)) + "%";
    return Block::formatValue (i, v);
}

void MasterBlock::prepareImpl (double sr, int)
{
    filter.clear(); env.kill(); wide.prepare (sr); keysDown = 0; down.fill (false);
    for (auto& d : dirt) d.reset();
    for (auto& t : tape) t.assign ((size_t) juce::nextPowerOfTwo ((int) (sr * 3.0)), 0.0f);
    at = 0; delay = oldDelay = 0; speed = 1; backFade = 0; drop = dropTo = 1; stopGain = 1;
    sq = lowL = lowR = sideLp = sideLp2 = wl = wr = toneL = toneR = level = 0;
}

void MasterBlock::processImpl (juce::AudioBuffer<float>& buf, int n) noexcept
{
    const double sr = sampleRate;
    auto on = [&] (int p) { return get (p) > 0.5f; };
    float* l = buf.getWritePointer (0); float* r = buf.getNumChannels() > 1 ? buf.getWritePointer (1) : l;
    if (auto* b = RigBuses::current)
    {
        const bool p = on (pPlayOn);
        b->playing = { p ? getChoice (pVMode) - 1 : -1, p ? get (pGlide) : 0.0f, p ? get (pAnalog) : 0.0f, p ? get (pTune) : 0.0f };
        if (on (pThickOn)) { b->playing.unison = juce::roundToInt (get (pUnison)); b->playing.detune = get (pDetune) * 0.01f; b->playing.down = get (pOctDown) * 0.01f; b->playing.up = get (pOctUp) * 0.01f; }
    }
    // the keys: the filter's envelope, and where a rhythm that starts with the key starts
    rhythm.begin (*this, pRhythm, 4, sr, (double) bpmIfFree.load (std::memory_order_relaxed));
    env.set (sr, get (pEAtk), get (pEDec), get (pESus) * 0.01f, get (pERel));
    if (const auto* ev = RigMidi::events)
        for (auto it = ev->findNextSamplePosition (RigIo::offset); it != ev->cend(); ++it)
        {
            const auto meta = *it; if (meta.samplePosition - RigIo::offset >= n) break;
            const auto m = meta.getMessage(); const auto k = (size_t) juce::jlimit (0, 127, m.getNoteNumber());
            if (m.isNoteOn()) { if (keysDown == 0) rhythm.firstKey(); if (! down[k]) { down[k] = true; ++keysDown; } note = (float) m.getNoteNumber(); env.start(); }
            else if (m.isNoteOff()) { if (down[k]) { down[k] = false; if (--keysDown == 0) env.stop(); } }
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { down.fill (false); keysDown = 0; env.stop(); }
        }
    noteNow += (note - noteNow) * (1.0f - std::exp (-(float) n / (0.004f * (float) sr)));

    if (on (pDirtOn))
    {
        const int type = getChoice (pDirtType); const float d = get (pDrive) * 0.01f, mix = get (pDirtMix) * 0.01f, out = dbToGain (get (pDirtOut));
        // tone: down it darkens, up it leaves alone
        const float k = 1.0f - std::exp (-tau * 500.0f * std::exp2 (get (pTone) * 0.01f * 5.4f) / (float) sr);
        for (int i = 0; i < n; ++i)
        {
            toneL += k * (dirt[0].process (type, l[i] * 1.4f, d, (float) sr) - toneL); toneR += k * (dirt[1].process (type, r[i] * 1.4f, d, (float) sr) - toneR);
            l[i] += (toneL * 0.8f * out - l[i]) * mix; r[i] += (toneR * 0.8f * out - r[i]) * mix;
        }
    }
    {
        const bool f = on (pFilterOn); const int type = getChoice (pFType); const float cut = get (pFCut), res = get (pFRes) * 0.01f, amt = get (pFEnv) * 0.01f, key = get (pFKey) * 0.01f;
        for (int s = 0; s < n; s += 16)
        {
            const int m = juce::jmin (16, n - s);
            const float hz = cut * std::exp2 (key * (noteNow - 60.0f) / 12.0f + amt * 6.0f * env.level);
            if (f) filter.run (type, hz, res, sr, l + s, r + s, m);
            for (int i = 0; i < m; ++i) env.next();
            liveCut.store (hz, std::memory_order_relaxed);
        }
    }
    if (on (pTapeOn))
    {
        const int mask = (int) tape[0].size() - 1; const float age = get (pAge) * 0.01f, warble = get (pWarble) * 0.01f, flut = get (pFlutter) * 0.01f, hiss = get (pHiss) * 0.01f, drops = get (pDrops) * 0.01f;
        const bool stop = on (pStop);
        const double base = 0.0035 * sr + warble * warble * 0.0045 * sr;
        const float lpK = 1.0f - std::exp (-tau * 16000.0f * std::exp2 (-3.1f * age) / (float) sr), hpK = 1.0f - std::exp (-tau * (12.0f + 60.0f * age * age) / (float) sr), g = 1.0f + 2.2f * age;
        auto read = [&] (int c, double back) { back = juce::jlimit (1.0, (double) mask - 4.0, back); const int i = (int) back; const float f = (float) (back - i); const auto& t = tape[c]; const float a = t[(size_t) ((at - i) & mask)]; return a + (t[(size_t) ((at - i - 1) & mask)] - a) * f; };
        for (int i = 0; i < n; ++i)
        {
            tape[0][(size_t) at] = l[i]; tape[1][(size_t) at] = r[i];
            if (--wanderLeft <= 0) { wanderLeft = (int) (sr * (0.2 + 0.6 * rng.nextDouble())); wanderTo = rng.nextDouble() * 2.0 - 1.0; }
            wander += (wanderTo - wander) * 1.4 / sr;
            wowPh += (0.55 + 0.25 * wander) / sr; flutPh += (7.3 + 1.5 * wander) / sr; if (wowPh > 1) wowPh -= 1; if (flutPh > 1) flutPh -= 1;
            const double wow = warble * warble * (std::sin (tau * wowPh) + 0.9 * wander) * 0.0019 * sr + flut * flut * std::sin (tau * flutPh) * 0.00016 * sr;
            // the reels slow to nothing, and come back up to speed
            if (stop)
            {
                speed = juce::jmax (0.0, speed - 1.0 / (0.9 * sr)); delay += 1.0 - speed; if (delay > mask - 10) delay = mask - 10; stopGain = (float) juce::jmin (1.0, speed * 6.0); backFade = 0;
            }
            else if (speed < 1.0) { if (backFade <= 0) { backFade = 1; } speed = 1.0; oldDelay = delay; delay = 0; }
            float a = read (0, base + wow + delay) * (stop ? stopGain : 1.0f), b = read (1, base + wow + delay) * (stop ? stopGain : 1.0f);
            if (backFade > 0) { a *= (float) (1.0 - backFade); b *= (float) (1.0 - backFade); backFade -= 1.0 / (0.03 * sr); }
            if (--dropLeft <= 0) { dropLeft = (int) (sr * (0.03 + 0.22 * rng.nextDouble())); dropTo = rng.nextFloat() < drops * 0.45f ? 1.0f - drops * (0.4f + 0.6f * rng.nextFloat()) : 1.0f; }
            drop += (dropTo - drop) * (float) (90.0 / sr);
            level = juce::jmax (std::abs (a) + std::abs (b), level * (1.0f - 0.6f / (float) sr));
            hissLp += 0.45f * ((rng.nextFloat() * 2 - 1) - hissLp);
            const float hs = (rng.nextFloat() * 2 - 1 - hissLp) * hiss * hiss * 0.05f * juce::jmin (1.0f, level * 12.0f);
            float* ch[2] { &a, &b };
            for (int c = 0; c < 2; ++c) { float x = *ch[c]; x += (dsp::fastTanh (x * g) / (1.0f + 0.9f * age) - x) * juce::jmin (1.0f, age * 1.6f); ageLp[c] += lpK * (x - ageLp[c]); x = age > 0.01f ? ageLp[c] : x; ageHp[c] += hpK * (x - ageHp[c]); *ch[c] = (x - ageHp[c]) * drop + hs; }
            l[i] = a; r[i] = b; at = (at + 1) & mask;
            if ((i & 15) == 0) liveWow.store ((float) (wow / (0.004 * sr)), std::memory_order_relaxed);
        }
    }
    else { speed = 1; delay = 0; }
    if (on (pGlueOn))
    {
        const float s = get (pSqueeze) * 0.01f, weight = get (pWeight) * 0.01f, out = dbToGain (get (pOut));
        const float thr = dbToGain (-6.0f - 26.0f * s), ratio = 1.0f - 1.0f / (1.0f + 5.0f * s), makeup = dbToGain (s * 9.0f);
        const float atk = 1.0f - std::exp (-1.0f / (0.012f * (float) sr)), rel = 1.0f - std::exp (-1.0f / (0.16f * (float) sr)), wk = 1.0f - std::exp (-tau * 85.0f / (float) sr);
        for (int i = 0; i < n; ++i)
        {
            const float pk = juce::jmax (std::abs (l[i]), std::abs (r[i])), over = pk > thr ? 20.0f * std::log10 (pk / thr) * ratio : 0.0f;
            sq += (over - sq) * (over > sq ? atk : rel);
            const float g = dbToGain (-sq) * makeup;
            float a = l[i] * g, b = r[i] * g;
            // weight: the bottom, thickened and pushed forward
            lowL += wk * (a - lowL); lowR += wk * (b - lowR); wl += wk * (lowL - wl); wr += wk * (lowR - wr);
            a += dsp::fastTanh (wl * (1.0f + 3.0f * weight)) * weight * 0.9f; b += dsp::fastTanh (wr * (1.0f + 3.0f * weight)) * weight * 0.9f;
            l[i] = a * out; r[i] = b * out;
        }
        liveSqueeze.store (sq, std::memory_order_relaxed);
    }
    if (on (pWideOn) && l != r)
    {
        const float w = get (pWidth) * 0.01f, mono = get (pMono), mk = 1.0f - std::exp (-tau * mono / (float) sr);
        if (const float d = get (pDim) * 0.01f; d > 0.002f || dimmed) { dimmed = d > 0.002f; wide.process (l, r, n, d, get (pDimSize) * 0.01f, 0.4f, juce::jmax (90.0f, mono)); }
        for (int i = 0; i < n; ++i)
        {
            const float mid = 0.5f * (l[i] + r[i]); float side = 0.5f * (l[i] - r[i]);
            if (mono > 21.0f) { sideLp += mk * (side - sideLp); const float h = side - sideLp; sideLp2 += mk * (h - sideLp2); side = h - sideLp2; }
            side *= w; l[i] = mid + side; r[i] = mid - side;
        }
    }
    if (rhythm.on) rhythm.gate (l, r, n);
    liveStep.store ((keysDown > 0 || RigIo::ppq >= 0.0) ? rhythm.liveIndex() : -1, std::memory_order_relaxed);
    rhythm.advance (n);
}

//==============================================================================
CloudBlock::CloudBlock() : Block (NodeType::Cloud, {
        P ("mix", "Mix", 0.0f, 100.0f, 45.0f, "%").rand (20.0f, 80.0f), P ("size", "Size", 15.0f, 1500.0f, 260.0f, "ms").mid (220.0f).rand (40.0f, 900.0f), P ("scatter", "Scatter", 0.0f, 100.0f, 60.0f, "%").rand (20.0f, 100.0f),
        P ("pitch", "Pitch", -24.0f, 24.0f, 0.0f, "st").dec (0).fixed(), Toggle ("freeze", "Freeze", false) }) {}

void CloudBlock::prepareImpl (double sr, int) { bufL.assign ((size_t) (sr * 6.0), 0.0f); bufR.assign (bufL.size(), 0.0f); at = 0; quiet = 1 << 30; wasFrozen = false; wetNow = 0; for (auto& g : grains) g.on = false; }

void CloudBlock::processImpl (juce::AudioBuffer<float>& buf, int n) noexcept
{
    float* l = buf.getWritePointer (0); float* r = buf.getNumChannels() > 1 ? buf.getWritePointer (1) : l;
    const float amt = get (pMix) * 0.01f, ms0 = get (pSize), scatter = get (pScatter) * 0.01f; const bool frozen = get (pFreeze) > 0.5f; const int size = (int) bufL.size();
    if (size < 1000) return;
    float pk = 0; for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (l[i]), std::abs (r[i]));
    if (pk > 1.0e-4f) quiet = 0; else if (quiet < (1 << 29)) quiet += n;
    if (frozen && ! wasFrozen) frozenAt = at;
    wasFrozen = frozen;
    const bool asleep = quiet > size && ! frozen;
    const double sr = sampleRate, step0 = std::exp2 (get (pPitch) / 12.0), every = juce::jmax (40.0, ms0 * 0.001 * sr / (5.0 + 5.0 * scatter)), reach = (0.02 + scatter * (frozen ? 1.6 : 3.4)) * sr;
    for (int i = 0; i < n; ++i)
    {
        if (! frozen) { bufL[(size_t) at] = l[i]; bufR[(size_t) at] = r[i]; if (++at >= size) at = 0; }
        wetNow += (amt - wetNow) * 0.0004f;
        if (! asleep && (untilGrain -= 1.0) <= 0.0)
        {
            untilGrain = every * (1.0 + 0.6 * scatter * (dice.nextDouble() * 2.0 - 1.0));
            for (auto& g : grains)
            {
                if (g.on) continue;
                g.on = true; g.age = 0; g.len = juce::jmax (64, (int) (ms0 * 0.001 * sr * (1.0 + 0.5 * scatter * (dice.nextDouble() - 0.5))));
                const float odd = dice.nextFloat(); g.step = step0 * (odd < 0.16f * scatter ? 2.0 : odd < 0.26f * scatter ? 0.5 : 1.0) * (1.0 + 0.004 * scatter * (dice.nextDouble() - 0.5));
                if (dice.nextFloat() < 0.4f * scatter) g.step = -g.step;
                double back = 32.0 + reach * dice.nextDouble();
                if (g.step > 0) back = juce::jmax (back, (g.step - (frozen ? 0.0 : 1.0)) * g.len + 32.0);     // never past what has been written
                back = juce::jmin (back, (double) size - (double) g.len * 1.2 * (std::abs (g.step) + 1.0) - 64.0); g.at = (double) (frozen ? frozenAt : at) - juce::jmax (32.0, back);
                const float p = 0.5f + (dice.nextFloat() - 0.5f) * (0.3f + 0.7f * scatter); g.gl = std::sqrt (1.0f - p) * 0.62f; g.gr = std::sqrt (p) * 0.62f;
                break;
            }
        }
        float a = 0, b = 0;
        for (auto& g : grains)
        {
            if (! g.on) continue;
            const float w = 0.5f - 0.5f * std::cos (tau * (float) g.age / (float) g.len);
            double q = g.at; while (q < 0) q += size; while (q >= size) q -= size;
            const int k = (int) q, m = k + 1 < size ? k + 1 : 0; const float f = (float) (q - k);
            a += w * g.gl * (bufL[(size_t) k] + (bufL[(size_t) m] - bufL[(size_t) k]) * f); b += w * g.gr * (bufR[(size_t) k] + (bufR[(size_t) m] - bufR[(size_t) k]) * f);
            g.at = q + g.step; if (++g.age >= g.len) g.on = false;
        }
        const float dry = 1.0f - 0.75f * wetNow * wetNow; l[i] = l[i] * dry + a * wetNow; r[i] = r[i] * dry + b * wetNow;
    }
}
} // namespace rig
