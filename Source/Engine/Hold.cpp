#include "Hold.h"
#include "Synth.h"
#include "Dsp.h"
#include <algorithm>

namespace rig
{
HoldBlock::HoldBlock() : Block (NodeType::Hold, {
        Toggle ("hold", "Hold", false).fixed(),
        Choice ("into", "Turns into", { "Endless string", "Dark choir", "Slow machine", "Frozen air" }, 0),
        P ("mix", "Mix", 0.0f, 100.0f, 55.0f, "%").fixed(),
        P ("swell", "Swell in", 0.02f, 10.0f, 0.6f, "s").mid (1.2f).dec (2).rand (0.1f, 3.0f),
        P ("letgo", "Let go", 0.05f, 15.0f, 2.0f, "s").mid (2.5f).dec (2).rand (0.5f, 6.0f),
        P ("drift", "Drift", 0.0f, 100.0f, 30.0f, "%").rand (10.0f, 80.0f),
        P ("dark", "Darken", 0.0f, 100.0f, 35.0f, "%").rand (10.0f, 75.0f),
        Choice ("foot", "Foot pedal", { "Off", "Sustain pedal", "Any pedal" }, 1),
        Choice ("how", "The pedal", { "While held", "On, then off" }, 0) })
{}

juce::String HoldBlock::formatValue (int i, float v) const { if ((i == pSwell || i == pLet) && v < 0.995f) return juce::String (juce::roundToInt (v * 1000)) + " ms"; return Block::formatValue (i, v); }

void HoldBlock::randomise (juce::Random& r, float amount)
{
    // how it is pressed is yours
    const float on = getBase (pOn), foot = getBase (pFoot), how = getBase (pHow); Block::randomise (r, amount); set (pOn, on); set (pFoot, foot); set (pHow, how);
}

juce::ValueTree HoldBlock::toState() const
{
    auto v = Block::toState(); v.removeProperty ("p_hold", nullptr);    // (nothing is ringing when it is opened)
    const juce::SpinLock::ScopedLockType sl (moveLock); juce::String s; for (int i = 0; i < numMoves.load(); ++i) s << juce::String (moves[(size_t) i].beat, 6) << (moves[(size_t) i].down ? "+ " : "- ");
    if (s.isNotEmpty()) v.setProperty ("presses", s.trim(), nullptr); return v;
}
void HoldBlock::fromState (const juce::ValueTree& v)
{
    Block::fromState (v); const auto t = juce::StringArray::fromTokens (v["presses"].toString(), " ", ""); const juce::SpinLock::ScopedLockType sl (moveLock); int n = 0;
    for (auto& m : t) if (m.length() > 1 && n < maxMoves) moves[(size_t) n++] = { m.dropLastCharacters (1).getDoubleValue(), m.endsWithChar ('+') };
    numMoves = n;
}

int HoldBlock::pressAll (Node& root)
{
    std::vector<HoldBlock*> all; bool any = false; visitNodes (root, [&] (Node& n) { if (auto* h = dynamic_cast<HoldBlock*> (&n); h != nullptr && ! h->bypassed.load()) { all.push_back (h); any = any || h->getBase (pOn) > 0.5f; } });
    for (auto* h : all) h->set (pOn, any ? 0.0f : 1.0f); return (int) all.size();
}

void HoldBlock::prepareImpl (double sr, int)
{
    order = sr > 50000.0 ? sr > 100000.0 ? 16 : 15 : 14; N = 1 << order; H = N / 4; fft = std::make_unique<juce::dsp::FFT> (order);
    const int len = N * 8; mask = len - 1; for (auto& r : ring) r.assign ((size_t) len, 0.0f);
    window.resize ((size_t) N); for (int i = 0; i < N; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N);
    for (auto* v : { &a0, &b0, &work, &work2 }) v->assign ((size_t) N, C());
    const size_t bins = (size_t) N / 2 + 1; tone.assign (bins, 1.0f); pitch.assign (bins, 0.0f); rough = pitch; toneDark = -1;
    for (auto& v : voices) { for (int k = 0; k < 3; ++k) { v.now[k].assign (bins, C()); v.nowR[k].assign (bins, C()); v.turn[k].assign (bins, C (1, 0)); v.mag[k].assign (bins, 0); v.magR[k].assign (bins, 0); } v.later.assign (bins, 0); v.laterR.assign (bins, 0); v.outL.assign ((size_t) N * 2, 0); v.outR = v.outL; v.live = v.up = false; v.stage = 0; v.env = 0; v.rng.setSeed (71); }
    written = onset = capAt = 0; waiting = was = pedal = pedalOn = playedOn = false; fast = slow = recent = 0; lastBeat = -1; holding = false; lp[0] = lp[1] = hp[0] = hp[1] = 0;
}

/** Whether it is held, by any of the things that can. */
bool HoldBlock::pressed (int) noexcept
{
    const int foot = getChoice (pFoot); bool down = false;
    if (foot > 0)
    {
        for (int cc = 64; cc < 120; ++cc) if ((cc == 64 || (foot == 2 && RigFeet::isSwitch (cc))) && RigFeet::value[(size_t) cc].load (std::memory_order_relaxed) >= 64) { down = true; break; }
        if (RigMidi::events != nullptr)
            for (const auto m : *RigMidi::events) { const auto msg = m.getMessage(); if (msg.isController() && (msg.getControllerNumber() == 64 || (foot == 2 && RigFeet::isSwitch (msg.getControllerNumber())))) pedal = msg.getControllerValue() >= 64; }
        down = down || pedal;
    }
    if (getChoice (pHow) == 1) { if (down && ! pedalOn) press(); pedalOn = down; down = false; } else pedalOn = down;
    bool on = down || get (pOn) > 0.5f;

    // the song: written while it is being recorded, done again when it plays
    const double at = RigIo::ppq;
    if (at < 0) { lastBeat = -1; playedOn = false; return on; }
    const juce::SpinLock::ScopedTryLockType sl (moveLock); if (! sl.isLocked()) return on || playedOn;
    int n = numMoves.load (std::memory_order_relaxed);
    if (RigIo::recording)
    {
        playedOn = false; const bool jumped = lastBeat < 0 || at < lastBeat || at > lastBeat + 1.0; const double from = jumped ? at : lastBeat;
        // what was here before makes way
        int keep = 0; for (int i = 0; i < n; ++i) if (moves[(size_t) i].beat < from || (! jumped && moves[(size_t) i].beat <= from) || moves[(size_t) i].beat > at + 1.0e-6) moves[(size_t) keep++] = moves[(size_t) i]; n = keep;
        bool before = false; int put = 0; while (put < n && moves[(size_t) put].beat <= at) before = moves[(size_t) put++].down;
        if (before != on && n < maxMoves) { for (int i = n; i > put; --i) moves[(size_t) i] = moves[(size_t) (i - 1)]; moves[(size_t) put] = { at, on }; ++n; }
        numMoves.store (n, std::memory_order_relaxed);
    }
    else { playedOn = false; for (int i = 0; i < n && moves[(size_t) i].beat <= at + 1.0e-5; ++i) playedOn = moves[(size_t) i].down; }
    lastBeat = at; return on || playedOn;
}

void HoldBlock::listen (Voice& v) noexcept
{
    // two looks a little apart say how each tone turns; a third, earlier one is somewhere for it to drift to
    juce::ignoreUnused (v); capAt = written; v.stage = 1; v.live = false; v.env = 0; v.left = 0; v.at = 0; v.walk = 0; std::fill (v.outL.begin(), v.outL.end(), 0.0f); std::fill (v.outR.begin(), v.outR.end(), 0.0f);
}

bool HoldBlock::analyse (Voice& v) noexcept
{
    const int bins = N / 2;
    auto look = [this] (juce::int64 from, std::vector<C>& to) { for (int i = 0; i < N; ++i) { const auto p = (size_t) ((from + i) & mask); const float w = window[(size_t) i]; work[(size_t) i] = C (ring[0][p] * w, ring[1][p] * w); } fft->perform (work.data(), to.data(), false); };
    auto sides = [this] (const std::vector<C>& z, int k, C& l, C& r) { const C a = z[(size_t) k], b = std::conj (z[(size_t) ((N - k) & (N - 1))]); l = 0.5f * (a + b); const C d = a - b; r = 0.5f * C (d.imag(), -d.real()); };
    switch (v.stage)
    {
        case 1: look (capAt - N - H, a0); break;
        case 2: look (capAt - N, b0); break;
        case 3:
        {
            const float per = juce::MathConstants<float>::twoPi * (float) H / (float) N;
            for (int k = 1; k < bins; ++k)
            {
                C al, ar, bl, br; sides (a0, k, al, ar); sides (b0, k, bl, br); const C as = al + ar, bs = bl + br; const float ml = std::abs (bl), mr = std::abs (br);
                v.mag[0][(size_t) k] = ml; v.magR[0][(size_t) k] = mr;
                v.now[0][(size_t) k] = ml > 1.0e-9f ? bl / ml : C (1, 0); v.nowR[0][(size_t) k] = mr > 1.0e-9f ? br / mr : C (1, 0);
                // (how far it turned, whole turns included: tone by tone, its exact pitch)
                const float expect = per * (float) k, d = std::arg (bs * std::conj (as)), off = d - expect, whole = off - juce::MathConstants<float>::twoPi * std::round (off / juce::MathConstants<float>::twoPi);
                rough[(size_t) k] = expect + whole;
            }
            break;
        }
        case 4:
        {
            // the tones round a peak turn together, or they would wander off each other
            const auto& m = v.mag[0]; pitch = rough; int last = 1, lastPeak = -1;
            auto lock = [&] (int from, int to, int peak) { for (int j = from; j < to; ++j) pitch[(size_t) j] = rough[(size_t) peak]; };
            for (int k = 3; k < bins - 2; ++k)
                if (m[(size_t) k] + v.magR[0][(size_t) k] > 1.0e-7f && m[(size_t) k] + v.magR[0][(size_t) k] >= m[(size_t) k - 1] + v.magR[0][(size_t) k - 1] && m[(size_t) k] + v.magR[0][(size_t) k] > m[(size_t) k + 1] + v.magR[0][(size_t) k + 1] && m[(size_t) k] + v.magR[0][(size_t) k] >= m[(size_t) k - 2] + v.magR[0][(size_t) k - 2] && m[(size_t) k] + v.magR[0][(size_t) k] > m[(size_t) k + 2] + v.magR[0][(size_t) k + 2])
                {
                    if (lastPeak >= 0) { int low = lastPeak; for (int j = lastPeak; j <= k; ++j) if (m[(size_t) j] + v.magR[0][(size_t) j] < m[(size_t) low] + v.magR[0][(size_t) low]) low = j; lock (last, low, lastPeak); last = low; }
                    lastPeak = k;
                }
            if (lastPeak >= 0) lock (last, bins, lastPeak);
            for (int k = 0; k < bins; ++k) v.turn[0][(size_t) k] = std::polar (1.0f, pitch[(size_t) k]); break;
        }
        case 5: spread (v, 1, 1, 2); break;
        case 6: spread (v, 2, 2, 1); break;
        case 7: { const auto back = std::min<juce::int64> ((juce::int64) (0.25 * sampleRate), std::max<juce::int64> (0, capAt - N - H - onset)); look (capAt - N - H - back, a0); for (int k = 1; k < bins; ++k) { C l, r; sides (a0, k, l, r); v.later[(size_t) k] = std::abs (l); v.laterR[(size_t) k] = std::abs (r); } break; }
        default: { float s = 0; for (int i = 0; i < N; ++i) { const auto p = (size_t) ((capAt - N + i) & mask); s += ring[0][p] * ring[0][p] + ring[1][p] * ring[1][p]; } const float rms = std::sqrt (s / (float) (2 * N)); // as loud as what was played, not as quiet as what was left of it
            v.loud = rms > 1.0e-6f ? juce::jlimit (1.0f, 8.0f, recent * 0.42f / rms) : 0.0f; v.stage = 0; v.live = rms > 1.0e-5f; v.up = true; return true; }
    }
    ++v.stage; return false;
}

/** The chord again at num / den of its pitch: each peak carried over whole. */
void HoldBlock::spread (Voice& v, int layer, int num, int den) noexcept
{
    const int bins = N / 2; auto& m = v.mag[0]; auto& r = v.magR[0];
    std::fill (v.mag[layer].begin(), v.mag[layer].end(), 0.0f); std::fill (v.magR[layer].begin(), v.magR[layer].end(), 0.0f);
    for (int k = 4; k < bins - 4; ++k)
    {
        const float here = m[(size_t) k] + r[(size_t) k]; bool peak = here > 1.0e-5f; for (int j = 1; j < 4 && peak; ++j) peak = here >= m[(size_t) (k - j)] + r[(size_t) (k - j)] && here > m[(size_t) (k + j)] + r[(size_t) (k + j)];
        if (! peak) continue;
        // where it lands, by how it turns
        const float turned = pitch[(size_t) k] * (float) num / (float) den; const int to = k * num / den; if (to < 3 || to > bins - 4) continue;
        const C t = std::polar (1.0f, turned);
        for (int j = -3; j < 4; ++j) { const auto d = (size_t) (to + j), s = (size_t) (k + j); if (m[s] + r[s] < v.mag[layer][d] + v.magR[layer][d]) continue; v.mag[layer][d] = m[s]; v.magR[layer][d] = r[s]; v.now[layer][d] = v.now[0][s]; v.nowR[layer][d] = v.nowR[0][s]; v.turn[layer][d] = t; }
    }
}

void HoldBlock::shapeTone() noexcept
{
    const float dark = get (pDark) * 0.01f; const int into = getChoice (pInto); if (std::abs (dark - toneDark) < 0.004f && into == toneInto) return; toneDark = dark; toneInto = into;
    const float top = (into == Choir ? 3800.0f : into == Air ? 16000.0f : 11000.0f) * std::pow (into == Air ? 0.25f : 0.045f, dark);
    for (int k = 0; k < N / 2; ++k)
    {
        const float f = (float) k * (float) sampleRate / (float) N, x = f / top; float g = 1.0f / (1.0f + x * x);
        if (into == Choir) { auto hill = [f] (float c, float w) { const float d = (f - c) / w; return 1.0f / (1.0f + d * d); }; g *= 0.25f + 1.5f * hill (430, 130) + 1.1f * hill (820, 160) + 0.5f * hill (2500, 300); }
        if (into == Air) { const float y = f / 420.0f; g *= y * y / (1.0f + y * y) * 1.6f; }
        tone[(size_t) k] = f < 25.0f ? 0.0f : g;
    }
}

void HoldBlock::next (Voice& v) noexcept
{
    shapeTone(); const int into = getChoice (pInto), bins = N / 2;
    static const float weight[4][3] { { 1, 0, 0 }, { 0.75f, 0.7f, 0 }, { 0.8f, 0.75f, 0 }, { 0.35f, 0, 0.9f } };
    const float drift = juce::jmax (get (pDrift) * 0.01f, into == Choir ? 0.35f : into == Air ? 0.25f : 0.0f), loose = drift * drift * 0.9f + (drift > 0 ? 0.015f : 0);
    // (it wanders between two moments of the chord)
    v.walk = juce::jlimit (0.0f, 1.0f, v.walk + (v.rng.nextFloat() - 0.5f) * drift * 0.5f); const float w2 = v.walk, w1 = 1.0f - w2;
    std::fill (work.begin(), work.end(), C()); juce::uint32 seed = (juce::uint32) v.rng.nextInt();
    auto rnd = [&seed] { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 8388608.0f - 1.0f; };
    for (int layer = 0; layer < 3; ++layer)
    {
        auto* p = v.now[layer].data(); auto* q = v.nowR[layer].data(); const auto* t = v.turn[layer].data(); const auto* m = v.mag[layer].data(); const auto* mr = v.magR[layer].data(); const float w = weight[into][layer];
        const bool two = layer == 0;
        for (int k = 1; k < bins; ++k)
        {
            if (m[k] + mr[k] < 1.0e-6f) continue;
            // on by one stretch, and a little astray: each side its own way
            C a = p[k] * t[k], b = q[k] * t[k]; if (loose > 0) { a *= C (1.0f, loose * rnd()); b *= C (1.0f, loose * rnd()); } a *= 1.5f - 0.5f * std::norm (a); b *= 1.5f - 0.5f * std::norm (b); if (std::norm (a) < 0.3f || std::norm (a) > 2) a = p[k]; if (std::norm (b) < 0.3f || std::norm (b) > 2) b = q[k]; p[k] = a; q[k] = b;
            if (w <= 0) continue; const float g = w * tone[(size_t) k], l = (two ? m[k] * w1 + v.later[(size_t) k] * w2 : m[k]) * g, r = (two ? mr[k] * w1 + v.laterR[(size_t) k] * w2 : mr[k]) * g;
            const C x = a * l, y = b * r; work[(size_t) k] += C (x.real() - y.imag(), x.imag() + y.real()); work[(size_t) (N - k)] += C (x.real() + y.imag(), -x.imag() + y.real());
        }
    }
    fft->perform (work.data(), work2.data(), true); const int size = (int) v.outL.size() - 1;
    for (int i = 0; i < N; ++i) { const auto d = (size_t) ((v.at + i) & size); const float w = window[(size_t) i] * (2.0f / 3.0f); v.outL[d] += work2[(size_t) i].real() * w; v.outR[d] += work2[(size_t) i].imag() * w; }
    v.left += H;
}

void HoldBlock::processImpl (juce::AudioBuffer<float>& b, int n) noexcept
{
    auto* l = b.getWritePointer (0); auto* r = b.getWritePointer (1); const float sr = (float) sampleRate;
    const float inPk = juce::jmax (b.getMagnitude (0, 0, n), b.getMagnitude (1, 0, n));
    {
        const float fu = 1.0f - std::exp (-1.0f / (0.001f * sr)), fd = 1.0f - std::exp (-1.0f / (0.03f * sr)), su = 1.0f - std::exp (-1.0f / (0.03f * sr)), sd = 1.0f - std::exp (-1.0f / (0.25f * sr)); float e = 0;
        for (int i = 0; i < n; ++i) { const auto p = (size_t) ((written + i) & mask); ring[0][p] = l[i]; ring[1][p] = r[i]; const float x = juce::jmax (std::abs (l[i]), std::abs (r[i])); fast += (x - fast) * (x > fast ? fu : fd); slow += (fast - slow) * (fast > slow ? su : sd); if (fast > slow * 1.6f + 0.002f && written + i - onset > (juce::int64) (0.06f * sr)) onset = written + i; e += l[i] * l[i] + r[i] * r[i]; }
        const float rms = std::sqrt (e / (float) (2 * n)); recent = juce::jmax (rms, recent * std::exp (-(float) n / (4.0f * sr))); written += n;
    }
    const bool now = pressed (n); holding.store (now, std::memory_order_relaxed);
    if (now && ! was) { waiting = true; waited = 0; for (auto& v : voices) v.up = false; }
    if (! now) { waiting = false; for (auto& v : voices) v.up = false; }
    was = now;
    if (waiting)
    {
        // the ring of it, not the pick: just after a strike, wait until that has gone
        waited += n; const auto since = written - onset;
        // (pressed in a silence: the next thing played)
        if (slow < 0.0007f) waited = juce::jmin (waited, (int) (0.05f * sr)); else if (written > N + H && (since >= N + H + (juce::int64) (0.05f * sr) || waited > (int) (0.5f * sr))) { waiting = false; voice = 1 - voice; auto& v = voices[(size_t) voice]; listen (v); v.up = true; }
    }
    const int size = N * 2 - 1, into = getChoice (pInto); const float mix = get (pMix) * 0.01f, level = mix * mix * 3.3f, in = 1.0f - std::exp (-1.0f / (juce::jmax (0.01f, get (pSwell) * 0.4f) * sr)), out = 1.0f - std::exp (-1.0f / (juce::jmax (0.02f, get (pLet) * 0.3f) * sr));
    const double perSample = (RigIo::bpm > 1.0 ? RigIo::bpm : 100.0) / 60.0 / sampleRate; if (RigIo::ppq >= 0) beat = RigIo::ppq;
    for (auto& v : voices)
    {
        if (v.stage > 0) { const bool hold = v.up; if (analyse (v)) { v.up = hold; next (v); } continue; }
        if (! v.live) continue;
        double at = beat;
        for (int i = 0; i < n; ++i)
        {
            if (v.left <= 0) next (v);
            const auto p = (size_t) (v.at & size); float x = v.outL[p], y = v.outR[p]; v.outL[p] = v.outR[p] = 0; ++v.at; --v.left;
            v.env += ((v.up ? 1.0f : 0.0f) - v.env) * (v.up ? in : out); float g = v.env * v.loud;
            if (into == Machine) { at += perSample; const double f = at - std::floor (at), s = at * 4.0 - std::floor (at * 4.0); const float beatNow = (float) std::exp (-3.2 * f), tick = (float) std::exp (-5.0 * s); const float thud = juce::jmin (1.0f, (float) f * 60.0f); x = dsp::fastTanh (x * g * 2.6f) * 0.62f * (0.16f + thud * (0.84f * beatNow + 0.18f * tick)); y = dsp::fastTanh (y * g * 2.6f) * 0.62f * (0.16f + thud * (0.84f * beatNow + 0.18f * tick)); g = 1.0f; }
            l[i] += x * g * level; r[i] += y * g * level;
        }
        if (! v.up && v.env < 1.0e-4f) { v.live = false; }
    }
    beat += perSample * n; livePhase.store (voices[(size_t) voice].env);
    updateMeters (inPk, juce::jmax (b.getMagnitude (0, 0, n), b.getMagnitude (1, 0, n)), 0.0f);
}
} // namespace rig
