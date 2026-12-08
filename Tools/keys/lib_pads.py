from keysgen import *  # noqa: F401,F403

category("PAD")

P("Velvet Darkness", "A soft, dark analogue pad with a velvet low end and a slow-breathing filter.",
  a=W("Basic Shapes", pos=55, uni=5, det=18), b=W("Basic Shapes", pos=33, lvl=45, semi=-12),
  f=("LP 24", 1100, 15, 15), amp=(800, 2000, 100, 2200), env2=(2500, 3000, 60, 2000),
  fxs=[cho(0.25, 40, 30), rev("Hall", 5.0, 32)],
  mods=[lfo(1, "Sine", 0.08, cutoff=0.2)],
  tags=T("Pad, Synth", "Dark, Warm, Vintage", "Dark, Peaceful", "Chords, Atmosphere", "Soft", "Analog, Unison, Modulated"))

P("Ethereal Machine", "Choir air and a turning spectral table: a voice made of gears and light.",
  a=S("Choir Air"), b=W("Spectral", pos=20, uni=4, det=15, lvl=45),
  f=("LP 12", 4500, 10), amp=(1000, 2000, 100, 2500), env2=(5000, 4000, 80, 2000), posenv=60,
  fxs=[dly("Ping-Pong", 500, 35, 18), rev("Shimmer", 6.0, 32, shimmer=25)],
  tags=T("Pad, Choir", "Ethereal, Mechanical", "Dreamy, Futuristic", "Atmosphere", "Soft", "Hybrid, Evolving, Shimmer"))

P("Frozen Glass", "Glass pad granulated into frost, with a crystalline FM bell layer on the top.",
  a=S("Glass Pad", gran=1, gpos=30, gsize=90, gdens=7, gposrand=40, gspread=90), b=W("FM Bell", pos=50, lvl=25, semi=12),
  amp=(700, 2000, 100, 2500),
  fxs=[rev("Hall", 6.0, 36)],
  tags=T("Pad, Texture", "Glassy, Ethereal, Beautiful", "Dreamy", "Atmosphere", "Soft", "Granular, Hybrid"))

P("Deep Atmosphere", "A huge, slow pad: low saws and a stretched choir drifting under a long hall.",
  a=W("Basic Shapes", pos=66, uni=6, det=22, semi=-12), b=S("Choir Air", lvl=40, stretch=250),
  f=("LP 24", 1400, 12), amp=(1500, 2000, 100, 3000),
  fxs=[rev("Hall", 8.0, 40)],
  mods=[lfo(1, "Drift", 0.06, cutoff=0.25)],
  tags=T("Pad", "Dark, Wide", "Mysterious, Peaceful", "Atmosphere, Background", "Soft", "Stretched, Hybrid"))

P("Luminous", "A bright, shining pad of harmonics an octave apart, opening slowly into a shimmer.",
  a=W("Harmonics", pos=60, uni=4, det=14), b=W("Harmonics", pos=80, uni=4, det=14, lvl=40, semi=12),
  f=("LP 12", 3500, 8, 20), amp=(600, 2000, 100, 2000), env2=(4000, 3000, 80, 2000), posenv=30,
  fxs=[cho(0.3, 30, 25), rev("Shimmer", 6.0, 30, shimmer=30)],
  tags=T("Pad, Synth", "Bright, Beautiful, Ethereal", "Hopeful, Spiritual", "Chords, Atmosphere", "Soft", "Wavetable, Shimmer"))

P("Black Velvet", "A heavy, plush pad with a sub layer and a dark phaser: luxurious and low.",
  a=W("Formant", pos=40, uni=4, det=16), b=W("Basic Shapes", pos=0, lvl=40, semi=-12),
  f=("LP 24", 900, 18), amp=(700, 2000, 100, 2000),
  fxs=[pha(0.06, 60, 40, 35), rev("Hall", 5.0, 30)],
  tags=T("Pad", "Dark, Warm", "Romantic, Dark", "Chords, Atmosphere", "Moderate", "Formant, Modulated"))

P("Slow Motion", "A pad whose wavetables crawl from one end to the other over ten seconds.",
  a=W("Digital", pos=0, uni=3, det=12), b=W("Spectral", pos=100, uni=3, det=12, lvl=50),
  f=("LP 12", 2600, 12), amp=(1200, 2000, 100, 2500), env2=(10000, 2000, 100, 3000), posenv=90,
  fxs=[rev("Hall", 6.0, 34)],
  tags=T("Pad, Synth", "Digital, Ethereal", "Dreamy, Mysterious", "Atmosphere", "Soft", "Evolving, Wavetable"))

P("Distant Light", "A faraway, high pad of glass bells and air through tape echoes.",
  a=S("Textures/Glass Bells"), b=S("Designed/Breath Pad", lvl=40, semi=12),
  f=("HP 12", 400, 8), amp=(1500, 2000, 100, 3000),
  fxs=[dly("Tape", 800, 45, 25), rev("Hall", 7.0, 38)],
  tags=T("Pad, Texture", "Ethereal, Beautiful", "Hopeful, Dreamy", "Atmosphere, Background", "Subtle", "Layered, Feedback"))

P("Evolving Matter", "Two tables morphing at different rates, never quite repeating: a living pad.",
  a=W("Synth/Granular", pos=20, uni=3, det=12), b=W("Synth/Snippets", pos=60, uni=3, det=12, lvl=50),
  f=("LP 12", 2800, 15), amp=(900, 2000, 100, 2500),
  fxs=[cho(0.2, 35, 25), rev("Hall", 5.0, 32)],
  mods=[lfo(1, "Triangle", 0.07, apos=0.4), lfo(2, "Drift", 0.11, bpos=0.4, cutoff=0.15)],
  tags=T("Pad, Texture", "Experimental, Digital", "Mysterious", "Atmosphere", "Moderate", "Wavetable, Modulated, Evolving"))

P("Dream Sequence", "A soft pad that pulses gently in dotted eighths: lullaby motion.",
  a=W("Basic Shapes", pos=33, uni=3, det=10), b=S("Felt Keys", lvl=35, smode="Gate"),
  f=("LP 12", 2400, 10), amp=(300, 1500, 100, 1500),
  fxs=[mot("Dotted", "1/8", 45, smooth=60), dly("Ping-Pong", 375, 35, 20), rev("Hall", 4.0, 30)],
  tags=T("Pad, Keys", "Warm, Beautiful", "Dreamy, Peaceful", "Rhythm, Atmosphere", "Soft", "Sequenced, Hybrid"))

P("Endless Sky", "A wide, open major-feeling pad with a fifth on top and a long shimmer.",
  a=W("Basic Shapes", pos=66, uni=6, det=24), b=W("Harmonics", pos=50, uni=3, det=12, lvl=35, semi=19),
  f=("LP 12", 4500, 8), amp=(900, 2000, 100, 2800),
  fxs=[cho(0.2, 35, 25), rev("Shimmer", 8.0, 34, shimmer=30, shift="Octave + fifth")],
  tags=T("Pad", "Bright, Wide, Ethereal", "Hopeful, Peaceful", "Chords, Atmosphere", "Soft", "Unison, Shimmer"))

P("Hollow Space", "A pad of hollow odd harmonics with a comb resonance, like wind through a tube.",
  a=W("Harmonics", pos=10, uni=3, det=10, hamt=40, hoddeven=-80), noise=8,
  f=("Comb +", 500, 45), amp=(1000, 2000, 100, 2500),
  fxs=[rev("Hall", 6.0, 34)],
  mods=[lfo(1, "Sine", 0.05, cutoff=0.3)],
  tags=T("Pad, Texture", "Ethereal, Experimental", "Mysterious", "Atmosphere", "Soft", "Resonance, Modulated"))

P("Angelic Machine", "A choir 'ah' with a vocoder-like formant wave on top: angels built in a lab.",
  a=S("Designed/Choir Ah"), b=W("Formant", pos=70, uni=3, det=10, lvl=40, semi=12),
  f=("LP 12", 5000, 8), amp=(600, 2000, 100, 2200),
  fxs=[cho(0.3, 30, 20), rev("Hall", 5.0, 32)],
  tags=T("Choir, Pad", "Ethereal, Digital", "Spiritual, Futuristic", "Chords, Atmosphere", "Soft", "Formant, Hybrid"))

P("Dark Bloom", "A dark pad that blooms open over a few seconds and closes again on release.",
  a=W("Growl", pos=80, uni=4, det=14), b=W("Basic Shapes", pos=40, uni=3, det=10, lvl=40),
  f=("LP 24", 400, 20, 60), amp=(600, 2000, 100, 1800), env2=(3500, 2000, 80, 1500), posenv=-50,
  fxs=[rev("Hall", 5.0, 30)],
  tags=T("Pad", "Dark, Warm", "Dark, Romantic", "Chords, Atmosphere", "Moderate", "Filtering, Evolving"))

P("Soft Focus", "A mellow, slightly blurred pad with tape wobble: everything a little out of focus.",
  a=W("Basic Shapes", pos=40, uni=4, det=20), b=S("Felt Keys", lvl=30, smode="Gate"),
  f=("LP 12", 1800, 8), amp=(400, 1500, 100, 1600),
  fxs=[dly("Tape", 400, 20, 12, mod=70), cho(0.15, 50, 35), rev("Plate", 3.0, 28)],
  tags=T("Pad", "Warm, Vintage", "Nostalgic, Dreamy", "Chords, Background", "Soft", "Analog, Modulated"))

P("Eternal", "An unending organ-and-string swell with a freeze reverb: one chord forever.",
  a=S("Textures/Organ Smear"), b=S("Textures/Frozen Cellos", lvl=50),
  amp=(1500, 2000, 100, 4000),
  fxs=[rev("Hall", 10.0, 42)],
  tags=T("Pad, Organ, Strings", "Ethereal, Beautiful", "Spiritual, Peaceful", "Atmosphere, Drone", "Soft", "Stretched, Layered"))

P("Weightless", "A floating sine-and-air pad with no bottom: suspension in zero gravity.",
  a=W("Basic Shapes", pos=0, uni=4, det=10), b=S("Designed/Breath Pad", lvl=35, semi=12),
  f=("HP 12", 200, 5), amp=(1200, 2000, 100, 3000),
  fxs=[dly("Ping-Pong", 600, 40, 20), rev("Shimmer", 7.0, 36, shimmer=20)],
  tags=T("Pad", "Ethereal, Clean", "Dreamy, Peaceful", "Atmosphere", "Subtle", "Shimmer, Hybrid"))

P("Fragile", "A delicate, thin pad of high harmonics that wavers like a candle flame.",
  a=W("Harmonics", pos=90, uni=2, det=6), b=None,
  f=("LP 12", 6000, 5), amp=(800, 2000, 100, 2000),
  fxs=[cho(0.4, 30, 20), rev("Hall", 4.0, 30)],
  mods=[lfo(1, "Drift", 0.4, alvl=0.15)],
  tags=T("Pad", "Beautiful, Ethereal", "Intimate, Sad", "Atmosphere, Chords", "Subtle", "Modulated"))

P("The Deep", "A submerged pad: low, wet, and moving in slow currents of filter and phase.",
  a=W("Spectral", pos=10, uni=4, det=16, semi=-12), b=S("Textures/Growl Haze", lvl=30),
  f=("LP 24", 700, 25), amp=(1200, 2000, 100, 2500),
  fxs=[pha(0.04, 80, 55, 40), rev("Hall", 7.0, 36)],
  mods=[lfo(1, "Sine", 0.05, cutoff=0.3)],
  tags=T("Pad, Texture", "Dark, Ethereal", "Mysterious, Dark", "Atmosphere, Drone", "Soft", "Hybrid, Modulated"))

P("Afterglow", "A warm, glowing pad with a slowly dimming brightness after each chord.",
  a=W("Basic Shapes", pos=66, uni=4, det=16), b=W("PWM", pos=50, uni=2, det=8, lvl=40),
  f=("LP 24", 1600, 12, 35), amp=(400, 3000, 80, 2000), env2=(200, 5000, 30, 2000),
  fxs=[cho(0.3, 40, 30), rev("Hall", 4.5, 30)],
  tags=T("Pad, Synth", "Warm, Vintage, Beautiful", "Nostalgic, Hopeful", "Chords", "Soft", "Analog, Filtering"))

P("Polar Drift", "Shimmering cold pad of detuned pulse waves drifting apart and back together.",
  a=W("PWM", pos=30, uni=5, det=28), b=W("PWM", pos=70, uni=5, det=28, lvl=50, semi=12),
  f=("LP 12", 3000, 8), amp=(900, 2000, 100, 2500),
  fxs=[cho(0.15, 50, 35), rev("Hall", 6.0, 34)],
  mods=[lfo(1, "Triangle", 0.09, apos=0.4, bpos=-0.4)],
  tags=T("Pad, Synth", "Wide, Ethereal", "Melancholic, Dreamy", "Atmosphere, Chords", "Soft", "Unison, Modulated"))
