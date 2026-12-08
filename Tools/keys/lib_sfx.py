from keysgen import *  # noqa: F401,F403

category("SFX")

P("Final Impact", "Impact, sub drop and gong in one: the very last hit of the trailer.",
  a=S("Designed/Impact", smode="One-shot"), b=S("Percussion/Gong", lvl=45, smode="One-shot"),
  amp=(1, 4000, 0, 3500), sub=25, velocity=50,
  fxs=[pun(35, "Smash", 50, 45), rev("Hall", 5.0, 28)],
  tags=T("FX, Percussion", "Powerful, Dark", "Epic, Apocalyptic", "Impact", "Extreme", "Layered, Distortion"))

P("Dark Rise", "A noise riser with a growl climbing beneath it, filter opening over five seconds.",
  a=S("Designed/Riser", smode="One-shot"), b=W("Growl", pos=0, lvl=40, uni=3, det=20, semi=-12, penv=12),
  f=("LP 24", 400, 25, 75), amp=(10, 5000, 100, 600), env2=(5000, 500, 100, 600), posenv=80,
  fxs=[rev("Hall", 3.0, 22)],
  tags=T("FX", "Dark, Powerful", "Tense, Epic", "Transition", "Strong", "Evolving, Hybrid, Filtering"))

P("Industrial Fall", "A machine winding down: a downlifter and a falling hum, crushed as they drop.",
  a=S("Designed/Downlifter", smode="One-shot"), b=S("Designed/Machine Hum", lvl=45, penv=-12),
  amp=(1, 3500, 0, 800), env2=(1, 3500, 0, 800),
  fxs=[cru(8, 2, 40), rev("Hall", 3.0, 22)],
  tags=T("FX", "Mechanical, Dark", "Apocalyptic", "Transition", "Strong", "Hybrid, Bitcrushing"))

P("Reverse Explosion", "A swell that sucks backwards into the downbeat, cut dead at the top.",
  a=S("Noise Swell", smode="One-shot"), b=S("Textures/Cymbal Wash", lvl=50, smode="One-shot", srev=1),
  f=("LP 12", 600, 15, 80), amp=(2500, 100, 0, 30), env2=(2500, 100, 100, 30),
  fxs=[pun(25, "Crush", 40, 50), rev("Hall", 2.0, 16)],
  tags=T("FX, Noise", "Powerful, Experimental", "Tense, Epic", "Transition", "Heavy", "Filtering, Layered"))

P("Metal Sweep", "A metal scrape swept through a resonant comb, sliding up the spectrum.",
  a=S("Designed/Metal Scrape", smode="One-shot"), b=None,
  f=("Comb +", 300, 60, 80), amp=(50, 3000, 100, 800), env2=(2500, 500, 100, 600),
  fxs=[fla(0.1, 70, 60, 40), rev("Plate", 2.0, 20)],
  tags=T("FX, Noise", "Metallic, Experimental", "Tense", "Transition, Sound Effect", "Strong", "Resonance, Filtering"))

P("Deep Hit", "A sub-heavy drum and boom with no top end: felt more than heard.",
  a=S("Percussion/Bass Drum", smode="One-shot", semi=-12), b=S("Scoring/Sub Boom", lvl=70, smode="One-shot"),
  f=("LP 24", 500, 10), amp=(1, 2500, 0, 2000), velocity=50,
  fxs=[comp(-14, 4), rev("Hall", 3.0, 14)],
  tags=T("FX, Percussion", "Dark, Powerful", "Threatening", "Impact", "Heavy", "Layered, Filtering"))

P("Cinematic Boom", "A big drum and timpani with a gong tail: a wide, classical-sized boom.",
  a=S("Percussion/Big Drum", smode="One-shot"), b=S("Percussion/Timpani", lvl=55, smode="One-shot", semi=-12),
  amp=(1, 3500, 0, 3000), velocity=50,
  fxs=[rev("Hall", 6.0, 32)],
  tags=T("FX, Percussion", "Powerful, Organic", "Epic", "Impact", "Heavy", "Layered, Sample-based"))

P("Mechanical Drop", "A piston clank that drops in pitch into a sub: a machine falling into place.",
  a=S("Designed/Anvil", smode="One-shot", penv=12), b=S("Designed/Sub Drop", lvl=60, smode="One-shot"),
  amp=(1, 2500, 0, 1500), env2=(1, 800, 0, 400),
  fxs=[pun(30, "Smash", 45, 45), rev("Room", 1.8, 18)],
  tags=T("FX", "Mechanical, Metallic", "Threatening", "Impact, Transition", "Strong", "Hybrid, Layered"))

P("Tension Builder", "Tremolo violins climbing an octave over a noise riser: the last four bars before the chorus.",
  a=S("Strings/Violins Tremolo", lstart=30, lend=90, lxfade=50, penv=12), b=S("Designed/Riser", lvl=40, smode="One-shot"),
  f=("LP 12", 800, 15, 70), amp=(800, 5000, 100, 400), env2=(6000, 500, 100, 400),
  fxs=[rev("Hall", 3.0, 22)],
  tags=T("Strings, FX", "Powerful, Emotional", "Tense, Epic", "Transition", "Strong", "Hybrid, Evolving"))

P("Energy Surge", "A synced wave screaming upward with a bitcrushed edge: electricity building.",
  a=W("Sync", pos=0, uni=4, det=20, sync=0, penv=24), b=None,
  f=("LP 24", 1000, 30, 60), amp=(200, 4000, 100, 300), env2=(4000, 400, 100, 300), posenv=100,
  fxs=[cru(9, 2, 40), dly("Ping-Pong", 125, 40, 20), rev("Hall", 2.0, 16)],
  tags=T("FX, Synth", "Digital, Powerful", "Futuristic, Tense", "Transition", "Strong", "Evolving, Bitcrushing"))

P("Digital Collapse", "A glitch fragment crushed further and further as it falls apart.",
  a=S("Designed/Glitch", smode="One-shot", penv=-12), b=W("Synth/Bit Reduced 1", pos=50, lvl=35, penv=-12),
  amp=(1, 2500, 0, 800), env2=(1, 2500, 0, 800),
  fxs=[cru(6, 4, 60), dly("Digital", 90, 50, 20)],
  tags=T("FX", "Digital, Experimental", "Futuristic, Apocalyptic", "Sound Effect, Transition", "Strong", "Bitcrushing, Hybrid"))

P("Dark Transition", "A cymbal swell and a low sweep into darkness: four bars from one section to the next.",
  a=S("Percussion/Cymbal Swell", smode="One-shot"), b=W("Basic Shapes", pos=66, uni=3, det=15, semi=-12, lvl=40),
  f=("LP 24", 300, 20, 60), amp=(1500, 3000, 100, 1500), env2=(4000, 1000, 100, 1500),
  fxs=[rev("Hall", 4.0, 26)],
  tags=T("FX, Percussion", "Dark, Ethereal", "Tense, Mysterious", "Transition", "Moderate", "Hybrid, Filtering"))

P("Falling Machine", "A downward wavetable dive with gear-like stutter as it goes.",
  a=W("Digital", pos=100, uni=3, det=15, penv=-24), b=None,
  f=("LP 24", 4000, 25, -50), amp=(1, 3000, 0, 500), env2=(1, 3000, 0, 500), posenv=-100,
  fxs=[mot("Stutter", "1/16", 60), cru(8, 2, 35), rev("Hall", 2.5, 18)],
  tags=T("FX, Synth", "Mechanical, Digital", "Apocalyptic", "Transition", "Strong", "Sequenced, Evolving"))

P("Steam Release", "A pressurised hiss with a clank at the start: a valve opening.",
  a=S("Designed/Steam Hiss", smode="One-shot"), b=S("Designed/Anvil", lvl=35, smode="One-shot", semi=-12),
  amp=(1, 2500, 0, 800),
  fxs=[rev("Room", 1.6, 18)],
  tags=T("FX, Noise", "Mechanical", "Tense", "Sound Effect, Accent", "Moderate", "Layered, Sample-based"))
