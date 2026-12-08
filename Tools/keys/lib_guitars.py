from keysgen import *  # noqa: F401,F403

category("GTR")

P("Clean Electric Guitar", "A plucked-string electric with a touch of chorus and spring: clean picking and arpeggios.",
  a=S("Designed/Clean Guitar", smode="Gate"), b=None,
  amp=(1, 3500, 30, 400), velocity=70,
  fxs=[comp(-18, 3), cho(0.6, 25, 20), rev("Spring", 1.6, 16)],
  tags=T("Guitar", "Clean, Warm", "Peaceful, Nostalgic", "Melody, Arpeggio", "Soft", "Sample-based"))

P("Ambient Guitar", "A clean guitar swelling in slowly through long echoes and a shimmer: the post-rock wash.",
  a=S("Designed/Clean Guitar", smode="Gate"), b=None,
  amp=(250, 3500, 60, 2000), velocity=50,
  fxs=[dly("Ping-Pong", 500, 50, 30), rev("Shimmer", 6.0, 36, shimmer=25)],
  tags=T("Guitar, Texture", "Ethereal, Beautiful", "Dreamy, Hopeful", "Atmosphere, Melody", "Soft", "Shimmer, Feedback"))

P("Dark Electric Guitar", "A low, slightly overdriven guitar with a tremolo and a dark spring: desert noir.",
  a=S("Designed/Clean Guitar", smode="Gate"), b=W("Basic Shapes", pos=33, lvl=15, semi=-12),
  f=("LP 12", 2500, 8), amp=(1, 3500, 30, 600), velocity=70,
  fxs=[od("Klon", 4, 3, -4), trem(5.0, 40), rev("Spring", 2.2, 22)],
  tags=T("Guitar", "Dark, Vintage", "Mysterious, Melancholic", "Melody, Chords", "Moderate", "Hybrid, Modulated"))

P("Distorted Guitar Layer", "A sustained distorted power chord with a gritty synth edge: a layer under real guitars.",
  a=S("Designed/Power Chord"), b=W("Synth/Distorted", pos=40, lvl=25),
  f=("LP 24", 4500, 10), amp=(3, 800, 90, 300),
  fxs=[comp(-16, 3), rev("Room", 1.0, 10)],
  tags=T("Guitar, Synth", "Distorted, Powerful", "Tense", "Layer, Chords", "Heavy", "Layered, Hybrid"))

P("Acoustic Guitar", "A nylon-string pluck through the Acoustic Sim body: playable, intimate, not a sampled guitar.",
  a=S("Designed/Nylon Guitar", smode="Gate"), b=None,
  amp=(1, 3500, 25, 500), velocity=70,
  fxs=[fx("acousticbody", body="Dreadnought", resonance=55, mix=70), rev("Room", 1.4, 14)],
  tags=T("Guitar", "Warm, Organic", "Intimate, Peaceful", "Chords, Melody", "Soft", "Sample-based"))

P("Fingerpicked Guitar", "A soft, close nylon guitar for fingerpicked patterns: gentle and warm.",
  a=S("Designed/Nylon Guitar", smode="Gate"), b=W("Instruments/Acoustic Guitar", pos=50, lvl=20),
  f=("LP 12", 4500, 5), amp=(1, 3000, 20, 600), velocity=80,
  fxs=[comp(-20, 2), rev("Room", 1.6, 16)],
  tags=T("Guitar", "Warm, Organic, Beautiful", "Intimate, Romantic", "Arpeggio, Melody", "Soft", "Hybrid"))

P("Guitar Harmonics", "Bell-like natural harmonics: a high, glassy guitar sparkle.",
  a=S("Designed/Clean Guitar", smode="Gate", semi=12), b=W("Basic Shapes", pos=0, lvl=40, semi=12),
  f=("HP 12", 500, 10), amp=(1, 3000, 0, 1500), velocity=60,
  fxs=[dly("Ping-Pong", 375, 35, 20), rev("Hall", 3.0, 24)],
  tags=T("Guitar, Bells", "Glassy, Beautiful", "Dreamy", "Melody", "Subtle", "Hybrid"))

P("Bowed Guitar", "An ebow-sustained guitar fading in like a bow: violin-like sustain from a guitar.",
  a=S("Designed/Ebow Guitar"), b=None,
  amp=(500, 1500, 100, 1200), vmode="Legato", glide=60,
  fxs=[cho(0.3, 25, 20), dly("Tape", 600, 35, 20), rev("Hall", 4.0, 30)],
  tags=T("Guitar", "Ethereal, Emotional", "Melancholic, Dreamy", "Melody, Atmosphere", "Soft", "Sample-based, Glide"))

P("Cello Texture", "Cello tremolo with a granular cloud of the same cellos behind it.",
  a=S("Strings/Cellos Tremolo", lstart=30, lend=90, lxfade=50), b=S("Strings/Cellos", lvl=35, gran=1, gpos=40, gsize=200, gdens=5, gposrand=50, gspread=80),
  amp=(300, 1500, 100, 1500),
  fxs=[rev("Hall", 4.0, 28)],
  tags=T("Cello, Texture", "Organic, Haunting", "Tense, Melancholic", "Atmosphere", "Moderate", "Granular, Layered"))

P("Twelve String Shimmer", "A bright twelve-string with chorus and a sparkling reverb: folk-rock chime.",
  a=S("Designed/Twelve String", smode="Gate"), b=None,
  amp=(1, 3500, 30, 800), velocity=70,
  fxs=[cho(0.5, 30, 25), rev("Plate", 2.0, 20)],
  tags=T("Guitar", "Bright, Organic", "Happy, Nostalgic", "Chords, Arpeggio", "Moderate", "Sample-based"))

P("Dulcimer", "A hammered dulcimer with doubled strings: bright, folk and slightly exotic.",
  a=S("Designed/Dulcimer", smode="Gate"), b=None,
  amp=(1, 2500, 0, 800), velocity=70,
  fxs=[rev("Room", 1.6, 18)],
  tags=T("Pluck, Strings", "Bright, Organic", "Nostalgic, Mysterious", "Melody, Arpeggio", "Moderate", "Sample-based"))

P("Kalimba", "A thumb piano with soft tines and a woody knock: playful, warm and small.",
  a=S("Designed/Kalimba", smode="One-shot"), b=None,
  amp=(1, 2000, 0, 600), velocity=70,
  fxs=[rev("Room", 1.2, 14)],
  tags=T("Mallets, Pluck", "Warm, Organic", "Happy, Peaceful", "Melody, Arpeggio", "Soft", "Sample-based"))

P("Plucked Strings", "Violin and cello pizzicato together, an octave apart: light orchestral plucks.",
  a=S("Strings/Violins Pizzicato", smode="One-shot"), b=S("Strings/Cellos Pizzicato", lvl=55, smode="One-shot", semi=-12),
  amp=(1, 800, 0, 300), velocity=70,
  fxs=[rev("Hall", 2.0, 18)],
  tags=T("Strings, Pluck", "Organic, Clean", "Happy", "Rhythm, Melody", "Soft", "Layered, Sample-based"))

P("Organic Hybrid", "A marimba and a soft FM tine, blended into a warm, woody hybrid mallet.",
  a=S("Mallets/Marimba", smode="One-shot"), b=W("FM Bell", pos=10, lvl=30),
  amp=(1, 1500, 0, 600), env2=(1, 500, 0, 300), posenv=20, velocity=70,
  fxs=[cho(0.3, 25, 15), rev("Room", 1.6, 16)],
  tags=T("Mallets", "Warm, Organic", "Peaceful", "Melody, Chords", "Soft", "Hybrid, FM"))

P("Slide Guitar", "A sustained guitar with long glide between notes: play legato for bottleneck slides.",
  a=S("Designed/Ebow Guitar"), b=None,
  f=("LP 12", 3500, 8), amp=(20, 1200, 95, 600), vmode="Legato", glide=250,
  fxs=[od("Tube Screamer", 4, 5, -4), rev("Spring", 2.0, 18)],
  tags=T("Guitar", "Warm, Vintage", "Melancholic, Nostalgic", "Melody, Solo", "Moderate", "Glide, Sample-based"))
