from keysgen import *  # noqa: F401,F403

category("MET")

P("Metal Shredder", "A hard-synced lead through a Metal Zone, with a slap of delay: built to sit on top of a wall of guitars.",
  a=W("Sync", pos=50, uni=3, det=14, sync=35), b=W("Basic Shapes", pos=66, lvl=40, semi=12),
  f=("LP 24", 5000, 20, 20), amp=(2, 400, 90, 200), env2=(2, 500, 40, 200), vmode="Legato", glide=35, velocity=40,
  fxs=[dist("Metal Zone", 5, 6, -16), dly("Digital", 120, 15, 12), rev("Plate", 1.4, 12)],
  tags=T("Synth, Lead", "Distorted, Aggressive, Bright", "Triumphant", "Lead, Solo", "Heavy", "Distortion, Glide"))

P("Nuclear Lead", "Seven saws folded and pushed through a HM-2: a lead with the glow of a reactor.",
  a=W("Basic Shapes", pos=66, uni=7, det=38, ws="Fold", wsdrive=45), b=W("Synth/Overtones", pos=60, lvl=30, semi=12),
  f=("LP 24", 4500, 25, 20), amp=(3, 500, 90, 300), env2=(2, 600, 50, 300), vmode="Legato", glide=25,
  fxs=[dist("HM-2", 5, 6, -18), dly("Ping-Pong", 375, 25, 14), rev("Hall", 2.0, 14)],
  tags=T("Synth, Lead", "Distorted, Powerful, Bright", "Epic", "Lead", "Extreme", "Unison, Distortion"))

P("Drop-Tuned Monster", "A down-tuned metal chug layered with a sub-octave growl: play riffs on the lowest keys.",
  a=S("Designed/Metal Chug", smode="One-shot"), b=W("Growl", pos=30, semi=-12, lvl=40),
  f=("LP 24", 3500, 15, 30), amp=(1, 500, 0, 150), env2=(1, 250, 0, 120), sub=30, velocity=70,
  fxs=[comp(-16, 4), eq(low=2, mid=-3, high=1), rev("Room", 0.8, 8)],
  tags=T("Guitar, Bass", "Distorted, Aggressive, Powerful", "Threatening", "Rhythm, Bassline", "Heavy", "Hybrid, Layered"))

P("Aggressor", "A clipped square with a fast filter snap and a noisy front: punchy, rhythmic aggression.",
  a=W("PWM", pos=40, uni=2, det=12, ws="Clip", wsdrive=60), noise=12,
  f=("LP 24", 1800, 35, 60, 40), amp=(1, 300, 80, 150), env2=(1, 220, 10, 150), vmode="Mono",
  fxs=[dist("RAT", 6, 5, -16), comp(-14, 6)],
  tags=T("Synth, Lead", "Aggressive, Dirty", "Threatening", "Rhythm, Lead", "Heavy", "Distortion, Filtering"))

P("Chainsaw Lead", "A buzzing HM-2 on a narrow pulse wave, every mid cranked: the Swedish death-metal saw as a synth.",
  a=W("Synth/Distorted", pos=50, uni=3, det=20), b=W("PWM", pos=85, lvl=35),
  f=("LP 24", 4200, 15), amp=(2, 400, 90, 200), vmode="Legato", glide=20,
  fxs=[dist("HM-2", 8, 8, -20), eq(midfreq=1000, mid=4, high=-2), rev("Room", 0.9, 10)],
  tags=T("Synth, Lead", "Distorted, Aggressive, Dirty", "Threatening", "Lead, Rhythm", "Extreme", "Distortion"))

P("Razor Wire", "A thin, bright FM lead with a sharp edge and a tight slapback: cuts through anything.",
  a=W("Basic Shapes", pos=33, fm=45, fmratio=3, fmfb=25), b=W("Sync", pos=60, lvl=25, semi=12),
  f=("HP 12", 250, 10), amp=(1, 400, 85, 200), env2=(1, 300, 20, 150), vmode="Legato", glide=15,
  fxs=[dist("DS-1", 5, 7, -14), dly("Digital", 90, 10, 10)],
  tags=T("Synth, Lead", "Bright, Aggressive, Metallic", "Tense", "Lead, Solo", "Strong", "FM, Distortion"))

P("Hellfire", "A burning organ through a cranked rotary and fuzz: Lord-of-darkness Hammond for heavy rock.",
  a=S("Keys/Organ"), b=W("Organ", pos=80, lvl=45),
  amp=(3, 500, 100, 150), velocity=0,
  fxs=[fuzz(6, 6, -12), rot("Fast", drive=60), rev("Room", 1.2, 12)],
  tags=T("Organ", "Distorted, Vintage, Powerful", "Threatening", "Chords, Rhythm", "Heavy", "Distortion, Hybrid"))

P("Toxic Lead", "A vowel-filtered sync lead that talks when you hold it: venomous and vocal.",
  a=W("Sync", pos=40, uni=2, det=10, sync=55), b=W("Formant", pos=50, lvl=35),
  f=("Vowel A", 1500, 45), amp=(2, 500, 90, 250), vmode="Legato", glide=40,
  fxs=[od("Tube Screamer", 7, 6, -8), dly("Ping-Pong", 250, 25, 14)],
  mods=[lfo(1, "Triangle", 0.8, cutoff=0.3)],
  tags=T("Synth, Lead", "Aggressive, Experimental", "Threatening", "Lead", "Strong", "Formant, Modulated, Glide"))

P("Iron Fist", "A power chord and a stabbing synth brass in one: big riffs with one finger.",
  a=S("Designed/Power Chord"), b=W("Basic Shapes", pos=66, uni=4, det=20, lvl=35, semi=12),
  f=("LP 24", 4000, 15, 25), amp=(2, 800, 85, 250), env2=(1, 400, 20, 200), velocity=60,
  fxs=[comp(-16, 4), rev("Room", 1.0, 10)],
  tags=T("Guitar, Synth", "Distorted, Powerful", "Triumphant, Epic", "Chords, Rhythm", "Heavy", "Hybrid, Layered"))

P("War Machine", "A low, rhythmic chug-and-clank pattern for verses: metal riffage driven by a machine gate.",
  a=S("Designed/Metal Chug", smode="One-shot"), b=S("Designed/Anvil", lvl=25, smode="One-shot", semi=12),
  amp=(1, 400, 0, 120), velocity=70,
  fxs=[mot("Gallop", "1/16", 60), comp(-16, 5), rev("Room", 0.8, 8)],
  tags=T("Guitar, Percussion", "Distorted, Mechanical", "Threatening", "Rhythm, Sequence", "Heavy", "Sequenced, Hybrid"))

P("Death Pulse", "A gated, detuned low saw and a sub, chopped in stuttering sixteenths: a pulse for breakdowns.",
  a=W("Basic Shapes", pos=66, uni=5, det=25, semi=-12), b=W("Synth/Distorted", pos=40, lvl=35),
  f=("LP 24", 900, 30, 40, 50), amp=(1, 250, 90, 100), env2=(1, 150, 10, 100), sub=50,
  fxs=[mot("Stutter", "1/16", 90), dist("Metal Zone", 3, 4, -16)],
  tags=T("Bass, Synth", "Distorted, Dark", "Threatening", "Rhythm, Bassline", "Heavy", "Sequenced, Distortion, Unison"))

P("Dark Riff", "An ebow-like sustained guitar with a dark formant shadow: single-note riffs that sing and growl.",
  a=S("Designed/Ebow Guitar"), b=W("Formant", pos=80, lvl=25, semi=-12),
  f=("LP 24", 3500, 15), amp=(20, 800, 95, 300), vmode="Legato", glide=30, velocity=50,
  fxs=[od("Tube Screamer", 5, 4, -6), rev("Plate", 1.5, 14)],
  tags=T("Guitar", "Dark, Distorted, Emotional", "Dark", "Lead, Melody", "Strong", "Sample-based, Glide, Hybrid"))

P("Power Surge", "A clean, bright power chord stacked with a synced octave lead: the chorus hook.",
  a=S("Designed/Power Chord"), b=W("Sync", pos=30, lvl=30, semi=12, sync=40),
  amp=(2, 700, 90, 250),
  fxs=[cho(0.5, 30, 20), dly("Ping-Pong", 375, 20, 12), rev("Hall", 1.8, 14)],
  tags=T("Guitar, Synth", "Powerful, Bright", "Triumphant, Hopeful", "Chords", "Strong", "Layered, Hybrid"))

P("Feedback Monster", "A sustained distorted tone that blooms into feedback an octave and a fifth up as you hold it.",
  a=S("Designed/Ebow Guitar"), b=W("Basic Shapes", pos=0, semi=19, lvl=0),
  amp=(10, 1000, 100, 500), velocity=40,
  fxs=[dist("Big Muff", 8, 5, -18), dly("Tape", 250, 55, 15), rev("Room", 1.3, 12)],
  mods=[lfo(1, "Saw Up", 0.2, blvl=0.6)],
  tags=T("Guitar", "Distorted, Aggressive", "Tense", "Lead, Sound Effect", "Heavy", "Feedback, Distortion, Modulated"))

P("Industrial Guitar Layer", "Power chord and machine hum: a guitar layer with an industrial engine behind it.",
  a=S("Designed/Power Chord"), b=S("Designed/Machine Hum", lvl=35),
  f=("LP 24", 5000, 10), amp=(2, 700, 90, 300),
  fxs=[pun(25, "Crush", 40, 45), comp(-16, 4), rev("Room", 1.0, 10)],
  tags=T("Guitar, Texture", "Distorted, Mechanical", "Threatening", "Chords, Layer", "Heavy", "Layered, Hybrid, Distortion"))

P("Brutal Bass", "A grinding bass guitar with a sub sine and a clanky top: brutal but defined.",
  a=S("Designed/Grind Bass"), b=W("Basic Shapes", pos=0, lvl=55),
  f=("LP 24", 4000, 10), amp=(1, 700, 85, 150), vmode="Mono", velocity=60,
  fxs=[comp(-18, 5), eq(lowfreq=80, low=2, midfreq=600, mid=-3, high=2)],
  tags=T("Bass Guitar, Bass", "Distorted, Powerful", "Threatening", "Bassline", "Heavy", "Layered, Sample-based"))

P("Crushing Low End", "A punished low saw with a resonant filter and a tight gate: weight for the downtuned riffs.",
  a=W("Basic Shapes", pos=66, semi=-12, uni=3, det=12), b=W("Growl", pos=60, lvl=35, semi=-12),
  f=("LP 24", 700, 30, 45, 60), amp=(1, 350, 90, 120), env2=(1, 250, 20, 120), sub=40, vmode="Mono",
  fxs=[pun(50, "Smash", 55, 35), comp(-18, 6)],
  tags=T("Bass, Synth", "Distorted, Powerful, Dark", "Threatening", "Bassline", "Extreme", "Distortion, Resonance"))

P("Feral Bass", "A growl table swept hard by the envelope and a bit of fold: a bass that bites back.",
  a=W("Growl", pos=0, uni=2, det=10, semi=-12, ws="Fold", wsdrive=35), b=None,
  f=("LP 24", 900, 40, 50, 40), amp=(1, 400, 85, 150), env2=(1, 300, 10, 150), posenv=70, sub=35, vmode="Mono", glide=40,
  fxs=[dist("RAT", 5, 5, -12, blend=35)],
  tags=T("Bass, Synth", "Aggressive, Dirty", "Threatening", "Bassline", "Heavy", "Wavetable, Distortion, Glide"))

P("Thrash Stab", "A short, high-gain octave stab with a bright crack: for accents in fast songs.",
  a=W("Basic Shapes", pos=66, uni=3, det=18), b=W("Basic Shapes", pos=100, lvl=45, semi=12),
  f=("LP 24", 2000, 25, 70), amp=(1, 300, 0, 150), env2=(1, 180, 0, 120), velocity=60,
  fxs=[dist("Shredmaster", 6, 6, -16), rev("Room", 0.9, 10)],
  tags=T("Synth", "Distorted, Bright, Aggressive", "Tense", "Accent", "Heavy", "Distortion, Filtering"))

P("Djent Pulse", "A palm-muted chug quantised to a broken pattern with a sub kick under each hit: modern prog-metal rhythm.",
  a=S("Designed/Metal Chug", smode="One-shot"), b=W("Basic Shapes", pos=0, semi=-24, lvl=45),
  amp=(1, 300, 0, 100), env2=(1, 120, 0, 80), velocity=70,
  fxs=[mot("Broken", "1/16", 70), comp(-14, 6), eq(lowfreq=60, low=3, mid=-2)],
  tags=T("Guitar, Bass", "Distorted, Modern", "Tense", "Rhythm, Sequence", "Heavy", "Sequenced, Hybrid"))

P("Grunge Wall", "A fuzzed, chorused chord with a slow, wobbly tail: nineties heaviness, more grime than gain.",
  a=S("Designed/Power Chord"), b=W("Synth/Distorted", pos=30, lvl=25),
  f=("LP 12", 3500, 10), amp=(3, 800, 90, 400),
  fxs=[fuzz(7, 4, -12), cho(0.4, 50, 35), rev("Room", 1.5, 14)],
  tags=T("Guitar", "Dirty, Vintage, Distorted", "Melancholic", "Chords", "Strong", "Distortion, Layered"))

P("Stoner Fuzz", "A slow, thick octave-fuzz lead with a dark tone: desert doom for slow solos.",
  a=W("Basic Shapes", pos=80, uni=2, det=8), b=S("Designed/Ebow Guitar", lvl=40, semi=-12),
  f=("LP 24", 1800, 20), amp=(20, 1000, 95, 400), vmode="Legato", glide=60,
  fxs=[fuzz(9, 3, -16, octave=1), rev("Spring", 2.0, 18)],
  tags=T("Synth, Guitar", "Distorted, Vintage, Warm", "Dark", "Lead, Solo", "Heavy", "Distortion, Glide, Hybrid"))

P("Doom Choir", "Dark voices and an octave-down power chord: slow, crushing and sacred.",
  a=S("Scoring/Dark Voices"), b=S("Designed/Power Chord", lvl=45, semi=-12),
  f=("LP 12", 3500, 8), amp=(300, 1500, 100, 2000),
  fxs=[rev("Hall", 5.0, 30)],
  tags=T("Choir, Guitar", "Dark, Powerful, Haunting", "Apocalyptic, Spiritual", "Chords, Atmosphere", "Heavy", "Layered, Sample-based"))

P("Black Metal Tremolo", "A thin, cold tremolo-picked lead washed in reverb: raw and icy.",
  a=W("Basic Shapes", pos=66, uni=3, det=12), b=W("Spectral", pos=90, lvl=25, semi=12),
  f=("HP 12", 400, 10), amp=(2, 300, 90, 200),
  fxs=[trem(12, 85, "Square"), dist("DS-1", 6, 7, -16), rev("Hall", 5.0, 35)],
  tags=T("Synth, Lead", "Distorted, Dark, Haunting", "Dark, Melancholic", "Lead, Rhythm", "Heavy", "Distortion, Modulated"))

P("Nu Metal Scratch", "A bit-reduced chip stab with a pitch-dropping envelope: turntable scratch energy in a keyboard.",
  a=W("Synth/Bit Reduced 1", pos=50, penv=-12), b=S("Designed/Glitch", lvl=35, smode="One-shot"),
  f=("Band", 2500, 30, 40), amp=(1, 250, 0, 100), env2=(1, 200, 0, 100),
  fxs=[cru(8, 3, 50), dly("Digital", 125, 25, 12)],
  tags=T("Synth, FX", "Digital, Dirty, Experimental", "Tense", "Accent, Sound Effect", "Strong", "Bitcrushing, Hybrid"))

P("Metalcore Pad", "A wide, bright pad to sit behind breakdowns: supersaws, a chorus and a big plate.",
  a=W("Basic Shapes", pos=66, uni=7, det=30), b=W("Harmonics", pos=50, uni=4, det=20, lvl=40, semi=12),
  f=("LP 12", 3500, 10, 15), amp=(150, 1500, 100, 1200), env2=(1500, 2000, 70, 1000),
  fxs=[cho(0.3, 40, 30), rev("Plate", 3.0, 28)],
  tags=T("Synth, Pad", "Bright, Wide, Modern", "Epic, Hopeful", "Chords, Atmosphere", "Moderate", "Unison, Layered"))

P("Riff Doubler", "A clean, mid-forward guitar-like tone to double a riff an octave up: thickens without fighting the guitars.",
  a=S("Designed/Clean Guitar", smode="Gate"), b=W("Basic Shapes", pos=80, lvl=25, uni=2, det=8),
  f=("Band", 1800, 10), amp=(1, 600, 60, 200), velocity=50,
  fxs=[od("Klon", 4, 5, -3), comp(-16, 3)],
  tags=T("Guitar, Synth", "Clean, Warm", "Tense", "Layer, Rhythm", "Moderate", "Layered, Hybrid"))

P("Gallop Engine", "An Iron Maiden gallop at sixteenths on a bright, overdriven synth: classic metal momentum.",
  a=W("Basic Shapes", pos=66, uni=3, det=15), b=W("Sync", pos=30, lvl=30),
  f=("LP 24", 2500, 25, 35), amp=(1, 200, 80, 100), env2=(1, 150, 10, 100),
  fxs=[mot("Gallop", "1/16", 90), od("Tube Screamer", 7, 6, -10), rev("Room", 1.0, 10)],
  tags=T("Synth", "Distorted, Bright", "Triumphant, Tense", "Rhythm, Sequence", "Strong", "Sequenced, Distortion"))

P("Scream Machine", "A screaming formant lead with pitch-dive vibrato on the wheel and a ripping fuzz.",
  a=W("Formant", pos=70, uni=2, det=12, sync=30), b=W("Synth/Distorted", pos=50, lvl=30),
  f=("Vowel E", 2000, 40), amp=(2, 500, 95, 250), env2=(1, 600, 30, 300), vmode="Legato", glide=50, bend=12,
  fxs=[fuzz(8, 7, -18), dly("Ping-Pong", 375, 20, 12)],
  tags=T("Synth, Lead", "Aggressive, Distorted, Experimental", "Threatening", "Lead, Solo", "Extreme", "Formant, Distortion, Glide"))

P("Breakdown Sub", "A clean sine sub that drops an octave on each hit: the floor under a breakdown.",
  a=W("Basic Shapes", pos=0, semi=-12, penv=12), b=None,
  amp=(1, 1500, 0, 600), env2=(1, 120, 0, 80), vmode="Mono",
  fxs=[pun(20, "Crush", 30, 30), comp(-14, 4)],
  tags=T("Bass", "Powerful, Clean", "Threatening", "Bassline, Impact", "Heavy", "Analog"))

P("Anthem Lead", "A singing, slightly overdriven two-saw lead with vibrato after the attack: the solo after the bridge.",
  a=W("Basic Shapes", pos=66, uni=2, det=8), b=W("Basic Shapes", pos=66, lvl=55, fine=7),
  f=("LP 24", 3800, 15, 15), amp=(4, 600, 95, 300), env2=(500, 800, 60, 300), vmode="Legato", glide=45, velocity=40,
  fxs=[od("OCD", 6, 6, -10), dly("Tape", 400, 30, 18), rev("Hall", 2.2, 16)],
  mods=[lfo(1, "Sine", 5.5, apos=0.03)],
  tags=T("Synth, Lead", "Warm, Distorted, Emotional", "Triumphant", "Lead, Solo", "Strong", "Analog, Glide"))

P("Sludge Organ", "A drawbar organ dragged through a doom fuzz and a slow rotor: thick, slow, filthy.",
  a=W("Organ", pos=40), b=W("Instruments/Organ 2", pos=50, lvl=50, semi=-12),
  amp=(5, 500, 100, 250),
  fxs=[fuzz(8, 3, -14), rot("Slow", drive=40), rev("Room", 1.5, 14)],
  tags=T("Organ", "Dirty, Vintage, Dark", "Dark", "Chords", "Heavy", "Distortion, Modulated"))

P("Steel String Riff", "A twelve-string with crunchy drive: acoustic-electric riffing for heavier ballads.",
  a=S("Designed/Twelve String", smode="Gate"), b=None,
  amp=(1, 2500, 30, 600), velocity=60,
  fxs=[od("Klon", 5, 6, -6), cho(0.4, 25, 20), rev("Room", 1.4, 16)],
  tags=T("Guitar", "Bright, Organic", "Nostalgic", "Chords, Rhythm", "Moderate", "Sample-based"))

P("Detonator", "A single hit: metal chug, impact and anvil at once, for the downbeat of the heaviest section.",
  a=S("Designed/Impact", smode="One-shot"), b=S("Designed/Metal Chug", lvl=65, smode="One-shot"),
  amp=(1, 2500, 0, 2000), velocity=60,
  fxs=[pun(40, "Smash", 50, 45), rev("Hall", 3.0, 18)],
  tags=T("FX, Guitar", "Powerful, Distorted", "Apocalyptic, Epic", "Impact", "Extreme", "Layered, Distortion"))
