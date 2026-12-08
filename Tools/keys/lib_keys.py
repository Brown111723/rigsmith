from keysgen import *  # noqa: F401,F403

category("KEY")

P("Felt Piano", "A soft, close felt piano with the hammers muffled: intimate, for quiet writing.",
  a=S("Felt Keys", smode="Gate"), b=None,
  f=("LP 12", 2400, 5, 25), amp=(3, 4000, 15, 900), env2=(1, 1500, 0, 600), velocity=80,
  fxs=[comp(-22, 2), rev("Room", 1.6, 18)],
  tags=T("Piano, Keys", "Warm, Organic", "Intimate, Peaceful", "Melody, Chords", "Soft", "Sample-based"))

P("Dark Felt Piano", "The felt piano pitched darker and drowned in a long, dark hall.",
  a=S("Felt Keys", smode="Gate", formant=-4), b=W("Basic Shapes", pos=0, lvl=15, semi=-12),
  f=("LP 12", 1500, 5, 20), amp=(3, 4500, 15, 1500), env2=(1, 1500, 0, 600), velocity=80,
  fxs=[rev("Hall", 4.5, 32, damping=75)],
  tags=T("Piano, Keys", "Dark, Emotional", "Melancholic, Intimate", "Melody, Chords", "Soft", "Sample-based, Hybrid"))

P("Cinematic Piano", "The upright with a sub-octave shadow and a big hall: a single note that fills the room.",
  a=S("Keys/Upright Piano", smode="Gate"), b=S("Keys/Upright Piano", lvl=30, smode="Gate", semi=-12),
  f=("LP 12", 6000, 5, 15), amp=(2, 5000, 10, 2000), env2=(1, 1200, 0, 500), velocity=75,
  fxs=[rev("Hall", 5.0, 32)],
  tags=T("Piano", "Emotional, Beautiful", "Epic, Melancholic", "Melody, Chords", "Moderate", "Layered, Sample-based"))

P("Broken Piano", "An out-of-tune, crushed piano with a wobbling tape echo: beautiful damage.",
  a=S("Keys/Upright Piano", smode="Gate", uni=2, det=18), b=None,
  f=("LP 12", 3500, 8), amp=(2, 4000, 10, 1200), velocity=70,
  fxs=[cru(10, 3, 40), dly("Tape", 420, 35, 22, mod=80), rev("Plate", 2.5, 24)],
  tags=T("Piano", "Vintage, Experimental", "Nostalgic, Sad", "Melody", "Soft", "Bitcrushing, Modulated, Sample-based"))

P("Warm Electric Piano", "A mellow tine piano wavetable with a gentle tremolo and chorus.",
  a=W("Instruments/E-Piano 1", pos=50), b=W("Basic Shapes", pos=0, lvl=25),
  f=("LP 12", 3500, 5, 25), amp=(2, 3500, 20, 500), env2=(1, 800, 0, 300), velocity=80,
  fxs=[trem(4.0, 25, stereo=1), cho(0.5, 30, 20), rev("Room", 1.4, 14)],
  tags=T("Electric Piano, Keys", "Warm, Vintage", "Romantic, Peaceful", "Chords", "Soft", "Wavetable, Modulated"))

P("Dark Rhodes", "A low, gritty electric piano through a phaser and a dark plate: smoky late-night chords.",
  a=W("Instruments/E-Piano 2", pos=60), b=W("FM Bell", pos=20, lvl=20),
  f=("LP 12", 1800, 8, 30), amp=(2, 3500, 25, 600), env2=(1, 600, 0, 300), velocity=80,
  fxs=[od("Tube Screamer", 3, 3, -4), pha(0.3, 50, 30, 35), rev("Plate", 2.5, 22)],
  tags=T("Electric Piano, Keys", "Dark, Vintage, Warm", "Mysterious, Romantic", "Chords", "Moderate", "Wavetable, Distortion"))

P("Ambient Piano", "The upright with slow echoes and a shimmer: notes that keep ringing after you let go.",
  a=S("Keys/Upright Piano", smode="Gate"), b=None,
  amp=(2, 5000, 10, 2500), velocity=70,
  fxs=[dly("Ping-Pong", 500, 45, 25), rev("Shimmer", 6.0, 32, shimmer=20)],
  tags=T("Piano", "Ethereal, Beautiful", "Dreamy, Peaceful", "Melody, Atmosphere", "Soft", "Shimmer, Feedback"))

P("Piano Atmosphere", "Piano over a slowly rising breath pad: the chord has air under it.",
  a=S("Keys/Upright Piano", smode="Gate"), b=S("Designed/Breath Pad", lvl=40),
  f=("LP 12", 5000, 5), amp=(3, 4000, 40, 2000), velocity=70,
  fxs=[rev("Hall", 4.5, 30)],
  tags=T("Piano, Texture", "Ethereal, Emotional", "Melancholic, Dreamy", "Chords, Atmosphere", "Soft", "Layered, Hybrid"))

P("Glass Piano", "A piano with a glassy FM bell an octave up: sparkle on every attack.",
  a=S("Keys/Upright Piano", smode="Gate"), b=W("FM Bell", pos=40, lvl=30, semi=12),
  amp=(2, 4000, 10, 1500), env2=(1, 1000, 0, 500), posenv=30, velocity=70,
  fxs=[rev("Hall", 3.5, 26)],
  tags=T("Piano, Bells", "Glassy, Bright, Beautiful", "Hopeful, Dreamy", "Melody", "Moderate", "Hybrid, FM"))

P("Prepared Piano", "A piano with bolts on the strings: damped, metallic and percussive.",
  a=S("Keys/Upright Piano", smode="Gate"), b=S("Designed/Anvil", lvl=30, smode="One-shot", semi=12),
  f=("Comb -", 2500, 40), amp=(1, 1500, 0, 400), velocity=75,
  fxs=[rev("Room", 1.2, 14)],
  tags=T("Piano, Percussion", "Metallic, Experimental", "Mysterious", "Rhythm, Melody", "Moderate", "Resonance, Hybrid"))

P("Piano and Strings", "Piano on the attack, violins swelling in behind it: a whole arrangement in one hand.",
  a=S("Keys/Upright Piano", smode="Gate"), b=S("Strings/Violins", lvl=40, lstart=35, lend=85, lxfade=60),
  amp=(3, 4000, 60, 1500), velocity=70,
  fxs=[rev("Hall", 4.0, 28)],
  tags=T("Piano, Strings", "Emotional, Beautiful", "Romantic, Hopeful", "Chords, Melody", "Moderate", "Layered, Sample-based"))

P("Mechanical Piano", "A piano gated into a ticking sixteenth pattern: the player piano of a broken machine.",
  a=S("Keys/Upright Piano", smode="Gate"), b=None,
  amp=(1, 3000, 20, 600), velocity=60,
  fxs=[mot("Machine", "1/16", 60), dly("Ping-Pong", 250, 25, 15), rev("Room", 1.4, 14)],
  tags=T("Piano", "Mechanical, Experimental", "Tense", "Rhythm, Sequence", "Moderate", "Sequenced, Sample-based"))

P("Dream Keys", "A soft electric piano with long delays and a chorus wash: chords that float.",
  a=W("Instruments/E-Piano 1", pos=40), b=W("Harmonics", pos=50, lvl=25, semi=12),
  f=("LP 12", 3000, 5), amp=(5, 3500, 30, 1500), velocity=70,
  fxs=[cho(0.3, 45, 35), dly("Ping-Pong", 500, 40, 25), rev("Hall", 4.0, 30)],
  tags=T("Electric Piano, Keys", "Ethereal, Warm", "Dreamy", "Chords", "Soft", "Wavetable, Feedback"))

P("Deep Organ", "A church organ with the pedal two octaves down: full and solemn.",
  a=S("Keys/Organ"), b=S("Keys/Organ Pedal", lvl=55, semi=-24),
  amp=(20, 1000, 100, 1200),
  fxs=[rev("Hall", 5.0, 30)],
  tags=T("Organ", "Powerful, Warm", "Spiritual, Epic", "Chords", "Strong", "Layered, Sample-based"))

P("Dark Organ", "A drawbar organ, filtered dark with a slow rotary and a little drive.",
  a=W("Instruments/Organ 3", pos=50), b=W("Organ", pos=20, lvl=40, semi=-12),
  f=("LP 12", 1800, 8), amp=(5, 800, 100, 200),
  fxs=[od("Klon", 3, 3, -3), rot("Slow"), rev("Room", 1.6, 16)],
  tags=T("Organ, Keys", "Dark, Vintage", "Mysterious", "Chords", "Moderate", "Wavetable, Modulated"))

P("Clavinet Funk", "A bright, percussive clavinet with an auto-wah-like envelope: rhythm keys.",
  a=W("Instruments/Clavinet", pos=50), b=None,
  f=("Band", 1200, 35, 50), amp=(1, 800, 30, 100), env2=(1, 250, 0, 100), velocity=80,
  fxs=[comp(-18, 4), pha(0.6, 40, 30, 25)],
  tags=T("Keys", "Bright, Vintage", "Happy", "Rhythm, Chords", "Moderate", "Wavetable, Filtering"))
