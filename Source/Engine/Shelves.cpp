#include "Shelves.h"
#include "PatchKit.h"

namespace rig::shelf
{
namespace kit = rig::patchkit;

const std::vector<Object>& objects()
{
    // kinds: 0 bars and plates, 1 bells and gongs, 2 strings and cables, 3 skins, 4 pipes and throats, 5 springs and chains
    static const std::vector<Object> o {
        { "Bowed girder", 0, "morph=12;size=78;material=86;stiff=54;ring=14;body=30;force=66;rough=42;chaos=30;exciter=Bow;place=13;earl=31;earr=77" },
        { "Struck girder", 0, "morph=8;size=82;material=86;stiff=50;ring=18;body=36;force=74;rough=30;chaos=14;exciter=Hammer;place=11;earl=28;earr=80" },
        { "Thunder sheet", 0, "morph=100;size=88;material=84;stiff=38;ring=11;body=10;force=88;rough=55;chaos=48;exciter=Hammer;place=30;earl=22;earr=71" },
        { "Bone marimba", 0, "morph=0;size=22;material=30;stiff=46;ring=5;body=46;force=52;rough=18;chaos=2;exciter=Hammer;place=46;earl=34;earr=68" },
        { "Glass plate", 0, "morph=72;size=30;material=57;stiff=56;ring=7;body=6;force=40;rough=8;chaos=6;exciter=Pick;place=24;earl=27;earr=79" },
        { "Breathing hull", 0, "morph=64;size=96;material=78;stiff=42;ring=20;body=72;force=44;rough=38;chaos=26;exciter=Breath;place=20;earl=24;earr=83" },

        { "Cathedral bell", 1, "morph=6;size=70;material=72;stiff=50;ring=26;body=24;force=58;rough=12;chaos=4;exciter=Hammer;place=15;earl=30;earr=74" },
        { "Tam-tam", 1, "morph=96;size=76;material=73;stiff=44;ring=24;body=12;force=72;rough=26;chaos=12;exciter=Hammer;place=33;earl=26;earr=77" },
        { "Bowed gong", 1, "morph=80;size=72;material=74;stiff=46;ring=30;body=18;force=58;rough=30;chaos=22;exciter=Bow;place=21;earl=22;earr=81" },
        { "Glass lung", 1, "morph=48;size=34;material=58;stiff=52;ring=9;body=8;force=52;rough=22;chaos=34;exciter=Breath;place=17;earl=24;earr=76" },
        { "Cracked bell", 1, "morph=30;size=56;material=66;stiff=62;ring=9;body=20;force=76;rough=46;chaos=62;exciter=Hammer;place=12;earl=33;earr=72" },
        { "Ice bowls", 1, "morph=22;size=16;material=55;stiff=58;ring=12;body=4;force=30;rough=6;chaos=8;exciter=Pick;place=27;earl=29;earr=81" },

        { "Bass wire", 2, "morph=18;size=58;material=84;stiff=40;ring=9;body=34;force=72;rough=22;chaos=10;exciter=Pick;place=14;earl=21;earr=36" },
        { "Bridge cable", 2, "morph=92;size=86;material=86;stiff=62;ring=22;body=38;force=70;rough=30;chaos=24;exciter=Hammer;place=9;earl=17;earr=43" },
        { "Loose string on steel", 2, "morph=26;size=60;material=82;stiff=42;ring=8;body=26;force=82;rough=48;chaos=74;exciter=Pick;place=16;earl=20;earr=39" },
        { "Bowed cable", 2, "morph=60;size=70;material=86;stiff=55;ring=16;body=48;force=64;rough=46;chaos=32;exciter=Bow;place=11;earl=19;earr=41" },
        { "Gut and bone", 2, "morph=4;size=36;material=22;stiff=34;ring=7;body=60;force=56;rough=24;chaos=12;exciter=Pick;place=24;earl=28;earr=45" },

        { "War drum", 3, "morph=22;size=72;material=30;stiff=46;ring=6;body=66;force=90;rough=34;chaos=6;exciter=Hammer;place=24;earl=31;earr=70" },
        { "Room-sized membrane", 3, "morph=100;size=98;material=46;stiff=40;ring=14;body=58;force=82;rough=30;chaos=10;exciter=Hammer;place=19;earl=24;earr=78" },
        { "Blown skin", 3, "morph=76;size=66;material=36;stiff=44;ring=10;body=52;force=48;rough=52;chaos=36;exciter=Breath;place=28;earl=26;earr=75" },
        { "Tin skin", 3, "morph=54;size=20;material=84;stiff=66;ring=3.5;body=16;force=70;rough=40;chaos=30;exciter=Pick;place=22;earl=30;earr=72" },

        { "Iron flue", 4, "morph=0;size=62;material=80;stiff=48;ring=2;body=24;force=58;rough=26;chaos=18;exciter=Breath;place=20;earl=22;earr=64" },
        { "Bone flute", 4, "morph=8;size=18;material=30;stiff=56;ring=1;body=10;force=44;rough=44;chaos=24;exciter=Breath;place=20;earl=30;earr=58" },
        { "Giant's throat", 4, "morph=100;size=78;material=24;stiff=34;ring=1.4;body=46;force=66;rough=52;chaos=44;exciter=Breath;place=20;earl=26;earr=60" },
        { "Choir of pipes", 4, "morph=62;size=40;material=48;stiff=52;ring=1.8;body=20;force=46;rough=16;chaos=20;exciter=Breath;place=20;earl=24;earr=66" },
        { "Struck pipe", 4, "morph=0;size=54;material=88;stiff=50;ring=5;body=30;force=76;rough=30;chaos=0;exciter=Hammer;place=20;earl=20;earr=70" },

        { "Garage spring", 5, "morph=6;size=58;material=86;stiff=44;ring=9;body=22;force=66;rough=20;chaos=14;exciter=Hammer;place=12;earl=25;earr=74" },
        { "Anchor chain", 5, "morph=100;size=80;material=80;stiff=50;ring=4;body=44;force=78;rough=58;chaos=52;exciter=Hammer;place=21;earl=22;earr=79" },
        { "Bowed spring", 5, "morph=20;size=50;material=84;stiff=58;ring=12;body=28;force=54;rough=34;chaos=40;exciter=Bow;place=16;earl=27;earr=76" },
        { "Rattling links", 5, "morph=84;size=24;material=83;stiff=60;ring=2.2;body=12;force=60;rough=62;chaos=70;exciter=Pick;place=25;earl=20;earr=82" } };
    return o;
}

static const char* const objectKnobs[] { "kind", "morph", "size", "material", "stiff", "ring", "body", "force", "rough", "chaos", "exciter", "place", "earl", "earr" };

bool applyObject (LayerBlock& b, const juce::String& name, juce::StringArray* problems)
{
    b.loadOwn ({});
    for (auto& o : objects())
        if (name.equalsIgnoreCase (o.name))
        {
            b.set (LayerBlock::pSource, 1.0f);
            b.set (LayerBlock::pKind, (float) o.kind);
            for (auto& [id, v] : kit::list (o.settings, ";")) kit::set (b, id, v, problems, o.name);
            return true;
        }
    // or one of your own
    for (auto& n : OwnObject::kept()) if (n.equalsIgnoreCase (name)) return b.useOwn (OwnObject::ofKept (n));
    if (problems != nullptr) problems->add ("no object called '" + name + "'");
    return false;
}

juce::String objectName (const LayerBlock& b)
{
    if (b.own() != nullptr) return b.own()->name;
    using L = LayerBlock;
    struct Mark { int param; float value, weight; bool choice; };
    // read once: the strip asks this for every layer it draws
    static const std::vector<std::vector<Mark>> marks = []
    {
        std::vector<std::vector<Mark>> all;
        L t;
        for (auto& o : objects())
        {
            applyObject (t, o.name);
            std::vector<Mark> m;
            for (auto& [id, v] : kit::list (o.settings, ";"))
                if (const int i = t.indexOf (id); i >= 0)
                {
                    const auto& s = t.getSpecs()[(size_t) i];
                    m.push_back ({ i, s.isChoice() ? t.getBase (i) : s.toProportion (t.getBase (i)), id == "morph" || id == "material" ? 1.4f : 0.6f, s.isChoice() });
                }
            all.push_back (std::move (m));
        }
        return all;
    }();
    float best = 1.0e9f; juce::String name;
    const int kind = juce::roundToInt (b.getBase (L::pKind));
    for (size_t k = 0; k < marks.size(); ++k)
    {
        if (objects()[k].kind != kind) continue;
        float d = 0;
        for (auto& m : marks[k])
        {
            if (m.choice) { d += std::abs (b.getBase (m.param) - m.value) < 0.5f ? 0.0f : 0.5f; continue; }
            const float x = b.getSpecs()[(size_t) m.param].toProportion (b.getBase (m.param)) - m.value;
            d += m.weight * x * x;
        }
        if (d < best) { best = d; name = objects()[k].name; }
    }
    return name;
}

//==============================================================================
static juce::File minesFile (bool filter)
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Synsmith").getChildFile (filter ? "Filter envelopes.txt" : "Loudness envelopes.txt");
}

static std::vector<Envelope> mine (bool filter)
{
    std::vector<Envelope> out;
    juce::StringArray lines; lines.addLines (minesFile (filter).loadFileAsString());
    for (auto& l : lines)
    {
        const auto t = juce::StringArray::fromTokens (l, "\t", "");
        if (t.size() < 10) continue;
        Envelope e; e.category = "Mine"; e.name = t[0]; e.mine = true;
        e.a = t[1].getFloatValue(); e.d = t[2].getFloatValue(); e.s = t[3].getFloatValue(); e.r = t[4].getFloatValue();
        e.curve = t[5].getFloatValue(); e.punch = t[6].getFloatValue(); e.amount = t[9].getFloatValue();
        out.push_back (e);
    }
    return out;
}

static void writeMine (const std::vector<Envelope>& v, bool filter)
{
    juce::String s;
    for (auto& e : v)
        s << e.name.replaceCharacter ('\t', ' ') << "\t" << e.a << "\t" << e.d << "\t" << e.s << "\t" << e.r << "\t" << e.curve << "\t" << e.punch << "\t0\t5\t" << e.amount << "\n";
    minesFile (filter).getParentDirectory().createDirectory();
    minesFile (filter).replaceWithText (s);
}

void keep (Envelope e, bool filter)
{
    auto v = mine (filter);
    v.erase (std::remove_if (v.begin(), v.end(), [&] (auto& x) { return x.name.equalsIgnoreCase (e.name); }), v.end());
    v.push_back (e);
    writeMine (v, filter);
}
void forget (const juce::String& name, bool filter)
{
    auto v = mine (filter);
    v.erase (std::remove_if (v.begin(), v.end(), [&] (auto& x) { return x.name.equalsIgnoreCase (name); }), v.end());
    writeMine (v, filter);
}

std::vector<Envelope> envelopes (bool filter)
{
    static const std::vector<Envelope> loud {
        { "Struck", "Needle", 0.1f, 90, 0, 60, 0, 60 }, { "Struck", "Hammer", 0.1f, 420, 0, 260, 0, 45 }, { "Struck", "Anvil", 0.5f, 1400, 0, 900, 0, 70 }, { "Struck", "Door slam", 1, 240, 12, 500, 0, 85 },
        { "Struck", "Long ring", 0.5f, 9000, 0, 6000, 0, 20 }, { "Struck", "Detonation", 0.1f, 3200, 8, 3800, 0, 100 },
        { "Held", "Organ", 4, 100, 100, 90 }, { "Held", "Slab", 1, 600, 78, 180, 0, 40 }, { "Held", "Bowed", 180, 500, 88, 420, -30 }, { "Held", "Brass weight", 60, 380, 72, 240, 30, 25 },
        { "Held", "Tight bass", 0.8f, 340, 82, 60, 0, 30 }, { "Held", "Let it hang", 8, 1200, 85, 5200 },
        { "Swells", "Slow tide", 3800, 2400, 86, 6500, 40 }, { "Swells", "Dawn", 9000, 4000, 90, 12000, 55 }, { "Swells", "Reverse", 1400, 120, 0, 90, 100 }, { "Swells", "Riser", 7800, 200, 100, 140, 100 },
        { "Swells", "Inhale", 1900, 1500, 30, 2600, 20 }, { "Swells", "Fog bank", 6000, 9000, 60, 16000, 10 },
        { "Struck", "Click", 0.1f, 28, 0, 20, 0, 80 }, { "Struck", "Thud", 0.3f, 180, 0, 140, 0, 60 }, { "Struck", "Slab drop", 0.1f, 2200, 0, 2400, 0, 90 }, { "Struck", "Reverb tail", 0.5f, 5200, 0, 5200, 0, 40 },
        { "Held", "Machine", 2, 400, 100, 170, 0, 30 }, { "Held", "Stab", 1, 260, 40, 180, 0, 60 }, { "Held", "Tremolando", 90, 700, 82, 700, 10 } };
    static const std::vector<Envelope> filt {
        { "Bites", "Snap", 0.1f, 130, 0, 90, 0, 0, 70 }, { "Bites", "Pluck", 0.5f, 420, 0, 260, 0, 0, 60 }, { "Bites", "Acid bite", 0.5f, 240, 12, 120, 0, 0, 85 }, { "Bites", "Bark", 14, 300, 28, 200, 0, 0, 65 },
        { "Bites", "Chew", 60, 180, 10, 220, 0, 0, 75 }, { "Bites", "Knock", 0.1f, 40, 0, 40, 0, 0, 100 },
        { "Opens", "Curtain", 2600, 1800, 80, 2400, 0, 0, 60 }, { "Opens", "Sunrise", 9000, 4000, 90, 9000, 0, 0, 70 }, { "Opens", "Yawn", 900, 1600, 35, 1800, 0, 0, 60 }, { "Opens", "Furnace door", 340, 2600, 45, 900, 0, 0, 80 },
        { "Opens", "Late bloom", 5200, 900, 100, 3000, 0, 0, 50 }, { "Opens", "Riser", 7800, 300, 100, 200, 0, 0, 95 },
        { "Closes", "Sinking", 1, 5200, 0, 4000, 0, 0, 60 }, { "Closes", "Dying light", 40, 12000, 6, 9000, 0, 0, 75 }, { "Closes", "Shut", 1, 700, 0, 300, 0, 0, -70 }, { "Closes", "Undertow", 2200, 5000, 20, 6000, 0, 0, -55 },
        { "Closes", "Duck", 0.5f, 380, 0, 200, 0, 0, -90 },
        { "Still", "Flat", 1, 100, 100, 300, 0, 0, 0 }, { "Still", "Lift", 1, 100, 100, 400, 0, 0, 30 }, { "Still", "After the key", 1, 100, 50, 6000, 0, 0, 45 } };
    auto v = filter ? filt : loud;
    for (auto& e : mine (filter)) v.push_back (e);
    return v;
}

juce::StringArray envelopeCategories (bool filter)
{
    juce::StringArray c;
    for (auto& e : envelopes (filter)) c.addIfNotAlreadyThere (e.category);
    c.addIfNotAlreadyThere ("Mine");
    return c;
}

void apply (LayerBlock& b, const Envelope& e, bool filter)
{
    using L = LayerBlock;
    if (filter) { b.set (L::pEAtk, e.a); b.set (L::pEDec, e.d); b.set (L::pESus, e.s); b.set (L::pERel, e.r); b.set (L::pFEnv, e.amount); return; }
    b.set (L::pAAtk, e.a); b.set (L::pADec, e.d); b.set (L::pASus, e.s); b.set (L::pARel, e.r);
    b.set (L::pCurve, e.curve); b.set (L::pPunch, e.punch);
}

Envelope read (const LayerBlock& b, bool filter)
{
    using L = LayerBlock;
    Envelope e;
    e.category = "Mine"; e.mine = true;
    if (filter) { e.a = b.getBase (L::pEAtk); e.d = b.getBase (L::pEDec); e.s = b.getBase (L::pESus); e.r = b.getBase (L::pERel); e.amount = b.getBase (L::pFEnv); return e; }
    e.a = b.getBase (L::pAAtk); e.d = b.getBase (L::pADec); e.s = b.getBase (L::pASus); e.r = b.getBase (L::pARel);
    e.curve = b.getBase (L::pCurve); e.punch = b.getBase (L::pPunch);
    return e;
}

//==============================================================================
bool read (LayerBlock& b, const juce::String& text, juce::StringArray* problems)
{
    const auto kv = kit::list (text, ";"); bool ok = true;
    for (auto& [id, v] : kv)
    {
        juce::String err;
        if (id == "wave") { if (! b.loadWave (v, err)) { ok = false; if (problems != nullptr) problems->add (err); } }
        else if (id == "sample") { if (b.loadSample (v, err)) b.set (LayerBlock::pSource, 2.0f); else { ok = false; if (problems != nullptr) problems->add (err); } }
        else if (id == "own") { if (! b.useOwn (v)) { ok = false; if (problems != nullptr) problems->add ("that object of yours doesn't read"); } }
        else if (id == "object") ok = applyObject (b, v, problems) && ok;
        else if (id == "env" || id == "fenvelope")
        {
            bool found = false;
            for (auto& x : envelopes (id != "env")) if (! x.mine && x.name.equalsIgnoreCase (v)) { apply (b, x, id != "env"); found = true; break; }
            if (! found) { ok = false; if (problems != nullptr) problems->add ("no envelope '" + v + "'"); }
        }
    }
    for (auto& [id, v] : kv) if (id != "wave" && id != "own" && id != "object" && id != "sample" && id != "env" && id != "fenvelope") kit::set (b, id, v, problems, "layer");
    return ok;
}

juce::String write (const LayerBlock& b)
{
    juce::StringArray s;
    if (b.isSample()) s.add ("sample=" + b.samplePath());
    else if (b.isModel() && b.ownRef().isNotEmpty()) s.add ("own=" + b.ownRef());
    else if (! b.isModel() && b.waveRef().isNotEmpty()) s.add ("wave=" + b.waveRef());
    for (int i = 0; i < b.numParams(); ++i)
    {
        const auto& p = b.getSpecs()[(size_t) i]; const float v = b.getBase (i);
        if (std::abs (p.toProportion (v) - p.toProportion (p.def)) < 1.0e-4f && ! (b.isModel() && b.own() != nullptr && i >= LayerBlock::pKind && i <= LayerBlock::pEarR)) continue;   // (your own object sets these)
        s.add (p.id + "=" + (p.isChoice() ? p.choices[juce::roundToInt (v)] : juce::String (v, 4)));
    }
    return s.joinIntoString (";");
}
} // namespace rig::shelf
