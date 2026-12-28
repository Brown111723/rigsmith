#include "Preview.h"

namespace rig
{
Preview Preview::render (const juce::ValueTree& state, int note, double held, double total, double rate)
{
    juce::ScopedNoDenormals quick;
    Preview p;
    p.rate = rate;
    LayerBlock b;
    b.fromState (state);
    b.prepare (rate, 64);
    b.slot = 0;
    const int n = (int) (total * rate) / 64 * 64, off = (int) (held * rate) / 64 * 64;
    p.l.resize ((size_t) n); p.r.resize ((size_t) n);
    RigBuses buses;
    buses.prepare (64);
    if (b.getChoice (LayerBlock::pModBy) == 1) b.slot = 1;    // it must not hear itself
    double ph = 0;
    const double inc = 440.0 * std::exp2 ((note + b.get (LayerBlock::pTune) - 69) / 12.0) / rate;
    juce::AudioBuffer<float> buf (2, 64);
    // (whatever is playing on this thread keeps its own)
    auto* const wasEvents = RigMidi::events; auto* const wasBuses = RigBuses::current;
    const auto wasOffset = RigIo::offset; const auto wasBpm = RigIo::bpm, wasPpq = RigIo::ppq;
    RigIo::offset = 0; RigIo::bpm = 120.0; RigIo::ppq = -1.0;
    RigBuses::current = &buses;
    for (int at = 0; at < n; at += 64)
    {
        juce::MidiBuffer m;
        if (at == 0) m.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
        if (at == off) m.addEvent (juce::MidiMessage::noteOff (1, note), 0);
        RigMidi::events = &m;
        for (int i = 0; i < 64; ++i)
        {
            ph += inc; ph -= std::floor (ph);
            const float x = at < off ? (float) (0.45 * (2.0 * ph - 1.0)) : 0.0f;
            for (int k = 0; k < 4; ++k) if (k != b.slot.load()) buses.layers[(size_t) k][(size_t) i] = x;
            buses.heard[0][(size_t) i] = buses.heard[1][(size_t) i] = x;
        }
        buf.clear();
        b.process (buf, 64);
        std::copy_n (buf.getReadPointer (0), 64, p.l.begin() + at);
        std::copy_n (buf.getReadPointer (1), 64, p.r.begin() + at);
    }
    RigMidi::events = wasEvents; RigBuses::current = wasBuses;
    RigIo::offset = wasOffset; RigIo::bpm = wasBpm; RigIo::ppq = wasPpq;
    return p;
}

float Preview::loudness() const
{
    const int win = (int) (rate * 0.3), hop = win / 3;
    double best = 0;
    for (int a = 0; a + win <= (int) l.size(); a += hop)
    {
        double s = 0;
        for (int i = a; i < a + win; ++i) s += 0.5 * ((double) l[(size_t) i] * l[(size_t) i] + (double) r[(size_t) i] * r[(size_t) i]);
        best = juce::jmax (best, s / win);
    }
    return (float) (10.0 * std::log10 (best + 1.0e-12));
}
} // namespace rig
