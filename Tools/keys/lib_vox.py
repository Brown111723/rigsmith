from keysgen import *  # noqa: F401,F403

category("VOX")

P("Ethereal Choir", "A soft 'oo' choir with a high 'ah' above it, washed in shimmer: angelic and still.",
  a=S("Designed/Choir Oo"), b=S("Designed/Choir Ah", lvl=40, semi=12),
  f=("LP 12", 6000, 5), amp=(600, 2000, 100, 2500),
  fxs=[rev("Shimmer", 6.0, 34, shimmer=20)],
  tags=T("Choir", "Ethereal, Beautiful", "Spiritual, Peaceful", "Chords, Atmosphere", "Soft", "Layered, Shimmer"))

P("Cinematic Brass", "Trumpet and trombone together, bright and bold: a playable heroic brass section.",
  a=S("Brass/Trumpet", lstart=40, lend=85, lxfade=50), b=S("Brass/Trombone", lvl=60, lstart=40, lend=85, lxfade=50, semi=-12),
  f=("LP 12", 2500, 8, 40), amp=(40, 1500, 95, 600), env2=(150, 1000, 60, 500), velocity=70,
  fxs=[comp(-18, 3), rev("Hall", 3.5, 26)],
  tags=T("Brass", "Powerful, Bright", "Triumphant, Epic", "Melody, Chords", "Strong", "Layered, Sample-based"))

P("Low Horn", "A French horn an octave down with a tuba underneath: dark, round and noble.",
  a=S("Brass/French Horn", lstart=40, lend=85, lxfade=50, semi=-12), b=S("Brass/Tuba", lvl=50, lstart=40, lend=85, lxfade=50, semi=-12),
  f=("LP 12", 1800, 8, 20), amp=(120, 1500, 95, 900), velocity=60,
  fxs=[rev("Hall", 4.0, 28)],
  tags=T("Brass", "Dark, Warm", "Epic, Melancholic", "Melody, Chords", "Moderate", "Layered, Sample-based"))

P("Haunting Vocal Texture", "A single voice granulated into whispers and drifting across the stereo field.",
  a=S("Designed/Choir Ah", gran=1, gpos=50, gsize=320, gdens=4, gposrand=70, gspread=100), b=W("Formant", pos=60, lvl=20),
  f=("LP 12", 4000, 8), amp=(900, 2000, 100, 3000),
  fxs=[dly("Ping-Pong", 600, 40, 22), rev("Hall", 6.0, 36)],
  tags=T("Choir, Texture", "Haunting, Ethereal", "Mysterious, Spiritual", "Atmosphere", "Subtle", "Granular, Hybrid"))

P("Woodwind Ensemble", "Flute, clarinet and bassoon in octaves: a gentle, pastoral woodwind section.",
  a=S("Woodwinds/Flute", lstart=35, lend=85, lxfade=50), b=S("Woodwinds/Bassoon", lvl=45, lstart=35, lend=85, lxfade=50, semi=-12),
  amp=(80, 1500, 95, 700), velocity=60,
  fxs=[rev("Hall", 3.0, 24)],
  tags=T("Woodwinds", "Organic, Beautiful", "Peaceful, Hopeful", "Chords, Melody", "Soft", "Layered, Sample-based"))
