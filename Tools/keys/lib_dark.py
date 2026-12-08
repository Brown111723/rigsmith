from keysgen import *  # noqa: F401,F403

category("DRK")

P("Haunted Memories", "A felt piano half-remembered through warped tape echoes and a dark plate.",
  a=S("Felt Keys", smode="Gate"), b=W("Basic Shapes", pos=0, lvl=20, semi=12),
  f=("LP 12", 2600, 8), amp=(5, 3500, 20, 1500), velocity=70,
  fxs=[dly("Tape", 560, 45, 28, mod=60), rev("Plate", 3.5, 30)],
  mods=[lfo(1, "Drift", 0.3, cutoff=0.15)],
  tags=T("Piano, Keys", "Haunting, Vintage", "Nostalgic, Sad", "Melody, Chords", "Soft", "Feedback, Modulated"))

P("Dark Elegy", "Violas and a low choir 'oo' in a long hall: a slow, grieving chord.",
  a=S("Strings/Violas", lstart=35, lend=85, lxfade=60), b=S("Designed/Choir Oo", lvl=40, semi=-12),
  f=("LP 12", 3000, 8), amp=(600, 2000, 100, 2500),
  fxs=[rev("Hall", 6.0, 34)],
  tags=T("Viola, Choir, Strings", "Dark, Emotional, Haunting", "Sad, Melancholic", "Chords, Atmosphere", "Soft", "Layered, Sample-based"))

P("Hollow Presence", "A hollow, comb-filtered breath with a ghostly fifth: something in the room with you.",
  a=S("Designed/Breath Pad"), b=W("Formant", pos=90, semi=7, lvl=25),
  f=("Comb +", 600, 50), amp=(1500, 2000, 100, 3000),
  fxs=[rev("Hall", 7.0, 38)],
  mods=[lfo(1, "Sine", 0.05, cutoff=0.3)],
  tags=T("Texture, Pad", "Haunting, Ethereal", "Mysterious, Threatening", "Atmosphere, Background", "Subtle", "Resonance, Hybrid"))

P("The Forgotten", "Sampled organ, filtered and far away, with a music-box glockenspiel on top: abandoned places.",
  a=S("Keys/Organ"), b=S("Mallets/Glockenspiel", lvl=30, smode="One-shot", semi=12),
  f=("LP 12", 1800, 10), amp=(200, 1500, 100, 1800),
  fxs=[dly("Tape", 700, 40, 25), rev("Hall", 6.0, 36)],
  tags=T("Organ, Bells", "Haunting, Vintage", "Nostalgic, Mysterious", "Atmosphere, Chords", "Soft", "Layered, Sample-based"))

P("Ghost Signal", "A theremin wave wandering in pitch with radio noise and a ring of delay: a transmission from nowhere.",
  a=W("Instruments/Theremin", pos=50), noise=6,
  f=("Band", 1400, 20), amp=(300, 1500, 100, 1500), vmode="Legato", glide=200,
  fxs=[cru(10, 4, 30), dly("Tape", 430, 55, 30), rev("Hall", 4.0, 30)],
  mods=[lfo(1, "Sine", 4.5, apos=0.05), lfo(2, "Drift", 0.2, cutoff=0.3)],
  tags=T("Synth", "Haunting, Experimental, Vintage", "Mysterious", "Melody, Sound Effect", "Soft", "Glide, Modulated, Bitcrushing"))

P("Blackened Sky", "A dark wide pad of detuned harmonics with a growl haze moving underneath.",
  a=W("Harmonics", pos=70, uni=5, det=22), b=S("Textures/Growl Haze", lvl=35, semi=-12),
  f=("LP 24", 1500, 15), amp=(1000, 2000, 100, 2500), env2=(4000, 4000, 60, 2000), posenv=-40,
  fxs=[pha(0.07, 60, 40, 30), rev("Hall", 7.0, 36)],
  tags=T("Pad, Texture", "Dark, Wide", "Dark, Apocalyptic", "Atmosphere", "Moderate", "Hybrid, Evolving"))

P("Distant Voices", "Airy voices granulated into fragments and scattered across the stereo field.",
  a=S("Choir Air", gran=1, gpos=50, gsize=260, gdens=5, gposrand=60, gspread=100), b=None,
  f=("LP 12", 4000, 8), amp=(1200, 2000, 100, 3000),
  fxs=[dly("Ping-Pong", 500, 40, 22), rev("Hall", 7.0, 40)],
  tags=T("Choir", "Ethereal, Haunting", "Mysterious, Spiritual", "Atmosphere", "Subtle", "Granular"))

P("Empty Cathedral", "A soft organ chord in an enormous, frozen reverb: the room is the instrument.",
  a=W("Organ", pos=30), b=S("Keys/Organ Pedal", lvl=40, semi=-12),
  amp=(400, 1500, 100, 3000),
  fxs=[rev("Hall", 10.0, 50, size=100)],
  tags=T("Organ", "Ethereal, Haunting", "Spiritual, Sad", "Chords, Atmosphere", "Soft", "Layered, Hybrid"))

P("The Watcher", "A single held tone that keeps changing: a slow S&H filter over a beating FM drone.",
  a=W("Synth/FM 1", pos=40, uni=2, det=6, fm=15, fmratio=1.5), b=None,
  f=("LP 24", 1200, 35), amp=(800, 2000, 100, 2500),
  fxs=[dly("Tape", 900, 45, 25), rev("Hall", 5.0, 30)],
  mods=[lfo(1, "S&H", 0.4, cutoff=0.3)],
  tags=T("Synth, Texture", "Dark, Experimental", "Threatening, Mysterious", "Drone, Atmosphere", "Subtle", "FM, Modulated"))

P("Silent Descent", "A pad whose pitch sinks a semitone over each held note: slowly falling into the dark.",
  a=W("Spectral", pos=30, uni=4, det=18, penv=-1), b=W("Basic Shapes", pos=33, lvl=40, semi=-12, penv=-1),
  f=("LP 12", 2000, 10, -20), amp=(1200, 2000, 100, 3000), env2=(8000, 2000, 100, 3000),
  fxs=[cho(0.2, 35, 25), rev("Hall", 7.0, 38)],
  tags=T("Pad", "Dark, Haunting", "Sad, Dark", "Atmosphere", "Soft", "Evolving, Wavetable"))

P("Ashes", "A lo-fi, crushed music-box marimba drifting in pitch: a memory falling apart.",
  a=S("Mallets/Marimba", smode="One-shot"), b=None,
  f=("LP 12", 3000, 10), amp=(1, 2000, 0, 1500),
  fxs=[cru(9, 3, 50), dly("Tape", 450, 40, 25, mod=70), rev("Plate", 2.5, 26)],
  mods=[lfo(1, "Drift", 0.4, cutoff=0.2)],
  tags=T("Mallets", "Vintage, Haunting", "Nostalgic, Sad", "Melody", "Soft", "Bitcrushing, Modulated"))

P("Deep Isolation", "A sub drone with a whistling high harmonic and nothing in between: the sound of being alone.",
  a=W("Basic Shapes", pos=0, semi=-12), b=W("Harmonics", pos=95, semi=24, lvl=15),
  f=("LP 12", 6000, 8), amp=(2000, 2000, 100, 3000), sub=30,
  fxs=[rev("Hall", 8.0, 40)],
  mods=[lfo(1, "Sine", 0.1, blvl=0.3)],
  tags=T("Synth, Texture", "Dark, Ethereal", "Melancholic, Mysterious", "Drone, Background", "Subtle", "Wavetable, Modulated"))

P("Frozen Echoes", "Bowed metal and glass bells feeding long, dark echoes: cold and slowly fading.",
  a=S("Designed/Bowed Metal"), b=S("Textures/Glass Bells", lvl=40),
  f=("LP 12", 4500, 10), amp=(800, 2000, 100, 2500),
  fxs=[dly("Ping-Pong", 750, 60, 30, highcut=3500), rev("Hall", 6.0, 34)],
  tags=T("Texture, Bells", "Metallic, Ethereal", "Melancholic", "Atmosphere", "Soft", "Feedback, Layered"))

P("Hollow Earth", "A cavernous low drone of timpani rumble and a hollow organ table: deep underground.",
  a=S("Textures/Timpani Rumble"), b=W("Organ", pos=10, semi=-12, lvl=35),
  f=("LP 24", 900, 15), amp=(1500, 2000, 100, 3500),
  fxs=[rev("Hall", 9.0, 42, damping=80)],
  tags=T("Texture, Percussion", "Dark, Powerful", "Dark, Mysterious", "Drone, Background", "Moderate", "Layered, Hybrid"))

P("Nightfall", "A soft, dusky pad with slow movement: warm enough to play chords under a vocal.",
  a=W("Basic Shapes", pos=40, uni=4, det=14), b=W("Formant", pos=20, lvl=35, uni=2, det=8),
  f=("LP 12", 1600, 12, 15), amp=(700, 2000, 100, 1800), env2=(3000, 3000, 60, 1500),
  fxs=[cho(0.3, 40, 30), rev("Hall", 4.5, 30)],
  mods=[lfo(1, "Sine", 0.1, cutoff=0.15)],
  tags=T("Pad, Synth", "Warm, Dark", "Melancholic, Peaceful", "Chords, Atmosphere", "Soft", "Analog, Formant"))

P("Lost in Time", "A clock-tick xylophone and a stretched cello drone in slow motion: memory on a loop.",
  a=S("Textures/Frozen Cellos"), b=S("Mallets/Xylophone", lvl=25, smode="One-shot", semi=12),
  f=("LP 12", 3500, 8), amp=(800, 2000, 100, 2500),
  fxs=[dly("Tape", 1000, 45, 25), rev("Hall", 6.0, 34)],
  tags=T("Strings, Mallets", "Haunting, Ethereal", "Nostalgic, Melancholic", "Atmosphere", "Soft", "Stretched, Layered"))

P("The Unknown", "A digital texture with grains drifting at random: no tonal centre, all suspense.",
  a=S("Designed/Glitch", gran=1, gpos=50, gsize=300, gdens=3, gposrand=80, gspread=100), b=W("Synth/Granular", pos=50, lvl=35),
  f=("LP 12", 3000, 20), amp=(1500, 2000, 100, 3000),
  fxs=[rev("Hall", 7.0, 40)],
  mods=[lfo(2, "S&H", 0.5, bpos=0.4)],
  tags=T("Texture", "Experimental, Digital", "Mysterious, Tense", "Atmosphere, Sound Effect", "Subtle", "Granular, Modulated, Hybrid"))

P("Shadow Figure", "A low, breathing formant that seems to whisper: a shape just behind you.",
  a=W("Formant", pos=50, uni=3, det=10), noise=10,
  f=("Vowel U", 900, 40), amp=(800, 1500, 100, 2000),
  fxs=[rev("Hall", 5.0, 32)],
  mods=[lfo(1, "Drift", 0.15, cutoff=0.3, apos=0.25)],
  tags=T("Synth, Texture", "Dark, Haunting", "Threatening, Mysterious", "Atmosphere", "Soft", "Formant, Modulated"))

P("Fragile Darkness", "A celesta-like bell over a velvet low pad: delicate on top, uneasy below.",
  a=S("Bell Tines", smode="Gate"), b=W("Basic Shapes", pos=33, uni=3, det=12, lvl=30, semi=-12),
  f=("LP 12", 3000, 8), amp=(5, 3000, 40, 2000), velocity=60,
  fxs=[dly("Tape", 600, 35, 20), rev("Hall", 5.0, 32)],
  tags=T("Bells, Pad", "Beautiful, Dark", "Melancholic, Intimate", "Melody, Chords", "Soft", "Hybrid, Layered"))

P("Last Breath", "A single exhale stretched into a slow, fading tone.",
  a=S("Designed/Breath Pad", stretch=200), b=W("Basic Shapes", pos=0, lvl=20),
  f=("LP 12", 2200, 8, -30), amp=(300, 5000, 0, 3000), env2=(1, 5000, 0, 3000),
  fxs=[rev("Hall", 8.0, 40)],
  tags=T("Texture", "Ethereal, Haunting", "Sad", "Atmosphere, Transition", "Subtle", "Stretched, Evolving"))

P("Witching Hour", "A detuned music-box glockenspiel playing out of tune with itself: childhood horror.",
  a=S("Mallets/Glockenspiel", smode="One-shot", uni=3, det=12), b=None,
  f=("LP 12", 5000, 8), amp=(1, 2500, 0, 1800),
  fxs=[dly("Tape", 380, 40, 22, mod=80), rev("Hall", 4.0, 30)],
  tags=T("Bells, Mallets", "Haunting, Vintage", "Threatening, Mysterious", "Melody", "Soft", "Modulated"))

P("Undertow", "A low pad pulled back and forth by a slow, deep filter swell.",
  a=W("Basic Shapes", pos=66, uni=4, det=18, semi=-12), b=S("Textures/Low Strings Drone", lvl=40),
  f=("LP 24", 700, 25), amp=(800, 2000, 100, 2500),
  fxs=[rev("Hall", 5.0, 30)],
  mods=[lfo(1, "Sine", 0.08, cutoff=0.4)],
  tags=T("Pad, Strings", "Dark, Warm", "Melancholic, Dark", "Atmosphere, Drone", "Moderate", "Hybrid, Modulated"))

P("Static Prayer", "A choir 'ah' through a crushed radio band: faith through a broken speaker.",
  a=S("Designed/Choir Ah"), b=None,
  f=("Band", 1500, 20), amp=(500, 1500, 100, 2000),
  fxs=[cru(7, 4, 55), rev("Hall", 4.0, 28)],
  tags=T("Choir", "Vintage, Haunting, Experimental", "Spiritual, Melancholic", "Atmosphere", "Soft", "Bitcrushing, Filtering"))

P("Black Water", "A dark, wet bell-and-sub texture with slow ripples of phaser.",
  a=W("FM Bell", pos=60, uni=2, det=8), b=W("Basic Shapes", pos=0, lvl=45, semi=-12),
  f=("LP 12", 1800, 10), amp=(200, 2500, 70, 2500), env2=(2, 3000, 30, 2000), posenv=-30,
  fxs=[pha(0.1, 70, 50, 40), rev("Hall", 5.5, 34)],
  tags=T("Bells, Texture", "Dark, Metallic", "Mysterious", "Atmosphere, Chords", "Soft", "FM, Modulated"))

P("Séance", "Whispering formants answering an organ: a gathering in a dark parlour.",
  a=S("Textures/Organ Smear"), b=W("Formant", pos=60, uni=3, det=15, lvl=30),
  f=("LP 12", 2500, 10), amp=(1000, 2000, 100, 2500),
  fxs=[rev("Hall", 5.0, 32)],
  mods=[lfo(2, "Drift", 0.25, bpos=0.5)],
  tags=T("Organ, Texture", "Haunting, Dark", "Mysterious, Spiritual", "Atmosphere", "Soft", "Hybrid, Formant, Modulated"))

P("Weeping Strings", "Solo violin falling in long glissandi with a slow vibrato: grief in one line.",
  a=S("Strings/Solo Violin", lstart=35, lend=85, lxfade=50), b=None,
  amp=(200, 1500, 95, 1500), velocity=50, vmode="Legato", glide=300,
  fxs=[rev("Hall", 5.0, 32)],
  tags=T("Violin, Strings", "Emotional, Haunting", "Sad", "Melody, Solo", "Soft", "Glide, Sample-based"))

P("Ritual", "A slow-pulsing drum and drone in a dark hall: something ancient being summoned.",
  a=S("Percussion/Big Drum", smode="One-shot", semi=-12), b=S("Textures/Low Strings Drone", lvl=45),
  amp=(5, 2000, 100, 2500),
  fxs=[mot("Heartbeat", "1/8", 40), rev("Hall", 5.0, 32)],
  tags=T("Percussion, Strings", "Dark, Organic", "Spiritual, Threatening", "Rhythm, Drone", "Moderate", "Layered, Sequenced"))
