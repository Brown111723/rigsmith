from keysgen import *  # noqa: F401,F403

category("LED")

P("Burning Lead", "A warm saw lead with a driven ladder filter that burns brighter the harder you play.",
  a=W("Basic Shapes", pos=66, uni=2, det=10), b=W("Basic Shapes", pos=100, lvl=40, fine=-7),
  f=("Ladder", 2200, 30, 30, 40), amp=(3, 600, 90, 250), env2=(2, 500, 40, 250), vmode="Legato", glide=35, velocity=60,
  fxs=[od("Tube Screamer", 6, 6, -8), dly("Tape", 375, 30, 16), rev("Plate", 1.6, 14)],
  tags=T("Synth, Lead", "Warm, Distorted, Vintage", "Triumphant", "Lead, Solo", "Strong", "Analog, Glide, Resonance"))

P("Dark Prophet", "A low, hollow formant lead that speaks in vowels as it moves: a voice from the dark.",
  a=W("Formant", pos=30, uni=2, det=8), b=W("Basic Shapes", pos=66, lvl=35, semi=-12),
  f=("Vowel O", 1100, 45), amp=(10, 800, 95, 400), vmode="Legato", glide=70,
  fxs=[dly("Ping-Pong", 500, 35, 20), rev("Hall", 3.0, 22)],
  mods=[lfo(1, "Triangle", 0.25, apos=0.4, cutoff=0.2)],
  tags=T("Synth, Lead", "Dark, Haunting", "Mysterious, Dark", "Lead, Melody", "Moderate", "Formant, Modulated, Glide"))

P("Analog Screamer", "A hard-synced square with a screaming sync edge and a filter sweep on every note: classic analogue lead.",
  a=W("Basic Shapes", pos=100, sync=20), b=W("Basic Shapes", pos=66, lvl=35, fine=5),
  f=("LP 24", 4500, 25, 15), amp=(2, 500, 90, 250), env2=(2, 700, 20, 250), vmode="Legato", glide=30,
  fxs=[od("OCD", 5, 6, -8), dly("Digital", 300, 25, 14)],
  tags=T("Synth, Lead", "Vintage, Bright, Aggressive", "Triumphant", "Lead, Solo", "Strong", "Analog, Glide"))

P("Electric Horizon", "A wide, bright lead with a shimmer tail: an anthem in the sunset.",
  a=W("Basic Shapes", pos=66, uni=5, det=22), b=W("Harmonics", pos=60, lvl=35, semi=12),
  f=("LP 12", 6000, 10), amp=(10, 800, 90, 500), vmode="Legato", glide=25,
  fxs=[cho(0.4, 30, 25), dly("Ping-Pong", 375, 35, 20), rev("Shimmer", 3.5, 22, shimmer=20)],
  tags=T("Synth, Lead", "Bright, Wide, Modern", "Hopeful, Triumphant", "Lead, Melody", "Moderate", "Unison, Shimmer"))

P("Massive Unison", "Eight detuned saws on each oscillator, an octave apart: the widest lead in the box.",
  a=W("Basic Shapes", pos=66, uni=8, det=40), b=W("Basic Shapes", pos=66, uni=8, det=35, lvl=50, semi=12),
  f=("LP 24", 5000, 15, 15), amp=(4, 600, 90, 300), env2=(2, 600, 50, 300),
  fxs=[rev("Hall", 2.0, 16)],
  tags=T("Synth, Lead", "Wide, Powerful, Bright", "Epic", "Lead, Chords", "Heavy", "Unison"))

P("Glass Edge", "A thin, glassy FM lead with a ringing upper partial: precise and cold.",
  a=W("Basic Shapes", pos=0, fm=30, fmratio=4.0, fmfb=10), b=W("FM Bell", pos=70, lvl=25, semi=24),
  f=("HP 12", 300, 10), amp=(2, 500, 85, 300), vmode="Legato", glide=20,
  fxs=[dly("Digital", 250, 30, 15), rev("Plate", 2.0, 18)],
  tags=T("Synth, Lead", "Glassy, Bright, Digital", "Futuristic", "Lead, Melody", "Moderate", "FM"))

P("Vintage Monster", "A fat three-oscillator style lead: two saws and a square sub, a bit out of tune on purpose.",
  a=W("Basic Shapes", pos=66, uni=2, det=12), b=W("Basic Shapes", pos=100, lvl=50, semi=-12, fine=4),
  f=("Ladder", 2500, 30, 25, 35), amp=(3, 600, 90, 200), env2=(2, 450, 30, 200), vmode="Mono", glide=50,
  fxs=[od("Klon", 5, 5, -6), dly("Tape", 330, 25, 14)],
  mods=[lfo(1, "Drift", 0.3, cutoff=0.08)],
  tags=T("Synth, Lead", "Vintage, Warm", "Nostalgic", "Lead, Solo", "Strong", "Analog, Glide"))

P("Neon Blade", "A bright pulse lead with fast vibrato and a slapback: eighties cyber-noir.",
  a=W("PWM", pos=30, uni=3, det=15), b=W("Basic Shapes", pos=66, lvl=30, semi=12),
  f=("LP 12", 5000, 15), amp=(2, 400, 85, 250), vmode="Legato", glide=20,
  fxs=[cho(0.6, 40, 30), dly("Ping-Pong", 250, 30, 18), rev("Plate", 1.6, 16)],
  mods=[lfo(1, "Sine", 0.5, apos=0.3)],
  tags=T("Synth, Lead", "Bright, Vintage", "Nostalgic, Futuristic", "Lead, Melody", "Moderate", "Modulated, Unison"))

P("Razor Lead", "A hard-clipped saw with a fast envelope snap and a ring of delay: short and sharp.",
  a=W("Basic Shapes", pos=66, ws="Clip", wsdrive=60, uni=2, det=8), b=None,
  f=("LP 24", 2200, 40, 55), amp=(1, 300, 80, 150), env2=(1, 250, 20, 150), vmode="Legato",
  fxs=[dist("DS-1", 5, 6, -14), dly("Digital", 180, 30, 14)],
  tags=T("Synth, Lead", "Aggressive, Bright", "Tense", "Lead, Rhythm", "Strong", "Distortion, Resonance"))

P("Dark Anthem", "A dark, singing lead with an octave below and a long hall: the melody of the villain's theme.",
  a=W("Spectral", pos=40, uni=3, det=12), b=W("Basic Shapes", pos=66, lvl=40, semi=-12),
  f=("LP 24", 2200, 20, 15), amp=(20, 800, 95, 700), vmode="Legato", glide=60,
  fxs=[od("Tube Screamer", 4, 4, -5), rev("Hall", 4.0, 28)],
  tags=T("Synth, Lead", "Dark, Powerful, Emotional", "Epic, Dark", "Lead, Melody", "Strong", "Wavetable, Glide"))

P("Broken Signal", "A chip lead that keeps dropping out and crushing itself: glitched melody.",
  a=W("Synth/Chip 3", pos=30), b=W("Synth/Video Game 1", pos=60, lvl=40, semi=12),
  f=("LP 12", 5000, 15), amp=(1, 300, 85, 200), vmode="Legato", glide=15,
  fxs=[mot("Broken", "1/16", 55), cru(8, 4, 50), dly("Ping-Pong", 188, 30, 15)],
  tags=T("Synth, Lead", "Digital, Experimental", "Futuristic, Happy", "Lead, Melody", "Moderate", "Bitcrushing, Sequenced"))

P("Pure Analog", "One saw, one filter, one envelope: the honest analogue lead.",
  a=W("Basic Shapes", pos=66), b=None,
  f=("LP 24", 3000, 20, 25), amp=(2, 500, 90, 200), env2=(2, 400, 30, 200), vmode="Mono", glide=30, velocity=50,
  fxs=[rev("Room", 1.0, 10)],
  tags=T("Synth, Lead", "Vintage, Clean, Warm", "Peaceful", "Lead", "Moderate", "Analog"))

P("Voltage", "A buzzing digital square with pitch-envelope blips: a lead that crackles with current.",
  a=W("Digital", pos=50, uni=2, det=10, penv=7), b=W("PWM", pos=80, lvl=35),
  f=("LP 24", 3500, 30, 30), amp=(1, 400, 85, 200), env2=(1, 60, 0, 60), vmode="Legato",
  fxs=[cru(10, 2, 30), dly("Digital", 125, 30, 14)],
  tags=T("Synth, Lead", "Digital, Bright", "Futuristic", "Lead", "Strong", "Wavetable, Bitcrushing"))

P("Crystal Lead", "A pure, bell-like lead of sine and FM sparkle with a crystalline reverb.",
  a=W("Basic Shapes", pos=0, uni=2, det=5), b=W("FM Bell", pos=40, lvl=35, semi=12),
  amp=(3, 800, 85, 500), env2=(1, 600, 20, 300), posenv=30, vmode="Legato", glide=30,
  fxs=[dly("Ping-Pong", 375, 35, 22), rev("Shimmer", 4.0, 26, shimmer=25)],
  tags=T("Synth, Lead", "Glassy, Beautiful, Clean", "Dreamy, Hopeful", "Lead, Melody", "Soft", "FM, Shimmer"))

P("Cinematic Solo", "A flute-like lead with breath on the attack and expressive glide: for melodic score lines.",
  a=S("Woodwinds/Flute", lstart=35, lend=85, lxfade=50), b=W("Basic Shapes", pos=0, lvl=30),
  f=("LP 12", 6000, 8), amp=(60, 1000, 95, 600), velocity=60, vmode="Legato", glide=80,
  fxs=[rev("Hall", 3.5, 26)],
  tags=T("Woodwinds, Lead", "Beautiful, Emotional, Organic", "Hopeful, Romantic", "Melody, Solo", "Soft", "Hybrid, Glide"))

P("Retro Machine", "A chip-tune arpeggio lead with an eighth-note echo: eight-bit nostalgia.",
  a=W("Synth/Video Game Basic", pos=40), b=W("Synth/Chip 2", pos=50, lvl=30, semi=12),
  amp=(1, 300, 80, 150), vmode="Legato", glide=10,
  fxs=[dly("Digital", 250, 35, 20)],
  tags=T("Synth, Lead", "Digital, Vintage", "Happy, Nostalgic", "Lead, Arpeggio", "Moderate", "Wavetable"))

P("Wicked Pulse", "A lead that pulses itself in triplets as you hold it: rhythmic, hypnotic, a little sinister.",
  a=W("PWM", pos=60, uni=3, det=15), b=W("Sync", pos=40, lvl=30),
  f=("LP 24", 2600, 35, 20), amp=(2, 500, 95, 200),
  fxs=[mot("Triplet Feel", "1/8T", 70), dly("Ping-Pong", 333, 30, 18), rev("Hall", 2.0, 16)],
  tags=T("Synth, Lead", "Dark, Modern", "Tense", "Lead, Rhythm", "Moderate", "Sequenced"))

P("Electric Soul", "A warm, Rhodes-coloured lead with a vowel bloom and vibrato: soulful and vocal.",
  a=W("Instruments/E-Piano 2", pos=50), b=W("Formant", pos=40, lvl=30),
  f=("Vowel A", 1800, 30), amp=(5, 700, 90, 350), vmode="Legato", glide=40, velocity=60,
  fxs=[cho(0.5, 35, 25), dly("Tape", 375, 25, 15), rev("Plate", 1.8, 16)],
  mods=[lfo(1, "Sine", 5.0, cutoff=0.05)],
  tags=T("Synth, Lead", "Warm, Emotional", "Romantic", "Lead, Melody", "Soft", "Formant, Glide"))

P("Iron Lead", "A heavy, metallic sync-FM lead with a tight crushed grit: industrial melody.",
  a=W("Sync", pos=60, fm=25, fmratio=2.0, sync=30), b=W("Synth/Distorted", pos=30, lvl=35),
  f=("LP 24", 3500, 25, 20), amp=(2, 500, 90, 250), vmode="Legato", glide=25,
  fxs=[pun(30, "Crush", 45, 50), dly("Digital", 250, 25, 14), rev("Room", 1.2, 12)],
  tags=T("Synth, Lead", "Metallic, Aggressive, Mechanical", "Threatening", "Lead", "Heavy", "FM, Distortion"))

P("Whistle in the Dark", "A breathy, whistled sine with a little air and a slow vibrato: lonely and human.",
  a=W("Basic Shapes", pos=0), noise=8,
  f=("Band", 1600, 10), amp=(40, 800, 95, 400), vmode="Legato", glide=60,
  fxs=[dly("Tape", 450, 30, 20), rev("Hall", 3.5, 28)],
  mods=[lfo(1, "Sine", 5.2, cutoff=0.03)],
  tags=T("Synth, Lead", "Ethereal, Haunting", "Melancholic, Intimate", "Melody, Solo", "Soft", "Glide"))

P("Saxophone Ghost", "A breathy, reedy sax wave through a vowel filter and a smoky plate: late-night noir lead.",
  a=W("Instruments/Alto Sax", pos=50), noise=5,
  f=("Vowel O", 1800, 20), amp=(30, 800, 90, 400), vmode="Legato", glide=50, velocity=60,
  fxs=[cho(0.3, 25, 20), rev("Plate", 2.5, 22)],
  tags=T("Woodwinds, Lead", "Warm, Vintage", "Romantic, Mysterious", "Lead, Melody", "Soft", "Wavetable, Formant"))

P("Mono Acid Lead", "A squelchy resonant lead with accent-like envelope bite: the acid line an octave up.",
  a=W("Basic Shapes", pos=80), b=None,
  f=("LP 24", 1200, 65, 55, 25), amp=(1, 300, 80, 120), env2=(1, 220, 0, 120), vmode="Legato", glide=70,
  fxs=[dist("RAT", 3, 6, -8), dly("Ping-Pong", 375, 30, 15)],
  tags=T("Synth, Lead", "Vintage, Aggressive", "Futuristic", "Lead, Sequence", "Strong", "Resonance, Glide"))
