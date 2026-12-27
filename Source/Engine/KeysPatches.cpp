#include "Engine.h"
#include "PatchKit.h"

// Synsmith's starting points: the rig with a Synth or Sampler (or layers of them on a split) at
// the front instead of an amp. Every patch is built from the blocks themselves, so the dice,
// scenes, modulation and presets all work on them as they do on a guitar rig.
namespace rig
{
namespace
{
struct KeysPatch { const char* name; const char* category; std::function<std::unique_ptr<Chain> (Engine&)> build; };

void setP (Block& b, const char* id, float v)
{
    const int i = b.indexOf (id);
    if (i >= 0) b.set (i, v);
}

void setChoice (Block& b, const char* id, const juce::String& name)
{
    const int i = b.indexOf (id);
    if (i < 0) return;
    const auto names = b.getChoiceNames (i);
    if (const int k = names.indexOf (name); k >= 0) b.set (i, (float) k);
}

template <typename T> T& add (Chain& c, Engine& e, NodeType t)
{
    c.nodes.push_back (e.createNode (t));
    return *dynamic_cast<T*> (c.nodes.back().get());
}

Block& fx (Chain& c, Engine& e, NodeType t) { return add<Block> (c, e, t); }

void reverb (Chain& c, Engine& e, const char* type, float decay, float mix, float shimmer = 0.0f)
{
    auto& r = fx (c, e, NodeType::Reverb);
    setChoice (r, "type", type);
    setP (r, "decay", decay);
    setP (r, "mix", mix);
    setP (r, "shimmer", shimmer);
}

void delay (Chain& c, Engine& e, const char* mode, float ms, float fb, float mix)
{
    auto& d = fx (c, e, NodeType::Delay);
    setChoice (d, "mode", mode);
    setP (d, "time", ms);
    setP (d, "feedback", fb);
    setP (d, "mix", mix);
}

/** A split whose paths are layers, all playing every note. */
[[maybe_unused]] Split& layers (Chain& c, int paths)
{
    auto s = std::make_unique<Split>();
    for (int i = 0; i < paths; ++i) s->branches.push_back (std::make_unique<Split::Branch>());
    s->setMode (SplitMode::Parallel);
    for (auto& b : s->branches) b->level = 0.8f;
    auto& ref = *s;
    c.nodes.push_back (std::move (s));
    return ref;
}

//==============================================================================
// The library (v0.28): the legacy patches above keep their numbers; the rest are recipes, written by
// Tools/keys/keysgen.py into KeysLibrary.inc, read here.
struct KeysMeta { const char* id; const char* name; const char* category; const char* description; const char* oscA; const char* oscB; const char* config; const char* tags; };
struct KeysRecipe { const char* name; const char* oscA; const char* oscB; const char* params; const char* fx; const char* mods; };
#include "KeysLibrary.inc"
struct KeysTrim { const char* name; float db; };
#include "KeysTrims.inc"

constexpr int numMeta = (int) std::size (keysMeta);
constexpr int numRecipes = (int) std::size (keysRecipes);

bool isNumber (const juce::String& v)
{
    return v.isNotEmpty() && v.containsOnly ("0123456789.-") && v != "-" && v != ".";
}

/** A choice by name: exact, then ignoring case, then the first that starts with or contains it ("RAT" -> "RAT 2"). */
int findChoice (const juce::StringArray& names, const juce::String& want)
{
    if (const int k = names.indexOf (want); k >= 0) return k;
    if (const int k = names.indexOf (want, true); k >= 0) return k;
    for (int k = 0; k < names.size(); ++k) if (names[k].startsWithIgnoreCase (want)) return k;
    for (int k = 0; k < names.size(); ++k) if (names[k].containsIgnoreCase (want)) return k;
    return -1;
}

/** "id=value" on a block: a number, or a choice by name. */
bool applyValue (Block& b, const juce::String& id, const juce::String& value, juce::StringArray* problems, const juce::String& where)
{
    const int i = b.indexOf (id);
    if (i < 0) { if (problems != nullptr) problems->add (where + ": no knob '" + id + "'"); return false; }
    if (isNumber (value)) { b.set (i, value.getFloatValue()); return true; }
    const int k = findChoice (b.getChoiceNames (i), value);
    if (k < 0) { if (problems != nullptr) problems->add (where + ": '" + id + "' has no '" + value + "'"); return false; }
    b.set (i, (float) k);
    if (b.getModelParam() == i || id == "model") { b.onChoiceChanged (i); if (b.hasModels()) b.applyModelStock(); }
    return true;
}

std::vector<std::pair<juce::String, juce::String>> pairs (const juce::String& list, const char* sep)
{
    std::vector<std::pair<juce::String, juce::String>> out;
    for (auto& item : juce::StringArray::fromTokens (list, sep, ""))
        if (item.contains ("=")) out.push_back ({ item.upToFirstOccurrenceOf ("=", false, false).trim(), item.fromFirstOccurrenceOf ("=", false, false).trim() });
    return out;
}

void loadSource (SynthBlock& s, const juce::String& src, int osc, juce::StringArray* problems, const juce::String& where)
{
    if (src.isEmpty()) return;
    const auto kind = src.upToFirstOccurrenceOf (":", false, false), ref = src.fromFirstOccurrenceOf (":", false, false);
    bool ok = true;
    if (kind == "table") ok = s.loadBankTable (ref, osc);
    else if (kind == "sample") ok = s.loadBankSample (ref, osc);
    // factory tables and samples are choices: set with the rest of the knobs ("atable", "asrc")
    if (! ok && problems != nullptr) problems->add (where + ": couldn't load " + src);
}

void addFxUnits (Chain& c, Engine& e, const juce::String& list, juce::StringArray* problems, const juce::String& where)
{
    for (auto& unit : juce::StringArray::fromTokens (list, "|", ""))
    {
        const auto kind = unit.upToFirstOccurrenceOf (":", false, false).trim();
        const auto type = nodeTypeFromString (kind);
        if (nodeTypeToString (type) != kind) { if (problems != nullptr) problems->add (where + ": no effect '" + kind + "'"); continue; }
        auto& b = fx (c, e, type);
        auto kv = pairs (unit.fromFirstOccurrenceOf (":", false, false), ",");
        // a model first: its stock settings, then the recipe's on top
        for (auto& [id, v] : kv) if (id == "model") applyValue (b, id, v, problems, where + " > " + kind);
        for (auto& [id, v] : kv) if (id != "model") applyValue (b, id, v, problems, where + " > " + kind);
    }
}

/** A patch of layers (oscA "layers"): params holds the layers, split by '#', each "src=<Classic | Sampler | an
    engine's name>;lvl=<path %>;<knobs>" and, after '~', that layer's own effects (as the fx field). A Classic
    layer loads bank sources with osca= / oscb= ("table:Synth/Distorted", "sample:Designed/Anvil"). The fx field
    is the master chain, after the layers. */
std::unique_ptr<Chain> buildLayered (Engine& e, const KeysRecipe& r, juce::StringArray* problems)
{
    auto c = std::make_unique<Chain>();
    const juce::String where (r.name);
    const auto specs = juce::StringArray::fromTokens (r.params, "#", "");
    auto split = std::make_unique<Split>();
    split->setMode (SplitMode::Parallel);
    for (int li = 0; li < specs.size(); ++li)
    {
        const auto at = where + " > layer " + juce::String (li + 1);
        auto params = pairs (specs[li].upToFirstOccurrenceOf ("~", false, false), ";");
        juce::String src = "Virtual Analog";
        float lvl = 80.0f;
        for (auto& [id, v] : params) { if (id == "src") src = v; else if (id == "lvl") lvl = v.getFloatValue(); }
        auto branch = std::make_unique<Split::Branch>();
        branch->chain = std::make_unique<Chain>();
        branch->level = juce::jlimit (0.0f, 1.0f, lvl * 0.01f);
        auto& chain = *branch->chain;
        if (src == "Classic")
        {
            auto& sy = add<SynthBlock> (chain, e, NodeType::Synth);
            for (auto& [id, v] : params) if (id == "atype" || id == "btype") applyValue (sy, id, v, problems, at);
            for (auto& [id, v] : params) if (id == "osca") loadSource (sy, v, 0, problems, at); else if (id == "oscb") loadSource (sy, v, 1, problems, at);
            for (auto& [id, v] : params)
                if (id != "src" && id != "lvl" && id != "atype" && id != "btype" && id != "osca" && id != "oscb") applyValue (sy, id, v, problems, at);
        }
        else
        {
            const bool sampler = src == "Sampler";
            auto& b = add<Block> (chain, e, sampler ? NodeType::Sampler : NodeType::Engine);
            if (! sampler)
            {
                const int ei = b.indexOf ("engine");
                const int k = findChoice (b.getChoiceNames (ei), src);
                if (k < 0 && problems != nullptr) problems->add (at + ": no engine '" + src + "'");
                b.set (ei, (float) juce::jmax (0, k));
                b.onChoiceChanged (ei);
            }
            for (auto& [id, v] : params) if (id != "src" && id != "lvl") applyValue (b, id, v, problems, at);
        }
        addFxUnits (chain, e, specs[li].fromFirstOccurrenceOf ("~", false, false), problems, at);
        split->branches.push_back (std::move (branch));
    }
    c->nodes.push_back (std::move (split));
    addFxUnits (*c, e, r.fx, problems, where);
    return c;
}

std::unique_ptr<Chain> buildRecipe (Engine& e, const KeysRecipe& r, juce::StringArray* problems)
{
    if (juce::String (r.oscA) == "layers") return buildLayered (e, r, problems);
    auto c = std::make_unique<Chain>();
    auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
    const juce::String where (r.name);
    auto params = pairs (r.params, ";");
    // the oscillators' kinds first (a sample loads into a sample oscillator), then the sources, then the rest
    for (auto& [id, v] : params) if (id == "atype" || id == "btype") applyValue (s, id, v, problems, where);
    loadSource (s, r.oscA, 0, problems, where);
    loadSource (s, r.oscB, 1, problems, where);
    for (auto& [id, v] : params) if (id != "atype" && id != "btype") applyValue (s, id, v, problems, where);
    addFxUnits (*c, e, r.fx, problems, where);
    return c;
}

const std::vector<KeysPatch>& patches()
{
    static const std::vector<KeysPatch> list {
        { "Piano", "Keys", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Keys/Upright Piano", 0);
              setChoice (s, "asmode", "Gate"); setP (s, "auni", 1.0f); setChoice (s, "ftype", "Off");
              setP (s, "sustain", 0.0f); setP (s, "decay", 4500.0f); setP (s, "release", 420.0f); setP (s, "velocity", 75.0f);
              reverb (*c, e, "Room", 1.3f, 14.0f);
              return c;
          } },
        { "Electric Piano", "Keys", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atable", "FM Bell"); setP (s, "apos", 10.0f); setP (s, "auni", 1.0f); setP (s, "posenv", 22.0f);
              setP (s, "matk", 1.0f); setP (s, "mdec", 600.0f); setP (s, "msus", 0.0f);
              setChoice (s, "ftype", "Off");
              setP (s, "attack", 2.0f); setP (s, "decay", 3200.0f); setP (s, "sustain", 15.0f); setP (s, "release", 380.0f); setP (s, "velocity", 80.0f);
              auto& t = fx (*c, e, NodeType::Tremolo);
              setP (t, "rate", 4.5f); setP (t, "depth", 35.0f); setP (t, "stereo", 1.0f);
              reverb (*c, e, "Plate", 1.6f, 16.0f);
              return c;
          } },
        { "Organ", "Keys", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atable", "Organ"); setP (s, "apos", 65.0f); setP (s, "auni", 1.0f);
              setChoice (s, "ftype", "Off"); setP (s, "velocity", 0.0f);
              setP (s, "attack", 3.0f); setP (s, "sustain", 100.0f); setP (s, "release", 60.0f);
              fx (*c, e, NodeType::Rotary);
              reverb (*c, e, "Room", 1.1f, 12.0f);
              return c;
          } },
        { "Strings", "Pad", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atable", "Basic Shapes"); setP (s, "apos", 66.0f); setP (s, "auni", 6.0f); setP (s, "adet", 24.0f);
              setChoice (s, "btable", "Basic Shapes"); setP (s, "bpos", 66.0f); setP (s, "blvl", 28.0f); setP (s, "bsemi", 12.0f); setP (s, "buni", 3.0f);
              setChoice (s, "ftype", "LP 12"); setP (s, "cutoff", 3200.0f); setP (s, "res", 8.0f); setP (s, "fenv", 10.0f);
              setP (s, "attack", 380.0f); setP (s, "decay", 1500.0f); setP (s, "sustain", 90.0f); setP (s, "release", 950.0f);
              fx (*c, e, NodeType::Chorus);
              reverb (*c, e, "Hall", 3.2f, 30.0f);
              return c;
          } },
        { "Bass", "Bass", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atable", "Basic Shapes"); setP (s, "apos", 55.0f); setP (s, "auni", 1.0f); setP (s, "asemi", -12.0f);
              setP (s, "sub", 60.0f);
              setP (s, "cutoff", 650.0f); setP (s, "res", 22.0f); setP (s, "fenv", 35.0f); setP (s, "mdec", 260.0f); setP (s, "msus", 10.0f); setP (s, "keytrack", 30.0f);
              setP (s, "attack", 2.0f); setP (s, "decay", 500.0f); setP (s, "sustain", 85.0f); setP (s, "release", 90.0f);
              setChoice (s, "vmode", "Mono"); setP (s, "glide", 0.0f);
              return c;
          } },
        // scoring: big, dark and driven (the hybrid-cinematic palette), built on the banks' Scoring and Textures sounds
        { "Industrial Pulse", "Scoring", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Scoring/Dark Pulse", 0); setP (s, "auni", 1.0f);
              s.loadBankSample ("Scoring/Industrial Bass", 1); setP (s, "blvl", 45.0f); setP (s, "buni", 1.0f);
              setChoice (s, "ftype", "LP 24"); setP (s, "cutoff", 2400.0f); setP (s, "res", 22.0f); setP (s, "fenv", 30.0f); setP (s, "mdec", 220.0f); setP (s, "msus", 0.0f);
              setP (s, "attack", 2.0f); setP (s, "sustain", 90.0f); setP (s, "release", 140.0f);
              auto& m = fx (*c, e, NodeType::Motion); setChoice (m, "pattern", "Pulse 16ths"); setChoice (m, "rate", "1/16"); setP (m, "filter", 55.0f); setP (m, "pan", 25.0f);
              auto& pu = fx (*c, e, NodeType::Punish); setP (pu, "amount", 45.0f); setP (pu, "drive", 50.0f);
              reverb (*c, e, "Room", 1.4f, 14.0f);
              return c;
          } },
        { "Brass Blast", "Scoring", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Scoring/Brass Blast", 0); setP (s, "auni", 1.0f);
              s.loadBankSample ("Brass/Trombone Growl", 1); setP (s, "blvl", 70.0f); setP (s, "buni", 1.0f);
              setChoice (s, "ftype", "Off");
              setP (s, "attack", 4.0f); setP (s, "sustain", 85.0f); setP (s, "release", 420.0f);
              auto& pu = fx (*c, e, NodeType::Punish); setP (pu, "amount", 40.0f); setP (pu, "drive", 45.0f); setP (pu, "tone", 55.0f);
              reverb (*c, e, "Hall", 3.4f, 24.0f);
              return c;
          } },
        { "Frozen Strings", "Scoring", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Textures/Frozen Cellos", 0); setP (s, "auni", 1.0f);
              s.loadBankSample ("Textures/Low Strings Drone", 1); setP (s, "blvl", 40.0f); setP (s, "buni", 1.0f);
              setChoice (s, "ftype", "LP 12"); setP (s, "cutoff", 5200.0f);
              setP (s, "attack", 900.0f); setP (s, "sustain", 100.0f); setP (s, "release", 2400.0f);
              reverb (*c, e, "Hall", 5.0f, 34.0f);
              return c;
          } },
        { "Gong Cloud", "Scoring", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Textures/Gong Cloud", 0); setP (s, "auni", 1.0f);
              s.loadBankSample ("Textures/Cymbal Wash", 1); setP (s, "blvl", 35.0f); setP (s, "buni", 1.0f);
              setChoice (s, "ftype", "Off"); setP (s, "level", 0.0f);
              setP (s, "attack", 600.0f); setP (s, "sustain", 100.0f); setP (s, "release", 3000.0f);
              auto& m = fx (*c, e, NodeType::Motion); setChoice (m, "pattern", "Swell"); setChoice (m, "rate", "1/8"); setP (m, "depth", 60.0f); setP (m, "filter", 40.0f); setP (m, "smooth", 80.0f);
              reverb (*c, e, "Hall", 6.0f, 36.0f);
              return c;
          } },
        { "Reese Menace", "Scoring", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Scoring/Reese Growl", 0); setP (s, "auni", 1.0f);
              setChoice (s, "ftype", "LP 24"); setP (s, "cutoff", 1500.0f); setP (s, "res", 30.0f); setP (s, "fenv", 25.0f);
              setP (s, "attack", 8.0f); setP (s, "sustain", 100.0f); setP (s, "release", 300.0f);
              setChoice (s, "vmode", "Mono"); setP (s, "glide", 40.0f); setP (s, "level", 0.0f);
              fx (*c, e, NodeType::Distortion);
              auto& pu = fx (*c, e, NodeType::Punish); setP (pu, "amount", 55.0f); setP (pu, "drive", 60.0f); setP (pu, "tone", 35.0f); setP (pu, "out", 6.0f);
              return c;
          } },
        { "Tension Gate", "Scoring", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Scoring/Tension Pad", 0); setP (s, "auni", 1.0f);
              setChoice (s, "ftype", "LP 12"); setP (s, "cutoff", 4200.0f);
              setP (s, "attack", 250.0f); setP (s, "sustain", 100.0f); setP (s, "release", 1200.0f);
              auto& m = fx (*c, e, NodeType::Motion); setChoice (m, "pattern", "Trance Gate"); setChoice (m, "rate", "1/16"); setP (m, "depth", 85.0f); setP (m, "filter", 35.0f); setP (m, "pan", 40.0f);
              delay (*c, e, "Ping-Pong", 375.0f, 30.0f, 18.0f);
              reverb (*c, e, "Hall", 3.0f, 22.0f);
              return c;
          } },
        { "Dark Voices", "Scoring", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Scoring/Dark Voices", 0); setP (s, "auni", 1.0f);
              s.loadBankSample ("Textures/Organ Smear", 1); setP (s, "blvl", 30.0f); setP (s, "buni", 1.0f);
              setChoice (s, "ftype", "Off");
              setP (s, "attack", 700.0f); setP (s, "sustain", 100.0f); setP (s, "release", 2000.0f);
              reverb (*c, e, "Hall", 5.5f, 34.0f);
              return c;
          } },
        { "Metal Ostinato", "Scoring", [] (Engine& e)
          {
              // a metal hit over ringing bells, pulsed by Motion into a gallop
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Scoring/Metal Pluck", 0); setP (s, "auni", 1.0f);
              s.loadBankSample ("Textures/Glass Bells", 1); setP (s, "blvl", 60.0f); setP (s, "buni", 1.0f); setP (s, "bsemi", -12.0f);
              setChoice (s, "ftype", "Off");
              setP (s, "attack", 1.0f); setP (s, "decay", 1200.0f); setP (s, "sustain", 70.0f); setP (s, "release", 700.0f);
              auto& m = fx (*c, e, NodeType::Motion); setChoice (m, "pattern", "Gallop"); setChoice (m, "rate", "1/16"); setP (m, "depth", 70.0f); setP (m, "pan", 50.0f);
              delay (*c, e, "Ping-Pong", 250.0f, 35.0f, 22.0f);
              reverb (*c, e, "Hall", 2.6f, 20.0f);
              return c;
          } },
        { "Sub Impact", "Scoring", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Scoring/Sub Boom", 0); setP (s, "auni", 1.0f); setChoice (s, "asmode", "One-shot");
              s.loadBankSample ("Percussion/Big Drum", 1); setP (s, "blvl", 60.0f); setP (s, "buni", 1.0f);
              setChoice (s, "ftype", "Off");
              setP (s, "attack", 1.0f); setP (s, "sustain", 100.0f); setP (s, "release", 1500.0f);
              auto& pu = fx (*c, e, NodeType::Punish); setP (pu, "amount", 50.0f);
              reverb (*c, e, "Hall", 4.0f, 24.0f);
              return c;
          } },
        { "Organ of Doom", "Scoring", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Keys/Organ", 0); setP (s, "auni", 1.0f);
              s.loadBankSample ("Keys/Organ Pedal", 1); setP (s, "blvl", 55.0f); setP (s, "buni", 1.0f); setP (s, "bsemi", -12.0f);
              setChoice (s, "ftype", "Off");
              setP (s, "attack", 30.0f); setP (s, "sustain", 100.0f); setP (s, "release", 1500.0f);
              reverb (*c, e, "Hall", 6.0f, 32.0f);
              return c;
          } },
        { "Init Synth", "Synth", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              add<SynthBlock> (*c, e, NodeType::Synth);
              reverb (*c, e, "Room", 1.2f, 12.0f);
              return c;
          } },
        { "Lead", "Lead", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atable", "Basic Shapes"); setP (s, "apos", 66.0f); setP (s, "auni", 7.0f); setP (s, "adet", 34.0f);
              setChoice (s, "btable", "Sync"); setP (s, "bpos", 35.0f); setP (s, "blvl", 35.0f); setP (s, "bsemi", 12.0f);
              setP (s, "cutoff", 5200.0f); setP (s, "res", 18.0f); setP (s, "fenv", 25.0f);
              setP (s, "attack", 3.0f); setP (s, "sustain", 85.0f); setP (s, "release", 260.0f);
              setChoice (s, "vmode", "Legato"); setP (s, "glide", 45.0f);
              delay (*c, e, "Ping-Pong", 375.0f, 32.0f, 22.0f);
              reverb (*c, e, "Plate", 1.8f, 18.0f);
              return c;
          } },
        { "Pad", "Pad", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atable", "Harmonics"); setP (s, "apos", 35.0f); setP (s, "auni", 4.0f); setP (s, "adet", 18.0f);
              setChoice (s, "btable", "Formant"); setP (s, "bpos", 20.0f); setP (s, "blvl", 45.0f); setP (s, "bsemi", 0.0f); setP (s, "bfine", 7.0f);
              setP (s, "posenv", 45.0f); setP (s, "matk", 1800.0f); setP (s, "mdec", 3000.0f); setP (s, "msus", 60.0f);
              setP (s, "cutoff", 1800.0f); setP (s, "res", 12.0f); setP (s, "fenv", 30.0f);
              setP (s, "attack", 900.0f); setP (s, "decay", 2000.0f); setP (s, "sustain", 90.0f); setP (s, "release", 1800.0f);
              fx (*c, e, NodeType::Chorus);
              reverb (*c, e, "Hall", 5.5f, 38.0f);
              return c;
          } },
        { "Glass Grains", "Texture", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atype", "Sample"); setChoice (s, "asrc", "Glass Pad"); setP (s, "auni", 2.0f); setP (s, "adet", 8.0f);
              setP (s, "agran", 1.0f); setP (s, "agpos", 30.0f); setP (s, "agsize", 140.0f); setP (s, "agdens", 6.0f);
              setP (s, "agposrand", 35.0f); setP (s, "agspread", 90.0f); setChoice (s, "ftype", "Off");
              setP (s, "attack", 600.0f); setP (s, "release", 2200.0f);
              delay (*c, e, "Ping-Pong", 500.0f, 45.0f, 25.0f);
              reverb (*c, e, "Shimmer", 7.0f, 40.0f, 35.0f);
              return c;
          } },
        { "Layered Keys", "Keys", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              // oscillator A a sample, B a wavetable: two layers in one engine
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atype", "Sample"); setChoice (s, "asrc", "Felt Keys"); setChoice (s, "asmode", "Gate"); setP (s, "auni", 1.0f);
              setChoice (s, "btable", "Basic Shapes"); setP (s, "bpos", 8.0f); setP (s, "buni", 2.0f); setP (s, "bdet", 10.0f); setP (s, "blvl", 40.0f); setP (s, "bsemi", 0.0f); setP (s, "bfine", 0.0f);
              setP (s, "cutoff", 2600.0f); setP (s, "res", 6.0f);
              setP (s, "sustain", 35.0f); setP (s, "decay", 3500.0f); setP (s, "release", 900.0f);
              fx (*c, e, NodeType::Chorus);
              reverb (*c, e, "Plate", 2.2f, 22.0f);
              return c;
          } },
        { "Choir Stretch", "Pad", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atype", "Sample"); setChoice (s, "asrc", "Choir Air"); setP (s, "auni", 1.0f);
              setP (s, "asstart", 15.0f); setP (s, "asend", 85.0f); setP (s, "astretch", 400.0f); setChoice (s, "ftype", "Off");
              setP (s, "attack", 400.0f); setP (s, "release", 1600.0f);
              reverb (*c, e, "Hall", 4.0f, 32.0f);
              return c;
          } },
        { "Bell Layers", "Keys", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atype", "Sample"); setChoice (s, "asrc", "Bell Tines"); setChoice (s, "asmode", "Gate"); setP (s, "auni", 1.0f);
              setChoice (s, "btable", "FM Bell"); setP (s, "bpos", 20.0f); setP (s, "blvl", 45.0f); setP (s, "bsemi", 12.0f); setP (s, "bfine", 0.0f);
              setP (s, "posenv", 60.0f); setP (s, "matk", 1.0f); setP (s, "mdec", 700.0f); setP (s, "msus", 0.0f); setChoice (s, "ftype", "Off");
              setP (s, "sustain", 0.0f); setP (s, "decay", 3500.0f); setP (s, "release", 900.0f);
              delay (*c, e, "Digital", 330.0f, 28.0f, 18.0f);
              reverb (*c, e, "Hall", 3.0f, 28.0f);
              return c;
          } },
        { "Growl Bass", "Bass", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atable", "Growl"); setP (s, "apos", 30.0f); setP (s, "auni", 2.0f); setP (s, "adet", 8.0f); setP (s, "asemi", -12.0f);
              setP (s, "sub", 55.0f); setP (s, "posenv", 50.0f); setP (s, "matk", 2.0f); setP (s, "mdec", 350.0f); setP (s, "msus", 20.0f);
              setP (s, "cutoff", 700.0f); setP (s, "res", 35.0f); setP (s, "fenv", 55.0f); setP (s, "fdrive", 30.0f);
              setP (s, "attack", 2.0f); setP (s, "sustain", 90.0f); setP (s, "release", 120.0f);
              setChoice (s, "vmode", "Mono"); setP (s, "glide", 60.0f);
              return c;
          } },
        { "Pluck", "Pluck", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atype", "Sample"); setChoice (s, "asrc", "Pluck"); setChoice (s, "asmode", "Gate"); setP (s, "auni", 1.0f);
              setP (s, "sustain", 0.0f); setP (s, "decay", 1500.0f);
              setChoice (s, "ftype", "LP 12"); setP (s, "cutoff", 3000.0f); setP (s, "fenv", 30.0f); setP (s, "mdec", 300.0f); setP (s, "msus", 0.0f);
              delay (*c, e, "Ping-Pong", 250.0f, 48.0f, 30.0f);
              reverb (*c, e, "Room", 1.4f, 18.0f);
              return c;
          } },
        { "Two-Engine Atmos", "Texture", [] (Engine& e)
          {
              // a choir stretched slow on A, a moving spectral table on B, a little noise
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atype", "Sample"); setChoice (s, "asrc", "Choir Air"); setP (s, "astretch", 300.0f); setP (s, "auni", 2.0f); setP (s, "adet", 10.0f);
              setChoice (s, "btable", "Spectral"); setP (s, "bpos", 10.0f); setP (s, "blvl", 55.0f); setP (s, "bsemi", 12.0f); setP (s, "bfine", 0.0f);
              setP (s, "posenv", 80.0f); setP (s, "matk", 4000.0f); setP (s, "mdec", 6000.0f); setP (s, "noise", 8.0f);
              setP (s, "attack", 1500.0f); setP (s, "release", 3000.0f); setP (s, "cutoff", 2500.0f);
              reverb (*c, e, "Shimmer", 9.0f, 45.0f, 40.0f);
              return c;
          } },
        { "Cello Ensemble", "Strings", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              s.loadBankSample ("Strings/Cellos", 0);
              setChoice (s, "asmode", "Loop"); setP (s, "alstart", 35.0f); setP (s, "alend", 85.0f); setP (s, "alxfade", 60.0f);
              setP (s, "auni", 2.0f); setP (s, "adet", 6.0f); setChoice (s, "ftype", "Off");
              setP (s, "attack", 180.0f); setP (s, "sustain", 95.0f); setP (s, "release", 600.0f);
              reverb (*c, e, "Hall", 3.0f, 26.0f);
              return c;
          } },
        { "FM Keys", "Keys", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atable", "Basic Shapes"); setP (s, "apos", 0.0f); setP (s, "auni", 1.0f);
              setP (s, "afm", 38.0f); setP (s, "afmratio", 2.0f); setP (s, "afmfb", 10.0f);
              setChoice (s, "ftype", "LP 12"); setP (s, "cutoff", 6000.0f); setP (s, "keytrack", 60.0f);
              setP (s, "attack", 2.0f); setP (s, "decay", 2200.0f); setP (s, "sustain", 20.0f); setP (s, "release", 500.0f);
              fx (*c, e, NodeType::Chorus);
              reverb (*c, e, "Plate", 1.8f, 18.0f);
              return c;
          } },
        { "Harmonic Pad", "Pad", [] (Engine& e)
          {
              auto c = std::make_unique<Chain>();
              auto& s = add<SynthBlock> (*c, e, NodeType::Synth);
              setChoice (s, "atable", "Basic Shapes"); setP (s, "apos", 0.0f); setP (s, "auni", 5.0f); setP (s, "adet", 20.0f);
              setP (s, "ahamt", 60.0f); setP (s, "ahcount", 14.0f); setP (s, "ahoddeven", -60.0f); setP (s, "ahdecay", 40.0f);
              setChoice (s, "ftype", "Vowel O"); setP (s, "cutoff", 1100.0f); setP (s, "res", 40.0f);
              setP (s, "attack", 900.0f); setP (s, "sustain", 90.0f); setP (s, "release", 1800.0f);
              reverb (*c, e, "Hall", 5.0f, 34.0f);
              return c;
          } },
    };
    return list;
}
} // namespace

const juce::StringArray& Engine::getKeysPatchNames()
{
    static const juce::StringArray names = [] { juce::StringArray n; for (auto& m : keysMeta) n.add (m.name); return n; }();
    return names;
}

const juce::StringArray& Engine::getKeysPatchCategories()
{
    static const juce::StringArray cats = [] { juce::StringArray n; for (auto& m : keysMeta) n.add (m.category); return n; }();
    return cats;
}

juce::StringArray Engine::KeysPresetInfo::allTags() const
{
    juce::StringArray t;
    for (auto* a : { &instrument, &character, &mood, &role, &design }) t.addArray (*a);
    t.add (intensity);
    t.add (config);
    return t;
}

const std::vector<Engine::KeysPresetInfo>& Engine::getKeysPresets()
{
    static const std::vector<KeysPresetInfo> all = []
    {
        std::vector<KeysPresetInfo> out;
        for (auto& m : keysMeta)
        {
            KeysPresetInfo p;
            p.id = m.id; p.name = m.name; p.category = m.category; p.description = m.description;
            p.oscA = m.oscA; p.oscB = m.oscB; p.config = m.config; p.author = "Rigsmith"; p.version = "1.0";
            for (auto& g : juce::StringArray::fromTokens (m.tags, ";", ""))
            {
                const auto key = g.upToFirstOccurrenceOf ("=", false, false);
                const auto vals = juce::StringArray::fromTokens (g.fromFirstOccurrenceOf ("=", false, false), ",", "");
                if (key == "i") p.instrument = vals;
                else if (key == "c") p.character = vals;
                else if (key == "m") p.mood = vals;
                else if (key == "r") p.role = vals;
                else if (key == "x") p.intensity = vals[0];
                else if (key == "d") p.design = vals;
            }
            out.push_back (p);
        }
        return out;
    }();
    return all;
}

const juce::StringArray& Engine::getKeysCategories()
{
    static const juce::StringArray c { "Industrial & Mechanical", "Cinematic & Hybrid", "Metal & Heavy Rock", "Dark & Atmospheric",
                                       "Bass & Low-End", "Leads & Synths", "Pads & Evolving Textures", "Keys & Piano",
                                       "Plucks, Sequences & Rhythmic", "Guitars & Organic Instruments", "Sound Effects & Transitions",
                                       "Strings & Orchestral", "Choirs, Vocals, Brass & Winds" };
    return c;
}

const std::vector<std::pair<juce::String, juce::StringArray>>& Engine::getKeysTagGroups()
{
    static const std::vector<std::pair<juce::String, juce::StringArray>> groups = []
    {
        std::vector<std::pair<juce::String, juce::StringArray>> g { { "Instrument", {} }, { "Character", {} }, { "Mood", {} }, { "Musical Role", {} },
                                                                   { "Intensity", { "Subtle", "Soft", "Moderate", "Strong", "Heavy", "Extreme" } },
                                                                   { "Sound Design", {} }, { "Oscillators", {} } };
        for (auto& p : getKeysPresets())
        {
            for (auto& t : p.instrument) g[0].second.addIfNotAlreadyThere (t);
            for (auto& t : p.character) g[1].second.addIfNotAlreadyThere (t);
            for (auto& t : p.mood) g[2].second.addIfNotAlreadyThere (t);
            for (auto& t : p.role) g[3].second.addIfNotAlreadyThere (t);
            for (auto& t : p.design) g[5].second.addIfNotAlreadyThere (t);
        }
        g[6].second = { "Dual Wavetable", "Wave + Sample", "Sample + Wave", "Dual Sample", "Single Wavetable", "Single Sample", "Multi-Engine" };
        for (int i : { 0, 1, 2, 3, 5 }) g[(size_t) i].second.sortNatural();
        return g;
    }();
    return groups;
}

float Engine::getKeysTrim (int index)
{
    if (! juce::isPositiveAndBelow (index, numMeta)) return 0.0f;
    for (auto& t : keysTrims) if (juce::String (t.name) == keysMeta[index].name) return t.db;
    return 0.0f;
}

std::unique_ptr<Chain> Engine::buildKeysPatch (int index, juce::StringArray* problems)
{
    index = juce::jlimit (0, numMeta - 1, index);
    const int legacyCount = (int) patches().size();
    std::unique_ptr<Chain> c;
    if (index < legacyCount)
    {
        c = patches()[(size_t) index].build (*this);
        if (problems != nullptr && juce::String (keysMeta[index].name) != patches()[(size_t) index].name)
            problems->add (juce::String ("the library's names are out of step at ") + keysMeta[index].name);
    }
    else if (index - legacyCount < numRecipes) c = buildRecipe (*this, keysRecipes[index - legacyCount], problems);
    else return std::make_unique<Chain>();
    // its level, as calibrated: on the output of the last drive in the chain (turning up what goes into a
    // distortion only makes it distort more), else on the synth's own level knob
    if (const float trim = getKeysTrim (index); trim != 0.0f)
    {
        Block* target = nullptr;
        int param = -1;
        for (auto& n : c->nodes)
            if (auto* b = dynamic_cast<Block*> (n.get()))
            {
                const auto t = b->getType();
                if (t == NodeType::Distortion || t == NodeType::Overdrive || t == NodeType::Fuzz || t == NodeType::BassDrive) { target = b; param = b->indexOf ("level"); }
                else if (t == NodeType::Punish) { target = b; param = b->indexOf ("out"); }
                else if (target == nullptr && dynamic_cast<SynthBlock*> (b) != nullptr) { target = b; param = b->indexOf ("level"); }
            }
        if (target != nullptr && param >= 0) target->set (param, target->getBase (param) + trim);
        else
            // layers: each layer's source, by the same amount
            for (auto& n : c->nodes)
                if (auto* sp = dynamic_cast<Split*> (n.get()))
                    for (auto& br : sp->branches)
                        for (auto& x : br->chain->nodes)
                            if (auto* nb = dynamic_cast<NoteBlock*> (x.get()))
                                if (const int li = nb->indexOf ("level"); li >= 0) nb->set (li, nb->getBase (li) + trim);
    }
    return c;
}

void Engine::applyKeysPatchMods (int index, Chain& built, juce::StringArray* problems)
{
    const int r = index - (int) patches().size();
    if (! juce::isPositiveAndBelow (r, numRecipes) || juce::String (keysRecipes[r].mods).isEmpty()) return;
    const juce::String where (keysRecipes[r].name);
    // the synth, and the effects in order (fx1, fx2...)
    Block* synth = nullptr;
    std::vector<Block*> effects, layerSources;   // layers: "L2.e1" is layer 2's knob 1
    for (auto& n : built.nodes)
    {
        if (auto* sp = dynamic_cast<Split*> (n.get()))
            for (auto& br : sp->branches)
                for (auto& x : br->chain->nodes)
                    if (auto* nb = dynamic_cast<NoteBlock*> (x.get())) { layerSources.push_back (nb); break; }
        if (auto* b = dynamic_cast<Block*> (n.get()))
        {
            if (dynamic_cast<SynthBlock*> (b) != nullptr) { if (synth == nullptr) synth = b; }
            else effects.push_back (b);
        }
    }
    if (synth == nullptr && ! layerSources.empty()) synth = layerSources.front();
    for (auto& unit : juce::StringArray::fromTokens (keysRecipes[r].mods, "|", ""))
    {
        // "1:Sine:0.2>cutoff=0.3,fx2.mix=0.2"
        const auto head = juce::StringArray::fromTokens (unit.upToFirstOccurrenceOf (">", false, false), ":", "");
        if (head.size() < 3) continue;
        const int src = head[0].getIntValue() - 1;
        if (! juce::isPositiveAndBelow (src, 3)) continue;
        auto& lfoBlock = mods.source (src);
        applyValue (lfoBlock, "shape", head[1], problems, where + " > LFO");
        const auto rate = head[2];
        if (isNumber (rate)) { applyValue (lfoBlock, "sync", "Free", problems, where + " > LFO"); applyValue (lfoBlock, "rate", rate, problems, where + " > LFO"); }
        else applyValue (lfoBlock, "sync", rate, problems, where + " > LFO");
        applyValue (lfoBlock, "depth", "100", problems, where + " > LFO");
        applyValue (lfoBlock, "polarity", "Bipolar", problems, where + " > LFO");
        for (auto& [target, amount] : pairs (unit.fromFirstOccurrenceOf (">", false, false), ","))
        {
            Block* b = synth;
            auto pid = target;
            if (target.startsWith ("L") && target.contains ("."))
            {
                const int k = target.substring (1).getIntValue() - 1;
                b = juce::isPositiveAndBelow (k, (int) layerSources.size()) ? layerSources[(size_t) k] : nullptr;
                pid = target.fromFirstOccurrenceOf (".", false, false);
            }
            else if (target.startsWith ("fx") && target.contains ("."))
            {
                const int k = target.substring (2).getIntValue() - 1;
                b = juce::isPositiveAndBelow (k, (int) effects.size()) ? effects[(size_t) k] : nullptr;
                pid = target.fromFirstOccurrenceOf (".", false, false);
            }
            const int pi = b != nullptr ? b->indexOf (pid) : -1;
            if (pi < 0) { if (problems != nullptr) problems->add (where + ": no LFO target '" + target + "'"); continue; }
            addModRoute (src, b->id, pi, amount.getFloatValue());
        }
    }
}

namespace patchkit
{
bool set (Block& b, const juce::String& id, const juce::String& value, juce::StringArray* problems, const juce::String& where) { return applyValue (b, id, value, problems, where); }
void effects (Chain& c, Engine& e, const juce::String& list, juce::StringArray* problems, const juce::String& where) { addFxUnits (c, e, list, problems, where); }
std::vector<std::pair<juce::String, juce::String>> list (const juce::String& text, const char* separator) { return pairs (text, separator); }
}

void Engine::loadKeysPatch (int index)
{
    index = juce::jlimit (0, numMeta - 1, index);
    installRig (buildKeysPatch (index), keysMeta[index].name, [this, index] { applyKeysPatchMods (index, *root); });
}

void Engine::installRig (std::unique_ptr<Chain> r, const juce::String& name, const std::function<void()>& after)
{
    if (dirty) checkpoint();
    factoryScenes.clear();
    // the last patch's modulation goes with it
    {
        const juce::ScopedLock sl (lock);
        mods.routes.clear();
        mods.routesChanged();
    }
    r->prepare (sampleRate, blockSize);
    {
        const juce::ScopedLock sl (lock);
        std::swap (root, r);
    }
    if (r != nullptr) announceDeletion (*r);
    r.reset();

    if (after) after();
    presetName = name;
    presetFile = juce::File();
    for (int i = 0; i < kNumScenes; ++i) sceneNames[i] = juce::String::charToString ((juce::juce_wchar) ('A' + i));
    for (auto& s : scenes) s = captureScene();
    activeScene = 0;
    mappings.erase (std::remove_if (mappings.begin(), mappings.end(), [] (const MidiMapping& m) { return ! m.isGlobal(); }), mappings.end());
    dirty = false;
    notifyGraphChanged();
    listeners.call ([] (Listener& l) { l.presetChanged(); l.sceneChanged(); });
}

juce::Array<juce::File> Engine::getSampleFiles (bool rescan)
{
    if (sampleFilesScanned && ! rescan) return sampleFiles;
    sampleFiles.clear();
    const auto paths = getSamplePaths();
    for (int i = 0; i < paths.getNumPaths(); ++i)
        for (const auto& entry : juce::RangedDirectoryIterator (paths[i], true, "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3", juce::File::findFiles))
        {
            sampleFiles.add (entry.getFile());
            if (sampleFiles.size() >= 20000) break;
        }
    sampleFilesScanned = true;
    return sampleFiles;
}

} // namespace rig
