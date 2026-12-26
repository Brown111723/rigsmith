#!/usr/bin/env python3
"""Keysmith's preset library: authored in library.py with the helpers here, checked (sources exist, tags
come from the vocabulary, no two presets nearly the same, every category near its target) and written
out as Source/Engine/KeysLibrary.inc.

    python3 Tools/keys/keysgen.py            # check and write
    python3 Tools/keys/keysgen.py --check    # check only
"""
import os, re, sys, itertools

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

# ---------------------------------------------------------------------------------------------
# What exists (KeysmithBanks.bin, the factory tables and samples)
FACTORY_TABLES = ["Basic Shapes", "PWM", "Harmonics", "Formant", "Organ", "FM Bell", "Sync", "Digital", "Growl", "Spectral"]
FACTORY_SAMPLES = ["Glass Pad", "Felt Keys", "Choir Air", "Bell Tines", "Noise Swell", "Pluck"]
BANK_TABLES = {
    "Basic": ["Saw", "Bright Saw", "Gap Saw", "Rounded Saw", "Sine", "Square / PWM 1", "Square / PWM 2", "Rounded Square", "Triangle",
              "Blended 1", "Blended 2", "Perfect Waves", "Sine Harmonics", "Linear 1", "Linear 2", "Symmetric", "Raw"],
    "Instruments": ["Piano", "E-Piano 1", "E-Piano 2", "Organ 1", "Organ 2", "Organ 3", "Clavinet", "Acoustic Guitar", "Electric Guitar",
                    "Electric Bass 1", "Electric Bass 2", "Double Bass 1", "Double Bass 2", "Cello", "Violin", "String Box", "Flute",
                    "Clarinet", "Oboe", "Alto Sax", "Voice 1", "Voice 2", "Theremin", "Pluck"],
    "Synth": ["FM 1", "FM 2", "Overtones", "Chip 1", "Chip 2", "Chip 3", "Video Game 1", "Video Game 2", "Video Game 3", "Video Game Basic",
              "Distorted", "Bit Reduced 1", "Bit Reduced 2", "Granular", "Hand Drawn", "Snippets", "C604", "Birds"],
}
BANK_SAMPLES = {
    "Brass": ["French Horn", "Muted Trumpet", "Trombone", "Trumpet Staccato", "Trumpet", "Tuba", "Horn Staccato", "Trombone Fall", "Trombone Growl", "Tuba Staccato"],
    "Keys": ["Harp", "Upright Piano", "Organ Pedal", "Organ"],
    "Mallets": ["Glockenspiel", "Marimba", "Xylophone"],
    "Percussion": ["Bass Drum", "Big Drum", "Brake Drum", "Cymbal Swell", "Gong", "Timpani"],
    "Scoring": ["Brass Blast", "Dark Pulse", "Dark Voices", "Industrial Bass", "Metal Pluck", "Reese Growl", "Sub Boom", "Tension Pad"],
    "Strings": ["Cellos Pizzicato", "Cellos", "Contrabass", "Solo Violin", "Violas", "Violins Pizzicato", "Violins Tremolo", "Violins",
                "Cellos Spiccato", "Cellos Tremolo", "Contrabass Pizzicato", "Violins Spiccato"],
    "Textures": ["Cymbal Wash", "Frozen Cellos", "Glass Bells", "Gong Cloud", "Growl Haze", "Low Strings Drone", "Organ Smear", "Timpani Rumble"],
    "Woodwinds": ["Bassoon", "Clarinet", "Flute", "Oboe", "Piccolo"],
    "Designed": ["Metal Chug", "Power Chord", "Grind Bass", "Clean Guitar", "Nylon Guitar", "Twelve String", "Ebow Guitar", "Dulcimer", "Kalimba",
                 "Anvil", "Bowed Metal", "Metal Scrape", "Machine Hum", "Piston Loop", "Steam Hiss", "Rust Drone", "Riser", "Downlifter",
                 "Impact", "Sub Drop", "Glitch", "Choir Ah", "Choir Oo", "Breath Pad"],
}
# the designed sources (Source/Engine/Designed.cpp): read from there, so there is one list
def _designed():
    src = open(os.path.join(ROOT, "Source", "Engine", "Designed.cpp")).read()
    for kind, cat, name in re.findall(r'\b([TS]) \("([^"]+)", "([^"]+)"', src):
        (BANK_TABLES if kind == "T" else BANK_SAMPLES).setdefault(cat, []).append(name)
_designed()

FILTERS = ["LP 12", "LP 24", "Band", "HP 12", "Notch", "Off", "LP 6", "HP 24", "Band 24", "Peak", "Ladder", "Comb +", "Comb -",
           "Vowel A", "Vowel E", "Vowel I", "Vowel O", "Vowel U", "Phaser"]
MOTION = ["Pulse 8ths", "Pulse 16ths", "Trance Gate", "Dotted", "Offbeat", "Gallop", "Stutter", "Heartbeat", "Swell", "Ramp Down",
          "Broken", "Machine", "Triplet Feel", "Sparse", "Four on Floor", "Clave 3-2", "Tresillo", "Djent Chug", "Blast", "War March",
          "Ostinato", "Glitch", "Half Time", "Build"]

CATEGORIES = [  # (code, name, target)
    ("IND", "Industrial & Mechanical", 35), ("CIN", "Cinematic & Hybrid", 35), ("MET", "Metal & Heavy Rock", 35),
    ("DRK", "Dark & Atmospheric", 30), ("BAS", "Bass & Low-End", 30), ("LED", "Leads & Synths", 25),
    ("PAD", "Pads & Evolving Textures", 25), ("KEY", "Keys & Piano", 20), ("PLK", "Plucks, Sequences & Rhythmic", 20),
    ("GTR", "Guitars & Organic Instruments", 15), ("SFX", "Sound Effects & Transitions", 15), ("STR", "Strings & Orchestral", 10),
    ("VOX", "Choirs, Vocals, Brass & Winds", 5),
]
CAT = {c: n for c, n, _ in CATEGORIES}

VOCAB = {   # the brief's vocabulary (section 5), with a few sound-design words the engine makes possible
    "i": ("Instrument", ["Piano", "Electric Piano", "Violin", "Viola", "Cello", "Strings", "Guitar", "Bass Guitar", "Choir", "Brass",
                         "Woodwinds", "Organ", "Bells", "Mallets", "Synth", "Lead", "Bass", "Pad", "Pluck", "Keys", "Percussion",
                         "Noise", "Texture", "FX"]),
    "c": ("Character", ["Clean", "Warm", "Bright", "Dark", "Aggressive", "Dirty", "Distorted", "Metallic", "Organic", "Digital", "Vintage",
                        "Modern", "Ethereal", "Haunting", "Emotional", "Beautiful", "Powerful", "Mechanical", "Experimental", "Glassy", "Wide"]),
    "m": ("Mood", ["Dark", "Happy", "Sad", "Hopeful", "Mysterious", "Romantic", "Nostalgic", "Dreamy", "Tense", "Threatening", "Peaceful",
                   "Epic", "Triumphant", "Melancholic", "Futuristic", "Apocalyptic", "Intimate", "Spiritual"]),
    "r": ("Musical Role", ["Lead", "Bassline", "Melody", "Chords", "Rhythm", "Arpeggio", "Sequence", "Atmosphere", "Drone", "Accent",
                           "Transition", "Impact", "Sound Effect", "Background", "Solo", "Layer"]),
    "x": ("Intensity", ["Subtle", "Soft", "Moderate", "Strong", "Heavy", "Extreme"]),
    "d": ("Sound Design", ["Analog", "Wavetable", "Sample-based", "Hybrid", "Unison", "Distortion", "Bitcrushing", "Filtering", "Resonance",
                           "Feedback", "Modulated", "Sequenced", "Evolving", "Layered", "Granular", "Stretched", "FM", "Glide", "Gated",
                           "Shimmer", "Formant", "Physical Model", "Multi-Engine"]),
}

# ---------------------------------------------------------------------------------------------
PRESETS = []
_cur = {"code": None}


def category(code):
    assert code in CAT, code
    _cur["code"] = code


def fmt(v):
    if isinstance(v, bool):
        return "1" if v else "0"
    if isinstance(v, (int, float)):
        s = f"{v:.4f}".rstrip("0").rstrip(".")
        return s if s not in ("", "-0") else "0"
    return str(v)


class Osc:
    def __init__(self, kind, src, kw):
        self.kind, self.src, self.kw = kind, src, kw   # kind: "wave" | "sample"

    def is_sample(self):
        return self.kind == "sample"


def W(table, **kw):
    """A wavetable: a factory table ("Growl") or a bank table ("Synth/FM 1")."""
    if "/" in table:
        cat, name = table.split("/", 1)
        assert name in BANK_TABLES.get(cat, []), f"no table {table}"
    else:
        assert table in FACTORY_TABLES, f"no factory table {table}"
    return Osc("wave", table, kw)


def S(ref, **kw):
    """A sample: a factory sample ("Glass Pad") or a bank sample ("Designed/Anvil")."""
    if "/" in ref:
        cat, name = ref.split("/", 1)
        assert name in BANK_SAMPLES.get(cat, []), f"no sample {ref}"
    else:
        assert ref in FACTORY_SAMPLES, f"no factory sample {ref}"
    return Osc("sample", ref, kw)


# the effects: (type, {param: value}); choice values by name
def fx(kind, **kw):
    return (kind, kw)


def rev(type_, decay, mix, **kw):
    return fx("reverb", type=type_, decay=decay, mix=mix, **kw)


def dly(mode, ms, fb, mix, **kw):
    return fx("delay", mode=mode, time=ms, feedback=fb, mix=mix, **kw)


def cho(rate=0.6, depth=40, mix=40, **kw):
    return fx("chorus", rate=rate, depth=depth, mix=mix, **kw)


def pha(rate=0.4, depth=60, fb=40, mix=50, **kw):
    return fx("phaser", rate=rate, depth=depth, feedback=fb, mix=mix, **kw)


def fla(rate=0.2, depth=60, fb=50, mix=50, **kw):
    return fx("flanger", rate=rate, depth=depth, feedback=fb, mix=mix, **kw)


def trem(rate, depth, shape="Sine", **kw):
    return fx("tremolo", rate=rate, depth=depth, shape=shape, **kw)


def pun(amount, mode="Crush", drive=50, tone=50, **kw):
    return fx("punish", amount=amount, mode=mode, drive=drive, tone=tone, **kw)


def mot(pattern, rate="1/16", depth=80, **kw):
    assert pattern in MOTION, pattern
    return fx("motion", pattern=pattern, rate=rate, depth=depth, **kw)


def cru(bits, down=1, mix=100, **kw):
    return fx("crusher", bits=bits, down=down, mix=mix, **kw)


# the pedals go by what they do in Rigsmith ("Filthy", not the box it's modelled on)
PEDALS = {"Tube Screamer": "Mids", "Klon": "Transparent", "OCD": "Open", "SansAmp": "Driver", "RAT": "Filthy", "HM-2": "Chainsaw",
          "Metal Zone": "Extreme", "Big Muff": "Sustain", "DS-1": "Abrasive", "Shredmaster": "Thrash"}


def dist(model, drive=6, tone=5, level=-6, **kw):
    # (the level is calibrated afterwards on the synth: the pedal only needs to be in the right region)
    return fx("distortion", model=PEDALS[model], drive=drive, tone=tone, level=max(level, -6), **kw)


def od(model, drive=5, tone=5, level=-3, **kw):
    return fx("overdrive", model=PEDALS[model], drive=drive, tone=tone, level=max(level, -6), **kw)


def fuzz(f=7, tone=5, level=-8, **kw):
    return fx("fuzz", fuzz=f, tone=tone, level=max(level, -6), **kw)


def comp(threshold=-18, ratio=4, **kw):
    return fx("comp", threshold=threshold, ratio=ratio, **kw)


def eq(**kw):
    return fx("eq", **kw)


def rot(speed="Slow", **kw):
    return fx("rotary", speed=speed, **kw)


def vibe(rate=2, intensity=70, **kw):
    return fx("vibe", rate=rate, intensity=intensity, **kw)


def pitch(mode, mix=40, **kw):
    return fx("pitch", mode=mode, mix=mix, **kw)


def trans(attack=0, sustain=0, **kw):
    return fx("transient", attack=attack, sustain=sustain, **kw)


def lfo(n, shape, rate, **targets):
    """An LFO (1-3) and where it goes: synth knobs by id, or fxN_param for the Nth effect (1-based)."""
    return (n, shape, rate, targets)


def P(name, desc, a=None, b=None, f=None, amp=None, env2=None, fxs=(), mods=(), tags=None, **kw):
    """One preset. f = (type, cutoff, res, env, ...) amp = (attack, decay, sustain, release) env2 likewise."""
    code = _cur["code"]
    assert code, "category() first"
    assert tags, name
    PRESETS.append(dict(name=name, desc=desc, code=code, a=a, b=b, f=f, amp=amp, env2=env2, fx=list(fxs), mods=list(mods), tags=tags, kw=kw))


ENGINES = ["Virtual Analog", "FM", "Phase Distortion", "Additive", "Wavefolder", "String", "Modal", "Tube", "Formant",
           "Noise / Resonator", "Ring / AM", "Linear Arithmetic", "Wave Terrain", "Scanned", "Vector"]
# the knobs that are lists, as the 0-100 value that picks an entry
MATERIAL = {m: i * 12.5 + 3 for i, m in enumerate(["Bar", "Marimba", "Glass", "Bell", "Plate", "Gong", "Skin", "Tine"])}
VOWEL = {"A": 0, "E": 25, "I": 50, "O": 75, "U": 100}
LA_ATTACK = {a: i * 6.25 + 2 for i, a in enumerate(["Anvil", "Impact", "Kalimba", "Glitch", "Metal Scrape", "Steam Hiss", "Metal Chug",
             "Clean Guitar", "Brake Drum", "Metal Pluck", "Marimba", "Upright Piano", "Violins Pizzicato", "Trumpet Staccato", "Timpani", "Sub Drop"])}


def ALG(n):
    """FM's algorithm 1-8 as the knob's value."""
    assert 1 <= n <= 8
    return (n - 1) * 12.5 + 2


def Lay(src, lvl=80, f=None, amp=None, env2=None, fxs=(), a=None, b=None, **kw):
    """One layer of a multi-engine patch: src is "Classic" (a / b oscillators as in P), "Sampler" or an engine
    (e1..e8 its knobs). f / amp / env2 as in P; fxs its own effects; lvl its path level (%)."""
    assert src in ENGINES or src in ("Classic", "Sampler"), src
    return dict(src=src, lvl=lvl, f=f, amp=amp, env2=env2, fx=list(fxs), a=a, b=b, kw=kw)


def LP(name, desc, layers, fxs=(), mods=(), tags=None):
    """A multi-engine preset: two to four layers (Lay), each with its own effects, then the master effects.
    mods target a layer's knob as L<n>_<id> (L2_e1) or an effect as fxN_param."""
    code = _cur["code"]
    assert code, "category() first"
    assert tags, name
    assert 2 <= len(layers) <= 4, name
    PRESETS.append(dict(name=name, desc=desc, code=code, layers=list(layers), a=None, b=None, f=None, amp=None, env2=None,
                        fx=list(fxs), mods=list(mods), tags=tags, kw={}))


def layer_params(l):
    s = {"src": l["src"], "lvl": l["lvl"]}
    if l["src"] == "Classic":
        p = dict(a=l["a"], b=l["b"], f=l["f"], amp=l["amp"], env2=l["env2"], kw={})
        s.update(synth_params(p))
        if l["a"] is not None and "/" in l["a"].src: s["osca"] = source_string(l["a"])
        if l["b"] is not None and "/" in l["b"].src: s["oscb"] = source_string(l["b"])
    else:
        if l["f"]:
            f = list(l["f"]) + [None] * 6
            assert f[0] in FILTERS, f[0]
            s["ftype"] = f[0]
            for k, v in zip(("cutoff", "res", "fenv", "fdrive", "keytrack"), f[1:6]):
                if v is not None: s[k] = v
        else:
            s["ftype"] = "Off"
        for key, ids in (("amp", ("attack", "decay", "sustain", "release")), ("env2", ("matk", "mdec", "msus", "mrel"))):
            if l[key]:
                for k, v in zip(ids, l[key]): s[k] = v
    for k, v in l["kw"].items():
        s[k] = v
    return s


def layers_string(p):
    out = []
    for l in p["layers"]:
        part = ";".join(f"{k}={fmt(v)}" for k, v in layer_params(l).items())
        if l["fx"]:
            part += "~" + fx_string(l["fx"])
        out.append(part)
    return "#".join(out)


def T(i, c, m, r, x, d):
    return {"i": i, "c": c, "m": m, "r": r, "x": x, "d": d}


# ---------------------------------------------------------------------------------------------
def osc_params(prefix, o, is_b):
    p = {}
    if o.is_sample():
        p[prefix + "type"] = "Sample"
        p[prefix + "uni"] = 1
        if "/" not in o.src:
            p[prefix + "src"] = o.src
    else:
        p[prefix + "type"] = "Wave"
        p[prefix + "uni"] = 1
        p[prefix + "det"] = 15
        if "/" not in o.src:
            p[prefix + "table"] = o.src
    if is_b:
        p.update({prefix + "semi": 0, prefix + "fine": 0, prefix + "lvl": 65})
    else:
        p[prefix + "lvl"] = 80
    for k, v in o.kw.items():
        p[prefix + k] = v
    return p


def source_string(o):
    if o is None:
        return ""
    if o.is_sample():
        return ("sample:" if "/" in o.src else "fsample:") + o.src
    return ("table:" if "/" in o.src else "wave:") + o.src


def describe_osc(o):
    if o is None:
        return ""
    kind = "Sample" if o.is_sample() else "Wavetable"
    return f"{kind}: {o.src.split('/')[-1]}"


def config(p):
    if p.get("layers"):
        return "Multi-Engine"
    a, b = p["a"], p["b"]
    if a and b:
        return {(False, False): "Dual Wavetable", (False, True): "Wave + Sample", (True, False): "Sample + Wave", (True, True): "Dual Sample"}[(a.is_sample(), b.is_sample())]
    o = a or b
    return "Single Sample" if o.is_sample() else "Single Wavetable"


def synth_params(p):
    s = {}
    if p["a"]:
        s.update(osc_params("a", p["a"], False))
    else:
        s["aon"] = 0
    if p["b"]:
        s.update(osc_params("b", p["b"], True))
    else:
        s["bon"] = 0
        s["blvl"] = 0
    if p["f"]:
        f = list(p["f"]) + [None] * 6
        assert f[0] in FILTERS, f[0]
        s["ftype"] = f[0]
        if f[1] is not None: s["cutoff"] = f[1]
        if f[2] is not None: s["res"] = f[2]
        if f[3] is not None: s["fenv"] = f[3]
        if f[4] is not None: s["fdrive"] = f[4]
        if f[5] is not None: s["keytrack"] = f[5]
    else:
        s["ftype"] = "Off"
    if p["amp"]:
        for k, v in zip(("attack", "decay", "sustain", "release"), p["amp"]):
            s[k] = v
    if p["env2"]:
        for k, v in zip(("matk", "mdec", "msus", "mrel"), p["env2"]):
            s[k] = v
    for k, v in p["kw"].items():
        s[k] = v
    return s


def tags_string(t):
    out = []
    for g in "icmrxd":
        vals = [v.strip() for v in t[g].split(",") if v.strip()]
        vocab = VOCAB[g][1]
        for v in vals:
            assert v in vocab, f"tag '{v}' not in {VOCAB[g][0]}"
        if g == "x":
            assert len(vals) == 1, "one intensity"
        out.append(g + "=" + ",".join(vals))
    return ";".join(out)


def fx_string(fxs):
    parts = []
    for kind, kw in fxs:
        parts.append(kind + ":" + ",".join(f"{k}={fmt(v)}" for k, v in kw.items()))
    return "|".join(parts)


def mods_string(mods):
    parts = []
    for n, shape, rate, targets in mods:
        assert 1 <= n <= 3
        assert targets, "an LFO with nowhere to go"
        def target(k):   # fx2_mix -> fx2.mix; L2_e1 -> L2.e1; a_sync -> async (a Python keyword)
            return k.replace("_", ".", 1) if re.match(r"(fx|L)\d+_", k) else k.replace("_", "")
        parts.append(f"{n}:{shape}:{fmt(rate)}>" + ",".join(f"{target(k)}={fmt(v)}" for k, v in targets.items()))
    return "|".join(parts)


def cstr(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


# ---------------------------------------------------------------------------------------------
LEGACY = []   # the 28 patches built in code (their place in the list never changes)


def legacy(name, code, desc, oscA, oscB, conf, tags):
    LEGACY.append(dict(name=name, code=code, desc=desc, oscA=oscA, oscB=oscB, config=conf, tags=tags))


def vector(p):
    """For the near-duplicate check: what a listener would hear first."""
    if p.get("layers"):
        return (tuple(l["src"] for l in p["layers"]), tuple(k for k, _ in p["fx"])), [float(layer_params(l).get("cutoff", 0)) for l in p["layers"]]
    s = synth_params(p)
    keyset = (source_string(p["a"]), source_string(p["b"]), s.get("ftype"), tuple(k for k, _ in p["fx"]))
    nums = [float(s.get(k, 0)) for k in ("cutoff", "res", "attack", "decay", "sustain", "release", "apos", "bpos", "auni", "sub")]
    return keyset, nums


def check():
    problems = []
    names = [p["name"] for p in PRESETS] + [l["name"] for l in LEGACY]
    for n in set(names):
        if names.count(n) > 1:
            problems.append(f"duplicate name {n}")
    for p in PRESETS:
        try:
            tags_string(p["tags"])
        except AssertionError as e:
            problems.append(f"{p['name']}: {e}")
        if len(p["desc"]) < 25:
            problems.append(f"{p['name']}: description too short")
    for l in LEGACY:
        try:
            tags_string(l["tags"])
        except AssertionError as e:
            problems.append(f"{l['name']}: {e}")
    # near duplicates: the same sources, filter and chain, and knobs all within a few percent
    for x, y in itertools.combinations(PRESETS, 2):
        kx, nx = vector(x)
        ky, ny = vector(y)
        if kx == ky:
            close = all(abs(a - b) <= 0.08 * max(abs(a), abs(b), 1.0) for a, b in zip(nx, ny))
            if close:
                problems.append(f"near-duplicates: {x['name']} / {y['name']}")
    return problems


def report():
    total = 0
    print(f"{'category':34s} have target")
    for code, name, target in CATEGORIES:
        n = sum(1 for p in PRESETS if p["code"] == code) + sum(1 for l in LEGACY if l["code"] == code)
        total += n
        print(f"{name:34s} {n:4d} {target:5d}")
    print(f"{'total':34s} {total:4d}")
    confs = {}
    for p in PRESETS:
        confs[config(p)] = confs.get(config(p), 0) + 1
    print("configurations:", confs)


def write(path):
    lines = ["// Generated by Tools/keys/keysgen.py from Tools/keys/library.py - edit those, not this.", ""]
    lines.append("static const KeysMeta keysMeta[] = {")
    counters = {}
    entries = [(l, True) for l in LEGACY] + [(p, False) for p in PRESETS]
    for e, is_legacy in entries:
        code = e["code"]
        counters[code] = counters.get(code, 0) + 1
        pid = f"{code}-{counters[code]:03d}"
        if is_legacy:
            oa, ob, conf = e["oscA"], e["oscB"], e["config"]
        elif e.get("layers"):
            names = [l["src"] for l in e["layers"]]
            oa, ob, conf = "Layers: " + " + ".join(names[:2]), " + ".join(names[2:]), config(e)
        else:
            oa, ob, conf = describe_osc(e["a"]), describe_osc(e["b"]), config(e)
        lines.append("    { " + ", ".join(cstr(v) for v in (pid, e["name"], CAT[code], e["desc"], oa, ob, conf, tags_string(e["tags"]))) + " },")
    lines.append("};")
    lines.append("")
    lines.append("static const KeysRecipe keysRecipes[] = {")
    for p in PRESETS:
        if p.get("layers"):
            lines.append("    { " + ", ".join(cstr(v) for v in (p["name"], "layers", "", layers_string(p), fx_string(p["fx"]), mods_string(p["mods"]))) + " },")
            continue
        s = synth_params(p)
        params = ";".join(f"{k}={fmt(v)}" for k, v in s.items())
        lines.append("    { " + ", ".join(cstr(v) for v in (p["name"], source_string(p["a"]), source_string(p["b"]), params, fx_string(p["fx"]), mods_string(p["mods"]))) + " },")
    lines.append("};")
    open(path, "w").write("\n".join(lines) + "\n")


def main():
    sys.path.insert(0, HERE)
    sys.modules["keysgen"] = sys.modules[__name__]   # the library's helpers write into this module's lists
    import library  # noqa: F401  (fills PRESETS and LEGACY)
    problems = check()
    report()
    for p in problems:
        print("PROBLEM:", p)
    if problems:
        sys.exit(1)
    if "--check" not in sys.argv:
        out = os.path.join(ROOT, "Source", "Engine", "KeysLibrary.inc")
        write(out)
        print("wrote", out)


if __name__ == "__main__":
    main()
