#include "Nodes.h"

namespace rig
{
static const std::pair<NodeType, const char*> typeNames[] = {
    { NodeType::Chain, "chain" }, { NodeType::Split, "split" }, { NodeType::Nam, "nam" }, { NodeType::Ir, "ir" },
    { NodeType::Gate, "gate" }, { NodeType::Eq, "eq" }, { NodeType::Gain, "gain" }, { NodeType::Comp, "comp" },
    { NodeType::Plugin, "plugin" }, { NodeType::Limiter, "limiter" }, { NodeType::Expander, "expander" },
    { NodeType::Transient, "transient" }, { NodeType::Swell, "swell" }, { NodeType::Overdrive, "overdrive" },
    { NodeType::Fuzz, "fuzz" }, { NodeType::Boost, "boost" }, { NodeType::Crusher, "crusher" }, { NodeType::Wah, "wah" },
    { NodeType::Chorus, "chorus" }, { NodeType::Flanger, "flanger" }, { NodeType::Phaser, "phaser" },
    { NodeType::Tremolo, "tremolo" }, { NodeType::Vibe, "vibe" }, { NodeType::Rotary, "rotary" },
    { NodeType::Delay, "delay" }, { NodeType::Reverb, "reverb" }, { NodeType::Pitch, "pitch" },
    { NodeType::Tuner, "tuner" }, { NodeType::Analyzer, "analyzer" }, { NodeType::Modulator, "modulator" }, { NodeType::Distortion, "distortion" },
    { NodeType::Cab, "cab" }, { NodeType::BassDrive, "bassdrive" },
    { NodeType::Amp, "amp" }, { NodeType::AcousticBody, "acousticbody" }, { NodeType::AcousticPre, "acousticpre" },
    { NodeType::VoiceStrip, "voicestrip" }, { NodeType::DeEsser, "deesser" }, { NodeType::PitchCorrect, "pitchcorrect" },
    { NodeType::Harmonizer, "harmonizer" }, { NodeType::TubeAmp, "tubeamp" }, { NodeType::Send, "send" }, { NodeType::Return, "return" }, { NodeType::Synth, "synth" }, { NodeType::Sampler, "sampler" },
    { NodeType::Dimension, "dimension" }, { NodeType::Hold, "hold" }, { NodeType::Ghost, "ghost" }, { NodeType::Punish, "punish" }, { NodeType::Motion, "motion" }, { NodeType::Engine, "engine" }, { NodeType::Layer, "layer" }, { NodeType::Master, "synmaster" }, { NodeType::Cloud, "cloud" }, { NodeType::Object, "object" }
};

const std::vector<NodeType>& sourceTypes()
{
    static const std::vector<NodeType> t { NodeType::Synth, NodeType::Sampler, NodeType::Engine };
    return t;
}

const std::vector<std::pair<juce::String, std::vector<NodeType>>>& builtInGroups()
{
    static const std::vector<std::pair<juce::String, std::vector<NodeType>>> groups {
        { "Dynamics",       { NodeType::Gate, NodeType::Comp, NodeType::Limiter, NodeType::Expander, NodeType::Transient, NodeType::Swell } },
        { "Drive",          { NodeType::Overdrive, NodeType::Distortion, NodeType::Fuzz, NodeType::Boost, NodeType::Crusher, NodeType::Punish } },
        { "Amp & Cabinet",  { NodeType::TubeAmp, NodeType::Amp, NodeType::Cab } },
        { "Bass",           { NodeType::BassDrive } },
        { "EQ & Filter",    { NodeType::Eq, NodeType::Wah } },
        { "Modulation",     { NodeType::Dimension, NodeType::Chorus, NodeType::Flanger, NodeType::Phaser, NodeType::Tremolo, NodeType::Vibe, NodeType::Rotary, NodeType::Motion, NodeType::Ghost } },
        { "Delay & Reverb", { NodeType::Delay, NodeType::Reverb, NodeType::Cloud, NodeType::Object, NodeType::Hold } },
        { "Pitch",          { NodeType::Pitch } },
        { "Acoustic & Vocal", { NodeType::AcousticBody, NodeType::AcousticPre, NodeType::VoiceStrip, NodeType::DeEsser, NodeType::PitchCorrect, NodeType::Harmonizer } },
        { "Utility",        { NodeType::Tuner, NodeType::Analyzer, NodeType::Gain } },
        { "Routing",        { NodeType::Send, NodeType::Return } } };
    return groups;
}

juce::String builtInMenuName (NodeType t)
{
    switch (t)
    {
        case NodeType::Gate:      return "Noise Gate";
        case NodeType::Comp:      return "Compressor";
        case NodeType::Limiter:   return "Limiter";
        case NodeType::Expander:  return "Expander";
        case NodeType::Transient: return "Transient Shaper";
        case NodeType::Swell:     return "Auto Swell (violin swells)";
        case NodeType::Overdrive: return "Overdrive";
        case NodeType::Distortion: return "Distortion";
        case NodeType::BassDrive: return "Bass Preamp / Drive";
        case NodeType::Cab:       return "Cabinet (speaker + mic, no IR needed)";
        case NodeType::Amp:       return "Amp (26 tube and solid-state amps)";
        case NodeType::TubeAmp:   return "Tube Amp (built part by part)";
        case NodeType::AcousticBody: return "Acoustic Sim (electric to acoustic)";
        case NodeType::AcousticPre:  return "Acoustic Preamp / DI";
        case NodeType::VoiceStrip:   return "Vocal Strip (channel strip)";
        case NodeType::DeEsser:      return "De-Esser";
        case NodeType::PitchCorrect: return "Pitch Correct (auto-tune)";
        case NodeType::Harmonizer:   return "Harmonizer (in key)";
        case NodeType::Fuzz:      return "Fuzz";
        case NodeType::Boost:     return "Clean Boost";
        case NodeType::Crusher:   return "Bit Crusher";
        case NodeType::Punish:    return "Punish (crushed parallel copy)";
        case NodeType::Motion:    return "Motion (rhythmic gate, pan and filter)";
        case NodeType::Eq:        return "Studio EQ";
        case NodeType::Wah:       return "Wah / Auto-Wah";
        case NodeType::Chorus:    return "Chorus";
        case NodeType::Hold:      return "Hold (a chord that never ends)";
        case NodeType::Ghost:     return "Ghost (haunted by another track)";
        case NodeType::Dimension: return "Dimension (wide and thick, no reverb)";
        case NodeType::Flanger:   return "Flanger";
        case NodeType::Phaser:    return "Phaser";
        case NodeType::Tremolo:   return "Tremolo";
        case NodeType::Vibe:      return "Uni-Vibe";
        case NodeType::Rotary:    return "Rotary Speaker";
        case NodeType::Delay:     return "Delay (digital / tape / ping-pong / dual)";
        case NodeType::Reverb:    return "Reverb (room / hall / plate / spring / shimmer)";
        case NodeType::Pitch:     return "Pitch / Octave / Doubler";
        case NodeType::Gain:      return "Volume / Pan";
        case NodeType::Tuner:     return "Tuner (strobe + needle)";
        case NodeType::Analyzer:  return "Analyzer (scopes, spectra, loudness, meters)";
        case NodeType::Send:      return "Send (to a bus)";
        case NodeType::Return:    return "Return (from a bus)";
        case NodeType::Synth:     return "Synth (wavetables, unison, filter)";
        case NodeType::Sampler:   return "Sampler (classic / stretch / granular)";
        case NodeType::Engine:    return "Synth Engine (FM, additive, physical, formant...)";
        case NodeType::Layer:     return "Synsmith layer (a wave or a modelled object)";
        case NodeType::Master:    return "Synsmith master (dirt, filter, tape, glue, rhythm)";
        case NodeType::Cloud:     return "Cloud (grains, freeze)";
        case NodeType::Object:    return "Resonator (a plate, a bell, strings... that rings to it)";
        default:                  return "Block";
    }
}

juce::String builtInShortName (NodeType t)
{
    const auto full = builtInMenuName (t);
    return full.upToFirstOccurrenceOf (" (", false, false);
}

juce::String builtInBlurb (NodeType t)
{
    switch (t)
    {
        case NodeType::Gate:      return "Cuts hiss and hum between notes. Advanced: keyed from the rig input, dual-band, lookahead";
        case NodeType::Comp:      return "Evens out your picking, adds sustain";
        case NodeType::Limiter:   return "Hard ceiling on peaks";
        case NodeType::Expander:  return "Gentle downward expansion";
        case NodeType::Transient: return "More or less pick attack";
        case NodeType::Swell:     return "Violin-style volume swells";
        case NodeType::Overdrive: return "10 classic overdrives: Tube Screamer, Klon, SD-1, OCD, Timmy, Soul Food, Morning Glory, OD-1, King of Tone, Lightspeed";
        case NodeType::Distortion: return "10 classic distortions: DS-1, RAT, Tube Screamer, Big Muff, Metal Zone, HM-2, Shredmaster, OCD, Distortion+, BE-OD";
        case NodeType::BassDrive: return "10 bass preamps and drives: SansAmp, Darkglass B3K / B7K / Alpha-Omega, SVT, M80, Bass Big Muff, ODB-3, Tone Hammer, Brassmaster";
        case NodeType::Cab:       return "10 guitar and 5 bass cabinets, 5 mics: drag the mic across the cone. No IR file needed";
        case NodeType::TubeAmp:   return "Every valve, cap and transformer solved as a circuit: 10 amps, pages like a modeller (preamp, power amp, supply, speaker)";
        case NodeType::Amp:       return "Twin, Deluxe, AC30, JC-120, Bassman, Plexi, JCM800, Rectifier, Mark IIC+, 5150, SLO and more, 4 bass amps, and Studio";
        case NodeType::AcousticBody: return "Your electric as a dreadnought, jumbo, parlour, nylon-string, 12-string or resonator";
        case NodeType::AcousticPre:  return "For an acoustic's own pickup: EQ, feedback notch, body image, comp (Venue DI, Platinum, Aura, Felix, PZ-Pre)";
        case NodeType::VoiceStrip:   return "Mic pre, tube warmth, comp, de-ess, EQ and gate (1073, API, SSL, VT-737, 610)";
        case NodeType::DeEsser:      return "Takes the harsh 's' off a vocal";
        case NodeType::PitchCorrect: return "Pulls a voice to the key: natural touch-up to robotic";
        case NodeType::Harmonizer:   return "One or two harmony voices that follow the key";
        case NodeType::Fuzz:      return "Thick fuzz, optional octave";
        case NodeType::Boost:     return "Clean level and tone boost";
        case NodeType::Crusher:   return "Lo-fi bits and sample rate";
        case NodeType::Punish:    return "A crushed, compressed and saturated copy under the sound: weight, aggression, the cinematic edge";
        case NodeType::Motion:    return "Tempo-synced patterns that pulse the volume, throw it across the stereo and sweep a filter: pulses, gates, stutters";
        case NodeType::Eq:        return "Draggable parametric bands";
        case NodeType::Wah:       return "Pedal, envelope or LFO wah";
        case NodeType::Chorus:    return "Classic shimmering chorus";
        case NodeType::Hold:      return "Press it and the chord that is ringing goes on for ever, while you play over it: a string, a choir, a slow machine or frozen air. By switch, foot pedal or the H key";
        case NodeType::Ghost:     return "Another track speaks through this one: a voice in the guitar, drums in a pad";
        case NodeType::Dimension: return "Turns something thin or mono wide and thick, with no reverb and no wobble. In mono it leaves the sound as it was";
        case NodeType::Flanger:   return "Jet sweeps with feedback";
        case NodeType::Phaser:    return "Swirling phase stages";
        case NodeType::Tremolo:   return "Volume or harmonic tremolo";
        case NodeType::Vibe:      return "Throbbing Uni-Vibe swirl";
        case NodeType::Rotary:    return "Leslie horn and drum";
        case NodeType::Object:    return "Your playing sets a modelled object ringing: a sheet of steel, a gong, a bridge cable, a chain. Or another track does";
        case NodeType::Cloud:     return "Scatters what it hears into grains: a haze, a shimmer, a frozen moment";
        case NodeType::Delay:     return "Digital, tape, ping-pong, dual";
        case NodeType::Reverb:    return "Room, hall, plate, spring, shimmer";
        case NodeType::Pitch:     return "Octaves, pitch shift, doubler";
        case NodeType::Gain:      return "Volume and pan";
        case NodeType::Tuner:     return "Strobe tuner - never in dice";
        case NodeType::Send:      return "Sends the signal here to a bus (1-4): carry on, or stop here like an amp's FX send";
        case NodeType::Return:    return "Brings a bus back in here - into another path, another amp's power section - added or in place of the signal";
        case NodeType::Analyzer:  return "18 meters and scopes: phase, spectrum, spectrogram, loudness, VU... - never in dice";
        case NodeType::Synth:     return "Two wavetable oscillators with unison, sub and noise, a filter and two envelopes";
        case NodeType::Sampler:   return "A sound played pitched, time-stretched or as a grain cloud. Layer them on a split";
        case NodeType::Engine:    return "Fifteen kinds of synthesis in one block: analogue, FM, phase distortion, additive, wavefolding, strings, struck metal, blown tubes, voices, noise, ring mod, sampled attacks, wave terrain, scanned, vector";
        default:                  return {};
    }
}

juce::String nodeTypeToString (NodeType t)
{
    for (auto& [type, name] : typeNames)
        if (type == t) return name;
    return "gain";
}

NodeType nodeTypeFromString (const juce::String& s)
{
    for (auto& [type, name] : typeNames)
        if (s == name) return type;
    return NodeType::Gain;
}

juce::String categoryName (Category c)
{
    switch (c)
    {
        case Category::Dynamics:   return "Dynamics";
        case Category::Drive:      return "Drive";
        case Category::Amp:        return "Amp";
        case Category::Cab:        return "Cab / IR";
        case Category::Eq:         return "EQ";
        case Category::Filter:     return "Filter / Wah";
        case Category::Modulation: return "Modulation";
        case Category::Delay:      return "Delay";
        case Category::Reverb:     return "Reverb";
        case Category::Pitch:      return "Pitch";
        case Category::Utility:    return "Utility";
        case Category::Routing:    return "Routing";
        case Category::Other:      return "Other";
        case Category::Source:     return "Sound source";
    }
    return "Other";
}

juce::Colour categoryColour (Category c)
{
    switch (c)
    {
        case Category::Dynamics:   return juce::Colour (0xfff0d264);  // yellow
        case Category::Drive:      return juce::Colour (0xffe86a5c);  // red
        case Category::Amp:        return juce::Colour (0xfff2a33a);  // amber
        case Category::Cab:        return juce::Colour (0xff6fd6c6);  // teal
        case Category::Eq:         return juce::Colour (0xff3dbe7a);  // green
        case Category::Filter:     return juce::Colour (0xff9fd85a);  // lime
        case Category::Modulation: return juce::Colour (0xff8ea7ff);  // blue
        case Category::Delay:      return juce::Colour (0xff5ac8fa);  // sky
        case Category::Reverb:     return juce::Colour (0xffc9a6ff);  // purple
        case Category::Pitch:      return juce::Colour (0xffff8fc7);  // pink
        case Category::Utility:    return juce::Colour (0xffb8bcc6);  // grey
        case Category::Routing:    return juce::Colour (0xfff2a33a);
        case Category::Other:      return juce::Colour (0xff8a8f99);
        case Category::Source:     return juce::Colour (0xff4fd8ff);  // cyan
    }
    return juce::Colour (0xff8a8f99);
}

Category categoryForBuiltIn (NodeType t)
{
    switch (t)
    {
        case NodeType::Gate: case NodeType::Comp: case NodeType::Limiter: case NodeType::Expander:
        case NodeType::Transient: case NodeType::Swell:                         return Category::Dynamics;
        case NodeType::Overdrive: case NodeType::Distortion: case NodeType::Fuzz: case NodeType::Boost:
        case NodeType::Crusher: case NodeType::BassDrive: case NodeType::Punish:  return Category::Drive;
        case NodeType::Motion:                                                   return Category::Modulation;
        case NodeType::Cab:                                                      return Category::Cab;
        case NodeType::Amp: case NodeType::TubeAmp:                              return Category::Amp;
        case NodeType::AcousticBody: case NodeType::AcousticPre:                 return Category::Eq;
        case NodeType::VoiceStrip: case NodeType::DeEsser:                       return Category::Dynamics;
        case NodeType::PitchCorrect: case NodeType::Harmonizer:                  return Category::Pitch;
        case NodeType::Nam:                                                      return Category::Amp;
        case NodeType::Ir:                                                       return Category::Cab;
        case NodeType::Eq:                                                       return Category::Eq;
        case NodeType::Wah:                                                      return Category::Filter;
        case NodeType::Dimension: case NodeType::Chorus: case NodeType::Flanger: case NodeType::Phaser: case NodeType::Tremolo:
        case NodeType::Vibe: case NodeType::Rotary: case NodeType::Modulator:    return Category::Modulation;
        case NodeType::Delay:                                                    return Category::Delay;
        case NodeType::Reverb:                                                   return Category::Reverb;
        case NodeType::Pitch:                                                    return Category::Pitch;
        case NodeType::Gain: case NodeType::Tuner: case NodeType::Analyzer:      return Category::Utility;
        case NodeType::Split: case NodeType::Chain: case NodeType::Send: case NodeType::Return: return Category::Routing;
        case NodeType::Plugin:                                                   return Category::Other;
        case NodeType::Synth: case NodeType::Sampler: case NodeType::Engine: case NodeType::Layer:     return Category::Source;
        case NodeType::Master:    return Category::Utility;
        case NodeType::Cloud:     return Category::Delay;
        case NodeType::Object: case NodeType::Hold: return Category::Reverb;
        case NodeType::Ghost:     return Category::Modulation;
    }
    return Category::Other;
}

Category categoriseDescription (const juce::PluginDescription& d)
{
    const auto cat = d.category.toLowerCase();
    const auto name = (d.name + " " + d.descriptiveName).toLowerCase();

    auto has = [] (const juce::String& s, std::initializer_list<const char*> words)
    {
        for (auto* w : words) if (s.contains (w)) return true;
        return false;
    };

    // the plug-in's name is usually more specific than its declared category
    if (has (name, { "cab", "impulse", " ir", "ir ", "speaker", "cabinet" }))            return Category::Cab;
    if (has (name, { "amp", "head", "nam", "neural", "marshall", "mesa", "5150", "plexi", "fender", "vox" })) return Category::Amp;
    if (has (name, { "reverb", "verb", "hall", "plate", "room", "spring", "shimmer", "space" })) return Category::Reverb;
    if (has (name, { "delay", "echo", "tape", "ping" }))                                  return Category::Delay;
    if (has (name, { "chorus", "flang", "phase", "phasr", "trem", "vibe", "rotary", "leslie", "ensemble", "mod" })) return Category::Modulation;
    if (has (name, { "wah", "filter", "envelope", "formant", "talk" }))                   return Category::Filter;
    if (has (name, { "pitch", "octa", "harmon", "whammy", "shift", "tune" }))             return Category::Pitch;
    if (has (name, { "drive", "dist", "fuzz", "boost", "screamer", " ts", "klon", "crush", "satur", "tube", "muff", "rat" })) return Category::Drive;
    if (has (name, { "comp", "limit", "gate", "expand", "transient", "dyna", "squeez", "swell" })) return Category::Dynamics;
    if (has (name, { "eq", "equal", "tone", "graphic", "parametric" }))                   return Category::Eq;

    if (has (cat, { "reverb" }))                         return Category::Reverb;
    if (has (cat, { "delay" }))                          return Category::Delay;
    if (has (cat, { "modulation" }))                     return Category::Modulation;
    if (has (cat, { "distortion" }))                     return Category::Drive;
    if (has (cat, { "dynamics" }))                       return Category::Dynamics;
    if (has (cat, { "eq" }))                             return Category::Eq;
    if (has (cat, { "filter" }))                         return Category::Filter;
    if (has (cat, { "pitch" }))                          return Category::Pitch;
    if (has (cat, { "tools", "analyzer", "spatial", "surround", "mastering", "restoration" })) return Category::Utility;
    return Category::Other;
}

//==============================================================================
void AnalyzerTap::push (bool isPost, const juce::AudioBuffer<float>& b, int n) noexcept
{
    auto& s = isPost ? post : pre;
    const int count = juce::jmin (n, s.fifo.getFreeSpace());
    if (count <= 0) return;
    auto* l = b.getReadPointer (0);
    auto* r = b.getReadPointer (1);
    int k = 0;
    s.fifo.write (count).forEach ([&] (int idx) { s.data[(size_t) idx] = 0.5f * (l[k] + r[k]); ++k; });
}

int AnalyzerTap::read (bool isPost, float* dest, int max)
{
    auto& s = isPost ? post : pre;
    const int ready = s.fifo.getNumReady();
    if (ready == 0) return 0;
    // keep only the newest `max` samples
    if (ready > max) s.fifo.read (ready - max).forEach ([] (int) {});
    const int count = juce::jmin (ready, max);
    int k = 0;
    s.fifo.read (count).forEach ([&] (int idx) { dest[k++] = s.data[(size_t) idx]; });
    return count;
}

juce::String splitModeName (SplitMode m)
{
    switch (m)
    {
        case SplitMode::Split:     return "Split %";
        case SplitMode::Parallel:  return "Parallel";
        case SplitMode::Crossover: return "Crossover";
        case SplitMode::Stereo:    return "Stereo L/R";
        case SplitMode::Compare:   return "A/B Compare";
    }
    return {};
}

void visitNodes (Node& root, const std::function<void (Node&)>& fn)
{
    fn (root);
    if (auto* c = dynamic_cast<Chain*> (&root))
        for (auto& n : c->nodes)
            visitNodes (*n, fn);
    else if (auto* s = dynamic_cast<Split*> (&root))
        for (auto& b : s->branches)
            visitNodes (*b->chain, fn);
}

//==============================================================================
void Node::prepare (double sr, int block)
{
    sampleRate = sr;
    maxBlock = juce::jmax (1, block);
    dry.setSize (2, maxBlock, false, true, true);
    portion.prepare (sr, maxBlock); silentFor = 0; resting = false;
    wetGain.reset (sr, 0.015);
    wetGain.setCurrentAndTargetValue (bypassed.load() ? 0.0f : 1.0f);
    compGain.reset (sr, 0.25);
    compGain.setCurrentAndTargetValue (autoGain.load() ? dbToGain (autoGainDb.load()) : 1.0f);
    inTrim.reset (sr, 0.03);
    outTrim.reset (sr, 0.03);
    inTrim.setCurrentAndTargetValue (dbToGain (inTrimDb.load()));
    outTrim.setCurrentAndTargetValue (dbToGain (outTrimDb.load()));
    mixGain.reset (sr, 0.03);
    mixGain.setCurrentAndTargetValue (juce::jlimit (0.0f, 1.0f, mixPct.load() * 0.01f));
    prepareImpl (sr, maxBlock);
}

void Node::process (juce::AudioBuffer<float>& buffer, int n) noexcept
{
    wetGain.setTargetValue (bypassed.load (std::memory_order_relaxed) || autoSkipped.load (std::memory_order_relaxed) ? 0.0f : 1.0f);
    auto* t = tap.load (std::memory_order_relaxed);
    if (t != nullptr) t->push (false, buffer, n);

    auto peakOf = [&buffer, n]
    {
        return juce::jmax (buffer.getMagnitude (0, 0, n), buffer.getMagnitude (1, 0, n));
    };
    auto hold = [] (std::atomic<float>& a, float v)
    {
        float cur = a.load (std::memory_order_relaxed);
        while (v > cur && ! a.compare_exchange_weak (cur, v, std::memory_order_relaxed)) {}
    };

    auto flowTo = [this, n] (float pk)
    {
        const float fall = std::exp (-(float) n / (0.3f * (float) sampleRate));
        flow.store (juce::jmax (pk, flow.load (std::memory_order_relaxed) * fall), std::memory_order_relaxed);
    };

    if (! wetGain.isSmoothing() && wetGain.getCurrentValue() < 0.5f)
    {
        const float pk = peakOf();
        hold (peakIn, pk);
        hold (peakOut, pk);
        flowTo (pk);
        if (t != nullptr) t->push (true, buffer, n);
        return;  // fully bypassed: untouched
    }

    // nothing coming in, and nothing left ringing: rest
    const float rests = restsAfter(); const bool quietIn = rests >= 0.0f && peakOf() < 1.0e-6f;
    if (! quietIn) { silentFor = 0; resting.store (false, std::memory_order_relaxed); }
    else if (resting.load (std::memory_order_relaxed)) { flowTo (0.0f); if (t != nullptr) t->push (true, buffer, n); return; }

    // the part of it this works on
    const bool ranged = rangeOn.load (std::memory_order_relaxed); const float lo = ranged ? rangeLo.load (std::memory_order_relaxed) : Portion::lowest, hi = ranged ? rangeHi.load (std::memory_order_relaxed) : Portion::highest * 1.1f;
    const int part = rangePart.load (std::memory_order_relaxed); const bool some = portion.busy (lo, hi, part);
    if (some)
    {
        if (wetGain.isSmoothing()) for (int ch = 0; ch < 2; ++ch) portion.whole.copyFrom (ch, 0, buffer, ch, 0, n);
        portion.split (buffer, n, lo, hi, part);
    }

    const bool ag = autoGain.load (std::memory_order_relaxed);
    mixGain.setTargetValue (juce::jlimit (0.0f, 1.0f, mixPct.load (std::memory_order_relaxed) * 0.01f));
    const bool mixing = mixGain.isSmoothing() || mixGain.getCurrentValue() < 0.9999f;
    const bool needDry = ag || wetGain.isSmoothing() || mixing;
    if (needDry)
        for (int ch = 0; ch < 2; ++ch)
            dry.copyFrom (ch, 0, buffer, ch, 0, n);

    // input trim, then the block
    inTrim.setTargetValue (dbToGain (inTrimDb.load (std::memory_order_relaxed)));
    if (inTrim.isSmoothing() || inTrim.getCurrentValue() != 1.0f)
    {
        auto* il = buffer.getWritePointer (0);
        auto* ir = buffer.getWritePointer (1);
        for (int i = 0; i < n; ++i) { const float g = inTrim.getNextValue(); il[i] *= g; ir[i] *= g; }
    }
    hold (peakIn, peakOf());

    processImpl (buffer, n);
    afterProcess (buffer, n);

    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);

    // a safety net: nothing that isn't a number ever leaves a block (it would live on in every
    // delay and reverb after it). x * 0 is 0 for any real number and NaN otherwise.
    {
        float bad = 0.0f;
        for (int i = 0; i < n; ++i) bad += l[i] * 0.0f + r[i] * 0.0f;
        if (bad != 0.0f)
            for (int i = 0; i < n; ++i)
            {
                if (! std::isfinite (l[i])) l[i] = 0.0f;
                if (! std::isfinite (r[i])) r[i] = 0.0f;
            }
    }

    // the block's own dry / wet
    if (mixing)
    {
        auto* dl = dry.getReadPointer (0);
        auto* dr = dry.getReadPointer (1);
        for (int i = 0; i < n; ++i)
        {
            const float m = mixGain.getNextValue();
            l[i] = dl[i] + (l[i] - dl[i]) * m;
            r[i] = dr[i] + (r[i] - dr[i]) * m;
        }
    }

    if (ag)
    {
        // Normalise-style gain compensation: measure while playing, then hold.
        const auto ec = editCount.load (std::memory_order_relaxed);
        if (relearn.exchange (false) || ec != learnedEdit.load (std::memory_order_relaxed))
        {
            learnedEdit.store (ec);
            learningNow = true;
            accIn = accOut = 0;
            accSamples = 0;
            autoGainProgress.store (0.0f);
        }

        if (learningNow)
        {
            double ein = 0, eout = 0;
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* d = dry.getReadPointer (ch);
                auto* o = buffer.getReadPointer (ch);
                for (int i = 0; i < n; ++i) { ein += (double) d[i] * d[i]; eout += (double) o[i] * o[i]; }
            }
            // only count blocks where something is being played (input above about -54 dBFS)
            if (ein / (2.0 * n) > 4.0e-6)
            {
                accIn += ein;
                accOut += eout;
                accSamples += n;
            }
            const int needed = (int) (sampleRate * 1.5);
            if (accSamples > (int) (sampleRate * 0.12) && accOut > 1.0e-12)
            {
                const float g = juce::jlimit (0.0316f, 31.6f, (float) std::sqrt (accIn / accOut));   // +-30 dB
                autoGainDb.store (gainToDb (g));
            }
            autoGainProgress.store (juce::jmin (1.0f, (float) accSamples / (float) needed));
            if (accSamples >= needed) learningNow = false;
        }

        compGain.setTargetValue (dbToGain (autoGainDb.load (std::memory_order_relaxed)));
        if (compGain.isSmoothing() || compGain.getCurrentValue() != 1.0f)
            for (int i = 0; i < n; ++i)
            {
                const float g = compGain.getNextValue();
                l[i] *= g; r[i] *= g;
            }
    }
    else if (compGain.getCurrentValue() != 1.0f)
    {
        compGain.setCurrentAndTargetValue (1.0f);
    }

    // output trim after gain compensation, so the compensation never undoes it
    outTrim.setTargetValue (dbToGain (outTrimDb.load (std::memory_order_relaxed)));
    if (outTrim.isSmoothing() || outTrim.getCurrentValue() != 1.0f)
        for (int i = 0; i < n; ++i) { const float g = outTrim.getNextValue(); l[i] *= g; r[i] *= g; }

    if (some) portion.join (buffer, n, getLatency(), rangeOnly.load (std::memory_order_relaxed));

    if (wetGain.isSmoothing())
    {
        auto& was = some ? portion.whole : dry;
        auto* dl = was.getReadPointer (0);
        auto* dr = was.getReadPointer (1);
        for (int i = 0; i < n; ++i)
        {
            const float g = wetGain.getNextValue();
            l[i] = dl[i] + (l[i] - dl[i]) * g;
            r[i] = dr[i] + (r[i] - dr[i]) * g;
        }
    }

    const float pkOut = peakOf();
    hold (peakOut, pkOut);
    flowTo (pkOut);
    if (quietIn && pkOut < 2.0e-6f && ! wetGain.isSmoothing()) { silentFor += n; if ((float) silentFor > juce::jmax (0.5f, rests) * (float) sampleRate) resting.store (true, std::memory_order_relaxed); }
    else silentFor = 0;
    if (t != nullptr) t->push (true, buffer, n);
}

juce::ValueTree Node::toState() const
{
    juce::ValueTree v ("Node");
    v.setProperty ("type", nodeTypeToString (type), nullptr);
    v.setProperty ("id", id, nullptr);
    v.setProperty ("bypass", bypassed.load(), nullptr);
    if (autoGain.load())
    {
        v.setProperty ("autoGain", true, nullptr);
        v.setProperty ("autoGainDb", autoGainDb.load(), nullptr);
    }
    if (locked.load()) v.setProperty ("locked", true, nullptr);
    if (inTrimDb.load() != 0.0f) v.setProperty ("inTrim", inTrimDb.load(), nullptr);
    if (outTrimDb.load() != 0.0f) v.setProperty ("outTrim", outTrimDb.load(), nullptr);
    if (mixPct.load() < 99.99f) v.setProperty ("mix", mixPct.load(), nullptr);
    if (rangeOn.load() || rangePart.load() != 0) { v.setProperty ("range", rangeOn.load(), nullptr); v.setProperty ("rangeLo", rangeLo.load(), nullptr); v.setProperty ("rangeHi", rangeHi.load(), nullptr); v.setProperty ("rangePart", rangePart.load(), nullptr); }
    if (presetName.isNotEmpty()) v.setProperty ("presetName", presetName, nullptr);
    return v;
}

juce::String Node::rangeText() const
{
    juce::String s; auto hz = [] (float f) { return f < 1000.0f ? juce::String (juce::roundToInt (f)) + " Hz" : juce::String (f / 1000.0f, f < 9950.0f ? 1 : 0) + " kHz"; };
    if (rangeOn.load()) s = rangeLo.load() <= 21.0f ? "below " + hz (rangeHi.load()) : rangeHi.load() >= 19800.0f ? "above " + hz (rangeLo.load()) : hz (rangeLo.load()) + " - " + hz (rangeHi.load());
    if (rangePart.load() != 0) s << (s.isEmpty() ? "" : ", ") << (rangePart.load() == 1 ? "hits" : "sustain");
    return s;
}

void Node::fromState (const juce::ValueTree& v)
{
    if (v.hasProperty ("id"))
        id = v["id"].toString();
    bypassed = (bool) v.getProperty ("bypass", false);
    autoGain = (bool) v.getProperty ("autoGain", false);
    autoGainDb = (float) v.getProperty ("autoGainDb", 0.0f);
    relearn = false;
    if (autoGain.load() && ! v.hasProperty ("autoGainDb")) requestRelearn();   // v0.2 presets: measure once
    locked = (bool) v.getProperty ("locked", false);
    inTrimDb = (float) v.getProperty ("inTrim", 0.0f);
    outTrimDb = (float) v.getProperty ("outTrim", 0.0f);
    mixPct = (float) v.getProperty ("mix", 100.0f);
    rangeOn = (bool) v.getProperty ("range", false); rangeLo = juce::jlimit (20.0f, 20000.0f, (float) v.getProperty ("rangeLo", 200.0f)); rangeHi = juce::jlimit (20.0f, 20000.0f, (float) v.getProperty ("rangeHi", 6000.0f)); rangePart = juce::jlimit (0, 2, (int) v.getProperty ("rangePart", 0));
    presetName = v["presetName"].toString();
}

//==============================================================================
int Chain::getLatency() const noexcept
{
    int total = 0;
    for (auto& n : nodes)
        total += n->getLatency();
    return total;
}

juce::ValueTree Chain::toState() const
{
    auto v = Node::toState();
    for (auto& n : nodes)
        v.appendChild (n->toState(), nullptr);
    return v;
}

void Chain::prepareImpl (double sr, int block)
{
    for (auto& n : nodes)
        n->prepare (sr, block);
}

void Chain::processImpl (juce::AudioBuffer<float>& b, int n) noexcept
{
    for (auto& node : nodes)
        node->process (b, n);
}

//==============================================================================
static float skewFor (const ParamSpec& s) noexcept
{
    if (! s.hasCentre || s.centre <= s.min || s.centre >= s.max) return 1.0f;
    return (float) (std::log (0.5) / std::log ((s.centre - s.min) / (s.max - s.min)));
}

float ParamSpec::toProportion (float v) const noexcept
{
    if (max <= min) return 0.0f;
    const float p = juce::jlimit (0.0f, 1.0f, (v - min) / (max - min));
    const float k = skewFor (*this);
    return k == 1.0f || p <= 0.0f ? p : std::pow (p, k);
}

float ParamSpec::fromProportion (float p) const noexcept
{
    p = juce::jlimit (0.0f, 1.0f, p);
    const float k = skewFor (*this);
    if (k != 1.0f && p > 0.0f) p = std::exp (std::log (p) / k);
    return min + (max - min) * p;
}

void Block::randomise (juce::Random& rng, float amount)
{
    amount = juce::jlimit (0.0f, 1.0f, amount);
    const bool full = amount >= 0.999f;
    for (size_t i = 0; i < specs.size(); ++i)
    {
        const auto& s = specs[i];
        if (s.noRand) continue;
        if (! s.hasRand && s.isDb() && (s.id == "level" || s.id == "output" || s.id == "makeup" || s.id == "ceiling"))
            continue;   // never randomise levels: random rigs should stay at a sane volume

        if (s.toggle || s.isChoice())
        {
            if (full || rng.nextFloat() < amount * 0.5f)
                set ((int) i, s.toggle ? (rng.nextBool() ? 1.0f : 0.0f) : (float) rng.nextInt (s.choices.size()));
            continue;
        }

        const float lo = s.toProportion (s.hasRand ? s.randMin : s.min + (s.max - s.min) * 0.1f);
        const float hi = s.toProportion (s.hasRand ? s.randMax : s.max - (s.max - s.min) * 0.1f);
        float p;
        if (full) p = lo + (hi - lo) * rng.nextFloat();
        else
        {
            const float cur = s.toProportion (getBase ((int) i));
            p = juce::jlimit (juce::jmin (lo, cur), juce::jmax (hi, cur), cur + (rng.nextFloat() * 2.0f - 1.0f) * 0.35f * amount);
        }
        float v = s.fromProportion (p);
        if (s.decimals == 0 && s.unit != "Hz" && s.unit != "ms" && s.unit != "%") v = (float) juce::roundToInt (v);
        set ((int) i, v);
    }
}

//==============================================================================
static std::vector<ParamSpec> withModels (NodeType t, std::vector<ParamSpec> s)
{
    const auto& ms = fxModelsFor (t);
    if (! ms.empty())
    {
        juce::StringArray names;
        for (auto& m : ms) names.add (m.title());
        s.push_back (Choice ("model", "Model", names, 0).fixed());
    }
    return s;
}

Block::Block (NodeType t, std::vector<ParamSpec> s)
    : Node (t), specs (withModels (t, std::move (s))), values (new std::atomic<float>[specs.size()]),
      effective (new std::atomic<float>[specs.size()]), modulated (new std::atomic<bool>[specs.size()])
{
    if (! fxModelsFor (t).empty())
    {
        fxModels = &fxModelsFor (t);
        modelParam = (int) specs.size() - 1;
    }
    for (size_t i = 0; i < specs.size(); ++i)
    {
        values[i].store (specs[i].def);
        effective[i].store (specs[i].def);
        modulated[i].store (false);
    }
    keyKnobs[0] = indexOf ("mix");
    for (auto* k : { "drive", "gain", "fuzz", "amount" }) if (keyKnobs[1] < 0) keyKnobs[1] = indexOf (k);
}

const FxModel* Block::currentModel() const noexcept
{
    if (fxModels == nullptr) return nullptr;
    const int m = juce::roundToInt (getBase (modelParam));
    return m > 0 && m < (int) fxModels->size() ? &(*fxModels)[(size_t) m] : nullptr;
}

juce::String Block::getParamName (int i) const
{
    if (auto* m = currentModel())
        for (auto& [pid, label] : m->labels)
            if (pid == specs[(size_t) i].id) return label;
    return specs[(size_t) i].name;
}

juce::String Block::getModelTitle() const { auto* m = currentModel(); return m != nullptr ? m->title() : juce::String(); }
juce::String Block::getModelBlurb() const { auto* m = currentModel(); return m != nullptr ? m->blurb : juce::String(); }

void Block::applyModelStock()
{
    calibrated.store (true);
    auto* m = currentModel();
    if (m == nullptr) return;
    for (auto& [pid, v] : m->stock)
        if (const int i = indexOf (pid); i >= 0) set (i, v);
}

void Block::onChoiceChanged (int param)
{
    if (param == modelParam) applyModelStock();
    else if (juce::isPositiveAndBelow (param, numParams()) && specs[(size_t) param].id == "model") calibrated.store (true);
}

std::vector<int> Block::modelPanel (std::vector<int> order) const
{
    if (fxModels == nullptr) return order;
    if (order.empty())
        for (int i = 0; i < (int) specs.size(); ++i) order.push_back (i);
    const auto* m = currentModel();
    std::vector<int> out { modelParam };
    for (int i : order)
        if (i != modelParam && (m == nullptr || ! m->hide.contains (specs[(size_t) i].id)))
            out.push_back (i);
    return out;
}

void Block::afterProcess (juce::AudioBuffer<float>& b, int n) noexcept
{
    if (fxModels == nullptr) return;
    const int m = juce::roundToInt (getBase (modelParam));
    const bool cal = calibrated.load (std::memory_order_relaxed);
    if (m != charModel || sampleRate != charRate || cal != charCal)
    {
        charModel = m;
        charRate = sampleRate;
        charCal = cal;
        charNow = m > 0 && m < (int) fxModels->size() ? (*fxModels)[(size_t) m].c : FxCharacter();
        if (charNow.darkHz > 0.0f) charLp.setLowPass (sampleRate, juce::jmin ((double) charNow.darkHz, sampleRate * 0.45), 0.707);
        charLp.reset();
        charTrim = cal ? dbToGain (fxTrimDb (getType(), m)) : 1.0f;
    }
    if (charNow.darkHz > 0.0f || charNow.drive > 0.0f)
    {
        const float k = 1.0f + 3.0f * charNow.drive;
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* d = b.getWritePointer (ch);
            for (int i = 0; i < n; ++i)
            {
                float y = d[i];
                if (charNow.drive > 0.0f) y = std::tanh (y * k) / k;
                if (charNow.darkHz > 0.0f) y = charLp.process (y, ch);
                d[i] = y;
            }
        }
    }
    if (charTrim != 1.0f)
        for (int ch = 0; ch < 2; ++ch)
            juce::FloatVectorOperations::multiply (b.getWritePointer (ch), charTrim, n);
}

void Block::modulate (int i, float offset) noexcept
{
    const auto& s = specs[(size_t) i];
    modulated[(size_t) i].store (true, std::memory_order_relaxed);
    float v = s.fromProportion (juce::jlimit (0.0f, 1.0f, s.toProportion (getBase (i)) + offset));
    if (s.isChoice() || s.toggle) v = (float) juce::roundToInt (v);
    effective[(size_t) i].store (juce::jlimit (s.min, s.max, v), std::memory_order_relaxed);
}

void Block::unmodulate (int i) noexcept
{
    modulated[(size_t) i].store (false, std::memory_order_relaxed);
    effective[(size_t) i].store (getBase (i), std::memory_order_relaxed);
}

juce::String Block::modelLabel (const std::vector<std::pair<juce::String, float>>* vals) const
{
    auto valueOf = [&] (int i) -> float
    {
        if (vals != nullptr) for (auto& [k, v] : *vals) if (k == specs[(size_t) i].id) return v;
        return vals != nullptr ? specs[(size_t) i].def : getBase (i);
    };
    auto choiceText = [&] (int i) -> juce::String
    {
        if (i < 0 || specs[(size_t) i].choices.isEmpty()) return {};
        return specs[(size_t) i].choices[juce::jlimit (0, specs[(size_t) i].choices.size() - 1, juce::roundToInt (valueOf (i)))];
    };
    const int mi = indexOf ("model");
    // the "kind" choice a type has: a reverb's type, a delay's, chorus's, pitch's or Punish's mode
    int ki = indexOf ("type");
    const auto t = getType();
    if (ki < 0 && (t == NodeType::Delay || t == NodeType::Chorus || t == NodeType::Pitch || t == NodeType::Punish)) ki = indexOf ("mode");
    const int modelIdx = mi >= 0 ? juce::roundToInt (valueOf (mi)) : 0;
    if (ki >= 0 && (mi < 0 || modelIdx == 0)) return choiceText (ki);
    return choiceText (mi);
}

juce::String Block::panelTitle() const
{
    const auto kind = builtInShortName (getType());
    const auto label = modelLabel();
    if (kind.isEmpty()) return getName();
    if (label.isEmpty() || label == "Studio" || label.equalsIgnoreCase (kind)) return kind;
    return kind + " - " + label;
}

int Block::indexOf (const juce::String& pid) const
{
    for (size_t i = 0; i < specs.size(); ++i)
        if (specs[i].id == pid)
            return (int) i;
    return -1;
}

juce::String Block::formatValue (int i) const { return formatValue (i, get (i)); }

juce::String Block::formatValue (int i, float v) const
{
    const auto& s = specs[(size_t) i];
    if (s.toggle)
        return v > 0.5f ? "On" : "Off";
    if (s.isChoice())
    {
        const auto names = getChoiceNames (i);
        return names[juce::jlimit (0, names.size() - 1, juce::roundToInt (v))];
    }
    if (s.unit == "Hz" && v >= 1000.0f)
        return juce::String (v / 1000.0f, 2) + " kHz";
    if (s.unit == "ms" && v >= 1000.0f)
        return juce::String (v / 1000.0f, 2) + " s";
    // every dB readout is shown to one decimal place
    const int dp = s.isDb() ? 1 : s.decimals;
    juce::String txt = dp == 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, dp);   // String (v, 0) would print every digit
    if (s.isDb() && v > 0.05f)
        txt = "+" + txt;
    if (s.isDb() && v <= s.min && s.min <= -60.0f)
        return "-inf dB";
    return s.unit.isEmpty() ? txt : (s.unit == "%" || s.unit == ":1" ? txt + s.unit : txt + " " + s.unit);
}

void Block::updateMeters (float inPeak, float outPeak, float grDb) noexcept
{
    meterIn.store (gainToDb (inPeak));
    meterOut.store (gainToDb (outPeak));
    meterGr.store (grDb);
}

float Block::restsAfter() const noexcept
{
    switch (getType())
    {
        // what makes sound by itself, carries somebody else's, or measures
        case NodeType::Layer: case NodeType::Master: case NodeType::Send: case NodeType::Return: case NodeType::Tuner: case NodeType::Analyzer: case NodeType::Plugin: return -1.0f;
        // (an echo can be a long time coming)
        case NodeType::Delay: case NodeType::Cloud: case NodeType::Motion: case NodeType::Reverb: return 12.0f;
        default: return categoryForBuiltIn (getType()) == Category::Source ? -1.0f : 2.0f;
    }
}

juce::ValueTree Block::toState() const
{
    auto v = Node::toState();
    for (size_t i = 0; i < specs.size(); ++i)
        v.setProperty ("p_" + specs[i].id, getBase ((int) i), nullptr);
    if (calibrated.load()) v.setProperty ("cal", 1, nullptr);
    return v;
}

void Block::fromState (const juce::ValueTree& v)
{
    Node::fromState (v);
    for (size_t i = 0; i < specs.size(); ++i)
        set ((int) i, (float) v.getProperty ("p_" + specs[i].id, specs[i].def));
    calibrated.store ((int) v.getProperty ("cal", 0) != 0);   // saved before 0.13: the level it was saved with
}

namespace
{
const char* const echoNames[] { "1/64", "1/32T", "1/32", "1/16T", "1/32D", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D", "1/4", "1/2T", "1/4D", "1/2", "1/2D", "1 bar" };
constexpr double echoLengths[] { 1.0 / 16.0, 1.0 / 12.0, 0.125, 1.0 / 6.0, 0.1875, 0.25, 1.0 / 3.0, 0.375, 0.5, 2.0 / 3.0, 0.75, 1.0, 4.0 / 3.0, 1.5, 2.0, 3.0, 4.0 };
}
const juce::StringArray& echoNotes() { static const juce::StringArray n = [] { juce::StringArray a; for (auto* s : echoNames) a.add (s); return a; }(); return n; }
double echoNoteBeats (int i) noexcept { return echoLengths[juce::jlimit (0, (int) std::size (echoLengths) - 1, i)]; }
int nearestEchoNote (double ms, double bpm) noexcept
{
    int best = 0; double off = 1.0e9;
    for (int i = 0; i < (int) std::size (echoLengths); ++i) if (const double d = std::abs (std::log (juce::jmax (1.0, ms) / (echoLengths[i] * 60000.0 / bpm))); d < off) { off = d; best = i; }
    return best;
}

//==============================================================================
Split::Branch::Branch() : chain (std::make_unique<Chain>()) {}

void Split::Branch::prepare (double sr, int block)
{
    buffer.setSize (2, block, false, true, true);
    chain->prepare (sr, block);
    gainL.reset (sr, 0.03);
    gainR.reset (sr, 0.03);
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 2 };
    delay.prepare (spec);
    delay.setMaximumDelayInSamples ((int) (sr * 0.5));
    delay.reset();
    xA.prepare (spec);
    xB.prepare (spec);
    compensation = 0;
}

Split::Split() : Node (NodeType::Split) {}

juce::String Split::getDetail() const
{
    return splitModeName (getMode()) + " - " + juce::String ((int) branches.size()) + " paths";
}

int Split::getLatency() const noexcept
{
    int m = 0;
    for (auto& b : branches)
        m = juce::jmax (m, b->chain->getLatency());
    return m;
}

std::unique_ptr<Split::Branch> Split::makeBranch() const
{
    auto b = std::make_unique<Branch>();
    b->prepare (sampleRate, maxBlock);
    return b;
}

void Split::startBlind()
{
    const int n = juce::jmin (8, (int) branches.size());
    for (int i = 0; i < 8; ++i) blindOrder[(size_t) i] = i;
    juce::Random r;
    for (int i = n - 1; i > 0; --i) std::swap (blindOrder[(size_t) i], blindOrder[(size_t) r.nextInt (i + 1)]);
    blind = true;
    listen = blindOrder[0];
}

void Split::setMode (SplitMode m)
{
    mode = (int) m;
    touched();
    const int n = (int) branches.size();
    if (n == 0)
        return;

    if (m == SplitMode::Split)
    {
        float total = 0;
        for (auto& b : branches) total += b->level.load();
        for (auto& b : branches)
            b->level = total > 0.001f ? b->level.load() / total : 1.0f / (float) n;
    }
    else if (m == SplitMode::Crossover || m == SplitMode::Parallel)
    {
        for (auto& b : branches) b->level = 1.0f;
    }
    else if (m == SplitMode::Stereo)
    {
        for (int i = 0; i < n; ++i)
        {
            branches[(size_t) i]->level = 1.0f;
            branches[(size_t) i]->pan = i == 0 ? -1.0f : (i == 1 ? 1.0f : 0.0f);
        }
    }
    else if (m == SplitMode::Compare)
    {
        listen = 0;
        blind = false;
        for (auto& b : branches) { b->power = 0.0; b->matchDb = 0.0f; b->pan = 0.0f; }
    }
}

void Split::setLevel (int index, float v, bool linked)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    touched();
    const int n = (int) branches.size();
    if (! juce::isPositiveAndBelow (index, n))
        return;

    if (! linked || getMode() != SplitMode::Split || n < 2)
    {
        branches[(size_t) index]->level = v;
        return;
    }

    float othersTotal = 0;
    for (int i = 0; i < n; ++i)
        if (i != index) othersTotal += branches[(size_t) i]->level.load();

    const float rest = 1.0f - v;
    for (int i = 0; i < n; ++i)
    {
        if (i == index) continue;
        const float cur = branches[(size_t) i]->level.load();
        branches[(size_t) i]->level = othersTotal > 1.0e-4f ? cur / othersTotal * rest : rest / (float) (n - 1);
    }
    branches[(size_t) index]->level = v;
}

juce::ValueTree Split::toState() const
{
    auto v = Node::toState();
    v.setProperty ("mode", mode.load(), nullptr);
    v.setProperty ("xoverLow", xoverLow.load(), nullptr);
    v.setProperty ("xoverHigh", xoverHigh.load(), nullptr);
    v.setProperty ("autoGainSum", autoGainSum.load(), nullptr);
    if (! matchLevels.load()) v.setProperty ("matchLevels", false, nullptr);
    for (auto& b : branches)
    {
        juce::ValueTree bt ("Branch");
        bt.setProperty ("level", b->level.load(), nullptr);
        bt.setProperty ("pan", b->pan.load(), nullptr);
        bt.setProperty ("mute", b->mute.load(), nullptr);
        if (b->solo.load()) bt.setProperty ("solo", true, nullptr);
        bt.setProperty ("phase", b->phase.load(), nullptr);
        if (b->input.load() != 0) bt.setProperty ("input", b->input.load(), nullptr);
        if (b->output.load() != 0) bt.setProperty ("output", b->output.load(), nullptr);
        bt.appendChild (b->chain->toState(), nullptr);
        v.appendChild (bt, nullptr);
    }
    return v;
}

void Split::fromState (const juce::ValueTree& v)
{
    Node::fromState (v);
    if (! v.hasProperty ("autoGainSum")) autoGain = false;   // v0.1 stored the sum compensation as "autoGain"
    mode = (int) v.getProperty ("mode", 0);
    xoverLow = (float) v.getProperty ("xoverLow", 250.0f);
    xoverHigh = (float) v.getProperty ("xoverHigh", 2500.0f);
    autoGainSum = (bool) v.getProperty ("autoGainSum", v.getProperty ("autoGain", true));
    matchLevels = (bool) v.getProperty ("matchLevels", true);
    blind = false;
}

void Split::prepareImpl (double sr, int block)
{
    input.setSize (2, block, false, true, true);
    mix.setSize (2, block, false, true, true);
    for (auto& b : branches)
        b->prepare (sr, block);
}

juce::StringArray pathInputNames()
{
    return { "Split signal", "Input 1", "Input 2", "Input 3", "Input 4", "Input 5", "Input 6", "Input 7", "Input 8",
             "Inputs 1+2", "Inputs 3+4", "Inputs 5+6", "Inputs 7+8" };
}

juce::StringArray pathOutputNames()
{
    return { "Rig", "Out 3/4 only", "Out 5/6 only", "Out 7/8 only", "Rig + Out 3/4", "Rig + Out 5/6", "Rig + Out 7/8" };
}

void Split::processImpl (juce::AudioBuffer<float>& buffer, int n) noexcept
{
    const int nb = (int) branches.size();
    if (nb == 0)
        return;

    for (int ch = 0; ch < 2; ++ch)
        input.copyFrom (ch, 0, buffer, ch, 0, n);
    mix.clear (0, n);

    const auto m = getMode();
    const bool crossover = m == SplitMode::Crossover && nb >= 2;
    const float fLow = xoverLow.load();
    const float fHigh = juce::jmax (fLow * 1.5f, xoverHigh.load());

    const bool compare = m == SplitMode::Compare;
    const int heard = juce::jlimit (0, nb - 1, listen.load());
    // Compare: is anything being played? (the paths' loudness is only learnt while it is)
    float inPeak = 0.0f;
    if (compare) inPeak = juce::jmax (input.getMagnitude (0, 0, n), input.getMagnitude (1, 0, n));
    const bool playing = inPeak > 0.003f;
    const double powerA = std::exp (-(double) n / (3.0 * getSampleRate()));

    bool soloed = false;
    for (auto& b : branches) soloed = soloed || b->solo.load();
    auto silent = [soloed] (const Branch& b) { return b.mute.load() || (soloed && ! b.solo.load()); };

    float comp = 1.0f;
    if (m == SplitMode::Parallel && autoGainSum.load())
    {
        float total = 0;
        for (auto& b : branches)
            if (! silent (*b)) total += b->level.load();
        if (total > 1.0f) comp = 1.0f / total;
    }

    int maxLatency = 0;
    for (auto& b : branches)
        maxLatency = juce::jmax (maxLatency, b->chain->getLatency());

    using LRType = juce::dsp::LinkwitzRileyFilterType;

    for (int bi = 0; bi < nb; ++bi)
    {
        auto& b = *branches[(size_t) bi];
        // --- this path's own input: an input channel of the interface instead of the split's signal
        const int src = b.input.load (std::memory_order_relaxed);
        if (src > 0)
        {
            const int first = src <= 8 ? src - 1 : (src - 9) * 2;
            const int second = src <= 8 ? first : first + 1;
            for (int ch = 0; ch < 2; ++ch)
            {
                const int k = ch == 0 ? first : second;
                if (RigIo::inputs != nullptr && k < RigIo::numInputs && RigIo::inputs[k] != nullptr)
                    b.buffer.copyFrom (ch, 0, RigIo::inputs[k] + RigIo::offset, n);
                else
                    b.buffer.clear (ch, 0, n);
            }
        }
        else
            for (int ch = 0; ch < 2; ++ch)
                b.buffer.copyFrom (ch, 0, input, ch, 0, n);

        // --- frequency split (Linkwitz-Riley, allpass-compensated for 3 bands)
        if (crossover && bi < 3 && src == 0)
        {
            LRType ta = LRType::lowpass, tb = LRType::allpass;
            bool useB = nb >= 3;
            if (bi == 0)      { ta = LRType::lowpass;  tb = LRType::allpass; }
            else if (bi == 1) { ta = LRType::highpass; tb = LRType::lowpass; }
            else              { ta = LRType::highpass; tb = LRType::highpass; }

            if (b.xA.getType() != ta) b.xA.setType (ta);
            if (b.xA.getCutoffFrequency() != fLow) b.xA.setCutoffFrequency (fLow);
            if (useB)
            {
                if (b.xB.getType() != tb) b.xB.setType (tb);
                if (b.xB.getCutoffFrequency() != fHigh) b.xB.setCutoffFrequency (fHigh);
            }

            for (int ch = 0; ch < 2; ++ch)
            {
                auto* d = b.buffer.getWritePointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    float x = b.xA.processSample (ch, d[i]);
                    if (useB) x = b.xB.processSample (ch, x);
                    d[i] = x;
                }
            }
        }

        b.chain->process (b.buffer, n);

        // --- align paths with different plug-in latency so blends don't comb-filter
        const int comp_ = maxLatency - b.chain->getLatency();
        if (comp_ != b.compensation)
        {
            b.compensation = comp_;
            b.delay.setDelay ((float) comp_);
        }
        if (b.compensation > 0)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* d = b.buffer.getWritePointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    b.delay.pushSample (ch, d[i]);
                    d[i] = b.delay.popSample (ch);
                }
            }
        }

        // --- Compare: learn this path's loudness; only the path being listened to is heard, matched to A
        float matchG = 1.0f;
        if (compare)
        {
            if (playing)
            {
                double ms = 0;
                for (int ch = 0; ch < 2; ++ch)
                {
                    auto* d = b.buffer.getReadPointer (ch);
                    for (int i = 0; i < n; ++i) ms += (double) d[i] * d[i];
                }
                ms /= (double) (2 * n);
                b.power = b.power <= 0.0 ? ms : ms + powerA * (b.power - ms);
            }
            const double ref = branches[0]->power;
            if (matchLevels.load() && ref > 1.0e-12 && b.power > 1.0e-12)
                b.matchDb = (float) juce::jlimit (-24.0, 24.0, 10.0 * std::log10 (ref / b.power));
            else if (! matchLevels.load())
                b.matchDb = 0.0f;
            matchG = juce::Decibels::decibelsToGain (b.matchDb.load());
        }

        // --- level / pan / phase / mute
        const float g = compare ? (bi == heard ? matchG : 0.0f)
                                : (silent (b) ? 0.0f : b.level.load() * comp * (b.phase.load() ? -1.0f : 1.0f));
        const float p = b.pan.load();
        b.gainL.setTargetValue (g * juce::jmin (1.0f, 1.0f - p));
        b.gainR.setTargetValue (g * juce::jmin (1.0f, 1.0f + p));

        auto* sl = b.buffer.getReadPointer (0);
        auto* sr = b.buffer.getReadPointer (1);
        // --- where it goes: back into the rig, and / or straight to an output of its own
        const int dest = juce::jlimit (0, 6, b.output.load (std::memory_order_relaxed));
        const bool toRig = dest == 0 || dest >= 4;
        float* ol = nullptr; float* orr = nullptr;
        if (dest > 0)
        {
            const int pair = (dest - 1) % 3;
            if (RigIo::outputs != nullptr && pair * 2 + 1 < RigIo::numOutputs)
            {
                ol = RigIo::outputs[pair * 2] + RigIo::offset;
                orr = RigIo::outputs[pair * 2 + 1] + RigIo::offset;
            }
        }
        auto* ml = toRig ? mix.getWritePointer (0) : nullptr;
        auto* mr = toRig ? mix.getWritePointer (1) : nullptr;
        for (int i = 0; i < n; ++i)
        {
            const float yl = sl[i] * b.gainL.getNextValue(), yr = sr[i] * b.gainR.getNextValue();
            if (ml != nullptr) { ml[i] += yl; mr[i] += yr; }
            if (ol != nullptr) { ol[i] += yl; orr[i] += yr; }
        }
    }

    for (int ch = 0; ch < 2; ++ch)
        buffer.copyFrom (ch, 0, mix, ch, 0, n);
}

} // namespace rig
