#include "FactoryPresets.h"
#include "Amp.h"
#include "TubeAmp.h"
#include "Engine.h"

namespace rig
{
namespace
{
    using V = std::vector<std::pair<juce::String, float>>;
    FactoryPreset fp (const char* name, const char* blurb, V v) { return { name, blurb, std::move (v) }; }

    /** A Motion with steps of its own: levels, then pans, filter and repeats (0..1, spaces between; they go round to sixteen). */
    FactoryPreset drawn (const char* name, const char* blurb, V v, const char* levels, const char* pans = "", const char* cuts = "", const char* repeats = "")
    {
        v.push_back ({ "own", 1.0f });
        const std::pair<const char*, const char*> lanes[] { { "s", levels }, { "sp", pans }, { "sc", cuts }, { "sr", repeats } };
        for (auto& [id, text] : lanes)
        {
            const auto t = juce::StringArray::fromTokens (text, " ", "");
            if (! t.isEmpty() && t[0].isNotEmpty()) for (int i = 0; i < 16; ++i) v.push_back ({ id + juce::String (i + 1), t[i % t.size()].getFloatValue() });
        }
        return { name, blurb, std::move (v) };
    }

    /** An amp model's index by (part of) its name. */
    float amp (const char* name)
    {
        const auto& ms = AmpBlock::models();
        for (int i = 0; i < (int) ms.size(); ++i)
            if (ms[(size_t) i].name.containsIgnoreCase (name) || ms[(size_t) i].aka.containsIgnoreCase (name)) return (float) i;
        jassertfalse;
        return 0.0f;
    }

    /** A Tube Amp model's index by (part of) its name. */
    float tube (const char* name)
    {
        const auto& ms = TubeAmpBlock::models();
        for (int i = 0; i < (int) ms.size(); ++i)
            if (ms[(size_t) i].name.containsIgnoreCase (name) || ms[(size_t) i].aka.containsIgnoreCase (name)) return (float) i;
        jassertfalse;
        return 0.0f;
    }

    std::map<NodeType, std::vector<FactoryPreset>> build()
    {
        std::map<NodeType, std::vector<FactoryPreset>> m;

        //--- Dynamics -----------------------------------------------------------
        m[NodeType::Gate] = {
            fp ("Transparent", "Just below the noise floor: kills hum between notes, never chops a note", { { "threshold", -66 }, { "release", 150 }, { "hold", 30 }, { "range", -40 } }),
            fp ("High-gain tight", "Stops hiss dead between palm-mutes", { { "threshold", -52 }, { "release", 40 }, { "hold", 10 }, { "range", -80 } }),
            fp ("Djent chug", "Fast, hard, keyed from the clean input like a Decimator X", { { "view", 1 }, { "key", 1 }, { "threshold", -45 }, { "attack", 0.1f }, { "hold", 5 }, { "release", 25 }, { "range", -90 }, { "hysteresis", 4 } }),
            fp ("Metal rhythm (keyed)", "Gate after the amp, listening to your guitar", { { "view", 1 }, { "key", 1 }, { "threshold", -50 }, { "attack", 0.3f }, { "hold", 15 }, { "release", 60 }, { "range", -80 }, { "hysteresis", 6 } }),
            fp ("Lead sustain", "Long tails survive; silence stays silent", { { "threshold", -62 }, { "release", 350 }, { "hold", 80 }, { "range", -60 } }),
            fp ("Hiss only (dual band)", "Leaves the lows alone, closes the highs where the hiss lives", { { "view", 1 }, { "bands", 1 }, { "threshold", -58 }, { "range", -6 }, { "highrange", -60 }, { "crossover", 2500 }, { "release", 120 } }),
            fp ("Soft downward", "A gentle 12 dB dip, more natural than a hard gate", { { "threshold", -55 }, { "release", 200 }, { "hold", 40 }, { "range", -12 } }),
            fp ("Palm-mute friendly", "Key ignores the low thump so chugs don't hold it open", { { "view", 1 }, { "threshold", -50 }, { "keyhpf", 250 }, { "release", 50 }, { "hold", 10 }, { "range", -80 } }),
            fp ("Pick attack (lookahead)", "Opens 2 ms early: no clipped transients on fast picking", { { "view", 1 }, { "threshold", -50 }, { "lookahead", 2 }, { "attack", 0.5f }, { "release", 40 }, { "hold", 10 }, { "range", -80 } }),
        };
        m[NodeType::Comp] = {
            fp ("Country squash", "The classic chicken-pickin' snap: fast attack, high ratio", { { "threshold", -30 }, { "ratio", 8 }, { "attack", 1 }, { "release", 120 }, { "knee", 3 }, { "mix", 100 } }),
            fp ("Clean sustain", "Evens out arpeggios, keeps the pick", { { "threshold", -24 }, { "ratio", 4 }, { "attack", 10 }, { "release", 200 }, { "knee", 8 }, { "mix", 100 } }),
            fp ("Parallel (NY)", "Heavy squash blended under the dry signal: punch with dynamics", { { "threshold", -36 }, { "ratio", 10 }, { "attack", 3 }, { "release", 150 }, { "knee", 6 }, { "mix", 40 } }),
            fp ("Squish", "The orange pedal: squishy, funky, lots of sustain", { { "threshold", -38 }, { "ratio", 12 }, { "attack", 2 }, { "release", 300 }, { "knee", 4 }, { "mix", 100 } }),
            fp ("Studio glue", "2:1, slow attack: barely there, just tidier", { { "threshold", -20 }, { "ratio", 2 }, { "attack", 30 }, { "release", 250 }, { "knee", 12 }, { "mix", 100 } }),
            fp ("Funk clean", "Tight and percussive for 16th-note strumming", { { "threshold", -28 }, { "ratio", 6 }, { "attack", 5 }, { "release", 80 }, { "knee", 4 }, { "mix", 85 } }),
            fp ("Lead before drive", "More sustain into the amp without more gain", { { "threshold", -26 }, { "ratio", 5 }, { "attack", 15 }, { "release", 250 }, { "knee", 6 }, { "mix", 100 } }),
            fp ("Slap guard", "Only catches the loudest peaks", { { "threshold", -12 }, { "ratio", 6 }, { "attack", 0.5f }, { "release", 60 }, { "knee", 2 }, { "mix", 100 } }),
            fp ("Bass: even fingers", "Levels out fingerstyle without squashing the note", { { "threshold", -22 }, { "ratio", 4 }, { "attack", 18 }, { "release", 180 }, { "knee", 8 }, { "mix", 100 } }),
            fp ("Bass: slap", "Fast and firm: catches pops, lets thumbs punch", { { "threshold", -18 }, { "ratio", 8 }, { "attack", 2 }, { "release", 90 }, { "knee", 3 }, { "mix", 100 } }),
            fp ("Bass: pick rock", "Slow attack keeps the click, long release holds the note", { { "threshold", -26 }, { "ratio", 5 }, { "attack", 30 }, { "release", 300 }, { "knee", 6 }, { "mix", 100 } }),
            fp ("Bass: parallel", "Crushed and blended under the clean bass", { { "threshold", -38 }, { "ratio", 12 }, { "attack", 5 }, { "release", 150 }, { "knee", 4 }, { "mix", 45 } }),
            fp ("Ambient swell sustain", "Long release for pads into reverb", { { "threshold", -32 }, { "ratio", 6 }, { "attack", 40 }, { "release", 800 }, { "knee", 10 }, { "mix", 100 } }),
        };
        m[NodeType::Limiter] = {
            fp ("Safety", "Catches stray peaks only", { { "drive", 0 }, { "ceiling", -1 }, { "release", 80 } }),
            fp ("Loud and even", "Pushes the level up 6 dB, flattens peaks", { { "drive", 6 }, { "ceiling", -1 }, { "release", 50 } }),
            fp ("Brickwall", "Hard ceiling for live rigs", { { "drive", 3 }, { "ceiling", -3 }, { "release", 30 } }),
            fp ("Smash", "Obvious, pumping limiting as an effect", { { "drive", 14 }, { "ceiling", -8 }, { "release", 15 } }),
            fp ("Transparent glue", "Slow release, a dB or two of catch", { { "drive", 2 }, { "ceiling", -0.5f }, { "release", 250 } }),
        };
        m[NodeType::Expander] = {
            fp ("Gentle noise reduction", "Lowers the hiss rather than chopping it", { { "threshold", -50 }, { "ratio", 2 }, { "range", -20 }, { "attack", 2 }, { "release", 150 } }),
            fp ("Tighten rhythm", "Shorter tails between chords", { { "threshold", -40 }, { "ratio", 4 }, { "range", -40 }, { "attack", 1 }, { "release", 80 } }),
            fp ("Clean-up after fuzz", "Fuzz hiss falls away as notes decay", { { "threshold", -45 }, { "ratio", 3 }, { "range", -35 }, { "attack", 1 }, { "release", 200 } }),
            fp ("Dynamic punch", "Soft notes softer, loud notes stay", { { "threshold", -30 }, { "ratio", 1.8f }, { "range", -12 }, { "attack", 5 }, { "release", 120 } }),
            fp ("Room taming", "For mic'd or reverb-heavy signals", { { "threshold", -42 }, { "ratio", 2.5f }, { "range", -24 }, { "attack", 3 }, { "release", 300 } }),
        };
        m[NodeType::Transient] = {
            fp ("More pick", "Sharper attack on every note", { { "attack", 50 }, { "sustain", 0 } }),
            fp ("Tight chug", "Punchy palm-mutes with short tails", { { "attack", 40 }, { "sustain", -40 } }),
            fp ("Soften picking", "Rounds off harsh attacks", { { "attack", -50 }, { "sustain", 10 } }),
            fp ("Bloom", "Notes swell into sustain", { { "attack", -30 }, { "sustain", 50 } }),
            fp ("Percussive clean", "Snappy funk and country", { { "attack", 70 }, { "sustain", -25 } }),
            fp ("Ambient wash", "Attack down, sustain up, into reverb", { { "attack", -70 }, { "sustain", 60 } }),
        };
        m[NodeType::Swell] = {
            fp ("Violin", "The classic volume-knob swell", { { "threshold", -45 }, { "rise", 400 }, { "rearm", 200 } }),
            fp ("Slow pad", "Long fade-ins for ambient chords", { { "threshold", -45 }, { "rise", 1500 }, { "rearm", 300 } }),
            fp ("Quick bow", "Short swell, still playable", { { "threshold", -48 }, { "rise", 150 }, { "rearm", 120 } }),
            fp ("Reverse-ish", "Very slow rise, sounds like a reversed note", { { "threshold", -42 }, { "rise", 2800 }, { "rearm", 500 } }),
            fp ("Sensitive", "Re-triggers on light picking", { { "threshold", -58 }, { "rise", 500 }, { "rearm", 80 } }),
        };

        //--- Drive ---------------------------------------------------------------
        // model numbers: see PedalBlock::overdriveModels()
        m[NodeType::Overdrive] = {
            fp ("Mids: boost (tighten)", "The metal trick: drive low, level up, into a dirty amp", { { "model", 0 }, { "voice", 0 }, { "drive", 1 }, { "tone", 6 }, { "level", 6 } }),
            fp ("Mids: at noon", "The classic mid-hump overdrive", { { "model", 0 }, { "voice", 0 }, { "drive", 5 }, { "tone", 5 } }),
            fp ("Mids: Texas lead", "SRV: drive low, tone up, into a loud clean amp", { { "model", 0 }, { "voice", 1 }, { "drive", 3 }, { "tone", 6.5f }, { "level", 4 } }),
            fp ("Transparent: clean boost", "Gain low, output up: the 'always on' Klon", { { "model", 1 }, { "drive", 1.5f }, { "tone", 5.5f }, { "level", 6 } }),
            fp ("Transparent: edge of breakup", "Gain at 10 o'clock", { { "model", 1 }, { "drive", 4 }, { "tone", 6 }, { "level", 3 } }),
            fp ("Transparent: lead", "Gain up, treble up", { { "model", 1 }, { "drive", 8 }, { "tone", 6.5f }, { "level", -4 } }),
            fp ("Asymmetric: into a stack", "Zakk / EVH: drive low, level up", { { "model", 2 }, { "drive", 2.5f }, { "tone", 6 }, { "level", 6 } }),
            fp ("Asymmetric: crunch", "Rhythm crunch on a clean amp", { { "model", 2 }, { "drive", 6.5f }, { "tone", 5.5f } }),
            fp ("Open LP: classic rock", "Drive at noon, vintage voice", { { "model", 3 }, { "voice", 0 }, { "drive", 5 }, { "tone", 5 } }),
            fp ("Open HP: big crunch", "More bass, gain and output", { { "model", 3 }, { "voice", 1 }, { "drive", 6.5f }, { "tone", 5.5f }, { "level", -2 } }),
            fp ("Flat: transparent", "Flat EQ, a little grit", { { "model", 4 }, { "voice", 0 }, { "drive", 3.5f }, { "bass", 7 }, { "treble", 6 }, { "level", 2 } }),
            fp ("Flat: tightened", "Bass cut before the gain for high-gain amps", { { "model", 4 }, { "voice", 1 }, { "drive", 5 }, { "bass", 3 }, { "treble", 6 } }),
            fp ("Everyday: sparkle", "Clean boost with a little hair", { { "model", 5 }, { "drive", 2.5f }, { "tone", 6 }, { "level", 5 } }),
            fp ("Chime: chime", "Edge of breakup with chime", { { "model", 6 }, { "voice", 0 }, { "drive", 4 }, { "tone", 6 }, { "level", 2 } }),
            fp ("Chime: hi gain", "Bluesbreaker pushed hard", { { "model", 6 }, { "voice", 1 }, { "drive", 7 }, { "tone", 5.5f } }),
            fp ("First: vintage", "The first compact overdrive", { { "model", 7 }, { "drive", 6 } }),
            fp ("Royal: slide", "Warm, open slide tone", { { "model", 8 }, { "voice", 0 }, { "drive", 4.5f }, { "tone", 5 }, { "level", 2 } }),
            fp ("Royal: distortion side", "More gain, harder clipping", { { "model", 8 }, { "voice", 1 }, { "drive", 6 }, { "tone", 5.5f } }),
            fp ("Royal: boost side", "Barely clipping, just push", { { "model", 8 }, { "voice", 2 }, { "drive", 6 }, { "tone", 6 }, { "level", 2 } }),
            fp ("Organic: organic", "Amp-like, flat, low gain", { { "model", 9 }, { "drive", 4 }, { "tone", 5 }, { "level", 2 } }),
            fp ("Bass-friendly (blend)", "Half clean, keeps the low end", { { "model", 0 }, { "drive", 6 }, { "tone", 5 }, { "blend", 50 } }),
        };
        m[NodeType::Distortion] = {
            fp ("Abrasive: shred", "Dist and tone around 2 o'clock", { { "model", 0 }, { "voice", 0 }, { "drive", 7 }, { "tone", 6 } }),
            fp ("Abrasive: grunge", "Cobain: dist up, tone down", { { "model", 0 }, { "voice", 0 }, { "drive", 8.5f }, { "tone", 3.5f } }),
            fp ("Abrasive: ultra", "The Waza Craft's thicker mode", { { "model", 0 }, { "voice", 1 }, { "drive", 7 }, { "tone", 5 } }),
            fp ("Filthy: dirty boost", "Distortion low: grit and push", { { "model", 1 }, { "voice", 0 }, { "drive", 3 }, { "tone", 3 }, { "level", 2 } }),
            fp ("Filthy: classic", "Distortion at 2 o'clock, filter at 10", { { "model", 1 }, { "voice", 0 }, { "drive", 7 }, { "tone", 3.5f } }),
            fp ("Filthy: fuzz", "Everything up, filter down: the RAT's fuzz", { { "model", 1 }, { "voice", 0 }, { "drive", 10 }, { "tone", 2 }, { "level", -2 } }),
            fp ("Filthy: turbo", "LED clipping: louder and more open", { { "model", 1 }, { "voice", 1 }, { "drive", 7 }, { "tone", 4 } }),
            fp ("Mids: into a hot amp", "Drive 0, level up", { { "model", 2 }, { "drive", 0.5f }, { "tone", 6 }, { "level", 6 } }),
            fp ("Sustain: soaring", "Comfortably Numb: sustain up, tone at noon", { { "model", 3 }, { "voice", 0 }, { "drive", 7.5f }, { "tone", 5.5f } }),
            fp ("Sustain: alt rock", "Siamese Dream wall of fuzz", { { "model", 3 }, { "voice", 1 }, { "drive", 9 }, { "tone", 4 } }),
            fp ("Sustain: triangle mids", "Less scoop, more cut", { { "model", 3 }, { "voice", 2 }, { "drive", 8 }, { "tone", 6 } }),
            fp ("Extreme: scooped", "Lows and highs up, mids down", { { "model", 4 }, { "drive", 7 }, { "bass", 7 }, { "mid", 3 }, { "midfreq", 700 }, { "treble", 7 } }),
            fp ("Extreme: done right", "Mids up around 1 kHz, lows tamed", { { "model", 4 }, { "drive", 6 }, { "bass", 4 }, { "mid", 7 }, { "midfreq", 1000 }, { "treble", 5 } }),
            fp ("Chainsaw: chainsaw", "Everything on 10: Swedish death metal", { { "model", 5 }, { "voice", 0 }, { "drive", 10 }, { "bass", 10 }, { "treble", 10 }, { "level", -4 } }),
            fp ("Chainsaw: tamed", "Big lows and mids, not maxed", { { "model", 5 }, { "voice", 0 }, { "drive", 7 }, { "bass", 6 }, { "treble", 5 } }),
            fp ("Thrash: alt crunch", "Gain up, contour at noon", { { "model", 6 }, { "drive", 8 }, { "bass", 5 }, { "mid", 5 }, { "treble", 6 } }),
            fp ("Thrash: thrash", "Scooped and tight", { { "model", 6 }, { "drive", 7 }, { "bass", 6 }, { "mid", 8 }, { "treble", 6.5f } }),
            fp ("Open HP: high gain", "Driven hard, HP mode", { { "model", 7 }, { "voice", 1 }, { "drive", 8.5f }, { "tone", 5.5f }, { "level", -3 } }),
            fp ("Op-amp: classic metal", "Distortion up, into a Marshall", { { "model", 8 }, { "drive", 7 } }),
            fp ("Roar: classic roar", "Gain at noon, tight up a bit", { { "model", 9 }, { "drive", 5 }, { "tight", 6 }, { "bass", 5 }, { "treble", 5.5f }, { "presence", 5 } }),
            fp ("Roar: modern metal", "Gain up, tight up, presence up", { { "model", 9 }, { "drive", 8 }, { "tight", 8 }, { "bass", 5.5f }, { "treble", 6 }, { "presence", 6.5f } }),
        };
        m[NodeType::Fuzz] = {
            fp ("Sustain fuzz", "Thick, sustaining wall of fuzz", { { "fuzz", 8 }, { "tone", 5 }, { "level", -6 }, { "gate", -75 } }),
            fp ("Germanium", "Vintage, clean-up with the guitar volume", { { "fuzz", 6 }, { "tone", 6 }, { "level", -4 }, { "gate", -85 } }),
            fp ("Raspy", "Raspy 60s British fuzz", { { "fuzz", 7 }, { "tone", 7 }, { "level", -5 }, { "gate", -80 } }),
            fp ("Octave fuzz", "Octave-up fuzz, best on the neck pickup", { { "fuzz", 7.5f }, { "tone", 6 }, { "level", -6 }, { "octave", 1 } }),
            fp ("Doom", "Dark, gated, enormous", { { "fuzz", 10 }, { "tone", 3 }, { "level", -8 }, { "gate", -55 } }),
            fp ("Velcro", "Sputtering, gated, broken-sounding", { { "fuzz", 9 }, { "tone", 5 }, { "level", -6 }, { "gate", -45 } }),
            fp ("Mild fuzz", "Low fuzz, more grit than wall", { { "fuzz", 3.5f }, { "tone", 6 }, { "level", -2 }, { "gate", -85 } }),
            fp ("Bright lead", "Cutting fuzz lead", { { "fuzz", 8 }, { "tone", 8 }, { "level", -6 }, { "gate", -70 } }),
        };
        m[NodeType::Boost] = {
            fp ("Clean boost", "Solo boost, flat", { { "gain", 6 }, { "tight", 40 }, { "bright", 0 } }),
            fp ("Treble booster", "Rangemaster-style into a dirty amp", { { "gain", 12 }, { "tight", 250 }, { "bright", 5 } }),
            fp ("Tight metal boost", "Cuts the flub before a high-gain amp", { { "gain", 10 }, { "tight", 180 }, { "bright", 2 } }),
            fp ("Mid push", "More presence in the mix", { { "gain", 4 }, { "tight", 120 }, { "bright", 1 } }),
            fp ("Fat boost", "Full-range level up", { { "gain", 8 }, { "tight", 20 }, { "bright", -2 } }),
            fp ("Tape sparkle", "Always-on preamp sweetener", { { "gain", 3 }, { "tight", 30 }, { "bright", 2 } }),
            fp ("Max smash", "Drives the amp as hard as it goes", { { "gain", 16 }, { "tight", 150 }, { "bright", 3 } }),
        };
        m[NodeType::Crusher] = {
            fp ("8-bit", "Chiptune grit", { { "bits", 8 }, { "down", 4 }, { "tone", 10000 }, { "mix", 100 } }),
            fp ("Lo-fi blend", "A little dirt under the dry tone", { { "bits", 10 }, { "down", 3 }, { "tone", 8000 }, { "mix", 30 } }),
            fp ("Radio", "Narrow, crunchy, AM-radio", { { "bits", 6 }, { "down", 6 }, { "tone", 3500 }, { "mix", 100 } }),
            fp ("Destroyed", "Total digital ruin", { { "bits", 3 }, { "down", 16 }, { "tone", 6000 }, { "mix", 100 } }),
            fp ("Sample-rate alias", "Metallic aliasing, full bit depth", { { "bits", 16 }, { "down", 12 }, { "tone", 20000 }, { "mix", 80 } }),
            fp ("Subtle texture", "Barely-there grain", { { "bits", 12 }, { "down", 2 }, { "tone", 12000 }, { "mix", 20 } }),
        };

        m[NodeType::Punish] = {
            fp ("Weight", "A little crushed body under it", { { "amount", 30 }, { "drive", 35 }, { "tone", 45 } }),
            fp ("Cinematic", "The scoring edge: thick, forward, aggressive", { { "amount", 55 }, { "drive", 50 }, { "tone", 55 } }),
            fp ("Dark menace", "Heavy and dark, the top end left alone", { { "amount", 65 }, { "drive", 60 }, { "tone", 20 } }),
            fp ("Bright bite", "Crunch you can hear in the mix", { { "amount", 45 }, { "drive", 45 }, { "tone", 85 } }),
            fp ("Obliterate", "All the way: squashed, saturated, loud", { { "amount", 100 }, { "drive", 100 }, { "tone", 60 }, { "out", -8 } }),
            fp ("Smashed", "Hard clipped into a wall", { { "amount", 90 }, { "drive", 85 }, { "tone", 65 }, { "out", -8 }, { "mode", 1 } }),
            fp ("Folded", "Wavefolded: metallic, screaming overtones", { { "amount", 80 }, { "drive", 75 }, { "tone", 55 }, { "out", -6 }, { "mode", 2 } }),
            fp ("Bitcrushed", "Crushed to a few bits and sample-held", { { "amount", 85 }, { "drive", 80 }, { "tone", 70 }, { "out", -6 }, { "mode", 3 } }),
            fp ("Spitting fuzz", "Gated, lopsided, broken", { { "amount", 90 }, { "drive", 70 }, { "tone", 50 }, { "out", -6 }, { "mode", 4 } }),
            fp ("Glue", "Barely there: holds a part together", { { "amount", 15 }, { "drive", 20 }, { "tone", 50 } }),
        };
        m[NodeType::Motion] = {
            fp ("Pulse 8ths", "Steady eighth-note pulses", { { "pattern", 0 }, { "rate", 2 }, { "depth", 100 }, { "smooth", 15 } }),
            fp ("Trance gate", "Sixteenth gate, a little pan", { { "pattern", 2 }, { "rate", 2 }, { "depth", 90 }, { "pan", 35 } }),
            fp ("Gallop", "Driving gallop with a filter that opens", { { "pattern", 5 }, { "rate", 2 }, { "depth", 80 }, { "filter", 50 } }),
            fp ("Stutter", "Broken stutter, hard steps", { { "pattern", 6 }, { "rate", 2 }, { "depth", 100 }, { "smooth", 0 } }),
            fp ("Slow swell", "Breathing swells, bar by bar", { { "pattern", 8 }, { "rate", 4 }, { "depth", 70 }, { "smooth", 80 }, { "filter", 40 } }),
            fp ("Heartbeat", "A low thud-thud", { { "pattern", 7 }, { "rate", 4 }, { "depth", 90 }, { "smooth", 30 } }),
            // (v0.33) the whole machine: rhythm, filter, echoes, space and the order they run in
            fp ("Gated hall", "Sixteenths chopping a big hall: the eighties-meets-industrial gated verb", { { "pattern", 2 }, { "rate", 2 }, { "depth", 100 }, { "smooth", 5 }, { "ir", 2 }, { "irmix", 55 }, { "order", 3 } }),
            fp ("Echo machine", "Dotted and ping-pong echoes that only answer the hits", { { "pattern", 3 }, { "depth", 85 }, { "d1time", 6 }, { "d1fb", 45 }, { "d1mix", 35 }, { "d2time", 9 }, { "d2fb", 40 }, { "d2mix", 25 }, { "drhythm", 80 } }),
            fp ("Clank factory", "A machine-clank space: the sound hammered in time", { { "pattern", 11 }, { "depth", 70 }, { "ir", 12 }, { "irmix", 45 }, { "irtone", 60 }, { "glue", 30 } }),
            fp ("Trailer pulse", "Eighths through a cathedral, pumped and glued", { { "pattern", 0 }, { "depth", 60 }, { "pump", 55 }, { "ir", 3 }, { "irmix", 35 }, { "glue", 45 }, { "low", 3 } }),
            fp ("War drum room", "A war march gate in a bunker, a little drive in the glue", { { "pattern", 19 }, { "depth", 90 }, { "ir", 5 }, { "irmix", 40 }, { "glue", 55 }, { "out", 2 } }),
            fp ("Djent chop", "The chug pattern, hard steps, tight and dry", { { "pattern", 17 }, { "rate", 2 }, { "depth", 100 }, { "smooth", 0 }, { "glue", 40 }, { "width", 80 } }),
            fp ("Blast wash", "A blast of sixteenths into a metal shimmer", { { "pattern", 18 }, { "depth", 60 }, { "ir", 14 }, { "irmix", 40 }, { "irsize", 140 } }),
            fp ("Rust tunnel", "Slow swells through rusted combs, the filter breathing", { { "pattern", 8 }, { "rate", 4 }, { "depth", 70 }, { "smooth", 70 }, { "filter", 60 }, { "fres", 50 }, { "ir", 15 }, { "irmix", 45 } }),
            fp ("Glitch storm", "Glitch steps, comb filter, broken grid echoes", { { "pattern", 21 }, { "depth", 100 }, { "smooth", 0 }, { "ftype", 3 }, { "filter", 50 }, { "fres", 70 }, { "ir", 11 }, { "irmix", 35 } }),
            fp ("Reverse swells", "Each bar sucked backwards into the downbeat", { { "pattern", 22 }, { "rate", 4 }, { "depth", 50 }, { "ir", 17 }, { "irmix", 60 }, { "order", 2 } }),
            fp ("Engine throb", "An engine room that throbs in eighths, under a slow filter", { { "pattern", 1 }, { "depth", 40 }, { "filter", 45 }, { "fsrc", 1 }, { "ir", 20 }, { "irmix", 40 } }),
            fp ("Debris field", "Scattered impacts behind every hit", { { "pattern", 13 }, { "depth", 60 }, { "ir", 21 }, { "irmix", 50 }, { "irsize", 120 } }),
            fp ("Triplet canyon", "Triplet echoes ping-ponging across a canyon", { { "pattern", 12 }, { "depth", 50 }, { "ir", 9 }, { "irmix", 40 }, { "d2time", 7 }, { "d2fb", 55 }, { "d2mix", 30 } }),
            fp ("Sub bloom", "A dark low bloom that swells after each hit", { { "pattern", 7 }, { "rate", 4 }, { "depth", 60 }, { "ir", 18 }, { "irmix", 45 }, { "high", -4 } }),
            fp ("Glass air", "Bright airy space on the off-beats", { { "pattern", 4 }, { "depth", 70 }, { "ir", 19 }, { "irmix", 40 }, { "irpre", 40 } }),
            fp ("Build up", "A bar-long build: rising steps into a big hall", { { "pattern", 23 }, { "rate", 2 }, { "depth", 100 }, { "filter", 60 }, { "ir", 2 }, { "irmix", 30 } }),
            fp ("Band-pass pulse", "A resonant band-pass that steps with a tresillo", { { "pattern", 16 }, { "depth", 60 }, { "ftype", 1 }, { "filter", 70 }, { "fres", 60 }, { "fbase", 400 } }),
            fp ("Follower wah", "The filter opens as you play harder", { { "depth", 0 }, { "filter", 80 }, { "fsrc", 2 }, { "fres", 55 }, { "fbase", 200 } }),
            fp ("Four on the floor pump", "Sidechain-style pump in quarters", { { "pattern", 14 }, { "depth", 30 }, { "pump", 80 }, { "glue", 30 } }),
            fp ("Ostinato space", "A driving ostinato with a quick plate behind it", { { "pattern", 20 }, { "depth", 80 }, { "ir", 4 }, { "irmix", 30 }, { "swing", 10 } }),
            fp ("Stutter tail", "Stuttered gate into a stuttering space", { { "pattern", 6 }, { "depth", 90 }, { "ir", 13 }, { "irmix", 45 } }),
            fp ("Wide chamber", "No gate: a wide chamber and a gentle glue", { { "depth", 0 }, { "ir", 1 }, { "irmix", 35 }, { "width", 150 }, { "glue", 20 } }),
            fp ("Clave space", "Clave rhythm into a pulsing rhythmic IR", { { "pattern", 15 }, { "depth", 85 }, { "ir", 6 }, { "irmix", 40 } }),
            fp ("Half-time doom", "Half-time hits, dark and heavy, filter low", { { "pattern", 22 }, { "rate", 4 }, { "depth", 80 }, { "filter", 40 }, { "fbase", 120 }, { "ir", 3 }, { "irmix", 30 }, { "low", 4 }, { "high", -3 } }),
            // (v0.36) drawn steps: levels, pans, filter, repeats
            drawn ("Ratchet", "Steps that repeat themselves, faster and faster", { { "rate", 4 } }, "1 .8 1 .7 1 .8 1 1", "", "", "0 0 .2 0 0 .4 .6 1"),
            drawn ("Seven", "Seven steps over a four: never lands twice", { { "steps", 7 }, { "len", 70 } }, "1 0 .6 0 .9 0 .4"),
            drawn ("Five legged", "Five steps, the filter climbing", { { "steps", 5 }, { "filter", 75 }, { "fres", 45 }, { "fsrc", 3 } }, "1 .5 .8 .5 .9", "", "0 .3 .5 .7 1"),
            drawn ("Talking machine", "The steps say vowels", { { "ftype", 7 }, { "filter", 100 }, { "fres", 60 }, { "fsrc", 3 }, { "depth", 60 } }, "1 .6 1 .4 .9 .7 1 .3", "", "1 .2 .7 0 .5 .9 .1 .6"),
            drawn ("Broken wing", "Hard left, hard right, missing beats", { { "pan", 100 }, { "ownpan", 1 }, { "len", 60 }, { "chance", 70 } }, "1 0 .7 1 0 .8 0 1 1 0 .6 0 1 .5 0 .9", "0 .5 1 0 .5 1 .5 0 1 .5 0 .5 1 0 .5 1"),
            drawn ("Jackhammer", "Fuzz on every hit, repeats at the end of the bar", { { "dirt", 3 }, { "dirtamt", 65 }, { "dirtfollow", 90 }, { "len", 55 }, { "glue", 35 } }, "1 0 1 1 0 1 0 1 1 0 1 1 0 1 1 1", "", "", "0 0 0 0 0 0 0 0 0 0 0 0 0 .4 .6 1"),
            drawn ("Rust gate", "Shredded, gated, filtered down a step at a time", { { "dirt", 6 }, { "dirtamt", 45 }, { "ftype", 5 }, { "filter", 80 }, { "fres", 50 }, { "fsrc", 3 } }, "1 1 0 1 1 0 1 0", "", "1 .85 .7 .6 .5 .35 .2 0"),
            drawn ("Skipping disc", "The same moment, eight times, then on", { { "rate", 4 }, { "depth", 40 } }, "1 1 1 1 1 1 1 1", "", "", "0 0 1 0 0 .8 0 0"),
            drawn ("Slow machinery", "Half bars that open and shut", { { "rate", 7 }, { "steps", 6 }, { "filter", 85 }, { "fres", 35 }, { "fsrc", 3 }, { "smooth", 100 }, { "depth", 50 } }, "1 .4 .8 .2 .9 .5", "", ".2 .8 .4 1 .1 .6"),
            drawn ("Falling hammers", "Each hit drops away: a gate with a shape", { { "shape", 90 }, { "rate", 4 } }, "1 .5 .7 .5 .9 .5 .7 .6"),
            drawn ("Scream at four", "A resonance howls on the last beat", { { "dirt", 7 }, { "dirtamt", 80 }, { "dirtfollow", 100 }, { "depth", 35 } }, ".1 0 .1 0 .2 0 .1 0 .1 0 .2 0 1 .8 .6 1"),
            drawn ("Trapdoor", "Everything stops where you least expect it", { { "steps", 11 }, { "smooth", 0 } }, "1 1 1 0 0 1 1 1 1 0 1", "", "", "0 0 .2 0 0 0 0 .4 0 0 .2"),
        };

        //--- Filter ---------------------------------------------------------------
        m[NodeType::Wah] = {
            fp ("Bass: envelope funk", "Opens when you dig in: Bootsy-style auto-wah that keeps the lows", { { "model", 0 }, { "mode", 1 }, { "sens", 65 }, { "low", 200 }, { "high", 1500 }, { "q", 5.5f }, { "mix", 75 } }),
            fp ("Classic sweep", "The stock Cry Baby sweep", { { "model", 0 }, { "mode", 0 }, { "low", 350 }, { "high", 2200 }, { "q", 6.5f }, { "mix", 100 } }),
            fp ("Vocal sweep", "Smoother, vocal: Clapton in Cream", { { "model", 1 }, { "mode", 0 }, { "low", 450 }, { "high", 1800 }, { "q", 4.2f }, { "mix", 100 } }),
            fp ("Multi: deep and boosted", "Range 2, high Q, +6 dB for solos", { { "model", 2 }, { "mode", 0 }, { "range", 1 }, { "q", 9 }, { "boost", 6 }, { "mix", 100 } }),
            fp ("Multi: bright funk", "Range 5, medium Q", { { "model", 2 }, { "mode", 0 }, { "range", 4 }, { "q", 5.5f }, { "mix", 100 } }),
            fp ("Optical (switchless)", "Rock it to turn it on, rest heel-down to turn it off", { { "model", 3 }, { "mode", 0 }, { "low", 330 }, { "high", 2700 }, { "q", 7.5f }, { "auto", 1 }, { "mix", 100 } }),
            fp ("Boutique: vintage", "Low Q, bias up, a touch of treble", { { "model", 4 }, { "mode", 0 }, { "q", 4 }, { "bias", 7 }, { "treble", 2 }, { "low", 400 }, { "high", 2000 }, { "mix", 100 } }),
            fp ("Boutique: modern funk", "High Q, more bass", { { "model", 4 }, { "mode", 0 }, { "q", 8 }, { "bias", 4 }, { "bass", 3 }, { "low", 350 }, { "high", 2500 }, { "mix", 100 } }),
            fp ("Parked wah", "Fixed half-cocked: the Money for Nothing honk", { { "model", 0 }, { "mode", 0 }, { "position", 55 }, { "low", 380 }, { "high", 2200 }, { "q", 7 }, { "mix", 100 } }),
            fp ("Auto-wah funk", "Follows your picking: dig in to open it", { { "model", 0 }, { "mode", 1 }, { "sens", 70 }, { "low", 350 }, { "high", 2400 }, { "q", 7 }, { "mix", 100 } }),
            fp ("Vintage envelope", "Quacky and deep", { { "model", 3 }, { "mode", 1 }, { "sens", 85 }, { "low", 250 }, { "high", 3000 }, { "q", 10 }, { "mix", 100 } }),
            fp ("Slow LFO sweep", "Hands-free wah", { { "model", 1 }, { "mode", 2 }, { "rate", 0.5f }, { "low", 400 }, { "high", 2000 }, { "q", 5 }, { "mix", 100 } }),
            fp ("Fast wobble", "Rhythmic LFO wah", { { "model", 0 }, { "mode", 2 }, { "rate", 4 }, { "low", 400 }, { "high", 2000 }, { "q", 6 }, { "mix", 100 } }),
        };

        //--- Modulation ------------------------------------------------------------
        m[NodeType::Chorus] = {
            fp ("Bass chorus", "Slow and gentle: movement without losing the low end", { { "rate", 0.5f }, { "depth", 30 }, { "delay", 9 }, { "width", 100 }, { "mix", 28 } }),
            fp ("Classic chorus", "Warm 80s chorus", { { "rate", 0.8f }, { "depth", 55 }, { "delay", 12 }, { "width", 80 }, { "mix", 50 } }),
            fp ("Subtle shimmer", "Slow and shallow, always-on", { { "rate", 0.35f }, { "depth", 25 }, { "delay", 10 }, { "width", 100 }, { "mix", 35 } }),
            fp ("80s clean", "Wide, lush, Andy Summers", { { "rate", 0.6f }, { "depth", 70 }, { "delay", 15 }, { "width", 100 }, { "mix", 50 } }),
            fp ("Seasick", "Deep and slow, Nirvana-style", { { "rate", 0.9f }, { "depth", 100 }, { "delay", 18 }, { "width", 60 }, { "mix", 55 } }),
            fp ("Doubler", "Short delay, little movement: two guitars", { { "rate", 0.2f }, { "depth", 15 }, { "delay", 22 }, { "width", 100 }, { "mix", 50 } }),
            fp ("Rotary-ish", "Fast, wide wobble", { { "rate", 4.5f }, { "depth", 40 }, { "delay", 8 }, { "width", 100 }, { "mix", 50 } }),
            fp ("Widener", "Very subtle stereo widening", { { "rate", 0.25f }, { "depth", 20 }, { "delay", 14 }, { "width", 100 }, { "mix", 45 } }),
            fp ("Vibrato", "Fully wet: pitch wobble only", { { "rate", 5 }, { "depth", 35 }, { "delay", 6 }, { "width", 0 }, { "mix", 100 } }),
        };
        m[NodeType::Dimension] = {
            fp ("Wide", "Opens a sound up and leaves its middle alone", { { "amount", 65 }, { "size", 40 }, { "move", 30 }, { "low", 140 }, { "width", 100 } }),
            fp ("Mono to huge", "For something thin: thick, and as wide as it goes", { { "amount", 100 }, { "size", 55 }, { "move", 45 }, { "low", 120 }, { "width", 130 } }),
            fp ("Close", "Short and tight: size without the sense of a space", { { "amount", 60 }, { "size", 10 }, { "move", 10 }, { "low", 180 }, { "width", 100 } }),
            fp ("Slow sway", "Long and drifting: pads and strings", { { "amount", 75 }, { "size", 85 }, { "move", 85 }, { "low", 160 }, { "width", 115 } }),
            fp ("Bass, wide on top", "The bottom stays exactly where it was", { { "amount", 70 }, { "size", 35 }, { "move", 20 }, { "low", 320 }, { "width", 100 } }),
        };
        m[NodeType::Hold] = {
            fp ("Endless", "The chord, for ever, almost as it was", { { "into", 0 }, { "mix", 55 }, { "swell", 0.6f }, { "letgo", 2 }, { "drift", 30 }, { "dark", 35 } }),
            fp ("Cathedral of one", "Slow to come and slow to go: play over it", { { "into", 0 }, { "mix", 60 }, { "swell", 2.5f }, { "letgo", 6 }, { "drift", 65 }, { "dark", 45 } }),
            fp ("Monks under the floor", "An octave down, and voices in it", { { "into", 1 }, { "mix", 62 }, { "swell", 1.8f }, { "letgo", 4 }, { "drift", 55 }, { "dark", 40 } }),
            fp ("Engine room", "The chord becomes a slow machine, in time", { { "into", 2 }, { "mix", 60 }, { "swell", 0.3f }, { "letgo", 1 }, { "drift", 20 }, { "dark", 55 } }),
            fp ("Breath on glass", "Only the air above it, octaves up", { { "into", 3 }, { "mix", 58 }, { "swell", 1.5f }, { "letgo", 5 }, { "drift", 70 }, { "dark", 30 } }),
            fp ("Frozen solid", "At once, and nothing moves", { { "into", 0 }, { "mix", 55 }, { "swell", 0.05f }, { "letgo", 0.3f }, { "drift", 0 }, { "dark", 15 } }),
        };
        m[NodeType::Ghost] = {
            fp ("Haunted", "Its shape, and still yourself", { { "mix", 70 }, { "detail", 24 }, { "hang", 0.12f }, { "shift", 0 }, { "silent", 0 } }),
            fp ("Possessed", "All of it: words through the guitar", { { "mix", 100 }, { "detail", 32 }, { "hang", 0.05f }, { "shift", 0 }, { "silent", 0 } }),
            fp ("It remembers", "Each shape hangs in the air", { { "mix", 85 }, { "detail", 24 }, { "hang", 2.5f }, { "shift", 0 }, { "silent", 2 } }),
            fp ("Something lower", "Its voice an octave down", { { "mix", 90 }, { "detail", 28 }, { "hang", 0.15f }, { "shift", -12 }, { "silent", 0 } }),
            fp ("Drum shadows", "From a kit: a pad that plays its rhythm", { { "mix", 100 }, { "detail", 10 }, { "hang", 0.25f }, { "shift", 0 }, { "silent", 0 } }),
            fp ("Only when it speaks", "As it was until the other one plays", { { "mix", 90 }, { "detail", 24 }, { "hang", 0.1f }, { "shift", 0 }, { "silent", 1 } }),
        };
        m[NodeType::Flanger] = {
            fp ("Jet", "Slow sweep, lots of feedback", { { "rate", 0.15f }, { "depth", 85 }, { "manual", 2 }, { "feedback", 75 }, { "mix", 50 } }),
            fp ("Silky flange", "Classic, silky", { { "rate", 0.3f }, { "depth", 70 }, { "manual", 1.5f }, { "feedback", 45 }, { "mix", 50 } }),
            fp ("Jet sweep", "Unchained: slow, deep, resonant", { { "rate", 0.2f }, { "depth", 90 }, { "manual", 2.5f }, { "feedback", 65 }, { "mix", 50 } }),
            fp ("Through-zero feel", "Negative feedback, hollow", { { "rate", 0.25f }, { "depth", 80 }, { "manual", 1 }, { "feedback", -60 }, { "mix", 50 } }),
            fp ("Subtle", "Gentle, chorus-like movement", { { "rate", 0.4f }, { "depth", 40 }, { "manual", 3 }, { "feedback", 20 }, { "mix", 35 } }),
            fp ("Metallic", "Static comb filter, robotic", { { "rate", 0.02f }, { "depth", 5 }, { "manual", 0.8f }, { "feedback", 85 }, { "mix", 50 } }),
            fp ("Fast whoosh", "Quick, rhythmic", { { "rate", 2.5f }, { "depth", 60 }, { "manual", 1.5f }, { "feedback", 50 }, { "mix", 50 } }),
        };
        m[NodeType::Phaser] = {
            fp ("Gentle", "Vintage, no feedback, Eruption", { { "rate", 0.45f }, { "depth", 80 }, { "centre", 700 }, { "feedback", 15 }, { "stages", 0 }, { "mix", 50 } }),
            fp ("Swirl", "More resonant, swirlier", { { "rate", 0.5f }, { "depth", 85 }, { "centre", 700 }, { "feedback", 45 }, { "stages", 0 }, { "mix", 50 } }),
            fp ("Liquid", "Deep, liquid, 70s", { { "rate", 0.3f }, { "depth", 100 }, { "centre", 900 }, { "feedback", 60 }, { "stages", 1 }, { "mix", 50 } }),
            fp ("Vibe-ish", "Throbbing 4-stage", { { "rate", 1.5f }, { "depth", 90 }, { "centre", 600 }, { "feedback", 20 }, { "stages", 0 }, { "mix", 55 } }),
            fp ("Slow ambient", "Very slow 12-stage sweep", { { "rate", 0.1f }, { "depth", 100 }, { "centre", 800 }, { "feedback", 50 }, { "stages", 3 }, { "mix", 50 } }),
            fp ("Funk", "Fast, shallow, for clean rhythm", { { "rate", 2.5f }, { "depth", 60 }, { "centre", 1000 }, { "feedback", 30 }, { "stages", 1 }, { "mix", 50 } }),
            fp ("Resonant sweep", "Vocal, high feedback", { { "rate", 0.6f }, { "depth", 90 }, { "centre", 1200 }, { "feedback", 80 }, { "stages", 2 }, { "mix", 50 } }),
        };
        m[NodeType::Tremolo] = {
            fp ("Opto", "Smooth, medium, amp tremolo", { { "rate", 5 }, { "depth", 55 }, { "shape", 0 } }),
            fp ("Boulder Canyon", "Slow and deep", { { "rate", 2.5f }, { "depth", 80 }, { "shape", 0 } }),
            fp ("Surf", "Fast, choppy, with reverb", { { "rate", 7 }, { "depth", 70 }, { "shape", 1 } }),
            fp ("Helicopter", "Hard square chop", { { "rate", 6 }, { "depth", 100 }, { "shape", 2 } }),
            fp ("Harmonic", "Phasey 60s harmonic vibrato", { { "rate", 4 }, { "depth", 60 }, { "shape", 3 } }),
            fp ("Stereo panner", "Ping-pongs between speakers", { { "rate", 1.5f }, { "depth", 90 }, { "shape", 0 }, { "stereo", 1 } }),
            fp ("Jungle beat", "Fast and strong", { { "rate", 8 }, { "depth", 85 }, { "shape", 0 } }),
            fp ("Gentle pulse", "Subtle movement under chords", { { "rate", 3.5f }, { "depth", 30 }, { "shape", 0 } }),
        };
        m[NodeType::Vibe] = {
            fp ("Machine Gun", "Hendrix at the Fillmore", { { "rate", 2.5f }, { "intensity", 80 }, { "mode", 0 } }),
            fp ("Slow throb", "Robin Trower, Bridge of Sighs", { { "rate", 0.8f }, { "intensity", 90 }, { "mode", 0 } }),
            fp ("Fast swirl", "Rotating-speaker feel", { { "rate", 6 }, { "intensity", 70 }, { "mode", 0 } }),
            fp ("Vibrato", "Pitch wobble only", { { "rate", 4.5f }, { "intensity", 60 }, { "mode", 1 } }),
            fp ("Subtle", "Gentle movement for clean chords", { { "rate", 1.5f }, { "intensity", 45 }, { "mode", 0 } }),
        };
        m[NodeType::Rotary] = {
            fp ("Rotary slow", "Chorale: the classic organ sound", { { "speed", 0 }, { "ramp", 1.2f }, { "balance", 60 }, { "width", 80 }, { "drive", 20 } }),
            fp ("Rotary fast", "Tremolo speed", { { "speed", 1 }, { "ramp", 1.2f }, { "balance", 60 }, { "width", 80 }, { "drive", 20 } }),
            fp ("Gritty fast", "Overdriven cabinet, fast", { { "speed", 1 }, { "ramp", 0.8f }, { "balance", 55 }, { "width", 90 }, { "drive", 65 } }),
            fp ("Drum heavy", "More low rotor, warmer", { { "speed", 0 }, { "ramp", 2 }, { "balance", 30 }, { "width", 70 }, { "drive", 25 } }),
            fp ("Horn heavy", "More shimmer, brighter", { { "speed", 0 }, { "ramp", 1 }, { "balance", 85 }, { "width", 90 }, { "drive", 15 } }),
            fp ("Brake", "Stopped rotors: a fixed, voiced tone", { { "speed", 2 }, { "ramp", 1.5f }, { "balance", 60 }, { "width", 70 }, { "drive", 20 } }),
        };

        m[NodeType::Cloud] = {
            fp ("Haze", "A soft blur behind the sound", { { "mix", 35 }, { "size", 420 }, { "scatter", 45 }, { "pitch", 0 }, { "freeze", 0 } }),
            fp ("Swarm", "Tiny pieces everywhere", { { "mix", 80 }, { "size", 45 }, { "scatter", 100 }, { "pitch", 0 }, { "freeze", 0 } }),
            fp ("Lift", "An octave up, slow and wide", { { "mix", 40 }, { "size", 700 }, { "scatter", 60 }, { "pitch", 12 }, { "freeze", 0 } }),
            fp ("Undertow", "An octave down", { { "mix", 50 }, { "size", 900 }, { "scatter", 70 }, { "pitch", -12 }, { "freeze", 0 } }),
            fp ("Dissolved", "Nothing left but the pieces", { { "mix", 100 }, { "size", 260 }, { "scatter", 85 }, { "pitch", 0 }, { "freeze", 0 } }),
            fp ("Held", "Frozen: the last moment, for ever", { { "mix", 70 }, { "size", 600 }, { "scatter", 50 }, { "pitch", 0 }, { "freeze", 1 } }),
        };

        m[NodeType::Object] = {
            fp ("Sheet of steel", "A plate behind the amp, shaking", { { "kind", 0 }, { "morph", 100 }, { "size", 60 }, { "material", 86 }, { "ring", 3 }, { "note", 40 }, { "chord", 0 }, { "mix", 35 } }),
            fp ("Low gong", "Slow, dark, blooming", { { "kind", 1 }, { "morph", 100 }, { "size", 85 }, { "material", 74 }, { "ring", 12 }, { "note", 28 }, { "chord", 0 }, { "mix", 40 } }),
            fp ("Bridge cable", "One huge string answers", { { "kind", 2 }, { "morph", 100 }, { "size", 90 }, { "material", 90 }, { "ring", 8 }, { "note", 28 }, { "chord", 1 }, { "mix", 40 } }),
            fp ("Strings in E minor", "Open strings that hum along", { { "kind", 2 }, { "morph", 10 }, { "size", 40 }, { "material", 88 }, { "ring", 7 }, { "note", 40 }, { "chord", 3 }, { "mix", 35 } }),
            fp ("Chains", "Links that rattle when you dig in", { { "kind", 5 }, { "morph", 100 }, { "size", 55 }, { "material", 84 }, { "ring", 1.6f }, { "chaos", 45 }, { "rough", 50 }, { "note", 45 }, { "chord", 0 }, { "mix", 40 } }),
            fp ("Down the pipe", "Playing into a drain", { { "kind", 4 }, { "morph", 20 }, { "size", 75 }, { "material", 60 }, { "ring", 1.2f }, { "note", 33 }, { "chord", 0 }, { "mix", 45 } }),
            fp ("War drum skin", "The kick drum hears you", { { "kind", 3 }, { "morph", 90 }, { "size", 80 }, { "material", 25 }, { "ring", 1.0f }, { "body", 60 }, { "note", 28 }, { "chord", 0 }, { "mix", 40 } }),
            fp ("Only the metal", "Nothing left of the guitar", { { "kind", 0 }, { "morph", 60 }, { "size", 45 }, { "material", 92 }, { "ring", 6 }, { "note", 40 }, { "chord", 2 }, { "mix", 100 } }),
        };

        //--- Delay -----------------------------------------------------------------
        m[NodeType::Delay] = {
            fp ("Slapback", "Rockabilly, country, 50s: one quick repeat", { { "mode", 1 }, { "time", 110 }, { "feedback", 5 }, { "mix", 35 }, { "lowcut", 150 }, { "highcut", 4500 }, { "mod", 10 } }),
            fp ("Dotted eighth", "Three or four repeats, dotted: the stadium guitar", { { "mode", 0 }, { "time", 375 }, { "feedback", 40 }, { "mix", 35 }, { "lowcut", 200 }, { "highcut", 6000 }, { "mod", 5 } }),
            fp ("Quarter note", "Rhythmic repeats in time", { { "mode", 0 }, { "time", 500 }, { "feedback", 35 }, { "mix", 30 }, { "lowcut", 150 }, { "highcut", 6000 } }),
            fp ("Soaring lead", "Long, warm tape echo behind solos", { { "mode", 1 }, { "time", 480 }, { "feedback", 45 }, { "mix", 30 }, { "lowcut", 150 }, { "highcut", 3500 }, { "mod", 25 } }),
            fp ("Multihead", "Dark, wobbly tape with long tails", { { "mode", 1 }, { "time", 330 }, { "feedback", 60 }, { "mix", 35 }, { "lowcut", 200 }, { "highcut", 2800 }, { "mod", 40 } }),
            fp ("Ambient wash", "Long ping-pong, ducked under your playing", { { "mode", 2 }, { "time", 700 }, { "feedback", 70 }, { "mix", 45 }, { "lowcut", 300 }, { "highcut", 4000 }, { "mod", 30 }, { "duck", 50 } }),
            fp ("Lead (ducked)", "Repeats only between phrases", { { "mode", 0 }, { "time", 420 }, { "feedback", 40 }, { "mix", 40 }, { "lowcut", 150 }, { "highcut", 5000 }, { "duck", 70 } }),
            fp ("Doubler", "Very short: thickens like two guitars", { { "mode", 3 }, { "time", 30 }, { "feedback", 0 }, { "mix", 40 }, { "spread", 100 }, { "mod", 20 } }),
            fp ("Ping-pong wide", "Bounces left to right", { { "mode", 2 }, { "time", 400 }, { "feedback", 45 }, { "mix", 35 }, { "spread", 100 } }),
            fp ("Analog BBD", "Murky, Carbon Copy-style", { { "mode", 1 }, { "time", 350 }, { "feedback", 45 }, { "mix", 30 }, { "lowcut", 120 }, { "highcut", 2500 }, { "mod", 35 } }),
            fp ("Self-oscillate", "Runaway feedback for effects (careful!)", { { "mode", 1 }, { "time", 250 }, { "feedback", 98 }, { "mix", 40 }, { "lowcut", 300 }, { "highcut", 3000 }, { "mod", 30 } }),
            fp ("Dual rhythmic", "Two taps in the stereo field", { { "mode", 3 }, { "time", 450 }, { "feedback", 35 }, { "mix", 35 }, { "spread", 80 } }),
            fp ("Clean digital", "Pristine, full-range repeats", { { "mode", 0 }, { "time", 400 }, { "feedback", 30 }, { "mix", 25 }, { "lowcut", 20 }, { "highcut", 16000 }, { "mod", 0 } }),
        };

        //--- Reverb ----------------------------------------------------------------
        // named for what they're for: the type goes in front ("Plate: Vocal")
        m[NodeType::Reverb] = {
            fp ("Small", "Natural, a touch of space", { { "type", 0 }, { "decay", 0.6f }, { "predelay", 5 }, { "size", 30 }, { "damping", 50 }, { "lowcut", 150 }, { "mix", 20 } }),
            fp ("Studio live", "Tight live room", { { "type", 0 }, { "decay", 1.0f }, { "predelay", 10 }, { "size", 45 }, { "damping", 45 }, { "lowcut", 150 }, { "mix", 22 } }),
            fp ("Always-on", "Just enough to not sound dry", { { "type", 0 }, { "decay", 0.8f }, { "predelay", 8 }, { "size", 35 }, { "damping", 55 }, { "lowcut", 200 }, { "mix", 12 } }),
            fp ("Drum room", "Short, bright, punchy ambience", { { "type", 0 }, { "decay", 0.9f }, { "predelay", 2 }, { "size", 50 }, { "damping", 25 }, { "lowcut", 200 }, { "mod", 10 }, { "mix", 25 } }),
            fp ("Concert", "Big and smooth", { { "type", 1 }, { "decay", 2.8f }, { "predelay", 30 }, { "size", 75 }, { "damping", 40 }, { "lowcut", 180 }, { "mix", 25 } }),
            fp ("Dark", "Warm, damped tail", { { "type", 1 }, { "decay", 3.5f }, { "predelay", 25 }, { "size", 80 }, { "damping", 75 }, { "lowcut", 150 }, { "mix", 25 } }),
            fp ("Cathedral", "Huge, long, modulated", { { "type", 1 }, { "decay", 9 }, { "predelay", 60 }, { "size", 100 }, { "damping", 50 }, { "lowcut", 250 }, { "mod", 50 }, { "mix", 40 } }),
            fp ("Infinite pad", "Near-endless sustain", { { "type", 1 }, { "decay", 20 }, { "predelay", 20 }, { "size", 100 }, { "damping", 40 }, { "lowcut", 300 }, { "mod", 60 }, { "mix", 50 } }),
            fp ("Classic", "Bright, dense, the studio classic", { { "type", 2 }, { "decay", 1.8f }, { "predelay", 15 }, { "size", 55 }, { "damping", 30 }, { "lowcut", 200 }, { "mix", 25 } }),
            fp ("Vocal", "Silky and bright, pre-delay to keep the words clear", { { "type", 2 }, { "decay", 2.0f }, { "predelay", 60 }, { "size", 60 }, { "damping", 25 }, { "lowcut", 250 }, { "mod", 20 }, { "mix", 22 } }),
            fp ("Lead", "Pre-delay keeps the solo clear", { { "type", 2 }, { "decay", 2.2f }, { "predelay", 80 }, { "size", 60 }, { "damping", 35 }, { "lowcut", 250 }, { "mix", 25 } }),
            fp ("Snare", "Short and splashy: the eighties snare plate", { { "type", 2 }, { "decay", 1.2f }, { "predelay", 0 }, { "size", 45 }, { "damping", 20 }, { "lowcut", 300 }, { "mix", 30 } }),
            fp ("Surf tank", "Amp spring tank, dial it up for surf", { { "type", 3 }, { "decay", 2 }, { "predelay", 0 }, { "size", 50 }, { "damping", 35 }, { "lowcut", 200 }, { "mix", 30 } }),
            fp ("Surf drip", "Wet, splashy, drippy", { { "type", 3 }, { "decay", 3 }, { "predelay", 0 }, { "size", 60 }, { "damping", 25 }, { "lowcut", 150 }, { "mix", 50 } }),
            fp ("Dub", "Boingy and long: kick the tank", { { "type", 3 }, { "decay", 4.5f }, { "predelay", 0 }, { "size", 70 }, { "damping", 45 }, { "lowcut", 120 }, { "mod", 20 }, { "mix", 45 } }),
            // shimmer: the octave-up feedback loop of the Eno / Lanois records, the Valhalla and Strymon shimmers
            fp ("Heavenly", "The classic: an octave climbing out of a long, soft hall, bright but never harsh", { { "type", 4 }, { "decay", 9 }, { "predelay", 45 }, { "size", 90 }, { "damping", 45 }, { "lowcut", 300 }, { "mod", 45 }, { "shimmer", 65 }, { "shift", 0 }, { "mix", 42 } }),
            fp ("Eno", "Ambient wash: two octaves of shimmer stacking up slowly", { { "type", 4 }, { "decay", 14 }, { "predelay", 60 }, { "size", 100 }, { "damping", 40 }, { "lowcut", 350 }, { "mod", 55 }, { "shimmer", 80 }, { "shift", 0 }, { "mix", 50 } }),
            fp ("Fifths", "A fifth instead of an octave: a choir of harmonics", { { "type", 4 }, { "decay", 8 }, { "predelay", 40 }, { "size", 85 }, { "damping", 50 }, { "lowcut", 300 }, { "mod", 40 }, { "shimmer", 60 }, { "shift", 1 }, { "mix", 40 } }),
            fp ("Organ", "Octave and fifth together: a pipe organ blooming from one note", { { "type", 4 }, { "decay", 10 }, { "predelay", 30 }, { "size", 95 }, { "damping", 40 }, { "lowcut", 300 }, { "mod", 35 }, { "shimmer", 70 }, { "shift", 2 }, { "mix", 45 } }),
            fp ("Abyss", "An octave down: darkness pooling under the note", { { "type", 4 }, { "decay", 12 }, { "predelay", 50 }, { "size", 100 }, { "damping", 60 }, { "lowcut", 80 }, { "mod", 50 }, { "shimmer", 60 }, { "shift", 3 }, { "mix", 45 } }),
            fp ("Subtle sparkle", "A little shimmer under a normal hall: always-on for clean guitar and keys", { { "type", 4 }, { "decay", 4 }, { "predelay", 30 }, { "size", 70 }, { "damping", 45 }, { "lowcut", 300 }, { "mod", 30 }, { "shimmer", 25 }, { "shift", 0 }, { "mix", 28 } }),
            fp ("Frozen", "Hold a chord and freeze it: an endless shimmering drone", { { "type", 4 }, { "decay", 20 }, { "predelay", 40 }, { "size", 100 }, { "damping", 40 }, { "lowcut", 300 }, { "mod", 50 }, { "shimmer", 60 }, { "freeze", 1 }, { "mix", 50 } }),
            // the huge, unreal spaces of the Valhalla and Eventide reverbs
            fp ("Supermassive", "Enormous and slow to bloom: a space bigger than any room", { { "type", 1 }, { "decay", 18 }, { "predelay", 120 }, { "size", 100 }, { "damping", 45 }, { "lowcut", 200 }, { "mod", 70 }, { "mix", 55 } }),
            fp ("Event horizon", "Near-infinite and dark, everything falling into it", { { "type", 1 }, { "decay", 20 }, { "predelay", 80 }, { "size", 100 }, { "damping", 70 }, { "lowcut", 150 }, { "mod", 80 }, { "mix", 60 } }),
            fp ("Gravity well", "An octave down, pulling the sound under", { { "type", 4 }, { "decay", 15 }, { "predelay", 90 }, { "size", 100 }, { "damping", 55 }, { "lowcut", 60 }, { "mod", 65 }, { "shimmer", 45 }, { "shift", 3 }, { "mix", 55 } }),
            fp ("Nebula", "Wide, modulated, gently pitched: drifting clouds", { { "type", 1 }, { "decay", 11 }, { "predelay", 70 }, { "size", 100 }, { "damping", 35 }, { "lowcut", 300 }, { "mod", 90 }, { "mix", 50 } }),
        };

        //--- Pitch -------------------------------------------------------------------
        m[NodeType::Pitch] = {
            fp ("Bass: sub octave", "A dark octave under the bass, OC-2 style synth lines", { { "mode", 0 }, { "mix", 45 }, { "tone", 1800 } }),
            fp ("Octave down (bass)", "Fake bass under your riffs", { { "mode", 0 }, { "mix", 50 }, { "tone", 6000 } }),
            fp ("Octave up", "Bright, 12-string-ish", { { "mode", 1 }, { "mix", 40 }, { "tone", 9000 } }),
            fp ("Harmony: fifth", "Power-chord from single notes", { { "mode", 2 }, { "semis", 7 }, { "mix", 45 } }),
            fp ("Harmony: fourth", "Classic dual-guitar interval", { { "mode", 2 }, { "semis", 5 }, { "mix", 45 } }),
            fp ("Harmony: major third", "Sweet harmony (in major keys)", { { "mode", 2 }, { "semis", 4 }, { "mix", 40 } }),
            fp ("Harmony: minor third", "Moody harmony", { { "mode", 2 }, { "semis", 3 }, { "mix", 40 } }),
            fp ("Drop tune -1", "Half step down without retuning", { { "mode", 2 }, { "semis", -1 }, { "mix", 100 } }),
            fp ("Drop tune -2", "Whole step down without retuning", { { "mode", 2 }, { "semis", -2 }, { "mix", 100 } }),
            fp ("Doubler (wide)", "Two slightly detuned takes", { { "mode", 3 }, { "detune", 12 }, { "mix", 50 } }),
            fp ("Doubler (subtle)", "Light thickening", { { "mode", 3 }, { "detune", 6 }, { "mix", 35 } }),
            fp ("Dive +12 (wet)", "Octave up, fully wet", { { "mode", 1 }, { "mix", 100 }, { "tone", 12000 } }),
        };

        //--- EQ, utility -----------------------------------------------------------------
        m[NodeType::Eq] = {
            fp ("Tighten (pre-amp)", "Cut lows before a high-gain amp", { { "hpf", 120 }, { "low", -3 }, { "lowfreq", 150 }, { "mid", 0 }, { "high", 0 }, { "lpf", 20000 } }),
            fp ("Scooped metal", "The classic V curve", { { "low", 4 }, { "lowfreq", 100 }, { "mid", -6 }, { "midfreq", 600 }, { "midq", 0.8f }, { "high", 3 }, { "highfreq", 4000 } }),
            fp ("Mid push (cut through)", "More presence in a busy mix", { { "mid", 4 }, { "midfreq", 900 }, { "midq", 0.9f }, { "hpf", 80 } }),
            fp ("Post-cab cleanup", "Low cut 80 Hz, high cut 7.5 kHz: the mix-ready recipe", { { "hpf", 80 }, { "lpf", 7500 } }),
            fp ("Fizz remover", "Tames 3-6 kHz harshness on high gain", { { "high", -4 }, { "highfreq", 5000 }, { "lpf", 9000 } }),
            fp ("Mud cut", "Clears 250-400 Hz boom", { { "mid", -4 }, { "midfreq", 300 }, { "midq", 1.2f }, { "hpf", 70 } }),
            fp ("Bright clean", "Sparkle for clean tones", { { "high", 4 }, { "highfreq", 6000 }, { "low", -2 }, { "lowfreq", 120 } }),
            fp ("Warm jazz", "Rolled-off top, round lows", { { "high", -5 }, { "highfreq", 3000 }, { "low", 2 }, { "lowfreq", 150 }, { "lpf", 6000 } }),
            fp ("Telephone", "Band-limited lo-fi", { { "hpf", 400 }, { "lpf", 3000 }, { "mid", 6 }, { "midfreq", 1500 } }),
            fp ("Solo boost (mids)", "Lifts a lead without more gain", { { "mid", 5 }, { "midfreq", 1200 }, { "midq", 0.7f } }),
            fp ("Bass guitar", "Lows and growl", { { "low", 3 }, { "lowfreq", 80 }, { "mid", 3 }, { "midfreq", 800 }, { "high", -2 }, { "highfreq", 5000 } }),
        };
        m[NodeType::Send] = {
            fp ("Bus 1", "A copy to bus 1; the signal carries on", { { "bus", 0 } }),
            fp ("Bus 2", "A copy to bus 2; the signal carries on", { { "bus", 1 } }),
            fp ("FX send (series)", "Bus 1, and the signal stops here: return it elsewhere", { { "bus", 0 }, { "thru", 0 } }),
            fp ("Amp B feed", "Bus 2 in series: feed another amp's power section", { { "bus", 1 }, { "thru", 0 } }),
            fp ("Low send", "Bus 3 at -12 dB, for a parallel effect", { { "bus", 2 }, { "level", -12 } }) };
        m[NodeType::Return] = {
            fp ("Bus 1 added", "Bus 1 mixed in with the signal here", { { "bus", 0 } }),
            fp ("FX return (series)", "Bus 1 in place of the signal here", { { "bus", 0 }, { "mode", 1 } }),
            fp ("Bus 2 added", "Bus 2 mixed in with the signal here", { { "bus", 1 } }),
            fp ("Into this power amp", "Bus 2 in place of the signal: put it before a power section", { { "bus", 1 }, { "mode", 1 } }),
            fp ("Parallel blend", "Bus 3 mixed in 6 dB down", { { "bus", 2 }, { "level", -6 } }) };

        m[NodeType::Gain] = {
            fp ("-6 dB pad", "Tame a hot block", { { "gain", -6 }, { "pan", 0 } }),
            fp ("-12 dB pad", "Big level drop", { { "gain", -12 }, { "pan", 0 } }),
            fp ("+3 dB", "A small lift", { { "gain", 3 }, { "pan", 0 } }),
            fp ("+6 dB solo", "Solo level", { { "gain", 6 }, { "pan", 0 } }),
            fp ("Pan left", "Hard left (use in a split)", { { "gain", 0 }, { "pan", -1 } }),
            fp ("Pan right", "Hard right (use in a split)", { { "gain", 0 }, { "pan", 1 } }),
        };
        m[NodeType::Cab] = {
            fp ("Modern metal", "V30 4x12, a 57 just off the cap, tight low cut", { { "cab", 6 }, { "mic", 0 }, { "position", 22 }, { "distance", 5 }, { "room", 0 }, { "lowcut", 90 }, { "highcut", 9500 } }),
            fp ("Classic rock stack", "Greenbacks with a 421, a little further out", { { "cab", 5 }, { "mic", 1 }, { "position", 35 }, { "distance", 12 }, { "room", 8 }, { "lowcut", 70 }, { "highcut", 20000 } }),
            fp ("Glassy clean", "Blackface 1x12, condenser, some air", { { "cab", 0 }, { "mic", 3 }, { "position", 30 }, { "distance", 35 }, { "room", 15 }, { "lowcut", 60 }, { "highcut", 20000 } }),
            fp ("British chime", "Alnico Blues with a 57 on the cap", { { "cab", 2 }, { "mic", 0 }, { "position", 15 }, { "distance", 8 }, { "room", 5 }, { "lowcut", 80 }, { "highcut", 20000 } }),
            fp ("Smooth lead (ribbon)", "Creambacks and a ribbon: thick, no fizz", { { "cab", 8 }, { "mic", 2 }, { "position", 25 }, { "distance", 15 }, { "room", 6 }, { "lowcut", 80 }, { "highcut", 20000 } }),
            fp ("Scooped 80s", "T75s, mic on the cap", { { "cab", 7 }, { "mic", 0 }, { "position", 10 }, { "distance", 5 }, { "room", 0 }, { "lowcut", 85 }, { "highcut", 11000 } }),
            fp ("Tweed breakup", "Small tweed combo, mic at the edge", { { "cab", 1 }, { "mic", 1 }, { "position", 60 }, { "distance", 20 }, { "room", 12 }, { "lowcut", 70 }, { "highcut", 20000 } }),
            fp ("Pedal platform", "Jazz clean 2x12: flat and wide", { { "cab", 3 }, { "mic", 3 }, { "position", 30 }, { "distance", 25 }, { "room", 10 }, { "lowcut", 60 }, { "highcut", 20000 } }),
            fp ("Dark & woolly", "Mic at the edge of the cone, pulled back", { { "cab", 5 }, { "mic", 2 }, { "position", 85 }, { "distance", 40 }, { "room", 10 }, { "lowcut", 60 }, { "highcut", 6500 } }),
            fp ("Room mic", "Far back: the cab in a space", { { "cab", 6 }, { "mic", 3 }, { "position", 40 }, { "distance", 100 }, { "room", 45 }, { "lowcut", 80 }, { "highcut", 20000 } }),
            fp ("Bass: rock 8x10", "The fridge with a bass dynamic", { { "cab", 10 }, { "mic", 4 }, { "position", 30 }, { "distance", 15 }, { "room", 0 }, { "lowcut", 20 }, { "highcut", 20000 } }),
            fp ("Bass: modern slap", "4x10 with a horn, condenser", { { "cab", 11 }, { "mic", 3 }, { "position", 25 }, { "distance", 20 }, { "room", 5 }, { "lowcut", 20 }, { "highcut", 20000 } }),
            fp ("Bass: vintage", "The flip-top 1x15: round and soft", { { "cab", 12 }, { "mic", 2 }, { "position", 45 }, { "distance", 20 }, { "room", 8 }, { "lowcut", 20 }, { "highcut", 20000 } }),
            fp ("Bass: dub", "2x15s, everything below", { { "cab", 13 }, { "mic", 4 }, { "position", 60 }, { "distance", 25 }, { "room", 0 }, { "lowcut", 20 }, { "highcut", 4000 } }),
            fp ("Bass: driven", "Neo 2x12 and a 421: takes distortion without fizz", { { "cab", 14 }, { "mic", 1 }, { "position", 30 }, { "distance", 10 }, { "room", 0 }, { "lowcut", 30 }, { "highcut", 9000 } }),
        };
        m[NodeType::BassDrive] = {
            fp ("Driver: rock DI", "The Bass Driver's classic: drive at 11, presence up", { { "model", 0 }, { "voice", 0 }, { "drive", 5 }, { "bass", 6 }, { "treble", 5.5f }, { "presence", 6 }, { "blend", 10 } }),
            fp ("Driver: fat tube", "Rounder: less presence, more bass", { { "model", 0 }, { "voice", 0 }, { "drive", 3.5f }, { "bass", 7 }, { "treble", 4.5f }, { "presence", 3.5f }, { "blend", 20 } }),
            fp ("Grind: djent grind", "Bright and tight over a clean low end", { { "model", 1 }, { "voice", 1 }, { "drive", 6.5f }, { "tone", 7 }, { "blend", 40 } }),
            fp ("Grind: fat growl", "Grunt on Fat, less top", { { "model", 1 }, { "voice", 0 }, { "drive", 5 }, { "tone", 4.5f }, { "blend", 30 } }),
            fp ("Growl: modern metal", "Scooped mids, clanky top, half clean", { { "model", 2 }, { "voice", 1 }, { "drive", 6 }, { "bass", 6 }, { "mid", 4 }, { "midfreq", 500 }, { "treble", 7 }, { "blend", 45 } }),
            fp ("Growl: prog punch", "Mids forward at 1 kHz", { { "model", 2 }, { "voice", 0 }, { "drive", 4.5f }, { "bass", 5.5f }, { "mid", 6.5f }, { "midfreq", 1000 }, { "treble", 5.5f }, { "blend", 40 } }),
            fp ("Alpha: tight", "Punchy and defined", { { "model", 3 }, { "voice", 0 }, { "drive", 5.5f }, { "bass", 5.5f }, { "treble", 5.5f }, { "blend", 30 } }),
            fp ("Omega: brutal", "Raw, wide-open distortion", { { "model", 3 }, { "voice", 1 }, { "drive", 7 }, { "bass", 6 }, { "treble", 6 }, { "blend", 25 } }),
            fp ("Rock: clean and huge", "Gain low: the big warm clean", { { "model", 4 }, { "voice", 0 }, { "drive", 3 }, { "bass", 6 }, { "mid", 5.5f }, { "midfreq", 800 }, { "treble", 5 }, { "blend", 0 } }),
            fp ("Rock: dug in", "Gain up until it growls", { { "model", 4 }, { "voice", 0 }, { "drive", 7 }, { "bass", 5.5f }, { "mid", 6 }, { "midfreq", 800 }, { "treble", 5.5f }, { "blend", 0 } }),
            fp ("Rock: ultra low", "The scooped, sub-heavy switch", { { "model", 4 }, { "voice", 1 }, { "drive", 4 }, { "bass", 5.5f }, { "mid", 5 }, { "midfreq", 800 }, { "treble", 5 }, { "blend", 0 } }),
            fp ("Blend: slap (Color)", "Mid scoop in, a touch of gain", { { "model", 5 }, { "voice", 1 }, { "drive", 2.5f }, { "bass", 5.5f }, { "mid", 5 }, { "treble", 6 }, { "blend", 60 } }),
            fp ("Blend: pick grit", "Distortion channel blended half and half", { { "model", 5 }, { "voice", 0 }, { "drive", 6 }, { "bass", 5.5f }, { "mid", 5.5f }, { "treble", 5.5f }, { "blend", 45 } }),
            fp ("Fuzz: wall of fuzz", "Sustain up, bass boost in", { { "model", 6 }, { "voice", 1 }, { "drive", 7.5f }, { "tone", 4.5f }, { "blend", 0 } }),
            fp ("Fuzz: fuzz + dry", "Fuzz on top of your clean bass", { { "model", 6 }, { "voice", 2 }, { "drive", 6.5f }, { "tone", 5.5f }, { "blend", 0 } }),
            fp ("Buzz: punk buzz", "Gain up, highs up", { { "model", 7 }, { "drive", 7 }, { "bass", 6 }, { "treble", 6.5f }, { "blend", 30 } }),
            fp ("Round: warm DI", "Flat and round, no grit", { { "model", 8 }, { "voice", 0 }, { "drive", 3 }, { "bass", 5.5f }, { "mid", 5 }, { "midfreq", 500 }, { "treble", 5 }, { "blend", 0 } }),
            fp ("Round: drive on", "The saturated second gain stage", { { "model", 8 }, { "voice", 1 }, { "drive", 5.5f }, { "bass", 5.5f }, { "mid", 6 }, { "midfreq", 650 }, { "treble", 4.5f }, { "blend", 0 } }),
            fp ("Snarl: synth bass", "Brassy fuzz against a clean low end", { { "model", 9 }, { "voice", 0 }, { "drive", 7 }, { "tone", 6 }, { "blend", 40 } }),
        };
        m[NodeType::TubeAmp] = {
            fp ("Sparkling clean", "Blackface glass: bright on, lots of headroom", { { "model", tube ("Blackface") }, { "gain", 3.5f }, { "bright", 1 }, { "treble", 6.5f }, { "mid", 4 }, { "bass", 4.5f }, { "master", 6 } }),
            fp ("Tweed breakup", "Cranked Bassman: sag from the GZ34, hair when you dig in", { { "model", tube ("Tweed") }, { "gain", 7.5f }, { "treble", 6 }, { "mid", 6 }, { "bass", 3.5f }, { "master", 7 }, { "sag", 7 } }),
            fp ("Chime and jangle", "Top Boost, no feedback: open and glassy", { { "model", tube ("Chime") }, { "gain", 4.5f }, { "treble", 7 }, { "bass", 4 }, { "presence", 7 } }),
            fp ("Plexi roar", "Volume up, bass down: the power tubes doing the work", { { "model", tube ("Plexi") }, { "gain", 8.5f }, { "bass", 3 }, { "mid", 8 }, { "treble", 6.5f }, { "presence", 6 }, { "master", 8 } }),
            fp ("Brown sound", "Plexi with a boost, variac'd down a touch", { { "model", tube ("Plexi") }, { "gain", 9.5f }, { "boost", 8 }, { "bass", 2.5f }, { "mid", 7 }, { "treble", 6.5f }, { "presence", 7 }, { "master", 7 }, { "bplus", 92 } }),
            fp ("Eighties rock", "JCM800 with a tightening boost", { { "model", tube ("Brit 800") }, { "gain", 7.5f }, { "boost", 6 }, { "lowcut", 90 }, { "bass", 4 }, { "mid", 7 }, { "treble", 6.5f }, { "presence", 6 } }),
            fp ("Singing lead", "Smooth overdrive: sustain for days", { { "model", tube ("Smooth") }, { "gain", 7 }, { "mid", 7 }, { "treble", 5 }, { "presence", 4.5f } }),
            fp ("Modern metal", "Rectifier, tight and gated", { { "model", tube ("Rect") }, { "gain", 7.5f }, { "boost", 6 }, { "lowcut", 110 }, { "bass", 6 }, { "mid", 3.5f }, { "treble", 6.5f }, { "gate", 4 } }),
            fp ("Lead chug", "5150: palm-mute crunch, solo-ready", { { "model", tube ("5150") }, { "gain", 6.5f }, { "lowcut", 80 }, { "bass", 5 }, { "mid", 5.5f }, { "treble", 6 }, { "gate", 3 } }),
            fp ("Recto into a Plexi", "Swapped sections: a Rectifier preamp into the Plexi's EL34s", { { "model", tube ("Plexi") }, { "preamp", tube ("Recto Modern") }, { "gain", 6 }, { "bass", 5 }, { "mid", 5 }, { "treble", 6 }, { "master", 6 } }),
            fp ("Blackface preamp, 6550 power", "Fender sparkle with a huge, clean KT88 power section", { { "model", tube ("Blackface") }, { "poweramp", tube ("6550") }, { "gain", 4 }, { "master", 7 } }),
            fp ("Terror crunch", "Orange lunchbox: one tone knob, EL84 grind", { { "model", tube ("Terror") }, { "gain", 6.5f }, { "treble", 8 }, { "master", 8 } }),
            fp ("Mark solo", "IIC+ lead: the stack up front, scooped and searing", { { "model", tube ("Mark") }, { "gain", 7 }, { "bass", 2.5f }, { "mid", 3.5f }, { "treble", 7.5f }, { "eqlomid", -3 }, { "eqlow", 2 } }) };

        m[NodeType::Amp] = {
            fp ("Glass: glassy clean", "Bright on, mids scooped a touch: country, funk, jazz-pop", { { "model", amp ("Twin") }, { "voice", 1 }, { "gain", 4 }, { "treble", 6.5f }, { "mid", 4 }, { "bass", 4 } }),
            fp ("Glass: warm jazz", "Bright off, treble down, volume low", { { "model", amp ("Twin") }, { "voice", 0 }, { "gain", 3 }, { "treble", 3.5f }, { "mid", 6 }, { "bass", 6 } }),
            fp ("Warm: edge of breakup", "Clean when you play soft, hair when you dig in", { { "model", amp ("Deluxe") }, { "gain", 5.5f }, { "treble", 6 }, { "bass", 4 } }),
            fp ("Warm: cranked", "Volume on 8: Neil Young's little amp roar", { { "model", amp ("Deluxe") }, { "gain", 8 }, { "treble", 5.5f }, { "bass", 4 } }),
            fp ("Chime: chime", "Top Boost jangle: Rickenbackers, The Byrds", { { "model", amp ("AC30") }, { "voice", 0 }, { "gain", 4 }, { "treble", 7 }, { "bass", 4 }, { "presence", 2 } }),
            fp ("Chime: regal lead", "Cranked with a treble booster in front", { { "model", amp ("AC30") }, { "voice", 0 }, { "gain", 9 }, { "treble", 6 }, { "bass", 5 }, { "presence", 4 } }),
            fp ("Jazz: pristine", "Spotless and wide: add the chorus after it", { { "model", amp ("JC-120") }, { "voice", 1 }, { "gain", 4 }, { "treble", 6 }, { "mid", 5 }, { "bass", 5 } }),
            fp ("Smooth: clean", "Fat, sweet and touchy", { { "model", amp ("Overdrive Special") }, { "voice", 0 }, { "gain", 5 }, { "treble", 5 }, { "mid", 6 }, { "bass", 4 } }),
            fp ("Smooth: singing lead", "The overdrive channel: liquid, vocal sustain", { { "model", amp ("Overdrive Special") }, { "voice", 1 }, { "gain", 5 }, { "treble", 5 }, { "mid", 7 }, { "bass", 4 }, { "presence", 4 } }),
            fp ("Tweed: tweed blues", "Jumped, cranked and saggy", { { "model", amp ("Bassman") }, { "voice", 2 }, { "gain", 7 }, { "treble", 6 }, { "mid", 6 }, { "bass", 3 }, { "presence", 5 } }),
            fp ("Brit: classic rock", "Jumped channels, everything up", { { "model", amp ("Plexi") }, { "voice", 2 }, { "gain", 8 }, { "treble", 6 }, { "mid", 8 }, { "bass", 3 }, { "presence", 6 } }),
            fp ("Brit: brown sound", "Cranked, bass low, presence up (add a boost)", { { "model", amp ("Plexi") }, { "voice", 2 }, { "gain", 10 }, { "treble", 6.5f }, { "mid", 7 }, { "bass", 2.5f }, { "presence", 7 } }),
            fp ("Eighties: rock rhythm", "AC/DC to Guns N' Roses", { { "model", amp ("JCM800") }, { "voice", 0 }, { "gain", 6 }, { "master", 6 }, { "treble", 6 }, { "mid", 6 }, { "bass", 4 }, { "presence", 6 } }),
            fp ("Eighties: 80s metal", "Gain up, mids forward: put a Tube Screamer before it", { { "model", amp ("JCM800") }, { "voice", 0 }, { "gain", 9 }, { "master", 5 }, { "treble", 6.5f }, { "mid", 7 }, { "bass", 5 }, { "presence", 6.5f } }),
            fp ("Stadium: huge clean", "Loud and clear: Pink Floyd's cleans", { { "model", amp ("DR103") }, { "gain", 4 }, { "treble", 6 }, { "mid", 5 }, { "bass", 5 }, { "presence", 5 }, { "master", 6 } }),
            fp ("Thick: stoner", "Low-mid fuzz and weight", { { "model", amp ("Rockerverb") }, { "gain", 7.5f }, { "bass", 6.5f }, { "mid", 6.5f }, { "treble", 4.5f }, { "master", 5 } }),
            fp ("Modded: modern rock", "Tight and huge", { { "model", amp ("BE-100") }, { "voice", 2 }, { "gain", 6.5f }, { "bass", 5 }, { "mid", 6 }, { "treble", 6 }, { "presence", 5 } }),
            fp ("Lead: thrash rhythm", "V scoop, lead drive up", { { "model", amp ("Mark IIC+") }, { "voice", 1 }, { "gain", 7.5f }, { "treble", 7 }, { "bass", 3 }, { "mid", 4 }, { "presence", 5 } }),
            fp ("Lead: liquid lead", "Flat EQ, mids up: sustain for days", { { "model", amp ("Mark IIC+") }, { "voice", 0 }, { "gain", 8 }, { "treble", 6 }, { "bass", 3 }, { "mid", 7 }, { "presence", 4.5f } }),
            fp ("Heavy: nu-metal", "Modern mode, mids scooped, tons of sag", { { "model", amp ("Rectifier") }, { "voice", 2 }, { "gain", 7 }, { "bass", 6 }, { "mid", 3.5f }, { "treble", 6.5f }, { "sag", 7 } }),
            fp ("Saturated: 80s lead", "Smooth and vocal", { { "model", amp ("SLO") }, { "gain", 7 }, { "bass", 4 }, { "mid", 7 }, { "treble", 6 }, { "presence", 5 } }),
            fp ("Chug: metalcore", "Pre gain 6 and a Tube Screamer: tight chugs", { { "model", amp ("5150 /") }, { "gain", 6 }, { "bass", 6 }, { "mid", 5 }, { "treble", 6.5f }, { "depth", 6 }, { "presence", 6 } }),
            fp ("Modern: djent", "Tight, bright and articulate", { { "model", amp ("5150III") }, { "gain", 5.5f }, { "bass", 5 }, { "mid", 6 }, { "treble", 6.5f }, { "depth", 4 }, { "presence", 6 } }),
            fp ("Doom: doom", "Bass up, gain up, slow and heavy", { { "model", amp ("Uberschall") }, { "gain", 8 }, { "bass", 7 }, { "mid", 4 }, { "treble", 5.5f }, { "depth", 6 } }),
            fp ("Tight: modern metal", "Scooped and razor-tight", { { "model", amp ("Powerball") }, { "gain", 7 }, { "bass", 5.5f }, { "mid", 4 }, { "treble", 6.5f }, { "depth", 5 } }),
            fp ("Massive: thick lead", "Mids up, deep on", { { "model", amp ("VH4") }, { "gain", 7 }, { "bass", 5 }, { "mid", 7 }, { "treble", 6 }, { "depth", 6 } }),
            fp ("Studio: edge of breakup", "Fender stack, low gain, sag up", { { "voice", 1 }, { "gain", 4 }, { "bass", 4.5f }, { "mid", 5 }, { "treble", 6.5f }, { "sag", 7 }, { "tight", 1 } }),
            fp ("Studio: modern high gain", "Tight, Mesa stack, gain way up", { { "voice", 3 }, { "gain", 8.5f }, { "bass", 5 }, { "mid", 4.5f }, { "treble", 6.5f }, { "tight", 7 }, { "sag", 2 }, { "depth", 6 } }),
            fp ("Bass: rock", "The fridge's head, pushed", { { "model", amp ("SVT") }, { "voice", 0 }, { "gain", 6.5f }, { "bass", 6 }, { "mid", 6 }, { "treble", 5 } }),
            fp ("Bass: ultra low", "Scooped and subby", { { "model", amp ("SVT") }, { "voice", 1 }, { "gain", 5 }, { "bass", 6 }, { "mid", 5 }, { "treble", 5.5f } }),
            fp ("Bass: flip-top", "Warm, woody and round", { { "model", amp ("B-15") }, { "gain", 5 }, { "bass", 6.5f }, { "treble", 3.5f } }),
            fp ("Bass: punchy slap", "Contour in, presence up", { { "model", amp ("800RB") }, { "voice", 1 }, { "gain", 5 }, { "bass", 6.5f }, { "mid", 4 }, { "treble", 7 }, { "presence", 7 } }),
            fp ("Bass: grind", "Pushed until it growls", { { "model", amp ("AD200") }, { "gain", 7 }, { "bass", 6 }, { "mid", 6 }, { "treble", 5 } }),
        };
        m[NodeType::AcousticBody] = {
            fp ("Strummer's dreadnought", "Big, full rhythm acoustic", { { "body", 0 }, { "resonance", 65 }, { "top", 5.5f }, { "width", 45 }, { "mix", 100 } }),
            fp ("Jumbo boom", "Huge low end for sparse strumming", { { "body", 1 }, { "resonance", 75 }, { "top", 5 }, { "width", 50 }, { "mix", 100 } }),
            fp ("Fingerstyle OM", "Balanced and clear for picking", { { "body", 2 }, { "resonance", 55 }, { "top", 6 }, { "width", 35 }, { "mix", 100 } }),
            fp ("Parlour blues", "Small, boxy, mid-forward", { { "body", 3 }, { "resonance", 60 }, { "top", 4.5f }, { "width", 20 }, { "mix", 100 } }),
            fp ("Nylon string", "Soft classical warmth", { { "body", 4 }, { "resonance", 60 }, { "top", 3 }, { "width", 35 }, { "mix", 100 } }),
            fp ("12-string jangle", "Octave strings shimmering on top", { { "body", 5 }, { "resonance", 55 }, { "top", 7 }, { "width", 70 }, { "mix", 100 } }),
            fp ("Resonator slide", "Metallic, honky dobro", { { "body", 6 }, { "resonance", 70 }, { "top", 5 }, { "width", 20 }, { "mix", 100 } }),
            fp ("Electric + acoustic blend", "Half and half: an electric with acoustic sparkle", { { "body", 0 }, { "resonance", 50 }, { "top", 6 }, { "width", 60 }, { "mix", 50 } }),
        };
        m[NodeType::AcousticPre] = {
            fp ("Natural stage", "Gentle cut of the boom and quack", { { "lowcut", 70 }, { "bass", 0 }, { "mid", -3 }, { "midfreq", 800 }, { "treble", 1 }, { "presence", 1 }, { "notchdepth", 0 }, { "bodyimage", 30 }, { "comp", 2 } }),
            fp ("Feedback fighter", "Deep notch on the body boom, lows trimmed", { { "lowcut", 100 }, { "bass", -2 }, { "mid", -2 }, { "midfreq", 700 }, { "treble", 1 }, { "notch", 120 }, { "notchdepth", -18 }, { "bodyimage", 10 }, { "comp", 3 } }),
            fp ("Piezo tamer", "Smooths the harsh quack and adds the body back", { { "lowcut", 60 }, { "bass", 1 }, { "mid", -5 }, { "midfreq", 1300 }, { "treble", -1 }, { "presence", -2 }, { "bodyimage", 70 }, { "comp", 2 } }),
            fp ("Bright strummer", "Cuts through a band", { { "lowcut", 120 }, { "bass", -3 }, { "mid", -2 }, { "midfreq", 500 }, { "treble", 4 }, { "presence", 3 }, { "bodyimage", 20 }, { "comp", 5 } }),
            fp ("Studio fingerpicking", "Warm and even, lightly compressed", { { "lowcut", 50 }, { "bass", 1 }, { "mid", 0 }, { "treble", 2 }, { "presence", 1 }, { "bodyimage", 50 }, { "comp", 4 } }),
            fp ("Upright bass DI", "Round, woody, with the boom notched", { { "lowcut", 35 }, { "bass", 2 }, { "mid", -3 }, { "midfreq", 600 }, { "treble", -2 }, { "notch", 90 }, { "notchdepth", -8 }, { "bodyimage", 40 }, { "comp", 3 } }),
        };
        m[NodeType::VoiceStrip] = {
            fp ("Pop vocal", "Bright, compressed, upfront", { { "lowcut", 100 }, { "warmth", 3 }, { "comp", 6 }, { "deess", 5 }, { "body", -1 }, { "presence", 3 }, { "air", 5 }, { "gate", -70 } }),
            fp ("Warm ballad", "Tube warmth, gentle comp, body", { { "lowcut", 80 }, { "warmth", 6 }, { "comp", 4 }, { "deess", 3 }, { "body", 2 }, { "presence", 1 }, { "air", 3 }, { "gate", -90 } }),
            fp ("Rock vocal", "Squashed and edgy, sits on loud guitars", { { "lowcut", 120 }, { "warmth", 5 }, { "comp", 8 }, { "deess", 4 }, { "body", -2 }, { "presence", 5 }, { "air", 3 }, { "gate", -60 } }),
            fp ("Spoken word / podcast", "Clear and even, room gated", { { "lowcut", 90 }, { "warmth", 2 }, { "comp", 6 }, { "deess", 5 }, { "body", 1 }, { "presence", 2 }, { "air", 2 }, { "gate", -55 } }),
            fp ("Live stage mic", "Low cut high, feedback-safe, compressed", { { "lowcut", 150 }, { "warmth", 2 }, { "comp", 6 }, { "deess", 4 }, { "body", -3 }, { "presence", 3 }, { "air", 1 }, { "gate", -50 } }),
            fp ("Vintage radio", "Dark, saturated, narrow", { { "lowcut", 300 }, { "warmth", 10 }, { "comp", 7 }, { "deess", 0 }, { "body", -6 }, { "presence", 6 }, { "air", -12 }, { "gate", -90 } }),
            fp ("Breathy & airy", "Silky top, light comp", { { "lowcut", 90 }, { "warmth", 4 }, { "comp", 3 }, { "deess", 6 }, { "body", 0 }, { "presence", 1 }, { "air", 8 }, { "gate", -90 } }),
        };
        m[NodeType::DeEsser] = {
            fp ("Gentle", "Just the sharpest 's'", { { "threshold", -26 }, { "freq", 7000 }, { "range", -6 }, { "mode", 0 } }),
            fp ("Standard", "Most voices", { { "threshold", -32 }, { "freq", 6500 }, { "range", -10 }, { "mode", 0 } }),
            fp ("Male voice", "Lower sibilance", { { "threshold", -32 }, { "freq", 5000 }, { "range", -10 }, { "mode", 0 } }),
            fp ("Female voice", "Higher sibilance", { { "threshold", -32 }, { "freq", 8000 }, { "range", -10 }, { "mode", 0 } }),
            fp ("Heavy", "Strong reduction for harsh mics", { { "threshold", -40 }, { "freq", 6500 }, { "range", -18 }, { "mode", 0 } }),
            fp ("Wideband", "Ducks the whole voice on an 's'", { { "threshold", -30 }, { "freq", 6500 }, { "range", -6 }, { "mode", 1 } }),
            fp ("Acoustic string squeak", "Takes the edge off fret squeaks and pick click", { { "threshold", -34 }, { "freq", 4500 }, { "range", -8 }, { "mode", 0 } }),
        };
        m[NodeType::PitchCorrect] = {
            fp ("Natural touch-up", "Slow and humanised: nobody will know", { { "scale", 0 }, { "speed", 120 }, { "humanize", 60 }, { "mix", 100 } }),
            fp ("Modern pop", "Tight but still human", { { "scale", 1 }, { "speed", 35 }, { "humanize", 30 }, { "mix", 100 } }),
            fp ("Hard tune (robot)", "Instant snap: the T-Pain / Cher effect", { { "scale", 1 }, { "speed", 0 }, { "humanize", 0 }, { "mix", 100 } }),
            fp ("Minor key snap", "Fast, in a minor key", { { "scale", 2 }, { "speed", 10 }, { "humanize", 10 }, { "mix", 100 } }),
            fp ("Chromatic safety net", "Every note allowed, gentle pull to centre", { { "scale", 0 }, { "speed", 80 }, { "humanize", 50 }, { "mix", 100 } }),
            fp ("Octave down monster", "Corrected and an octave lower", { { "scale", 0 }, { "speed", 20 }, { "humanize", 0 }, { "transpose", -12 }, { "mix", 100 } }),
        };
        m[NodeType::Harmonizer] = {
            fp ("Third above", "The classic harmony part", { { "scale", 1 }, { "voice1", 1 }, { "voice2", 0 }, { "level1", 60 }, { "spread", 40 } }),
            fp ("Thirds and fifths", "A full three-part chord", { { "scale", 1 }, { "voice1", 1 }, { "voice2", 3 }, { "level1", 55 }, { "level2", 45 }, { "spread", 80 } }),
            fp ("Third below", "Warm low harmony", { { "scale", 1 }, { "voice1", 6 }, { "voice2", 0 }, { "level1", 60 }, { "spread", 30 } }),
            fp ("Octaves", "Above and below: huge unison", { { "scale", 0 }, { "voice1", 5 }, { "voice2", 10 }, { "level1", 45 }, { "level2", 50 }, { "spread", 70 } }),
            fp ("Guitar twin leads", "Thin Lizzy / Iron Maiden thirds (minor key)", { { "scale", 2 }, { "voice1", 1 }, { "voice2", 0 }, { "level1", 80 }, { "spread", 90 }, { "glide", 10 } }),
            fp ("Sixths", "Sweet, country-ish", { { "scale", 1 }, { "voice1", 4 }, { "voice2", 0 }, { "level1", 55 }, { "spread", 50 } }),
            fp ("Choir", "Fourth and sixth, wide and soft", { { "scale", 1 }, { "voice1", 2 }, { "voice2", 4 }, { "level1", 40 }, { "level2", 40 }, { "spread", 100 }, { "glide", 60 } }),
        };
        m[NodeType::Ir] = {
            fp ("Mix-ready", "80 Hz - 7.5 kHz: the standard cab cleanup", { { "lowcut", 80 }, { "highcut", 7500 }, { "mix", 100 }, { "level", 0 } }),
            fp ("Tight metal", "Low cut higher, fizz cut", { { "lowcut", 110 }, { "highcut", 6500 }, { "mix", 100 }, { "level", 0 } }),
            fp ("Full range", "No filtering", { { "lowcut", 20 }, { "highcut", 20000 }, { "mix", 100 }, { "level", 0 } }),
            fp ("Dark & warm", "Rolled-off top", { { "lowcut", 70 }, { "highcut", 5000 }, { "mix", 100 }, { "level", 0 } }),
            fp ("Bright clean", "Open top end for cleans", { { "lowcut", 90 }, { "highcut", 11000 }, { "mix", 100 }, { "level", 0 } }),
        };
        m[NodeType::Nam] = {
            fp ("Flat (as captured)", "Tone stack at noon, gain as captured", { { "gain", 5 }, { "bass", 5 }, { "mid", 5 }, { "treble", 5 }, { "presence", 5 } }),
            fp ("Scooped", "Metal V: mids down", { { "bass", 6.5f }, { "mid", 3 }, { "treble", 6.5f }, { "presence", 6 } }),
            fp ("Mid-forward lead", "Cuts through the band", { { "gain", 6 }, { "bass", 4.5f }, { "mid", 7 }, { "treble", 5.5f }, { "presence", 5.5f } }),
            fp ("Tight rhythm", "Less bass, a little more gain", { { "gain", 6 }, { "bass", 3.5f }, { "mid", 5.5f }, { "treble", 6 }, { "presence", 6 } }),
            fp ("Warm", "Smoother top end", { { "bass", 6 }, { "mid", 5.5f }, { "treble", 3.5f }, { "presence", 3.5f } }),
            fp ("Bright", "More sparkle and bite", { { "bass", 4.5f }, { "mid", 5 }, { "treble", 7 }, { "presence", 7 } }),
            fp ("Cleaner", "Gain down for a cleaner take on the capture", { { "gain", 3 }, { "bass", 5 }, { "mid", 5 }, { "treble", 5.5f }, { "presence", 5 } }),
            fp ("Hotter", "Gain up for more saturation", { { "gain", 7.5f }, { "bass", 4.5f }, { "mid", 5.5f }, { "treble", 5 }, { "presence", 5 } }),
        };
        return m;
    }
}

namespace
{
    /** Every effect preset named "[Model]: [Name]": what it is (its model, or the reverb's type, the delay's mode
        ...) then what it's for, with the model's words taken out of the name ("Plate: Lead", not "Plate: Lead plate"). */
    std::map<NodeType, std::vector<FactoryPreset>> named (std::map<NodeType, std::vector<FactoryPreset>> m)
    {
        static const std::set<NodeType> skip { NodeType::Amp, NodeType::TubeAmp, NodeType::Cab, NodeType::Nam, NodeType::Ir, NodeType::Synth,
                                               NodeType::Sampler, NodeType::Send, NodeType::Return, NodeType::Gain, NodeType::Tuner, NodeType::Analyzer };
        for (auto& [t, list] : m)
        {
            if (skip.count (t) > 0) continue;
            auto node = Engine::makeNode (t);
            auto* b = dynamic_cast<Block*> (node.get());
            if (b == nullptr) continue;
            for (auto& p : list)
            {
                auto label = b->modelLabel (&p.values);
                if (label.isEmpty()) continue;
                auto name = p.name;
                // the model's own words out of the name (whole words), and "Bass: slap" -> "Bass - slap"
                for (auto& w : juce::StringArray::fromTokens (label, " /", ""))
                {
                    if (w.length() < 3) continue;
                    auto words = juce::StringArray::fromTokens (name, " ", "");
                    if (words.size() <= 1) continue;
                    words.removeString (w, true);
                    name = words.joinIntoString (" ");
                }
                name = name.replace (": ", " - ").trim().trimCharactersAtStart ("-:( ").trim();
                if (name.isEmpty() || name.equalsIgnoreCase (label)) name = "Classic";
                name = name.substring (0, 1).toUpperCase() + name.substring (1);
                p.name = label + ": " + name;
            }
        }
        return m;
    }
}

/** The delay's presets keep the song's time (the very short ones, which are a colour and not a rhythm, stay in ms). */
static std::map<NodeType, std::vector<FactoryPreset>> inTime (std::map<NodeType, std::vector<FactoryPreset>> m)
{
    for (auto& p : m[NodeType::Delay])
        for (size_t i = 0; i < p.values.size(); ++i)
            if (p.values[i].first == "time")
            {
                const float ms = p.values[i].second;
                if (ms < 140.0f) p.values.push_back ({ "sync", 1.0f }); else p.values.push_back ({ "note", (float) nearestEchoNote (ms) });
                break;
            }
    return m;
}

const std::vector<FactoryPreset>& factoryPresets (NodeType t)
{
    static const auto all = named (inTime (build()));
    static const std::vector<FactoryPreset> none;
    const auto it = all.find (t);
    return it != all.end() ? it->second : none;
}

} // namespace rig
