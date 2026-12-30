// Recordings: what is heard in a file, a folder of them, and a layer playing one.
#include "Engine/Layer.h"
#include "Engine/Preview.h"
#include "Engine/Shelves.h"
#include <iostream>
using namespace rig;

namespace
{
constexpr double sr = 44100.0;
using Buf = juce::AudioBuffer<float>;
void write (const Buf& b, const juce::File& f)
{
    f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::OutputStream> os = f.createOutputStream();
    if (auto wr = w.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (b.getNumChannels()).withBitsPerSample (24))) wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
Buf make (double seconds, std::function<float (double)> f) { Buf b (2, (int) (seconds * sr)); for (int i = 0; i < b.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, f (i / sr)); return b; }
double hz (int note) { return 440.0 * std::exp2 ((note - 69) / 12.0); }
float saw (double t, double f) { double y = 0; for (int h = 1; h < 14; ++h) y += std::sin (6.283185307 * f * h * t) / h; return (float) (y * 0.4); }
/** The pitch of a stretch, by its repeats. */
double pitchOf (const std::vector<float>& x, double rate, double from, double to)
{
    const int a = (int) (from * rate), n = (int) ((to - from) * rate) / 2; double best = -1; int at = 1;
    std::vector<double> r; for (int t = 0; t < (int) (rate / 40); ++t) { double s = 0, p = 1e-12, q = 1e-12; for (int i = 0; i < n; i += 2) { const double u = x[(size_t) (a + i)], v = x[(size_t) (a + i + t)]; s += u * v; p += u * u; q += v * v; } r.push_back (s / std::sqrt (p * q)); }
    for (int t = (int) (rate / 1000); t + 1 < (int) r.size(); ++t) best = juce::jmax (best, r[(size_t) t]);
    for (int t = (int) (rate / 1000); t + 1 < (int) r.size(); ++t) if (r[(size_t) t] > best * 0.93 && r[(size_t) t] >= r[(size_t) t - 1] && r[(size_t) t] >= r[(size_t) t + 1]) { at = t; break; }
    return rate / at;
}
double level (const std::vector<float>& x, double rate, double from, double to) { double s = 0; const int a = (int) (from * rate), b = juce::jmin ((int) x.size(), (int) (to * rate)); for (int i = a; i < b; ++i) s += x[(size_t) i] * x[(size_t) i]; return 10 * std::log10 (s / juce::jmax (1, b - a) + 1e-20); }
}

void recordingTests (std::function<void (bool, const juce::String&)> check)
{
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("recordings test"); dir.deleteRecursively(); dir.createDirectory();
    juce::Random rng (3);
    auto kick = [] (double u) { return u < 0 ? 0.0f : (float) (std::sin (6.283 * (50 * u + 6 * (1 - std::exp (-u * 40)))) * std::exp (-u * 14)); };
    auto tick = [&rng] (double u) { return u < 0 ? 0.0f : (rng.nextFloat() - 0.5f) * (float) std::exp (-u * 60); };
    write (make (3.0, [&] (double t) { return (rng.nextFloat() - 0.5f) * (float) std::exp (-t * 6) + kick (t); }), dir.getChildFile ("Container slam.wav"));
    // two bars at 100 BPM: 4.8 seconds, no tempo in its name
    write (make (4.8, [&] (double t) { const double b = t * 100 / 60; return 0.8f * kick ((b - std::floor (b)) * 0.6) + 0.5f * tick ((b * 2 - std::floor (b * 2)) * 0.3); }), dir.getChildFile ("Press room.wav"));
    write (make (60.0 / 137 * 8, [&] (double t) { const double b = t * 137 / 60; return kick ((b - std::floor (b)) * 60 / 137); }), dir.getChildFile ("Dark_137bpm_F#m.wav"));
    write (make (4.0, [&] (double t) { return saw (t, hz (45)) * (float) juce::jmin (1.0, t * 4); }), dir.getChildFile ("Bowed thing.wav"));
    write (make (3.0, [&] (double) { return (rng.nextFloat() - 0.5f) * 0.4f; }), dir.getChildFile ("Air.wav"));
    dir.getChildFile ("notes.txt").replaceWithText ("not a sound"); dir.getChildFile ("Broken.wav").replaceWithText ("not a sound either");

    SoundFolder::home() = dir.getChildFile ("list").getChildFile ("My sounds.json");
    auto& f = SoundFolder::get(); f.choose (dir); f.wait (60000);
    auto facts = [&] (const char* n) { for (auto& e : f.all()) if (e.name == n) return e.facts; return RecordingFacts(); };
    for (auto& e : f.all()) std::cout << "      " << e.name << ": " << RecordingFacts::kindNames()[e.facts.kind] << ", " << e.facts.about() << ", " << juce::roundToInt (e.facts.bright) << " Hz" << std::endl;
    check (f.count() == 5, "a folder's sounds are found, and only them (" + juce::String (f.count()) + ")");
    check (facts ("Container slam").kind == RecordingFacts::Hit && facts ("Air").kind == RecordingFacts::Noise, "a hit is a hit and noise is noise");
    check (facts ("Bowed thing").kind == RecordingFacts::Tone && std::abs (facts ("Bowed thing").root - 45.0f) < 0.3f, "a held note is a tone, and its note is known (" + juce::String (facts ("Bowed thing").root, 2) + ")");
    check (std::abs (facts ("Press room").bpm - 100.0) < 0.5 && facts ("Press room").beats == 8, "a loop's tempo is heard (" + juce::String (facts ("Press room").bpm, 1) + ")");
    check (std::abs (facts ("Dark_137bpm_F#m").bpm - 137.0) < 0.1 && juce::roundToInt (facts ("Dark_137bpm_F#m").root) % 12 == 6, "a name's tempo and key are read");

    juce::String err; LayerBlock b; const auto tone = dir.getChildFile ("Bowed thing.wav").getFullPathName(), loop = dir.getChildFile ("Press room.wav").getFullPathName();
    check (b.loadSample (tone, err), "a layer loads one " + err); b.set (LayerBlock::pSource, 2); b.set (LayerBlock::pAVel, 0);
    auto play = [&] (int mode, int note, double held, double total) { b.set (LayerBlock::pSMode, (float) mode); return Preview::render (b.toState(), note, held, total, 44100.0); };
    b.set (LayerBlock::pSGrain, 200); juce::StringArray off; for (int mode : { 0, 1, 2, 3 }) for (int note : { 40, 45, 52 }) { const auto p = play (mode, note, 2.0, 2.2); const double got = 69 + 12 * std::log2 (pitchOf (p.l, 44100.0, 1.0, 1.6) / 440.0); if (std::abs (got - note) > 0.35) off.add (juce::String (mode) + " at " + juce::String (note) + " gives " + juce::String (got, 2)); }
    check (off.isEmpty(), "it plays in tune with the keys, however it is played " + off.joinIntoString ("; "));
    { const auto whole = play (0, 45, 8.0, 8.1), round = play (1, 45, 8.0, 8.1); check (level (whole.l, 44100, 5, 7.5) < -80 && level (round.l, 44100, 5, 7.5) > -24, "whole, it ends; looped, it goes on"); }
    { double worst = 100, best = -100; b.set (LayerBlock::pSStart, 20); const auto p = play (1, 45, 12.0, 12.1); b.set (LayerBlock::pSStart, 0); for (double t = 1; t < 11.5; t += 0.02) { const double v = level (p.l, 44100, t, t + 0.04); worst = juce::jmin (worst, v); best = juce::jmax (best, v); } check (best - worst < 5, "with no hole where it goes round (" + juce::String (best - worst, 1) + " dB)"); }
    { double worst = 100, best = -100; const auto p = play (2, 47, 6.0, 6.1); for (double t = 0.6; t < 3.4; t += 0.02) { const double v = level (p.l, 44100, t, t + 0.04); worst = juce::jmin (worst, v); best = juce::jmax (best, v); } check (best - worst < 5, "stretched, it stays smooth (" + juce::String (best - worst, 1) + " dB)"); }
    b.set (LayerBlock::pSGrain, 90); b.set (LayerBlock::pSPos, 50); b.set (LayerBlock::pSSpeed, 0); { const auto p = play (3, 45, 6.0, 6.1); check (level (p.l, 44100, 1, 5.5) > -30, "frozen, it goes on"); } b.set (LayerBlock::pSSpeed, 100); b.set (LayerBlock::pSPos, 0);
    {
        // 100 BPM, in a song at 120 (what Preview plays at): its beats fall on the song's
        b.loadSample (loop, err); const auto p = play (2, 60, 6.0, 6.1); double on = 0, between = 0; for (int k = 1; k < 10; ++k) { on += std::pow (10, level (p.l, 44100, k * 0.5 - 0.01, k * 0.5 + 0.07) / 10); between += std::pow (10, level (p.l, 44100, k * 0.5 - 0.12, k * 0.5 - 0.04) / 10); }
        check (on > between * 6, "stretched, a loop keeps the song's time (" + juce::String (on / between, 1) + ")");
    }
    { const auto a = play (4, 36, 1.0, 1.1), c = play (4, 37, 1.0, 1.1); double d = 0; for (size_t i = 0; i < a.l.size(); ++i) d += std::abs (a.l[i] - c.l[i]); check (b.recording()->facts.slices.size() >= 8 && level (a.l, 44100, 0, 0.1) > -40 && d > 10, "each key plays a slice of its own (" + juce::String ((int) b.recording()->facts.slices.size()) + ")"); }
    { b.loadSample (tone, err); b.set (LayerBlock::pSWave, 100); const auto p = play (3, 57, 2.0, 2.1); const double got = 69 + 12 * std::log2 (pitchOf (p.l, 44100.0, 1.0, 1.6) / 440.0); check (std::abs (got - 57) < 0.2, "made into a wave it still knows its notes (" + juce::String (got, 2) + ")"); b.set (LayerBlock::pSWave, 0); }
    { LayerBlock c; c.fromState (b.toState()); LayerBlock d; shelf::read (d, shelf::write (b)); check (c.isSample() && c.recording() == b.recording() && d.samplePath() == tone && d.isSample(), "a project keeps it, and so does a line of text"); }
    { LayerBlock c; auto s = b.toState().createCopy(); s.setProperty ("sample", "C:\\Users\\Someone\\Old folder\\Bowed thing.wav", nullptr); c.fromState (s); check (c.recording() != nullptr, "a sound that moved is found by its name"); s.setProperty ("sample", "/nowhere/Gone.wav", nullptr); c.fromState (s); const auto p = Preview::render (s, 45, 0.5, 0.6); check (c.recording() == nullptr && c.sampleName() == "Gone" && c.toState()["sample"].toString() == "/nowhere/Gone.wav" && level (p.l, 24000, 0, 0.5) < -100, "one that is gone is silent, and not forgotten"); }
    { bool fine = true; float peak = 0; for (int mode = 0; mode < 5; ++mode) for (int k = 0; k < 25; ++k) { b.loadSample (k % 2 ? loop : tone, err); for (int i = LayerBlock::pSStart; i <= LayerBlock::pSKeys; ++i) b.set (i, b.getSpecs()[(size_t) i].fromProportion (rng.nextFloat())); const auto p = play (mode, 24 + rng.nextInt (72), 0.5, 0.7); for (float x : p.l) { fine = fine && std::isfinite (x); peak = juce::jmax (peak, std::abs (x)); } } check (fine && peak < 6.0f, "nothing breaks at any setting (peak " + juce::String (peak, 2) + ")"); }
    { LayerBlock h; h.fromState (b.toState()); h.set (LayerBlock::pSource, 2); h.set (LayerBlock::pSMode, 2); const auto t0 = juce::Time::getMillisecondCounterHiRes(); Preview::render (h.toState(), 45, 9.9, 10.0, 48000.0); std::cout << "      one stretched note: " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / 100.0, 2) << "% of a core" << std::endl; }
    f.choose (juce::File()); dir.deleteRecursively();
}
