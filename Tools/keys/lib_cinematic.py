from keysgen import *  # noqa: F401,F403

category("CIN")

P("Dark Horizon", "Low cellos with a slow spectral wave rising behind them: the opening shot of a dark film.",
  a=S("Strings/Cellos", lstart=35, lend=85, lxfade=60), b=W("Spectral", pos=10, uni=3, det=14, lvl=40),
  f=("LP 12", 3000, 10), amp=(400, 1500, 100, 1500), env2=(5000, 3000, 80, 2000), posenv=55,
  fxs=[rev("Hall", 5.0, 30)],
  tags=T("Cello, Strings, Texture", "Dark, Emotional", "Dark, Epic", "Atmosphere, Chords", "Moderate", "Hybrid, Evolving"))

P("Apocalyptic Rise", "A riser over a swelling growl wave, distortion opening as it climbs: the build before the drop.",
  a=S("Designed/Riser", smode="One-shot"), b=W("Growl", pos=0, uni=4, det=22, lvl=55),
  f=("LP 24", 600, 30, 70), amp=(10, 5000, 100, 800), env2=(5000, 500, 100, 800), posenv=70,
  fxs=[dist("Big Muff", 5, 5, -16), rev("Hall", 4.0, 24)],
  tags=T("FX, Synth", "Powerful, Distorted", "Apocalyptic, Epic", "Transition", "Extreme", "Evolving, Hybrid, Distortion"))

P("Eternal Descent", "A downlifter that never quite lands: falling layers through a long shimmer-down reverb.",
  a=S("Designed/Downlifter", smode="One-shot"), b=W("Harmonics", pos=60, uni=3, det=18, lvl=40, penv=-12),
  f=("LP 12", 6000, 10, -30), amp=(5, 3500, 0, 1500), env2=(1, 3500, 0, 1500),
  fxs=[dly("Tape", 600, 45, 22), rev("Shimmer", 8.0, 35, shimmer=30, shift="Octave down")],
  tags=T("FX, Texture", "Dark, Ethereal", "Melancholic, Apocalyptic", "Transition", "Strong", "Shimmer, Hybrid"))

P("The Awakening", "Glass bells and a choir 'ah' blooming together: a sunrise cue with a hint of unease.",
  a=S("Textures/Glass Bells"), b=S("Designed/Choir Ah", lvl=50),
  f=("LP 12", 5000, 8), amp=(600, 2000, 100, 2500),
  fxs=[cho(0.2, 35, 30), rev("Shimmer", 7.0, 32, shimmer=25)],
  tags=T("Choir, Bells", "Ethereal, Beautiful", "Hopeful, Spiritual", "Atmosphere, Chords", "Soft", "Layered, Shimmer"))

P("Cinematic Tension", "Tremolo violins and a beating sync wave in a slow-gated pulse: hold one note and wait.",
  a=S("Strings/Violins Tremolo", lstart=30, lend=90, lxfade=50), b=W("Sync", pos=50, lvl=30, fine=12),
  f=("LP 12", 5000, 8), amp=(300, 1500, 100, 1200),
  fxs=[mot("Swell", "1/8", 40, smooth=70), rev("Hall", 3.5, 26)],
  tags=T("Strings, Violin", "Dark, Emotional", "Tense", "Atmosphere, Background", "Moderate", "Hybrid, Sequenced"))

P("Massive Impact", "Big drum, sub boom and a crushed parallel smash: the hit for the title card.",
  a=S("Percussion/Big Drum", smode="One-shot"), b=S("Scoring/Sub Boom", lvl=70, smode="One-shot"),
  amp=(1, 3000, 0, 2500), velocity=60,
  fxs=[pun(55, "Smash", 60, 45), rev("Hall", 4.5, 26)],
  tags=T("Percussion, FX", "Powerful, Dark", "Epic", "Impact", "Extreme", "Layered, Distortion"))

P("Forgotten Kingdom", "A harp and a hollow formant pad, distant and old: fantasy with dust on it.",
  a=S("Keys/Harp", smode="Gate"), b=W("Formant", pos=40, uni=3, det=12, lvl=35),
  f=("LP 12", 4500, 10), amp=(5, 3000, 40, 1500), env2=(800, 2000, 50, 1000), posenv=25,
  fxs=[dly("Tape", 500, 35, 20), rev("Hall", 5.0, 32)],
  tags=T("Pluck, Pad", "Ethereal, Beautiful", "Nostalgic, Mysterious", "Melody, Arpeggio", "Soft", "Hybrid, Layered"))

P("The Last Stand", "French horn and trombone growl with a low saw underneath: the heroic, wounded theme.",
  a=S("Brass/French Horn", lstart=40, lend=85, lxfade=50), b=S("Brass/Trombone Growl", lvl=45, semi=-12),
  f=("LP 12", 3500, 8), amp=(60, 1500, 95, 700), velocity=70,
  fxs=[comp(-18, 3), rev("Hall", 4.0, 28)],
  tags=T("Brass", "Powerful, Emotional", "Epic, Triumphant", "Melody, Chords", "Strong", "Layered, Sample-based"))

P("Dark Matter", "A heavy, hovering mass: sub and growl haze drifting through a slow phaser.",
  a=S("Textures/Growl Haze"), b=W("Basic Shapes", pos=0, semi=-12, lvl=50),
  f=("LP 24", 1200, 20), amp=(1000, 2000, 100, 2500), sub=30,
  fxs=[pha(0.05, 70, 45, 40), rev("Hall", 6.0, 30)],
  mods=[lfo(1, "Drift", 0.08, cutoff=0.3)],
  tags=T("Texture, Bass", "Dark, Powerful", "Mysterious, Dark", "Drone, Atmosphere", "Strong", "Hybrid, Evolving"))

P("Fallen Empire", "Organ smear and tuba staccato in a slow gallop: the march of something old and broken.",
  a=S("Textures/Organ Smear"), b=S("Brass/Tuba Staccato", lvl=60, smode="One-shot", semi=-12),
  f=("LP 12", 4000, 10), amp=(100, 1200, 100, 1000),
  fxs=[mot("Gallop", "1/8", 45), rev("Hall", 4.5, 28)],
  tags=T("Organ, Brass", "Dark, Powerful", "Epic, Melancholic", "Rhythm, Chords", "Strong", "Layered, Sequenced"))

P("Distant Thunder", "Timpani rumble and big drum, far off, filtered and tremoloed: weather on the horizon.",
  a=S("Textures/Timpani Rumble"), b=S("Percussion/Big Drum", lvl=40, smode="One-shot", semi=-12),
  f=("LP 24", 900, 10), amp=(500, 2000, 100, 3000),
  fxs=[trem(0.3, 40), rev("Hall", 7.0, 38)],
  tags=T("Percussion, Texture", "Dark, Powerful", "Threatening, Epic", "Atmosphere, Background", "Moderate", "Layered, Sample-based"))

P("Abyssal", "Contrabass and a sub sine two octaves down, with a bowed-metal shimmer far above: depth without mud.",
  a=S("Strings/Contrabass", lstart=30, lend=85, lxfade=60), b=S("Designed/Bowed Metal", lvl=25, semi=24),
  f=("LP 12", 2500, 8), amp=(500, 1500, 100, 1800), sub=40, suboct="-2",
  fxs=[eq(hpf=30, lowfreq=120, low=2, mid=-2), rev("Hall", 6.0, 30)],
  tags=T("Strings, Bass", "Dark, Haunting", "Dark, Threatening", "Drone, Bassline", "Strong", "Hybrid, Layered"))

P("Unforgiven", "A solo violin with a hollow wave shadowing it a fifth below: lonely and hard.",
  a=S("Strings/Solo Violin", lstart=35, lend=85, lxfade=50), b=W("Formant", pos=70, semi=-7, lvl=25),
  f=("LP 12", 6000, 8), amp=(120, 1500, 95, 900), velocity=60, vmode="Legato", glide=60,
  fxs=[rev("Hall", 3.5, 26)],
  tags=T("Violin, Strings", "Dark, Emotional, Haunting", "Sad, Melancholic", "Melody, Solo", "Moderate", "Hybrid, Glide"))

P("The Void", "Almost nothing: a breath pad and a sine far below, slowly gated in and out of silence.",
  a=S("Designed/Breath Pad"), b=W("Basic Shapes", pos=0, semi=-24, lvl=35),
  f=("LP 12", 2500, 10), amp=(2000, 3000, 100, 4000),
  fxs=[mot("Sparse", "1/8", 35, smooth=90), rev("Hall", 9.0, 45)],
  tags=T("Texture, Pad", "Dark, Ethereal", "Mysterious, Dark", "Atmosphere, Background", "Subtle", "Evolving, Hybrid"))

P("Suspended Time", "Glockenspiel through freezing echoes and a frozen reverb: a moment that refuses to end.",
  a=S("Mallets/Glockenspiel", smode="One-shot"), b=W("FM Bell", pos=30, lvl=25, semi=12),
  amp=(1, 2500, 0, 2000),
  fxs=[dly("Ping-Pong", 666, 60, 30), rev("Shimmer", 10.0, 40, shimmer=20)],
  tags=T("Bells, Mallets", "Ethereal, Beautiful, Glassy", "Dreamy, Mysterious", "Melody, Atmosphere", "Soft", "Shimmer, Feedback, Hybrid"))

P("Frozen World", "Frozen cellos with a cold spectral glaze and a slow chorus: everything stopped in ice.",
  a=S("Textures/Frozen Cellos"), b=W("Spectral", pos=80, uni=4, det=20, lvl=35, semi=12),
  f=("LP 12", 4500, 10), amp=(1200, 2000, 100, 3000), env2=(4000, 4000, 70, 2000), posenv=-40,
  fxs=[cho(0.15, 40, 35), rev("Hall", 7.0, 36)],
  tags=T("Strings, Texture", "Ethereal, Haunting", "Sad, Melancholic", "Atmosphere", "Soft", "Stretched, Hybrid, Evolving"))

P("Aftermath", "Low strings drone, a gong cloud and a single tolling anvil: what is left after the battle.",
  a=S("Textures/Low Strings Drone"), b=S("Textures/Gong Cloud", lvl=45),
  f=("LP 12", 3500, 8), amp=(1500, 2000, 100, 3500),
  fxs=[rev("Hall", 8.0, 40)],
  tags=T("Strings, Percussion, Texture", "Dark, Haunting", "Sad, Apocalyptic", "Atmosphere, Drone", "Soft", "Layered, Stretched"))

P("The Reckoning", "Cello spiccato driven by a pulse with a distorted saw an octave below: an action ostinato.",
  a=S("Strings/Cellos Spiccato", smode="One-shot"), b=W("Basic Shapes", pos=66, uni=3, det=12, semi=-12, lvl=40),
  f=("LP 24", 2600, 20, 35), amp=(2, 300, 0, 200), env2=(1, 200, 0, 150),
  fxs=[mot("Pulse 16ths", "1/16", 50), od("OCD", 5, 5, -6), rev("Hall", 2.5, 18)],
  tags=T("Cello, Strings, Synth", "Powerful, Aggressive", "Tense, Epic", "Sequence, Rhythm", "Strong", "Hybrid, Sequenced"))

P("Shadow Realm", "Dark voices and a granular glass cloud: a choir that seems to come from inside the walls.",
  a=S("Scoring/Dark Voices"), b=S("Glass Pad", lvl=40, gran=1, gpos=40, gsize=180, gdens=5, gposrand=50, gspread=90),
  f=("LP 12", 3500, 10), amp=(1000, 2000, 100, 2500),
  fxs=[dly("Tape", 700, 40, 20), rev("Hall", 6.0, 34)],
  tags=T("Choir, Texture", "Dark, Haunting", "Mysterious, Threatening", "Atmosphere", "Soft", "Granular, Layered"))

P("Beyond the Light", "Choir 'oo' and a harmonic table rising an octave through a shimmer: the end-credits ascension.",
  a=S("Designed/Choir Oo"), b=W("Harmonics", pos=20, uni=4, det=16, lvl=40, semi=12),
  f=("LP 12", 5000, 8), amp=(900, 2000, 100, 3000), env2=(6000, 3000, 80, 2000), posenv=50,
  fxs=[rev("Shimmer", 8.0, 36, shimmer=40)],
  tags=T("Choir, Pad", "Ethereal, Beautiful", "Hopeful, Spiritual", "Atmosphere, Chords", "Soft", "Shimmer, Hybrid, Evolving"))

P("Hybrid Ostinato", "Violin spiccato and a punchy synth pluck in unison, gated into sixteenths: the engine of a trailer cue.",
  a=S("Strings/Violins Spiccato", smode="One-shot"), b=W("Basic Shapes", pos=66, uni=2, det=10, lvl=45),
  f=("LP 24", 3500, 25, 50), amp=(1, 250, 0, 150), env2=(1, 180, 0, 120),
  fxs=[mot("Pulse 16ths", "1/16", 40), dly("Ping-Pong", 375, 25, 15), rev("Hall", 2.0, 16)],
  tags=T("Strings, Synth", "Powerful, Modern", "Tense, Epic", "Sequence, Rhythm", "Strong", "Hybrid, Sequenced"))

P("War Drums", "Timpani and a punished big drum, pitched to play rolls and patterns: the battle under the score.",
  a=S("Percussion/Timpani", smode="One-shot"), b=S("Percussion/Big Drum", lvl=55, smode="One-shot"),
  amp=(1, 1500, 0, 1200), velocity=80,
  fxs=[pun(30, "Smash", 45, 45), rev("Hall", 3.0, 22)],
  tags=T("Percussion", "Powerful, Organic", "Epic, Threatening", "Rhythm, Impact", "Heavy", "Layered, Sample-based"))

P("Trailer Braam", "Trombones and tuba with a folded saw: the long, blaring brass hit.",
  a=S("Brass/Trombone", lstart=40, lend=85, lxfade=50), b=W("Basic Shapes", pos=66, uni=5, det=25, semi=-12, ws="Fold", wsdrive=40, lvl=45),
  f=("LP 24", 1500, 20, 40), amp=(30, 2000, 100, 1500), env2=(400, 1500, 60, 1000),
  fxs=[pun(40, "Smash", 50, 40), rev("Hall", 4.5, 26)],
  tags=T("Brass, Synth", "Powerful, Distorted", "Epic, Threatening", "Impact, Accent", "Extreme", "Hybrid, Distortion"))

P("Echoes of War", "A muted trumpet repeated far away through tape echoes: a memory of a battlefield.",
  a=S("Brass/Muted Trumpet", lstart=40, lend=85, lxfade=50), b=None,
  f=("Band", 1800, 15), amp=(40, 1500, 90, 800), velocity=60,
  fxs=[dly("Tape", 480, 50, 30, highcut=3000), rev("Hall", 5.0, 32)],
  tags=T("Brass", "Vintage, Haunting", "Melancholic, Nostalgic", "Melody, Solo", "Soft", "Feedback, Sample-based"))

P("Tidal Pull", "Two tables drifting against each other, pulled by slow LFOs: a pad that moves like water.",
  a=W("Harmonics", pos=30, uni=3, det=15), b=W("Spectral", pos=60, uni=3, det=15, lvl=50, semi=-12),
  f=("LP 12", 2200, 12), amp=(900, 2000, 100, 2500),
  fxs=[cho(0.2, 40, 35), rev("Hall", 6.0, 32)],
  mods=[lfo(1, "Sine", 0.06, apos=0.35, cutoff=0.2), lfo(2, "Triangle", 0.09, bpos=0.4)],
  tags=T("Pad, Synth", "Warm, Wide", "Dreamy, Mysterious", "Atmosphere", "Soft", "Wavetable, Modulated, Evolving"))

P("Sentinel", "A low horn with a growling under-layer and a long hall: the guardian's theme.",
  a=S("Brass/French Horn", lstart=40, lend=85, lxfade=50, semi=-12), b=W("Growl", pos=40, lvl=30, semi=-12),
  f=("LP 12", 2400, 10, 10), amp=(150, 1500, 95, 1200), velocity=60,
  fxs=[rev("Hall", 5.0, 30)],
  tags=T("Brass", "Dark, Powerful", "Epic, Threatening", "Melody, Chords", "Strong", "Hybrid, Layered"))

P("Cold Open", "A clean piano note answered by a reversed-sounding swell of noise: an intimate, uneasy opening.",
  a=S("Keys/Upright Piano", smode="Gate"), b=S("Noise Swell", lvl=35),
  f=("LP 12", 5000, 8), amp=(2, 3500, 10, 1500), velocity=75,
  fxs=[dly("Tape", 520, 30, 15), rev("Hall", 4.0, 30)],
  tags=T("Piano, Texture", "Dark, Emotional", "Mysterious, Intimate", "Melody, Accent", "Soft", "Hybrid, Layered"))

P("Pulse of the Earth", "A sub drop and a tremolo timpani bed, beating in time: the low heartbeat under a cue.",
  a=S("Designed/Sub Drop", smode="One-shot"), b=S("Textures/Timpani Rumble", lvl=40),
  amp=(2, 2000, 60, 1500),
  fxs=[mot("Heartbeat", "1/8", 70), rev("Hall", 3.0, 22)],
  tags=T("Percussion, Bass", "Dark, Powerful", "Tense, Epic", "Rhythm, Impact", "Strong", "Sequenced, Layered"))

P("Celestial Engine", "A bell tine arpeggiated by echoes over a granular choir: beautiful and mechanical at once.",
  a=S("Bell Tines", smode="Gate"), b=S("Choir Air", lvl=35, gran=1, gpos=50, gsize=220, gdens=4, gposrand=40, gspread=80),
  amp=(2, 2500, 30, 2000),
  fxs=[dly("Ping-Pong", 375, 45, 25), rev("Shimmer", 6.0, 32, shimmer=25)],
  tags=T("Bells, Choir", "Ethereal, Mechanical, Beautiful", "Dreamy, Hopeful", "Arpeggio, Atmosphere", "Soft", "Granular, Shimmer, Hybrid"))

P("Iron Curtain", "Cello tremolo stacked with a resonant comb-filtered saw: grim, sustained, closing in.",
  a=S("Strings/Cellos Tremolo", lstart=30, lend=90, lxfade=50), b=W("Basic Shapes", pos=66, uni=2, det=10, lvl=35),
  f=("Comb -", 1400, 40, 20), amp=(400, 1500, 100, 1500), env2=(3000, 2000, 60, 1500),
  fxs=[rev("Hall", 4.0, 26)],
  mods=[lfo(1, "Triangle", 0.15, cutoff=0.25)],
  tags=T("Cello, Strings", "Dark, Aggressive", "Tense, Threatening", "Atmosphere, Chords", "Strong", "Hybrid, Resonance"))

P("Rising Empire", "Horns and strings swelling together with a riser underneath: the reveal.",
  a=S("Strings/Violins", lstart=35, lend=85, lxfade=60), b=S("Brass/French Horn", lvl=55, lstart=40, lend=85, lxfade=50),
  f=("LP 12", 1500, 10, 60), amp=(700, 2000, 100, 1500), env2=(4000, 2000, 100, 1500),
  fxs=[rev("Hall", 4.5, 30)],
  tags=T("Strings, Brass", "Powerful, Emotional", "Epic, Triumphant", "Chords, Transition", "Strong", "Layered, Filtering"))

P("Lament", "Oboe over a soft formant pad: a single voice of grief in an empty room.",
  a=S("Woodwinds/Oboe", lstart=35, lend=85, lxfade=50), b=W("Formant", pos=30, lvl=25, uni=3, det=10),
  f=("LP 12", 5000, 8), amp=(90, 1500, 95, 900), velocity=50, vmode="Legato", glide=40,
  fxs=[rev("Hall", 4.0, 30)],
  tags=T("Woodwinds", "Emotional, Beautiful", "Sad, Melancholic", "Melody, Solo", "Soft", "Hybrid, Glide"))

P("Siege Engine", "A tuba, a metal chug and a big drum hit as one: a heavy, mechanical stab for hybrid action.",
  a=S("Brass/Tuba Staccato", smode="One-shot"), b=S("Designed/Metal Chug", lvl=60, smode="One-shot"),
  amp=(1, 900, 0, 600), velocity=70,
  fxs=[pun(35, "Smash", 50, 45), rev("Hall", 2.5, 18)],
  tags=T("Brass, Guitar", "Powerful, Distorted", "Epic, Threatening", "Accent, Rhythm", "Heavy", "Layered, Hybrid"))
