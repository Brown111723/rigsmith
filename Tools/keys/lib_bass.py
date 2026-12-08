from keysgen import *  # noqa: F401,F403

category("BAS")

P("Sub Destroyer", "A pure sine sub with a crushed parallel layer that gives it edge on small speakers.",
  a=W("Basic Shapes", pos=0, semi=-12), b=None,
  f=("LP 24", 400, 10), amp=(2, 800, 95, 150), vmode="Mono", velocity=50,
  fxs=[pun(35, "Crush", 45, 30), comp(-16, 4)],
  tags=T("Bass", "Powerful, Clean", "Threatening", "Bassline", "Strong", "Analog, Distortion"))

P("Industrial Growl", "A growl table pushed by the envelope through a resonant ladder filter and a parallel crush.",
  a=W("Growl", pos=20, uni=2, det=10, semi=-12), b=S("Scoring/Industrial Bass", lvl=45),
  f=("Ladder", 800, 40, 50, 40), amp=(1, 400, 90, 150), env2=(1, 300, 15, 150), posenv=60, vmode="Mono", glide=30,
  fxs=[pun(40, "Smash", 50, 40), comp(-16, 5)],
  tags=T("Bass, Synth", "Dirty, Mechanical, Aggressive", "Threatening", "Bassline", "Heavy", "Wavetable, Hybrid, Resonance"))

P("Dark Matter Bass", "A deep FM bass with a dark, rubbery body and a soft knock on the attack.",
  a=W("Basic Shapes", pos=0, semi=-12, fm=35, fmratio=1.0, fmfb=15), b=None,
  f=("LP 24", 600, 20, 40), amp=(1, 600, 85, 150), env2=(1, 250, 10, 120), vmode="Mono",
  fxs=[comp(-18, 4)],
  tags=T("Bass", "Dark, Modern", "Dark, Mysterious", "Bassline", "Moderate", "FM"))

P("Heavy Pulse", "A low saw pulsing in eighths, filter breathing on each step: instant drive under a verse.",
  a=W("Basic Shapes", pos=66, semi=-12, uni=2, det=8), b=None,
  f=("LP 24", 500, 30, 45), amp=(1, 250, 70, 100), env2=(1, 200, 0, 100), sub=40, vmode="Mono",
  fxs=[mot("Pulse 8ths", "1/8", 80), od("Tube Screamer", 4, 5, -6)],
  tags=T("Bass, Synth", "Vintage, Dark", "Tense", "Bassline, Rhythm", "Strong", "Sequenced, Analog"))

P("Distorted Monster", "Two growls an octave apart through a fuzz and a punished parallel copy: huge and ugly.",
  a=W("Growl", pos=70, semi=-12, uni=3, det=15), b=W("Synth/Distorted", pos=40, lvl=40),
  f=("LP 24", 1200, 30, 40, 50), amp=(1, 500, 95, 200), env2=(1, 400, 30, 200), vmode="Mono", glide=40,
  fxs=[fuzz(7, 5, -18), pun(40, "Smash", 50, 40)],
  tags=T("Bass, Synth", "Distorted, Aggressive, Dirty", "Threatening", "Bassline", "Extreme", "Distortion, Glide"))

P("Deep Pressure", "A sustained low drone-bass with slow filter pressure: sits under a cue for minutes.",
  a=W("Basic Shapes", pos=40, semi=-12, uni=3, det=10), b=S("Scoring/Sub Boom", lvl=35, smode="Loop"),
  f=("LP 24", 500, 25), amp=(300, 1500, 100, 1500),
  fxs=[rev("Hall", 3.0, 15)],
  mods=[lfo(1, "Sine", 0.07, cutoff=0.35)],
  tags=T("Bass, Texture", "Dark, Powerful", "Tense, Dark", "Drone, Bassline", "Strong", "Hybrid, Modulated"))

P("Analog Terror", "A screaming square bass with fast filter sweeps and portamento: vintage synth menace.",
  a=W("PWM", pos=50, semi=-12, uni=2, det=8), b=W("Basic Shapes", pos=66, lvl=45, semi=-12, fine=8),
  f=("Ladder", 700, 55, 55, 30), amp=(1, 300, 85, 120), env2=(1, 280, 10, 120), vmode="Legato", glide=80,
  fxs=[od("OCD", 5, 5, -8)],
  tags=T("Bass, Synth", "Aggressive, Vintage", "Threatening", "Bassline", "Strong", "Analog, Resonance, Glide"))

P("Metallic Growler", "A bass with a ring-like FM edge and an anvil on the attack: industrial bass with teeth.",
  a=W("Basic Shapes", pos=33, semi=-12, fm=40, fmratio=2.76, fmfb=20), b=S("Designed/Anvil", lvl=25, smode="One-shot", semi=-12),
  f=("LP 24", 1100, 35, 40), amp=(1, 400, 85, 150), env2=(1, 300, 10, 150), vmode="Mono",
  fxs=[dist("RAT", 4, 5, -10, blend=40), comp(-16, 4)],
  tags=T("Bass", "Metallic, Aggressive", "Threatening", "Bassline", "Heavy", "FM, Hybrid, Distortion"))

P("Hybrid Sub", "A sub sine fused with sampled contrabass: real bow noise on top of a synthetic floor.",
  a=S("Strings/Contrabass", lstart=30, lend=85, lxfade=60), b=W("Basic Shapes", pos=0, lvl=60),
  f=("LP 12", 2500, 8), amp=(40, 1000, 95, 600), velocity=50,
  fxs=[comp(-18, 3), rev("Room", 1.2, 10)],
  tags=T("Bass, Strings", "Warm, Organic", "Dark", "Bassline", "Moderate", "Hybrid, Layered"))

P("Nuclear Bass", "A wide supersaw bass detonating through a fold and a HM-2: for the heaviest drops.",
  a=W("Basic Shapes", pos=66, semi=-12, uni=6, det=30, ws="Fold", wsdrive=50), b=None,
  f=("LP 24", 1600, 25, 30), amp=(1, 600, 95, 250), env2=(1, 400, 30, 200), sub=40, vmode="Mono",
  fxs=[dist("HM-2", 4, 5, -20), comp(-16, 6)],
  tags=T("Bass, Synth", "Distorted, Powerful", "Apocalyptic", "Bassline", "Extreme", "Unison, Distortion"))

P("Rumble Engine", "A low, revving engine bass: the hum sample and a saw rising in pitch on each note.",
  a=S("Designed/Machine Hum", penv=-5), b=W("Basic Shapes", pos=66, semi=-12, lvl=45, penv=-5),
  f=("LP 24", 900, 25, 30), amp=(1, 500, 90, 200), env2=(1, 180, 0, 100), vmode="Mono",
  fxs=[od("Tube Screamer", 6, 4, -6), comp(-16, 4)],
  tags=T("Bass, Texture", "Mechanical, Dirty", "Tense", "Bassline", "Strong", "Hybrid"))

P("Aggressive Reese", "Two detuned saws beating hard, with a slow phase and a distorted edge.",
  a=W("Basic Shapes", pos=66, semi=-12, uni=2, det=35), b=W("Basic Shapes", pos=66, semi=-12, lvl=70, fine=25),
  f=("LP 24", 1100, 25, 10), amp=(2, 600, 100, 200), vmode="Mono", glide=40,
  fxs=[pha(0.15, 50, 30, 30), dist("RAT", 4, 4, -12, blend=40)],
  tags=T("Bass, Synth", "Dark, Aggressive", "Threatening", "Bassline", "Heavy", "Unison, Distortion, Glide"))

P("Machine Bass", "A tight, robotic bass stepping through a machine gate with a crushed click.",
  a=W("Synth/Chip 1", pos=60, semi=-12), b=W("Basic Shapes", pos=0, lvl=55, semi=-12),
  f=("LP 24", 1500, 25, 40), amp=(1, 200, 80, 80), env2=(1, 120, 0, 80), vmode="Mono",
  fxs=[mot("Machine", "1/16", 80), cru(10, 2, 40), comp(-16, 4)],
  tags=T("Bass, Synth", "Mechanical, Digital", "Tense, Futuristic", "Bassline, Sequence", "Strong", "Sequenced, Bitcrushing"))

P("Drop Bass", "A bass that dives an octave into every note, made for the downbeat after a riser.",
  a=W("Basic Shapes", pos=40, semi=-12, penv=12), b=S("Designed/Sub Drop", lvl=50, smode="One-shot"),
  f=("LP 24", 800, 25, 30), amp=(1, 1500, 60, 500), env2=(1, 400, 0, 300), vmode="Mono",
  fxs=[pun(30, "Smash", 40, 35)],
  tags=T("Bass", "Powerful, Dark", "Epic", "Impact, Bassline", "Heavy", "Hybrid"))

P("Doom Bass", "A slow, fuzzed bass guitar an octave down, wide open and droning: for riffs at 50 bpm.",
  a=S("Designed/Grind Bass", semi=-12), b=W("Basic Shapes", pos=66, lvl=35, semi=-12),
  f=("LP 24", 2000, 10), amp=(5, 2000, 90, 600), vmode="Mono", velocity=40,
  fxs=[fuzz(8, 3, -14), rev("Room", 1.6, 10)],
  tags=T("Bass Guitar, Bass", "Distorted, Dark, Vintage", "Dark, Apocalyptic", "Bassline, Drone", "Heavy", "Distortion, Hybrid"))

P("Broken Speaker", "A crunchy bass through a crushed, band-limited speaker: lo-fi weight.",
  a=W("Basic Shapes", pos=66, semi=-12), b=W("Synth/Bit Reduced 1", pos=40, lvl=40, semi=-12),
  f=("Band", 500, 20), amp=(1, 500, 85, 150), vmode="Mono",
  fxs=[cru(6, 4, 70), dist("DS-1", 6, 3, -14), eq(hpf=60, lpf=3000)],
  tags=T("Bass", "Dirty, Vintage, Experimental", "Tense", "Bassline", "Strong", "Bitcrushing, Distortion"))

P("Deep Impact", "A sub hit and a big drum on every note: a playable low-end impact for scoring.",
  a=S("Scoring/Sub Boom", smode="One-shot"), b=S("Percussion/Bass Drum", lvl=55, smode="One-shot"),
  amp=(1, 2500, 0, 2000), velocity=60,
  fxs=[pun(30, "Crush", 40, 35), rev("Hall", 2.5, 14)],
  tags=T("Bass, Percussion", "Powerful, Dark", "Epic", "Impact", "Extreme", "Layered, Sample-based"))

P("Dirty Analog", "A gritty Moog-style bass with a driven ladder filter: warm, fat and a bit filthy.",
  a=W("Basic Shapes", pos=66, semi=-12), b=W("PWM", pos=40, semi=-12, lvl=55, fine=-6),
  f=("Ladder", 900, 35, 35, 55), amp=(1, 500, 80, 150), env2=(1, 350, 15, 150), vmode="Mono", glide=25,
  fxs=[od("Klon", 5, 4, -6)],
  tags=T("Bass, Synth", "Vintage, Warm, Dirty", "Tense", "Bassline", "Strong", "Analog, Resonance"))

P("Cinematic Sub", "A deep, clean sub with a timpani rumble beneath: enormous and controlled.",
  a=W("Basic Shapes", pos=0, semi=-12), b=S("Textures/Timpani Rumble", lvl=35),
  f=("LP 24", 300, 10), amp=(80, 1500, 100, 1500), suboct="-2", sub=25,
  fxs=[rev("Hall", 3.0, 12)],
  tags=T("Bass, Percussion", "Dark, Powerful, Clean", "Epic", "Bassline, Drone", "Strong", "Hybrid, Layered"))

P("Crushing Bass", "A low, bit-crushed square with a hard clip and a gated tail: the dirtiest one in here.",
  a=W("Basic Shapes", pos=100, semi=-12, ws="Clip", wsdrive=70), b=W("Growl", pos=50, semi=-12, lvl=40),
  f=("LP 24", 1400, 20, 30), amp=(1, 300, 95, 80), env2=(1, 200, 30, 100), vmode="Mono",
  fxs=[cru(5, 2, 50), pun(50, "Smash", 60, 35), comp(-14, 6)],
  tags=T("Bass", "Distorted, Aggressive, Dirty", "Threatening", "Bassline", "Extreme", "Bitcrushing, Distortion"))

P("Finger Bass", "A clean, round electric bass with a soft attack: playable for rock and pop parts.",
  a=W("Instruments/Electric Bass 1", pos=50), b=W("Basic Shapes", pos=0, lvl=35),
  f=("LP 12", 1400, 10, 25), amp=(2, 900, 70, 150), env2=(1, 300, 10, 120), velocity=55, vmode="Mono",
  fxs=[comp(-18, 4)],
  tags=T("Bass Guitar, Bass", "Clean, Warm", "Peaceful", "Bassline", "Moderate", "Wavetable"))

P("Pick Bass", "A bright picked bass with growl when pushed: rock bass for fast eighths.",
  a=W("Instruments/Electric Bass 2", pos=50), b=None,
  f=("LP 12", 2800, 15, 35), amp=(1, 600, 75, 120), env2=(1, 200, 10, 100), velocity=60, vmode="Mono",
  fxs=[fx("bassdrive", model="Driver", drive=5, tone=6, level=-6), comp(-16, 5)],
  tags=T("Bass Guitar, Bass", "Bright, Dirty", "Tense", "Bassline", "Strong", "Wavetable, Distortion"))

P("Upright Pluck", "A double-bass pluck with a woody knock: jazz, noir and quiet cues.",
  a=S("Strings/Contrabass Pizzicato", smode="One-shot"), b=W("Instruments/Double Bass 1", pos=50, lvl=30),
  f=("LP 12", 2000, 10, 20), amp=(1, 1200, 0, 300), env2=(1, 250, 0, 150), velocity=60,
  fxs=[rev("Room", 1.2, 12)],
  tags=T("Bass, Strings", "Warm, Organic", "Intimate, Mysterious", "Bassline", "Soft", "Hybrid, Sample-based"))

P("Acid Pressure", "A squelching mono bass with heavy resonance and accent: acid lines with an industrial edge.",
  a=W("Basic Shapes", pos=66, semi=-12), b=None,
  f=("LP 24", 600, 70, 60, 30), amp=(1, 300, 70, 80), env2=(1, 220, 0, 100), vmode="Legato", glide=60, velocity=60,
  fxs=[dist("RAT", 4, 6, -10), dly("Ping-Pong", 375, 25, 12)],
  tags=T("Bass, Synth", "Vintage, Aggressive", "Tense, Futuristic", "Bassline, Sequence", "Strong", "Resonance, Glide, Analog"))

P("Wobble Engine", "A synced LFO bass, wobbling in eighths through a vowel filter.",
  a=W("Growl", pos=40, semi=-12, uni=2, det=8), b=None,
  f=("Vowel O", 800, 45), amp=(1, 500, 100, 150), sub=40, vmode="Mono",
  fxs=[dist("RAT", 4, 4, -12, blend=40)],
  mods=[lfo(1, "Sine", "1/8", cutoff=0.45, apos=0.3)],
  tags=T("Bass, Synth", "Modern, Aggressive", "Tense", "Bassline, Rhythm", "Heavy", "Formant, Modulated"))

P("Tectonic", "A slow-moving drone bass: a contrabass drone and a grinding fifth an octave below.",
  a=S("Textures/Low Strings Drone"), b=W("Synth/Distorted", pos=50, semi=-12, lvl=30),
  f=("LP 24", 800, 20), amp=(500, 1500, 100, 2000),
  fxs=[rev("Hall", 4.0, 20)],
  mods=[lfo(1, "Drift", 0.06, cutoff=0.3)],
  tags=T("Bass, Strings, Texture", "Dark, Powerful", "Apocalyptic, Dark", "Drone", "Strong", "Hybrid, Evolving"))

P("Steel Pluck Bass", "A short, metallic plucked bass with a quick FM bite: tight and percussive.",
  a=W("FM Bell", pos=20, semi=-12), b=W("Basic Shapes", pos=0, lvl=55, semi=-12),
  f=("LP 24", 1400, 25, 45), amp=(1, 350, 20, 120), env2=(1, 180, 0, 100), posenv=40, vmode="Mono",
  fxs=[comp(-16, 4)],
  tags=T("Bass, Pluck", "Metallic, Clean", "Tense", "Bassline, Rhythm", "Moderate", "FM, Wavetable"))
