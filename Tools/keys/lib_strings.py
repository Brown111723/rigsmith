from keysgen import *  # noqa: F401,F403

category("STR")

P("Solo Violin", "A single sampled violin with legato glide and a natural hall: for simple, expressive lines.",
  a=S("Strings/Solo Violin", lstart=35, lend=85, lxfade=50), b=None,
  amp=(80, 1500, 95, 700), velocity=60, vmode="Legato", glide=60,
  fxs=[rev("Hall", 3.0, 24)],
  tags=T("Violin, Strings", "Organic, Emotional", "Romantic, Sad", "Melody, Solo", "Soft", "Sample-based, Glide"))

P("Dark Violin", "A violin layered with a slowly evolving dark wavetable: haunting melodies and atmospheric scoring.",
  a=S("Strings/Solo Violin", lstart=35, lend=85, lxfade=50), b=W("Spectral", pos=20, uni=3, det=12, lvl=25, semi=-12),
  f=("LP 12", 4000, 8), amp=(120, 1500, 95, 1200), env2=(4000, 3000, 70, 1500), posenv=50, velocity=60, vmode="Legato", glide=60,
  fxs=[rev("Hall", 4.5, 30)],
  tags=T("Violin, Strings", "Dark, Haunting, Emotional", "Melancholic, Dark", "Melody, Atmosphere", "Moderate", "Hybrid, Evolving"))

P("Emotional Cello", "Sampled cellos with a slow swell on each note: warm, full and sorrowful.",
  a=S("Strings/Cellos", lstart=35, lend=85, lxfade=60), b=None,
  amp=(250, 1500, 100, 1200), velocity=50, vmode="Legato", glide=40,
  fxs=[rev("Hall", 4.0, 28)],
  tags=T("Cello, Strings", "Warm, Emotional", "Sad, Romantic", "Melody", "Moderate", "Sample-based, Glide"))

P("Low Cello", "Cellos and contrabass an octave apart for low, dark lines and pedal notes.",
  a=S("Strings/Cellos", lstart=35, lend=85, lxfade=60), b=S("Strings/Contrabass", lvl=50, lstart=30, lend=85, lxfade=60),
  f=("LP 12", 3000, 8), amp=(150, 1500, 100, 1200),
  fxs=[rev("Hall", 4.0, 26)],
  tags=T("Cello, Strings", "Dark, Warm", "Dark, Melancholic", "Bassline, Melody", "Moderate", "Layered, Sample-based"))

P("Cinematic Strings", "Violins, violas and cellos together in a big hall: a full section for chords.",
  a=S("Strings/Violins", lstart=35, lend=85, lxfade=60), b=S("Strings/Violas", lvl=55, lstart=35, lend=85, lxfade=60, semi=-12),
  amp=(300, 1500, 100, 1500), sub=0,
  fxs=[rev("Hall", 4.5, 30)],
  tags=T("Strings, Violin, Viola", "Emotional, Powerful, Beautiful", "Epic, Hopeful", "Chords", "Moderate", "Layered, Sample-based"))

P("Tension Strings", "Tremolo strings an octave apart with a cold sync shimmer: suspense held for a long time.",
  a=S("Strings/Violins Tremolo", lstart=30, lend=90, lxfade=50), b=S("Strings/Cellos Tremolo", lvl=55, lstart=30, lend=90, lxfade=50, semi=-12),
  amp=(400, 1500, 100, 1500),
  fxs=[rev("Hall", 4.0, 28)],
  tags=T("Strings", "Dark, Organic", "Tense", "Atmosphere, Chords", "Moderate", "Layered, Sample-based"))

P("Pulsing Strings", "Spiccato violins and cellos in sixteenths: the driving string ostinato of an action cue.",
  a=S("Strings/Violins Spiccato", smode="One-shot"), b=S("Strings/Cellos Spiccato", lvl=60, smode="One-shot", semi=-12),
  amp=(1, 300, 0, 150), velocity=70,
  fxs=[mot("Pulse 16ths", "1/16", 35), rev("Hall", 2.5, 20)],
  tags=T("Strings", "Powerful, Organic", "Tense, Epic", "Rhythm, Sequence", "Strong", "Sequenced, Layered"))
