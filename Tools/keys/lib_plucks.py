from keysgen import *  # noqa: F401,F403

category("PLK")

P("Clockwork", "A tight, ticking marimba-and-click sequence in sixteenths: a clock you can play.",
  a=S("Mallets/Marimba", smode="One-shot"), b=W("Synth/Chip 1", pos=50, lvl=20, semi=24),
  amp=(1, 500, 0, 250), env2=(1, 60, 0, 40),
  fxs=[mot("Pulse 16ths", "1/16", 60), dly("Ping-Pong", 250, 25, 15), rev("Room", 1.2, 14)],
  tags=T("Mallets, Pluck", "Mechanical, Clean", "Tense", "Sequence, Rhythm", "Moderate", "Sequenced, Hybrid"))

P("Dark Sequence", "A low, filtered saw pluck with an echo: the classic dark synth sequence.",
  a=W("Basic Shapes", pos=66, uni=2, det=8), b=W("Basic Shapes", pos=100, lvl=35, semi=-12),
  f=("LP 24", 600, 35, 55), amp=(1, 300, 0, 200), env2=(1, 220, 0, 150),
  fxs=[dly("Ping-Pong", 375, 40, 22), rev("Hall", 2.5, 18)],
  tags=T("Synth, Pluck", "Dark, Vintage", "Tense, Dark", "Sequence, Arpeggio", "Moderate", "Analog, Filtering, Feedback"))

P("Metallic Pluck", "A ringing, inharmonic FM pluck with a short metallic tail.",
  a=W("Basic Shapes", pos=0, fm=55, fmratio=3.5, fmfb=15), b=S("Designed/Anvil", lvl=25, smode="One-shot", semi=12),
  amp=(1, 700, 0, 400), env2=(1, 300, 0, 200),
  fxs=[dly("Digital", 188, 30, 15), rev("Plate", 1.6, 16)],
  tags=T("Pluck, Synth", "Metallic, Bright", "Tense", "Melody, Arpeggio", "Moderate", "FM, Hybrid"))

P("Pulse Engine", "A synced pulse with a sweeping position, driven by a triplet gate: hypnotic momentum.",
  a=W("PWM", pos=20, uni=2, det=10), b=None,
  f=("LP 24", 1800, 30, 30), amp=(1, 300, 80, 150), env2=(1, 250, 10, 150),
  fxs=[mot("Triplet Feel", "1/8T", 85), dly("Ping-Pong", 333, 30, 18)],
  mods=[lfo(1, "Triangle", 0.15, apos=0.5)],
  tags=T("Synth", "Modern, Mechanical", "Tense, Futuristic", "Sequence, Rhythm", "Moderate", "Sequenced, Modulated"))

P("Broken Rhythm", "A glitchy pluck chopped by an irregular gate: off-kilter, never quite where you expect.",
  a=W("Synth/Snippets", pos=40), b=S("Designed/Glitch", lvl=25, smode="One-shot"),
  f=("LP 24", 3000, 30, 40), amp=(1, 400, 0, 200), env2=(1, 200, 0, 100),
  fxs=[mot("Broken", "1/16", 80), cru(9, 2, 30), dly("Ping-Pong", 188, 30, 15)],
  tags=T("Synth, Pluck", "Experimental, Digital", "Tense", "Rhythm, Sequence", "Moderate", "Sequenced, Bitcrushing"))

P("Arpeggio Machine", "A bright, bouncy pluck with sixteenth echoes: play a chord and it arpeggiates itself in the delay.",
  a=W("Basic Shapes", pos=80, uni=3, det=12), b=None,
  f=("LP 24", 2500, 25, 50), amp=(1, 250, 0, 150), env2=(1, 180, 0, 120),
  fxs=[dly("Ping-Pong", 125, 55, 35), rev("Room", 1.2, 12)],
  tags=T("Synth, Pluck", "Bright, Modern", "Happy, Futuristic", "Arpeggio, Sequence", "Moderate", "Feedback, Unison"))

P("Glass Pluck", "A crisp glass bell pluck: clear, delicate and present.",
  a=S("Bell Tines", smode="Gate"), b=W("FM Bell", pos=30, lvl=25, semi=12),
  amp=(1, 900, 0, 500), env2=(1, 300, 0, 200), posenv=20,
  fxs=[dly("Ping-Pong", 375, 30, 18), rev("Hall", 2.5, 20)],
  tags=T("Pluck, Bells", "Glassy, Bright, Beautiful", "Hopeful", "Melody, Arpeggio", "Soft", "Hybrid, FM"))

P("Mechanical Pulse", "A machine-hum stab gated in a mechanical pattern: industrial clock for scoring.",
  a=S("Designed/Machine Hum"), b=W("Basic Shapes", pos=66, lvl=40),
  f=("LP 24", 1800, 30, 40), amp=(1, 300, 70, 120), env2=(1, 200, 0, 100),
  fxs=[mot("Machine", "1/16", 85), comp(-16, 4), rev("Room", 1.0, 10)],
  tags=T("Synth, Texture", "Mechanical, Dark", "Tense", "Rhythm, Sequence", "Strong", "Sequenced, Hybrid"))

P("Hybrid Motion", "Cello pizzicato fused with a synth pluck: orchestral motion with a modern edge.",
  a=S("Strings/Cellos Pizzicato", smode="One-shot"), b=W("Basic Shapes", pos=66, lvl=35),
  f=("LP 24", 2500, 25, 45), amp=(1, 600, 0, 300), env2=(1, 250, 0, 150),
  fxs=[dly("Ping-Pong", 375, 30, 18), rev("Hall", 2.5, 18)],
  tags=T("Cello, Pluck", "Organic, Modern", "Tense, Epic", "Sequence, Arpeggio", "Moderate", "Hybrid"))

P("Deep Pattern", "A deep, round pluck with an offbeat gate: a groove for the low register.",
  a=W("Basic Shapes", pos=33, semi=-12, uni=2, det=6), b=None,
  f=("LP 24", 900, 20, 40), amp=(1, 400, 30, 150), env2=(1, 250, 0, 120), sub=30,
  fxs=[mot("Offbeat", "1/8", 70), dly("Tape", 375, 25, 15)],
  tags=T("Synth, Bass", "Warm, Dark", "Tense", "Rhythm, Bassline", "Moderate", "Sequenced, Analog"))

P("Electric Rain", "High, bright drops of FM and kalimba scattered in stereo echoes.",
  a=S("Designed/Kalimba", smode="One-shot"), b=W("Basic Shapes", pos=0, fm=40, fmratio=5, lvl=25, semi=12),
  amp=(1, 600, 0, 400),
  fxs=[dly("Ping-Pong", 188, 50, 30), rev("Hall", 3.0, 24)],
  tags=T("Pluck, Mallets", "Bright, Glassy", "Dreamy, Happy", "Arpeggio, Melody", "Soft", "FM, Feedback, Hybrid"))

P("Dark Repeater", "A dull, dark pluck repeating itself in dotted eighths into a long tail.",
  a=W("Formant", pos=60), b=None,
  f=("LP 24", 800, 25, 40), amp=(1, 500, 0, 300), env2=(1, 300, 0, 200),
  fxs=[dly("Tape", 563, 60, 35, highcut=2500), rev("Hall", 4.0, 28)],
  tags=T("Pluck, Synth", "Dark, Haunting", "Mysterious, Dark", "Melody, Sequence", "Soft", "Feedback, Formant"))

P("Digital Motion", "A bit-reduced chip pluck stepping through a stuttering pattern: digital and bright.",
  a=W("Synth/Bit Reduced 2", pos=30), b=W("Synth/Chip 3", pos=60, lvl=30, semi=12),
  f=("LP 24", 4000, 20, 30), amp=(1, 250, 0, 150),
  fxs=[mot("Stutter", "1/16", 70), dly("Ping-Pong", 125, 35, 20)],
  tags=T("Synth, Pluck", "Digital, Bright", "Futuristic, Happy", "Sequence, Arpeggio", "Moderate", "Sequenced, Bitcrushing"))

P("Crystal Sequence", "A glockenspiel and a sine twinkle, echoing in eighths: a music box for the end titles.",
  a=S("Mallets/Glockenspiel", smode="One-shot"), b=W("Basic Shapes", pos=0, lvl=25, semi=12),
  amp=(1, 1500, 0, 800),
  fxs=[dly("Ping-Pong", 250, 40, 22), rev("Hall", 3.5, 26)],
  tags=T("Bells, Mallets", "Glassy, Beautiful", "Dreamy, Hopeful", "Sequence, Melody", "Soft", "Feedback, Hybrid"))

P("Ticking Machine", "A dry, short click-and-tone tick that sits under everything: the pulse of suspense.",
  a=W("Basic Shapes", pos=100, penv=24), b=S("Designed/Piston Loop", lvl=15, smode="One-shot"),
  f=("HP 12", 800, 15), amp=(1, 80, 0, 50), env2=(1, 20, 0, 20),
  fxs=[dly("Digital", 250, 20, 10), rev("Room", 0.8, 8)],
  tags=T("Percussion, Synth", "Mechanical, Clean", "Tense", "Rhythm, Background", "Subtle", "Hybrid"))

P("Evolving Pulse", "A pulse sequence whose wavetable and filter slowly drift over 16 bars.",
  a=W("Digital", pos=0, uni=2, det=8), b=W("Spectral", pos=50, lvl=35),
  f=("LP 24", 1500, 30, 35), amp=(1, 300, 70, 150), env2=(1, 200, 0, 100),
  fxs=[mot("Pulse 16ths", "1/16", 70), dly("Ping-Pong", 375, 30, 15), rev("Hall", 2.0, 16)],
  mods=[lfo(1, "Sine", "4 bars", apos=0.5), lfo(2, "Triangle", "2 bars", cutoff=0.25)],
  tags=T("Synth", "Modern, Digital", "Tense, Futuristic", "Sequence, Rhythm", "Moderate", "Sequenced, Evolving, Modulated"))

P("Tension Drive", "A staccato string-and-synth pulse gated in sixteenths: relentless chase-scene drive.",
  a=S("Strings/Violins Spiccato", smode="One-shot"), b=W("Sync", pos=40, lvl=35, sync=20),
  f=("LP 24", 3500, 20, 40), amp=(1, 200, 0, 120), env2=(1, 150, 0, 100),
  fxs=[mot("Pulse 16ths", "1/16", 55), comp(-16, 3), rev("Hall", 2.0, 16)],
  tags=T("Strings, Synth", "Powerful, Modern", "Tense, Epic", "Sequence, Rhythm", "Strong", "Hybrid, Sequenced"))

P("Harp Cascade", "A harp with long, bright echoes: glissandi turn into waterfalls.",
  a=S("Keys/Harp", smode="Gate"), b=None,
  amp=(1, 2500, 0, 1500), velocity=60,
  fxs=[dly("Ping-Pong", 188, 45, 28), rev("Hall", 3.5, 28)],
  tags=T("Pluck, Strings", "Beautiful, Organic", "Dreamy, Hopeful", "Arpeggio, Melody", "Soft", "Feedback, Sample-based"))
