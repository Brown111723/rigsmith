"""Presets on the designed sources (Source/Engine/Designed.cpp): metals, clangs, impacts, foley, drones, risers,
machines, dark plucks, and the Dark / Metal / Vocal / Aggressive / Digital tables. Dark, heavy, rhythmic first."""
from keysgen import *  # noqa: F401,F403


def one(ref, **kw):
    return S(ref, smode="One-shot", **kw)


def loop(ref, **kw):
    return S(ref, smode="Loop", lxfade=40, **kw)


# ---- Industrial & Mechanical ----------------------------------------------------------------------------
category("IND")
P("Piston Cantata", "A piston machine under a robotic vowel table: a factory that sings in time.",
  a=loop("Industrial/Piston Machine"), b=W("Vocal/Robot Vowels", pos=30, lvl=45), f=("LP 24", 3500, 20, 20), amp=(5, 1000, 100, 400),
  fxs=[mot("Machine", "1/16", 60, ir="Machine Clank", irmix=30), comp()], tags=T("Texture, Synth", "Mechanical, Metallic", "Tense, Futuristic", "Rhythm, Atmosphere", "Strong", "Sample-based, Formant, Gated"))
P("Conveyor Belt", "Clanking conveyor rollers, gated tight, with a rusted bell table ringing on top.",
  a=loop("Industrial/Conveyor Clank"), b=W("Metal/Industrial Bell", pos=40, lvl=35, semi=12), f=("Band", 2200, 25), amp=(2, 800, 100, 300),
  fxs=[mot("Ostinato", "1/16", 70), rev("Room", 1.2, 14)], tags=T("Texture, Percussion", "Mechanical, Metallic", "Tense", "Rhythm, Sequence", "Strong", "Sample-based, Gated, Hybrid"))
P("Hydraulic Grind", "A hydraulic press slamming through a grind of distorted saws: heavy industry.",
  a=one("Industrial/Hydraulic Press"), b=W("Aggressive/Asym Grind", pos=50, lvl=55, semi=-12), f=("LP 24", 1800, 30, 40, 50), amp=(1, 900, 70, 300),
  fxs=[pun(60, "Grind", 120, 45), comp(-20, 5)], tags=T("Synth, Texture", "Aggressive, Mechanical, Distorted", "Threatening", "Rhythm, Accent", "Heavy", "Distortion, Sample-based"))
P("Turbine Lead", "A turbine spin under a hard-synced lead: speed, metal and heat.",
  a=W("Aggressive/Sync Lead Hard", pos=40, uni=3, det=15), b=loop("Industrial/Turbine Spin", lvl=30), f=("LP 24", 4500, 25, 40), amp=(3, 600, 85, 250),
  fxs=[dist("RAT", 4, 6, -8), dly("Ping-Pong", 250, 30, 15)], vmode="Legato", glide=40, tags=T("Lead, Synth", "Aggressive, Mechanical", "Tense, Futuristic", "Lead, Melody", "Strong", "Wavetable, Hybrid, Glide"))
P("Servo Arpeggio", "Servo whine and crushed sines stepping through a sequence: the robot assembly line.",
  a=W("Digital/Crushed Sine", pos=50), b=one("Industrial/Servo Whine", lvl=30), f=("LP 12", 5000, 20, 35), amp=(1, 250, 0, 120),
  fxs=[mot("Pulse 16ths", "1/16", 60), dly("Ping-Pong", 375, 30, 20)], tags=T("Pluck, Synth", "Digital, Mechanical", "Futuristic, Tense", "Arpeggio, Sequence", "Moderate", "Bitcrushing, Sequenced"))
P("Static Machine", "Radio static and a broken DAC table, chopped by a glitch gate.",
  a=W("Digital/Broken DAC", pos=60), b=loop("Industrial/Radio Static", lvl=40), f=("Band", 2500, 30), amp=(2, 500, 90, 300),
  fxs=[mot("Glitch", "1/16", 90, ftype="Comb", filter=40), cru(7, 3, 40)], tags=T("Noise, Texture", "Digital, Experimental", "Tense, Futuristic", "Rhythm, Sound Effect", "Moderate", "Bitcrushing, Gated"))
P("Foundry Bells", "Industrial bells struck in a smoky foundry, a rust space behind them.",
  a=one("Metals/Iron Bell"), b=W("Metal/Industrial Bell", pos=30, lvl=30), f=("LP 12", 6000, 10), amp=(1, 4000, 0, 3000),
  fxs=[mot("Sparse", "1/8", 0, ir="Rust", irmix=45), rev("Hall", 3.0, 15)], tags=T("Bells, Mallets", "Metallic, Dark", "Mysterious, Tense", "Melody, Accent", "Moderate", "Sample-based, Physical Model"))
P("Pressure Valve", "Steam bursts and a clanking pipe table in a tight, pumping rhythm.",
  a=one("Foley/Steam Burst"), b=W("Metal/Iron Pipe", pos=50, lvl=50), f=("HP 12", 300, 10), amp=(1, 700, 30, 400),
  fxs=[mot("Four on Floor", "1/16", 50, pump=60), comp()], tags=T("Texture, Percussion", "Mechanical, Metallic", "Tense", "Rhythm, Accent", "Moderate", "Sample-based, Gated"))
P("Reactor Hum", "A reactor core drone with a transformer buzz: the room is alive and dangerous.",
  a=loop("Drones/Reactor Core"), b=loop("Drones/Transformer Buzz", lvl=30), f=("LP 24", 1500, 20), amp=(800, 2000, 100, 2000),
  fxs=[mot("Swell", "1/8", 30, smooth=80, ir="Engine Room", irmix=30)], tags=T("Texture, Pad", "Mechanical, Dark", "Threatening, Tense", "Drone, Atmosphere", "Moderate", "Sample-based, Evolving"))
P("Chainmail March", "Chain rattles and struck girders marching in a war rhythm.",
  a=one("Foley/Chain Rattle"), b=one("Clangs/Girder Strike", lvl=55), f=("LP 24", 8000, 10), amp=(1, 1500, 0, 800),
  fxs=[mot("War March", "1/16", 80), pun(35, "Smash", 60, 50), rev("Room", 1.5, 15)], tags=T("Percussion, Texture", "Metallic, Mechanical", "Tense, Epic", "Rhythm, Sequence", "Strong", "Sample-based, Gated, Layered"))
P("Locker Room Riot", "Locker bangs and bolt hits slammed through Punish, a dirty rhythm kit on keys.",
  a=one("Clangs/Locker Bang"), b=one("Clangs/Bolt Hit", lvl=60, semi=7), f=("LP 24", 9000, 10), amp=(1, 1200, 0, 600),
  fxs=[pun(65, "Annihilate", 140, 55), comp(-22, 6)], tags=T("Percussion", "Aggressive, Metallic, Dirty", "Threatening", "Rhythm, Accent", "Heavy", "Sample-based, Distortion"))
P("Geiger Pad", "A slow formant pad with Geiger crackle drifting through it: something is leaking.",
  a=W("Vocal/Whisper Air", pos=40, uni=3, det=15), b=loop("Industrial/Geiger Crackle", lvl=25), f=("LP 12", 2500, 10), amp=(1500, 2000, 100, 2500),
  fxs=[rev("Hall", 5.0, 30)], mods=[lfo(1, "Drift", 0.08, apos=0.3)], tags=T("Pad, Texture", "Haunting, Experimental", "Tense, Apocalyptic", "Atmosphere, Background", "Subtle", "Wavetable, Formant, Hybrid"))
P("Wrench Sequence", "Dropped wrenches tuned into a sequence, a short plate on each.",
  a=one("Clangs/Wrench Drop"), f=("LP 12", 7000, 10), amp=(1, 900, 0, 500),
  fxs=[mot("Tresillo", "1/16", 70), rev("Plate", 1.2, 14)], tags=T("Percussion, Mallets", "Metallic, Mechanical", "Tense", "Sequence, Rhythm", "Moderate", "Sample-based, Gated"))
P("Broken Speaker Bass", "A crushed square bass played through a broken speaker: buzzing, dirty and low.",
  a=W("Digital/Sample Hold Square", pos=30), b=loop("Industrial/Broken Speaker", lvl=20), f=("LP 24", 900, 25, 40, 40), amp=(1, 400, 85, 150),
  vmode="Mono", sub=35, fxs=[dist("RAT", 5, 4, -8)], tags=T("Bass, Synth", "Dirty, Distorted, Digital", "Threatening", "Bassline", "Heavy", "Bitcrushing, Distortion"))
P("Dumpster Fire", "Dumpster slams and hatch bangs crushed together: the ugliest hit on the keyboard.",
  a=one("Clangs/Dumpster Slam"), b=one("Clangs/Hatch Slam", lvl=70, semi=-5), f=("LP 24", 7000, 10), amp=(1, 1500, 0, 800),
  fxs=[pun(70, "Grind", 150, 50), cru(8, 2, 40)], tags=T("Percussion, FX", "Aggressive, Dirty, Metallic", "Apocalyptic", "Impact, Accent", "Extreme", "Sample-based, Distortion, Bitcrushing"))

# ---- Cinematic & Hybrid ------------------------------------------------------------------------------------
category("CIN")
P("Trailer Boom", "The trailer boom on every key, with a sub drop and a cathedral behind it.",
  a=one("Impacts/Trailer Boom"), b=one("Impacts/Sub Drop Hit", lvl=50), f=("LP 24", 6000, 10), amp=(1, 4000, 0, 3000),
  fxs=[comp(-18, 4), rev("Hall", 4.0, 20)], tags=T("Percussion, FX", "Powerful, Dark", "Epic", "Impact", "Heavy", "Sample-based, Layered"))
P("Braam Section", "The low braam with an inception horn under it: the sound of a ship arriving.",
  a=one("Risers & FX/Braam Low"), b=one("Risers & FX/Inception Horn", lvl=60), f=("LP 24", 2200, 15), amp=(30, 4000, 60, 2500),
  fxs=[rev("Hall", 5.0, 22)], tags=T("Brass, FX", "Powerful, Dark", "Epic, Threatening", "Impact, Chords", "Heavy", "Sample-based, Layered"))
P("Horn of Doom", "A horn of doom, distorted, dropping into a sub: the villain arrives.",
  a=one("Risers & FX/Horn of Doom"), b=one("Impacts/Sub Bass Hit", lvl=45), f=("LP 24", 2500, 20, 20, 30), amp=(20, 4000, 50, 2500),
  fxs=[pun(40, "Smash", 70, 40), rev("Hall", 4.5, 20)], tags=T("Brass, FX", "Aggressive, Dark, Powerful", "Threatening, Apocalyptic", "Impact, Accent", "Extreme", "Sample-based, Distortion"))
P("Collapse Sequence", "A building collapse, struck girders and rubble falling in sequence.",
  a=one("Impacts/Building Collapse"), b=one("Foley/Rubble Fall", lvl=55), f=("LP 24", 8000, 10), amp=(1, 5000, 0, 3000),
  fxs=[rev("Hall", 3.5, 18)], tags=T("FX, Percussion", "Powerful, Dark", "Apocalyptic, Epic", "Impact, Sound Effect", "Extreme", "Sample-based, Layered"))
P("War Drum Ostinato", "War drum booms in an ostinato pattern, a gated hall behind them.",
  a=one("Impacts/War Drum Boom"), f=("LP 24", 5000, 10), amp=(1, 2000, 0, 1000),
  fxs=[mot("Ostinato", "1/16", 80, ir="Hall", irmix=35, order="Space > Gate > Filter > Echoes"), comp(-20, 5)], tags=T("Percussion", "Powerful, Organic", "Epic, Tense", "Rhythm, Sequence", "Strong", "Sample-based, Gated"))
P("Desert Gong", "A low gong swell over a choir drone: a desert planet at dusk.",
  a=one("Metals/Gong Low"), b=loop("Drones/Haunted Choir Drone", lvl=40), f=("LP 12", 4000, 10), amp=(40, 6000, 50, 4000),
  fxs=[rev("Hall", 7.0, 35)], tags=T("Bells, Choir", "Ethereal, Dark", "Mysterious, Epic", "Atmosphere, Drone", "Moderate", "Sample-based, Layered"))
P("Inception Swell", "A horn swell that grows out of nothing and fills the room.",
  a=one("Risers & FX/Inception Horn"), f=("LP 24", 1500, 20, 40), amp=(800, 3000, 80, 3000), env2=(3000, 1000, 100, 2000),
  fxs=[rev("Hall", 6.0, 28)], tags=T("Brass, FX", "Powerful, Dark", "Epic, Tense", "Chords, Transition", "Strong", "Sample-based, Evolving"))
P("Bowed Steel Choir", "Bowed rails under a monk choir table: sacred and metallic at once.",
  a=one("Metals/Singing Rail"), b=W("Vocal/Monk Oo", pos=30, lvl=50, uni=3, det=12), f=("LP 12", 3000, 10), amp=(1200, 2000, 100, 3000),
  fxs=[rev("Hall", 6.0, 32)], tags=T("Choir, Texture", "Metallic, Haunting", "Spiritual, Mysterious", "Atmosphere, Chords", "Soft", "Sample-based, Formant, Layered"))
P("Thunder Cracks", "Thunder cracks played as hits, tuned low and very wide.",
  a=one("Impacts/Thunder Crack"), f=("LP 24", 9000, 10), amp=(1, 5000, 0, 3000), fxs=[rev("Hall", 3.0, 15)],
  tags=T("FX, Percussion", "Powerful, Dark", "Epic, Threatening", "Impact, Sound Effect", "Heavy", "Sample-based"))
P("Steel Door Hits", "Steel door slams with a short room, made for stingers.",
  a=one("Impacts/Steel Door Hit"), f=("LP 24", 9000, 10), amp=(1, 3000, 0, 2000), fxs=[comp(-18, 4), rev("Room", 1.5, 15)],
  tags=T("Percussion, FX", "Metallic, Powerful", "Tense", "Impact, Accent", "Strong", "Sample-based"))
P("Gated Choir Hall", "A choir formant table chopped in sixteenths inside a hall: hybrid trailer pulse.",
  a=W("Vocal/Choir Ah Oh", pos=40, uni=4, det=18), f=("LP 12", 5000, 10), amp=(20, 1000, 100, 600),
  fxs=[mot("Trance Gate", "1/16", 90, ir="Hall", irmix=40, order="Space > Gate > Filter > Echoes")], tags=T("Choir, Synth", "Ethereal, Powerful", "Epic, Tense", "Rhythm, Chords", "Strong", "Wavetable, Formant, Gated"))
P("Dark Hit Stack", "A dark hit with a metal clang and a sub on top: one key, a whole stinger.",
  a=one("Impacts/Dark Hit"), b=one("Clangs/Sheet Metal Hit", lvl=50), f=("LP 24", 8000, 10), amp=(1, 3500, 0, 2500),
  fxs=[pun(45, "Smash", 80, 45), rev("Hall", 3.5, 18)], tags=T("Percussion, FX", "Dark, Metallic, Powerful", "Threatening, Epic", "Impact", "Heavy", "Sample-based, Layered, Distortion"))
P("Glacier Drift", "A glacier drone with bowed glass on top, slowly breathing.",
  a=loop("Drones/Glacier"), b=one("Dark Instruments/Glass Harmonica", lvl=40), f=("LP 12", 6000, 5), amp=(2000, 2000, 100, 4000),
  fxs=[rev("Hall", 8.0, 40, shimmer=20)], tags=T("Pad, Texture", "Ethereal, Glassy", "Peaceful, Mysterious", "Atmosphere, Drone", "Subtle", "Sample-based, Shimmer"))
P("Tension Climb", "An eight-second tension riser with strings drone underneath it.",
  a=one("Risers & FX/Tension Riser 8s"), b=loop("Drones/Tension Strings Drone", lvl=40), f=("LP 24", 8000, 10), amp=(10, 8000, 100, 1500),
  fxs=[rev("Hall", 4.0, 25)], tags=T("FX, Strings", "Dark, Powerful", "Tense, Epic", "Transition, Atmosphere", "Strong", "Sample-based, Evolving"))
P("Metal Shimmer Keys", "Struck plates through a metal shimmer space: hybrid keys for score.",
  a=one("Metals/Struck Plate"), b=W("Metal/Bell Plate", pos=50, lvl=30), f=("LP 12", 7000, 10), amp=(1, 3500, 20, 2500),
  fxs=[mot("Sparse", "1/8", 0, ir="Metal Shimmer", irmix=40)], tags=T("Keys, Bells", "Metallic, Glassy", "Mysterious, Hopeful", "Melody, Chords", "Soft", "Sample-based, Shimmer"))

# ---- Metal & Heavy Rock ------------------------------------------------------------------------------------
category("MET")
P("Chainsaw Scream", "The chainsaw table, unison and driven: a lead for the heaviest riff.",
  a=W("Aggressive/Chainsaw Table", pos=60, uni=4, det=20), f=("LP 24", 5000, 20, 30, 40), amp=(2, 600, 90, 200),
  vmode="Legato", glide=30, fxs=[dist("Metal Zone", 5, 6, -10), dly("Ping-Pong", 375, 25, 12)], tags=T("Lead, Synth", "Aggressive, Distorted", "Apocalyptic", "Lead, Solo", "Extreme", "Wavetable, Distortion, Unison"))
P("Djent Grit Bass", "Bass pluck grit stacked with a hard-clip square, tight and slammed.",
  a=one("Dark Instruments/Bass Pluck Grit"), b=W("Aggressive/Hard Clip Square", pos=40, lvl=45, semi=-12), f=("LP 24", 2500, 20, 30, 50), amp=(1, 500, 60, 120),
  vmode="Mono", fxs=[comp(-22, 6), pun(50, "Grind", 100, 55)], tags=T("Bass, Guitar", "Aggressive, Distorted, Dirty", "Apocalyptic", "Bassline, Rhythm", "Extreme", "Sample-based, Distortion"))
P("Doom Organ", "A funeral organ through fuzz and a big plate: doom in a cathedral.",
  a=W("Dark/Funeral Organ", pos=70), b=W("Dark/Sub Octaves", pos=50, lvl=40, semi=-12), f=("LP 24", 3000, 15), amp=(20, 1500, 100, 1200),
  fxs=[fuzz(8, 4, -10), rev("Plate", 4.0, 25)], tags=T("Organ, Keys", "Distorted, Dark, Powerful", "Apocalyptic, Threatening", "Chords", "Heavy", "Wavetable, Distortion"))
P("Iron Riff", "Iron strings palm-muted and driven: a riff machine on the keys.",
  a=one("Dark Instruments/Iron String"), b=W("Aggressive/Tanh Saw", pos=60, lvl=40, semi=-12), f=("LP 24", 3500, 20, 35, 60), amp=(1, 400, 40, 150),
  vmode="Mono", fxs=[dist("Metal Zone", 6, 5, -10), comp(-20, 5)], tags=T("Guitar, Synth", "Aggressive, Distorted, Metallic", "Apocalyptic", "Rhythm, Melody", "Extreme", "Sample-based, Distortion"))
P("Blast Choir", "A demon vox table under a blast gate: black metal choir on fast chords.",
  a=W("Vocal/Demon Vox", pos=40, uni=3, det=15), f=("LP 24", 4000, 15), amp=(10, 1000, 100, 500),
  fxs=[mot("Blast", "1/16", 70), dist("RAT", 4, 5, -8), rev("Hall", 3.0, 20)], tags=T("Choir, Synth", "Aggressive, Haunting, Distorted", "Apocalyptic, Threatening", "Chords, Rhythm", "Extreme", "Wavetable, Formant, Gated"))
P("Sludge Pad", "Distorted organ stack crawling through a slow swell gate.",
  a=W("Aggressive/Overdriven Organ", pos=50, uni=3, det=14), f=("LP 24", 2000, 20), amp=(400, 2000, 100, 2000),
  fxs=[mot("Swell", "1/8", 60, smooth=70), fuzz(6, 3, -10)], tags=T("Pad, Organ", "Distorted, Dark, Dirty", "Threatening, Melancholic", "Chords, Atmosphere", "Heavy", "Wavetable, Distortion"))
P("Metal Pluck Gallop", "Muted steel in a gallop gate, driven, a tight room.",
  a=one("Dark Instruments/Muted Steel"), f=("LP 24", 5000, 15), amp=(1, 300, 0, 120),
  fxs=[mot("Gallop", "1/16", 80), dist("Metal Zone", 5, 6, -10)], tags=T("Guitar, Pluck", "Aggressive, Metallic", "Tense", "Rhythm, Sequence", "Heavy", "Sample-based, Gated, Distortion"))
P("Steel Rain Lead", "A distorted bell table screaming over a sync sweep: steel in the rain.",
  a=W("Aggressive/Distorted Bell", pos=50), b=W("Aggressive/Sync Tri Scream", pos=40, lvl=40), f=("LP 24", 6000, 20, 30), amp=(2, 600, 85, 300),
  vmode="Legato", glide=50, fxs=[dist("Metal Zone", 4, 6, -10), dly("Ping-Pong", 375, 30, 18)], tags=T("Lead", "Aggressive, Metallic, Distorted", "Apocalyptic, Triumphant", "Lead, Solo", "Extreme", "Wavetable, Distortion, Glide"))
P("Rip Bass", "An FM bark bass through Grind: the bass of a demon slayer.",
  a=W("Aggressive/FM Bark", pos=40), f=("LP 24", 1200, 30, 45, 50), amp=(1, 400, 85, 120), vmode="Mono", sub=40,
  fxs=[pun(55, "Grind", 130, 50), comp(-18, 4)], tags=T("Bass, Synth", "Aggressive, Distorted", "Apocalyptic", "Bassline", "Extreme", "FM, Distortion"))
P("Crushed Thrash Stab", "A crushed saw stab, short and nasty, for riff accents.",
  a=W("Digital/Crushed Saw", pos=40, uni=3, det=18), f=("LP 24", 4500, 15, 40), amp=(1, 250, 0, 120),
  fxs=[dist("Metal Zone", 5, 6, -10), rev("Room", 0.8, 10)], tags=T("Synth, Brass", "Aggressive, Distorted, Digital", "Apocalyptic", "Accent, Chords", "Heavy", "Bitcrushing, Distortion"))

# ---- Dark & Atmospheric ------------------------------------------------------------------------------------
category("DRK")
P("Abyss", "The abyss drone with a black-hole sub under it: endless, cold and empty.",
  a=loop("Drones/Abyss Drone"), b=loop("Drones/Black Hole", lvl=45), f=("LP 24", 1200, 15), amp=(2000, 2000, 100, 4000),
  fxs=[rev("Hall", 8.0, 35)], mods=[lfo(1, "Drift", 0.05, cutoff=0.3)], tags=T("Texture, Pad", "Dark, Haunting", "Mysterious, Threatening", "Drone, Atmosphere", "Subtle", "Sample-based, Evolving"))
P("Haunted Nursery", "A glass bowl and a ghostly vowel table, slow and a little detuned: something is wrong.",
  a=one("Metals/Glass Bowl"), b=W("Vocal/Ghost Ee Ah", pos=40, lvl=35, fine=-12), f=("LP 12", 5000, 5), amp=(5, 4000, 30, 3000),
  fxs=[dly("Tape", 600, 45, 28), rev("Hall", 5.0, 30)], tags=T("Bells, Texture", "Haunting, Glassy", "Mysterious, Sad", "Melody, Atmosphere", "Soft", "Sample-based, Formant"))
P("Dusk Harmonics", "Ashen harmonics drifting darker and brighter: a melancholic, slow pad.",
  a=W("Dark/Ashen Harmonics", pos=30, uni=4, det=16), b=W("Dark/Velvet Dusk", pos=50, lvl=50, semi=12), f=("LP 12", 2500, 8), amp=(1500, 2000, 100, 3000), posenv=40,
  env2=(4000, 3000, 60, 3000), fxs=[cho(0.2, 40, 30), rev("Hall", 6.0, 32)], tags=T("Pad", "Dark, Emotional, Warm", "Melancholic, Sad", "Chords, Atmosphere", "Soft", "Wavetable, Evolving, Unison"))
P("Black Choir", "A black choir harmonic table with a monk drone underneath: a requiem.",
  a=W("Dark/Black Choir Harm", pos=40, uni=4, det=14), b=W("Vocal/Bass Chant Oo", pos=30, lvl=50, semi=-12), f=("LP 12", 3000, 10), amp=(900, 2000, 100, 2800),
  fxs=[rev("Hall", 7.0, 35)], tags=T("Choir, Pad", "Dark, Haunting", "Spiritual, Melancholic", "Chords, Atmosphere", "Soft", "Wavetable, Formant"))
P("Rust Hum Pad", "A rust hum with a hollow odd table rising out of it.",
  a=loop("Drones/Rust Hum"), b=W("Dark/Hollow Odd", pos=30, lvl=40), f=("LP 24", 1800, 15), amp=(1500, 2000, 100, 3000), posenv=50, env2=(5000, 2000, 80, 3000),
  fxs=[rev("Hall", 5.0, 28)], tags=T("Pad, Texture", "Dark, Mechanical", "Tense, Mysterious", "Atmosphere, Drone", "Subtle", "Sample-based, Evolving"))
P("Bone Garden", "Bone cracks and skull knocks tuned into a sparse, dark melody.",
  a=one("Foley/Bone Crack"), b=one("Foley/Skull Knock", lvl=60, semi=5), f=("LP 12", 6000, 10), amp=(1, 900, 0, 600),
  fxs=[dly("Tape", 500, 40, 25), rev("Hall", 4.0, 25)], tags=T("Percussion, Texture", "Haunting, Organic", "Mysterious, Threatening", "Melody, Sound Effect", "Soft", "Sample-based"))
P("Dark Matter Drift", "A dark matter drone with a noise-spectrum table drifting through it.",
  a=loop("Drones/Dark Matter"), b=W("Digital/Noise Spectrum Dark", pos=20, lvl=30), f=("LP 24", 2000, 10), amp=(2000, 2000, 100, 4000),
  fxs=[rev("Hall", 9.0, 40)], mods=[lfo(1, "Drift", 0.04, bpos=0.4)], tags=T("Texture, Pad", "Dark, Experimental", "Mysterious, Apocalyptic", "Drone, Background", "Subtle", "Sample-based, Evolving"))
P("Koto of Ash", "A dark koto-like string with long echoes: east of nowhere.",
  a=one("Dark Instruments/Koto of Ash"), f=("LP 12", 5000, 10), amp=(1, 3000, 0, 2000),
  fxs=[dly("Tape", 450, 45, 30), rev("Hall", 4.0, 28)], tags=T("Pluck, Guitar", "Dark, Organic", "Melancholic, Mysterious", "Melody", "Soft", "Sample-based"))
P("Whisper Corridor", "A whispering vowel table and wind tunnel, moving slowly down a corridor.",
  a=W("Vocal/Whisper Air", pos=50), b=loop("Drones/Wind Tunnel", lvl=35), f=("Band", 2000, 15), amp=(1500, 2000, 100, 3000),
  fxs=[pha(0.06, 60, 40, 30), rev("Hall", 6.0, 35)], mods=[lfo(1, "Sine", 0.05, cutoff=0.3)], tags=T("Texture, Choir", "Haunting, Ethereal", "Mysterious, Tense", "Atmosphere", "Subtle", "Formant, Sample-based"))
P("Mourning Bells", "Iron bells and a mourning bell table: a funeral in the distance.",
  a=one("Metals/Tubular Bell"), b=W("Dark/Mourning Bell Harm", pos=40, lvl=30), f=("LP 12", 5000, 5), amp=(1, 5000, 10, 4000),
  fxs=[rev("Hall", 6.0, 32)], tags=T("Bells", "Dark, Haunting, Metallic", "Sad, Spiritual", "Melody, Accent", "Soft", "Sample-based, Layered"))
P("Grey Rain", "A grey square table with a soft glitch, falling like rain at night.",
  a=W("Dark/Grey Square", pos=40, uni=3, det=12), f=("LP 12", 2200, 10), amp=(400, 2000, 70, 2000),
  fxs=[mot("Broken", "1/16", 30, smooth=50, ir="Glass Air", irmix=30), rev("Hall", 4.0, 25)], tags=T("Pad, Synth", "Dark, Emotional", "Melancholic, Sad", "Chords, Atmosphere", "Soft", "Wavetable, Modulated"))
P("Static Prayer Pad", "Choir drone, radio static and a whisper, praying to nobody.",
  a=loop("Drones/Haunted Choir Drone"), b=loop("Industrial/Radio Static", lvl=20), f=("LP 12", 3500, 10), amp=(2000, 2000, 100, 3500),
  fxs=[cru(10, 2, 20), rev("Hall", 6.0, 32)], tags=T("Choir, Texture", "Haunting, Experimental", "Spiritual, Mysterious", "Atmosphere, Background", "Subtle", "Sample-based, Bitcrushing"))
P("Cold Iron Keys", "Bowed iron with a soft attack: dark keys for slow progressions.",
  a=one("Dark Instruments/Bowed Iron"), b=W("Dark/Velour Pad Table", pos=30, lvl=40), f=("LP 12", 3000, 8), amp=(300, 2000, 90, 2500),
  fxs=[rev("Hall", 5.0, 28)], tags=T("Keys, Pad", "Dark, Metallic, Emotional", "Melancholic", "Chords", "Soft", "Sample-based, Wavetable"))
P("Low Chant", "A deep chant table with an even glow above it: monastery at midnight.",
  a=W("Vocal/Throat Uh", pos=40, uni=3, det=10), b=W("Dark/Even Glow", pos=40, lvl=35, semi=12), f=("LP 12", 2500, 10), amp=(900, 2000, 100, 2500),
  fxs=[rev("Hall", 6.0, 30)], tags=T("Choir", "Dark, Haunting", "Spiritual, Mysterious", "Chords, Drone", "Soft", "Wavetable, Formant"))
P("Midnight Pluck", "A dark pluck through a dotted echo and a long hall.",
  a=one("Dark Instruments/Dark Pluck"), f=("LP 12", 4500, 10), amp=(1, 2500, 0, 1800),
  fxs=[dly("Tape", 375, 45, 30), rev("Hall", 4.5, 28)], tags=T("Pluck", "Dark, Emotional", "Melancholic, Mysterious", "Melody, Arpeggio", "Soft", "Sample-based, Feedback"))

# ---- Bass & Low-End ----------------------------------------------------------------------------------------
category("BAS")
P("808 Slam", "The 808 slam, glided and clipped: hybrid trap low end.",
  a=one("Impacts/808 Slam"), f=("LP 24", 3000, 10), amp=(1, 1600, 80, 300), vmode="Mono", glide=60,
  fxs=[fx("distortion", model="Filthy", drive=3, tone=4, level=-6, blend=30)], tags=T("Bass", "Powerful, Dark", "Threatening", "Bassline", "Heavy", "Sample-based, Glide"))
P("Distorted 808 Bass", "The distorted 808, mono and nasty, for drill and hybrid cues.",
  a=one("Impacts/Distorted 808"), f=("LP 24", 4000, 10), amp=(1, 1400, 80, 250), vmode="Mono", glide=40,
  fxs=[comp(-16, 4)], tags=T("Bass", "Distorted, Aggressive", "Threatening", "Bassline", "Extreme", "Sample-based, Distortion, Glide"))
P("Fold Bass", "A folded sine bass that grows teeth as you play harder.",
  a=W("Aggressive/Fold Sine", pos=10), f=("LP 24", 1500, 20, 40), amp=(1, 400, 85, 150), vmode="Mono", sub=40, posenv=60, env2=(1, 300, 20, 200), velocity=80,
  tags=T("Bass, Synth", "Aggressive, Warm", "Tense", "Bassline", "Strong", "Wavetable, Distortion, Modulated"))
P("Doom FM Bass", "The FM doom table, low and slow, with a growl in its sustain.",
  a=W("Aggressive/FM Doom", pos=30), f=("LP 24", 900, 25, 30, 40), amp=(5, 600, 90, 300), vmode="Mono", sub=35,
  mods=[lfo(1, "Sine", "1/8", apos=0.2)], fxs=[dist("RAT", 3, 4, -6)], tags=T("Bass", "Dark, Aggressive", "Threatening", "Bassline", "Heavy", "FM, Distortion, Modulated"))
P("Reese of the Damned", "Two FM reese tables detuned against each other, slowly beating.",
  a=W("Aggressive/FM Reese Body", pos=40, uni=4, det=25), b=W("Aggressive/FM Reese Body", pos=60, lvl=60, fine=12), f=("LP 24", 1100, 20, 20), amp=(5, 800, 100, 300),
  vmode="Mono", fxs=[cho(0.12, 40, 30), dist("RAT", 3, 4, -6)], tags=T("Bass, Synth", "Dark, Dirty, Wide", "Threatening", "Bassline", "Heavy", "FM, Unison"))
P("Sub Hit Bass", "A clean sub hit with a short click, mono, for cinematic pulses.",
  a=one("Impacts/Sub Bass Hit"), f=("LP 24", 1200, 10), amp=(1, 1500, 70, 200), vmode="Mono",
  tags=T("Bass", "Clean, Powerful", "Tense", "Bassline, Impact", "Strong", "Sample-based"))
P("Grind Pluck Bass", "Bass pluck grit with a sub, tight and short for sequences.",
  a=one("Dark Instruments/Bass Pluck Grit"), f=("LP 24", 2000, 25, 30), amp=(1, 350, 0, 120), vmode="Mono", sub=30,
  fxs=[mot("Pulse 16ths", "1/16", 40)], tags=T("Bass, Pluck", "Dirty, Aggressive", "Tense", "Bassline, Sequence", "Strong", "Sample-based, Sequenced"))
P("Rectified Low", "A rectified table bass, hollow and buzzing, glued with a comp.",
  a=W("Aggressive/Rectified", pos=40), f=("LP 24", 1400, 20, 35), amp=(1, 500, 85, 150), vmode="Mono", sub=30,
  fxs=[comp(-18, 4)], tags=T("Bass, Synth", "Dirty, Distorted", "Tense", "Bassline", "Strong", "Wavetable, Distortion"))
P("PD Bass", "A phase-distortion resonant bass that sweeps on every note.",
  a=W("Digital/PD Resonant", pos=20), f=("LP 24", 2000, 15, 40), amp=(1, 400, 85, 150), vmode="Mono", posenv=60, env2=(1, 250, 10, 150),
  tags=T("Bass, Synth", "Digital, Vintage", "Tense", "Bassline", "Moderate", "Wavetable, Resonance, Modulated"))
P("Power Hum Bass", "A power hum buzzing under a sub sine: low end with electricity in it.",
  a=loop("Drones/Power Hum"), f=("LP 24", 800, 15), amp=(5, 800, 100, 300), vmode="Mono", sub=50,
  tags=T("Bass, Texture", "Mechanical, Dark", "Tense", "Bassline, Drone", "Moderate", "Sample-based"))
P("Asym Grind Bass", "The asymmetric grind table, slammed and clipped: a bass that bites.",
  a=W("Aggressive/Asym Grind", pos=50), f=("LP 24", 1600, 30, 40, 40), amp=(1, 450, 85, 150), vmode="Mono", sub=35,
  fxs=[pun(55, "Annihilate", 120, 50)], tags=T("Bass, Synth", "Aggressive, Distorted", "Apocalyptic", "Bassline", "Extreme", "Wavetable, Distortion"))
P("Tresillo Sub", "A sub sine bass in a tresillo gate: Latin rhythm, horror tone.",
  a=W("Dark/Sub Octaves", pos=10), f=("LP 24", 600, 10), amp=(1, 800, 100, 200), vmode="Mono",
  fxs=[mot("Tresillo", "1/16", 90)], tags=T("Bass", "Dark, Clean", "Tense", "Bassline, Rhythm", "Moderate", "Wavetable, Gated"))

# ---- Leads & Synths ----------------------------------------------------------------------------------------
category("LED")
P("Siren Lead", "A siren vowel table with glide and a wide echo: a call from the dark.",
  a=W("Vocal/Siren Eh Ee", pos=50), f=("LP 12", 5000, 10), amp=(10, 800, 90, 500), vmode="Legato", glide=120,
  fxs=[dly("Ping-Pong", 375, 40, 25), rev("Hall", 3.5, 22)], tags=T("Lead", "Haunting, Ethereal", "Mysterious, Sad", "Lead, Melody", "Moderate", "Wavetable, Formant, Glide"))
P("Buchla Scream", "The Buchla bite table folding harder as it rises: a screaming West Coast lead.",
  a=W("Aggressive/Buchla Bite", pos=30), f=("LP 24", 6000, 20, 30), amp=(2, 600, 85, 300), posenv=50, env2=(1, 600, 40, 300),
  vmode="Legato", glide=40, fxs=[dly("Tape", 375, 30, 18)], tags=T("Lead, Synth", "Aggressive, Bright", "Tense", "Lead, Solo", "Strong", "Wavetable, Distortion, Modulated"))
P("Sync Scream", "A sync triangle scream with drive: the classic lead, made dangerous.",
  a=W("Aggressive/Sync Tri Scream", pos=50, uni=2, det=10), f=("LP 24", 7000, 20), amp=(2, 500, 90, 250), vmode="Legato", glide=30,
  mods=[lfo(1, "Triangle", "1/8", apos=0.3)], fxs=[dist("RAT", 3, 6, -6)], tags=T("Lead", "Aggressive, Bright", "Tense", "Lead, Solo", "Strong", "Wavetable, Modulated, Glide"))
P("Robot Choir Lead", "Robot vowels morphing as you hold: a lead that speaks.",
  a=W("Vocal/Robot Vowels", pos=20), f=("LP 12", 6000, 10), amp=(10, 800, 90, 400), posenv=70, env2=(300, 1500, 40, 500),
  vmode="Legato", glide=60, fxs=[cho(0.5, 40, 30), dly("Ping-Pong", 250, 30, 15)], tags=T("Lead, Choir", "Digital, Experimental", "Futuristic", "Lead, Melody", "Moderate", "Wavetable, Formant, Modulated"))
P("8-Bit Wraith", "An 8-bit choir table with a haunting echo: chiptune from a ghost.",
  a=W("Digital/8-Bit Choir", pos=40), f=("LP 12", 6000, 10), amp=(5, 600, 80, 400), vmode="Legato", glide=40,
  fxs=[dly("Tape", 450, 45, 28), rev("Hall", 3.0, 20)], tags=T("Lead", "Digital, Haunting", "Nostalgic, Mysterious", "Lead, Melody", "Moderate", "Bitcrushing, Glide"))
P("FM Snarl Lead", "The FM snarl table with a wide unison and drive: a lead with teeth.",
  a=W("Aggressive/FM Snarl 2:3", pos=40, uni=3, det=15), f=("LP 24", 5000, 20, 30), amp=(2, 500, 85, 250), vmode="Legato", glide=35,
  fxs=[dist("RAT", 4, 6, -8), dly("Ping-Pong", 375, 25, 15)], tags=T("Lead, Synth", "Aggressive, Bright", "Tense", "Lead, Solo", "Strong", "FM, Unison, Distortion"))
P("Cut Fold Lead", "A cut fold table with a resonant filter riding over it.",
  a=W("Aggressive/Cut Fold", pos=40), f=("LP 24", 3500, 45, 40), amp=(2, 500, 85, 300), vmode="Legato", glide=40,
  tags=T("Lead", "Aggressive, Warm", "Tense", "Lead, Melody", "Moderate", "Wavetable, Resonance, Glide"))
P("PD Lead", "A phase-distortion saw pulse lead, bright and vintage, a little echo.",
  a=W("Digital/PD Saw Pulse", pos=50), f=("LP 24", 6000, 15), amp=(2, 500, 90, 300), vmode="Legato", glide=30,
  fxs=[dly("Ping-Pong", 375, 30, 18)], tags=T("Lead, Synth", "Vintage, Bright", "Nostalgic", "Lead, Melody", "Moderate", "Wavetable, Glide"))
P("Demon Lead", "The demon vox table, glided and driven, for hellish melodies.",
  a=W("Vocal/Demon Vox", pos=60), f=("LP 24", 4500, 20), amp=(5, 700, 90, 400), vmode="Legato", glide=80,
  fxs=[dist("Metal Zone", 4, 5, -10), rev("Hall", 3.0, 20)], tags=T("Lead", "Aggressive, Haunting, Distorted", "Threatening, Apocalyptic", "Lead, Solo", "Heavy", "Wavetable, Formant, Glide"))
P("Glass Lead", "A glass partial table with a soft attack: a fragile lead.",
  a=W("Metal/Glass Partial", pos=40), f=("LP 12", 7000, 8), amp=(30, 800, 80, 600), vmode="Legato", glide=50,
  fxs=[dly("Tape", 500, 40, 25), rev("Hall", 4.0, 25)], tags=T("Lead", "Glassy, Ethereal", "Sad, Dreamy", "Lead, Melody", "Soft", "Wavetable, Glide"))

# ---- Pads & Evolving Textures --------------------------------------------------------------------------------
category("PAD")
P("Velour Night", "A velour pad table with chorus and a long hall: warm, dark and wide.",
  a=W("Dark/Velour Pad Table", pos=30, uni=5, det=20), f=("LP 12", 2500, 8), amp=(1200, 2000, 100, 3000), posenv=30, env2=(5000, 3000, 70, 3000),
  fxs=[cho(0.25, 45, 35), rev("Hall", 6.0, 32)], tags=T("Pad", "Warm, Dark, Wide", "Melancholic, Peaceful", "Chords, Atmosphere", "Soft", "Wavetable, Unison, Evolving"))
P("Spectral Scan Pad", "A spectral scan table sweeping slowly through its partials.",
  a=W("Digital/Spectral Scan", pos=10, uni=3, det=12), f=("LP 12", 5000, 10), amp=(1500, 2000, 100, 3000), posenv=80, env2=(8000, 2000, 100, 3000),
  fxs=[rev("Hall", 7.0, 35)], tags=T("Pad, Texture", "Digital, Ethereal", "Futuristic, Dreamy", "Atmosphere, Chords", "Subtle", "Wavetable, Evolving"))
P("Tam Tam Cloud", "A tam tam swell table rising out of silence into a hall.",
  a=W("Metal/Tam Tam Swell", pos=10, uni=3, det=10), f=("LP 12", 4000, 10), amp=(2000, 2000, 100, 4000), posenv=70, env2=(6000, 2000, 90, 4000),
  fxs=[rev("Hall", 8.0, 40)], tags=T("Pad, Bells", "Metallic, Ethereal", "Mysterious, Epic", "Atmosphere", "Subtle", "Wavetable, Evolving"))
P("Choir of Machines", "A choir formant saw with a machine room drone under it.",
  a=W("Vocal/Choir Formant Saw", pos=40, uni=4, det=15), b=loop("Drones/Machine Room", lvl=35), f=("LP 12", 3500, 10), amp=(1000, 2000, 100, 3000),
  fxs=[rev("Hall", 6.0, 30)], tags=T("Choir, Pad", "Mechanical, Haunting", "Futuristic, Tense", "Chords, Atmosphere", "Soft", "Wavetable, Formant, Hybrid"))
P("Smoke Peak Pad", "A smoke peak table with its resonance wandering: a pad that breathes.",
  a=W("Dark/Smoke Peak", pos=30, uni=4, det=14), f=("LP 12", 3000, 10), amp=(1200, 2000, 100, 3000),
  mods=[lfo(1, "Drift", 0.06, apos=0.4)], fxs=[rev("Hall", 6.0, 30)], tags=T("Pad", "Dark, Warm", "Mysterious, Melancholic", "Chords, Atmosphere", "Soft", "Wavetable, Modulated, Evolving"))
P("Granular Grit Pad", "A granular grit table, dusty and crackling, slowly evolving.",
  a=W("Digital/Granular Grit", pos=40, uni=3, det=15), f=("LP 12", 4000, 10), amp=(1500, 2000, 100, 3000), posenv=50, env2=(5000, 2000, 80, 3000),
  fxs=[cru(12, 1, 20), rev("Hall", 5.0, 30)], tags=T("Pad, Texture", "Dirty, Experimental", "Nostalgic, Mysterious", "Atmosphere", "Subtle", "Wavetable, Bitcrushing, Evolving"))
P("Organ Fog", "A cathedral drawbar table lost in fog: soft, tremulous, far away.",
  a=W("Dark/Cathedral Drawbars", pos=50, uni=3, det=10), f=("LP 12", 2500, 8), amp=(800, 2000, 100, 3000),
  fxs=[trem(4, 20), rev("Hall", 7.0, 38)], tags=T("Pad, Organ", "Warm, Haunting", "Nostalgic, Spiritual", "Chords, Atmosphere", "Soft", "Wavetable"))
P("Ice Choir", "Choir ee-oo vowels and a glacier drone with shimmer.",
  a=W("Vocal/Choir Ee Oo", pos=30, uni=4, det=14), b=loop("Drones/Glacier", lvl=30), f=("LP 12", 6000, 8), amp=(1500, 2000, 100, 3500),
  fxs=[rev("Hall", 8.0, 40, shimmer=25)], tags=T("Choir, Pad", "Ethereal, Glassy, Beautiful", "Peaceful, Spiritual", "Chords, Atmosphere", "Subtle", "Wavetable, Formant, Shimmer"))
P("Hammered Sheet Pad", "A hammered sheet metal table moving slowly, cold and wide.",
  a=W("Metal/Hammered Sheet", pos=20, uni=4, det=16), f=("LP 12", 4000, 10), amp=(1500, 2000, 100, 3000), posenv=40, env2=(6000, 2000, 90, 3000),
  fxs=[cho(0.2, 40, 30), rev("Hall", 6.0, 32)], tags=T("Pad, Texture", "Metallic, Wide", "Tense, Mysterious", "Atmosphere", "Soft", "Wavetable, Evolving"))
P("Random Partial Bloom", "Random partials blooming as the envelope opens: never the same twice.",
  a=W("Digital/Random Partials", pos=10, uni=3, det=12), f=("LP 12", 4500, 10), amp=(1000, 2000, 100, 3000), posenv=70, env2=(3000, 3000, 50, 3000),
  mods=[lfo(1, "S&H", 0.3, apos=0.2)], fxs=[rev("Hall", 6.0, 32)], tags=T("Pad", "Experimental, Ethereal", "Dreamy, Mysterious", "Atmosphere", "Subtle", "Wavetable, Evolving, Modulated"))
P("Wind Choir", "A wind tunnel drone and a chant table, slowly swelling.",
  a=loop("Drones/Wind Tunnel"), b=W("Vocal/Chant Oh Ah", pos=40, lvl=50, uni=3, det=12), f=("LP 12", 3000, 10), amp=(2000, 2000, 100, 3500),
  fxs=[mot("Swell", "1/8", 30, smooth=90), rev("Hall", 6.0, 32)], tags=T("Choir, Texture", "Ethereal, Haunting", "Mysterious, Spiritual", "Atmosphere", "Subtle", "Sample-based, Formant"))
P("Low Resonance Pad", "A low resonance table with a slow sweep: dark and full.",
  a=W("Dark/Low Resonance", pos=20, uni=4, det=14), f=("LP 24", 2000, 20), amp=(1000, 2000, 100, 3000),
  mods=[lfo(1, "Sine", 0.07, cutoff=0.3)], fxs=[rev("Hall", 5.0, 28)], tags=T("Pad", "Dark, Warm", "Tense, Mysterious", "Chords, Atmosphere", "Soft", "Wavetable, Modulated"))

# ---- Keys & Piano ----------------------------------------------------------------------------------------------
category("KEY")
P("Iron Bell Keys", "Iron bells with a warm harmonic table: dark electric-piano feel.",
  a=one("Metals/Iron Bell"), b=W("Dark/Even Glow", pos=30, lvl=45), f=("LP 12", 5000, 8), amp=(1, 2500, 30, 1500), velocity=70,
  fxs=[cho(0.4, 30, 25), rev("Plate", 2.0, 20)], tags=T("Keys, Electric Piano", "Dark, Warm, Metallic", "Melancholic", "Chords, Melody", "Soft", "Sample-based, Layered"))
P("Glass Bowl Keys", "Glass bowls tuned into a piano: delicate, cold and pretty.",
  a=one("Metals/Glass Bowl"), f=("LP 12", 8000, 5), amp=(1, 3000, 20, 2000), velocity=60,
  fxs=[rev("Hall", 3.5, 25)], tags=T("Keys, Bells", "Glassy, Beautiful", "Dreamy, Sad", "Melody, Chords", "Soft", "Sample-based"))
P("Steel Pan Night", "A dark steel pan through a tape echo: islands at the end of the world.",
  a=one("Metals/Steel Pan Dark"), f=("LP 12", 6000, 8), amp=(1, 1500, 0, 1000),
  fxs=[dly("Tape", 375, 40, 25), rev("Room", 1.5, 15)], tags=T("Mallets, Keys", "Metallic, Organic", "Nostalgic, Mysterious", "Melody", "Soft", "Sample-based, Feedback"))
P("Lo-Fi Organ Keys", "A lo-fi organ table on a worn tape: an old church recording.",
  a=W("Digital/Lo-Fi Organ", pos=40), f=("LP 12", 4000, 8), amp=(5, 1500, 90, 400),
  fxs=[trem(5, 10), rev("Room", 1.8, 18)], tags=T("Organ, Keys", "Vintage, Dirty", "Nostalgic", "Chords", "Soft", "Bitcrushing, Wavetable"))
P("Rebar Piano", "Tuned rebar struck like piano strings: industrial keys.",
  a=one("Metals/Rebar Ring"), b=W("Metal/Tuned Rebar", pos=40, lvl=35), f=("LP 12", 6000, 8), amp=(1, 3000, 20, 2000), velocity=70,
  fxs=[rev("Hall", 3.0, 20)], tags=T("Keys, Bells", "Metallic, Mechanical", "Tense, Mysterious", "Melody, Chords", "Moderate", "Sample-based, Layered"))
P("Brass Formant Keys", "A brass formant table played short: punchy keys for stabs.",
  a=W("Dark/Brass Formant", pos=50), f=("LP 24", 4000, 15, 40), amp=(2, 600, 40, 300),
  fxs=[comp(), rev("Room", 1.2, 12)], tags=T("Keys, Brass", "Warm, Powerful", "Triumphant", "Chords, Accent", "Moderate", "Wavetable, Formant"))

# ---- Plucks, Sequences & Rhythmic ------------------------------------------------------------------------------
category("PLK")
P("Iron String Seq", "Iron strings stepping in sixteenths with a ping-pong echo.",
  a=one("Dark Instruments/Iron String"), f=("LP 12", 5000, 10, 30), amp=(1, 600, 0, 300),
  fxs=[mot("Pulse 16ths", "1/16", 60, d2mix=25, d2time="1/8D"), rev("Room", 1.2, 12)], tags=T("Pluck, Guitar", "Metallic, Dark", "Tense", "Sequence, Arpeggio", "Moderate", "Sample-based, Sequenced"))
P("Distorted Pluck Arp", "A distorted pluck arpeggio that bites on the downbeats.",
  a=one("Dark Instruments/Distorted Pluck"), f=("LP 24", 5000, 15, 30), amp=(1, 400, 0, 200),
  fxs=[mot("Ostinato", "1/16", 50), dly("Ping-Pong", 375, 30, 18)], tags=T("Pluck", "Distorted, Aggressive", "Tense", "Arpeggio, Sequence", "Strong", "Sample-based, Distortion, Sequenced"))
P("Pipe Sequence", "Pipe strikes in a clave rhythm with a metal shimmer space.",
  a=one("Metals/Pipe Strike"), f=("LP 12", 7000, 8), amp=(1, 1500, 0, 800),
  fxs=[mot("Clave 3-2", "1/16", 80, ir="Metal Shimmer", irmix=30)], tags=T("Mallets, Percussion", "Metallic, Bright", "Tense", "Sequence, Rhythm", "Moderate", "Sample-based, Gated"))
P("PD Pluck", "A phase-distortion pulse pluck, short and percussive, for fast arps.",
  a=W("Digital/PD Pulse", pos=60), f=("LP 24", 4000, 20, 50), amp=(1, 250, 0, 150), posenv=-60, env2=(1, 200, 0, 150),
  fxs=[dly("Ping-Pong", 250, 30, 15)], tags=T("Pluck, Synth", "Digital, Bright", "Futuristic", "Arpeggio, Sequence", "Moderate", "Wavetable, Modulated"))
P("Crushed Seq", "A crushed saw pluck in a broken pattern: a malfunctioning sequencer.",
  a=W("Digital/Crushed Saw", pos=30), f=("LP 24", 3500, 20, 40), amp=(1, 300, 0, 150),
  fxs=[mot("Broken", "1/16", 80), dly("Digital", 180, 35, 15)], tags=T("Pluck, Synth", "Digital, Dirty", "Tense, Futuristic", "Sequence", "Moderate", "Bitcrushing, Sequenced"))
P("Chime Ostinato", "A chime cluster stepping through an ostinato, glass air behind it.",
  a=one("Metals/Chime Cluster"), f=("LP 12", 9000, 5), amp=(1, 2000, 0, 1500),
  fxs=[mot("Ostinato", "1/16", 70, ir="Glass Air", irmix=30)], tags=T("Bells, Mallets", "Glassy, Bright", "Hopeful, Tense", "Sequence, Arpeggio", "Soft", "Sample-based, Gated"))
P("Wood Knock Groove", "Wood knocks and door thuds tuned and sequenced: an organic groove.",
  a=one("Foley/Wood Knock"), b=one("Foley/Door Thud", lvl=60, semi=-12), f=("LP 12", 8000, 8), amp=(1, 700, 0, 400),
  fxs=[mot("Tresillo", "1/16", 70), rev("Room", 1.0, 12)], tags=T("Percussion", "Organic, Warm", "Tense", "Rhythm, Sequence", "Moderate", "Sample-based, Gated"))
P("Muted Steel Pulse", "Muted steel in steady eighths, a dotted echo answering.",
  a=one("Dark Instruments/Muted Steel"), f=("LP 12", 5000, 10), amp=(1, 300, 0, 150),
  fxs=[mot("Pulse 8ths", "1/16", 60, d1mix=30, d1time="1/8D", d1fb=40)], tags=T("Pluck, Guitar", "Metallic, Clean", "Tense", "Sequence, Rhythm", "Moderate", "Sample-based, Feedback"))
P("Glitch Arp", "A glitch stutter played as an arpeggio: digital rain.",
  a=one("Risers & FX/Data Glitch"), f=("LP 12", 9000, 8), amp=(1, 800, 0, 400),
  fxs=[dly("Ping-Pong", 250, 35, 20)], tags=T("FX, Pluck", "Digital, Experimental", "Futuristic, Tense", "Arpeggio, Sound Effect", "Moderate", "Sample-based, Bitcrushing"))
P("Pulse Train Seq", "A pulse train table sequenced tight: robotic and dry.",
  a=W("Digital/Pulse Train", pos=40), f=("LP 24", 4000, 15, 30), amp=(1, 250, 0, 120),
  fxs=[mot("Machine", "1/16", 70)], tags=T("Synth, Pluck", "Digital, Mechanical", "Futuristic", "Sequence", "Moderate", "Wavetable, Sequenced"))

# ---- Guitars & Organic --------------------------------------------------------------------------------------------
category("GTR")
P("Ash Koto Duet", "Koto of ash with a dark pluck an octave down: two strings in the dark.",
  a=one("Dark Instruments/Koto of Ash"), b=one("Dark Instruments/Dark Pluck", lvl=55, semi=-12), f=("LP 12", 5000, 8), amp=(1, 3000, 0, 2000),
  fxs=[dly("Tape", 450, 40, 25), rev("Hall", 3.5, 22)], tags=T("Guitar, Pluck", "Organic, Dark", "Melancholic, Mysterious", "Melody", "Soft", "Sample-based, Layered"))
P("Iron Twelve", "Iron strings doubled and detuned like a dark twelve-string.",
  a=one("Dark Instruments/Iron String"), b=one("Dark Instruments/Iron String", lvl=60, semi=12, fine=8), f=("LP 12", 6000, 8), amp=(1, 3500, 0, 2000),
  fxs=[cho(0.5, 30, 25), rev("Hall", 3.0, 20)], tags=T("Guitar", "Metallic, Organic", "Melancholic", "Chords, Melody", "Soft", "Sample-based, Layered"))
P("Bowed Blade", "A bowed saw blade, slow and wailing, like a cursed cello.",
  a=one("Metals/Bowed Saw Blade"), f=("LP 12", 5000, 8), amp=(400, 2000, 100, 2500), vmode="Legato", glide=80,
  fxs=[rev("Hall", 5.0, 30)], tags=T("Texture, Strings", "Haunting, Metallic", "Sad, Mysterious", "Melody, Solo", "Soft", "Sample-based, Glide"))
P("Muted Steel Strum", "Muted steel strummed in a gallop: dark folk on the keys.",
  a=one("Dark Instruments/Muted Steel"), f=("LP 12", 6000, 8), amp=(1, 500, 0, 300),
  fxs=[mot("Gallop", "1/16", 50), rev("Room", 1.5, 15)], tags=T("Guitar", "Organic, Dark", "Tense", "Rhythm, Chords", "Moderate", "Sample-based, Gated"))

# ---- Sound Effects & Transitions ------------------------------------------------------------------------------------
category("SFX")
P("Noise Riser", "A four-second noise riser for the bar before the hit.",
  a=one("Risers & FX/Noise Riser 4s"), f=("HP 12", 200, 5), amp=(1, 4000, 100, 800), fxs=[rev("Hall", 3.0, 20)],
  tags=T("FX, Noise", "Bright, Powerful", "Tense", "Transition", "Strong", "Sample-based"))
P("Screaming Riser", "A screaming riser: saws and noise climbing into distortion.",
  a=one("Risers & FX/Screaming Riser"), f=("HP 12", 150, 5), amp=(1, 5000, 100, 800), fxs=[rev("Hall", 3.0, 18)],
  tags=T("FX", "Aggressive, Distorted", "Tense, Apocalyptic", "Transition", "Extreme", "Sample-based, Distortion"))
P("Downlifter", "A downlifter falling away after the hit.",
  a=one("Risers & FX/Downlifter"), f=("LP 24", 9000, 5), amp=(1, 3000, 100, 800), fxs=[rev("Hall", 3.0, 20)],
  tags=T("FX, Noise", "Dark, Powerful", "Tense", "Transition", "Moderate", "Sample-based"))
P("Sub Fall", "A sub falling into the floor: the drop after the drop.",
  a=one("Risers & FX/Sub Fall"), f=("LP 24", 3000, 5), amp=(1, 2500, 100, 600),
  tags=T("FX, Bass", "Dark, Powerful", "Threatening", "Transition, Impact", "Strong", "Sample-based"))
P("Reverse Swell", "A reversed swell into the next downbeat.",
  a=one("Risers & FX/Reverse Swell", sstart=45), f=("LP 24", 9000, 5), amp=(1, 2000, 100, 100),
  tags=T("FX", "Ethereal, Dark", "Tense", "Transition", "Moderate", "Sample-based"))
P("Reverse Metal", "Reversed gong metal sucking into the hit.",
  a=one("Risers & FX/Reverse Metal", sstart=45), f=("LP 24", 9000, 5), amp=(1, 2500, 100, 100),
  tags=T("FX, Bells", "Metallic, Dark", "Tense, Mysterious", "Transition", "Moderate", "Sample-based"))
P("Reverse Boom", "A reversed boom: the hit before the hit.",
  a=one("Risers & FX/Reverse Boom"), f=("LP 24", 9000, 5), amp=(1, 1600, 100, 100),
  tags=T("FX, Percussion", "Powerful, Dark", "Tense, Epic", "Transition, Impact", "Strong", "Sample-based"))
P("Glitch Stutter", "A glitch stutter for edits and transitions.",
  a=one("Risers & FX/Glitch Stutter"), f=("LP 24", 9000, 5), amp=(1, 1200, 100, 200),
  tags=T("FX", "Digital, Experimental", "Futuristic, Tense", "Transition, Sound Effect", "Moderate", "Sample-based, Bitcrushing"))
P("Whoosh Heavy", "A heavy whoosh passing left to right.",
  a=one("Foley/Whoosh Heavy"), f=("LP 24", 9000, 5), amp=(1, 1500, 100, 300),
  tags=T("FX, Noise", "Powerful", "Tense", "Transition, Sound Effect", "Moderate", "Sample-based"))
P("Sword Draw", "A blade drawn from its sheath, ringing.",
  a=one("Foley/Sword Draw"), f=("LP 24", 12000, 5), amp=(1, 1200, 100, 300),
  tags=T("FX", "Metallic, Bright", "Tense, Epic", "Sound Effect, Accent", "Moderate", "Sample-based"))
P("Glass Shatter", "A pane of glass shattering, shards falling.",
  a=one("Foley/Glass Shatter"), f=("LP 24", 14000, 5), amp=(1, 2000, 100, 400), fxs=[rev("Room", 1.5, 15)],
  tags=T("FX", "Glassy, Bright", "Tense, Threatening", "Sound Effect, Impact", "Strong", "Sample-based"))
P("Pressure Release FX", "A long pressure release: a hatch opening on a dead ship.",
  a=one("Foley/Pressure Release"), f=("LP 24", 12000, 5), amp=(1, 2500, 100, 500),
  tags=T("FX, Noise", "Mechanical", "Tense, Futuristic", "Sound Effect", "Moderate", "Sample-based"))
P("Rubble Fall FX", "Rubble falling after a collapse.",
  a=one("Foley/Rubble Fall"), f=("LP 24", 10000, 5), amp=(1, 2500, 100, 500), fxs=[rev("Room", 1.5, 15)],
  tags=T("FX", "Organic, Dark", "Apocalyptic", "Sound Effect", "Moderate", "Sample-based"))
P("Footsteps in the Dark", "Heavy footsteps on gravel, tuned and spaced.",
  a=one("Foley/Footstep Heavy"), b=one("Foley/Gravel Step", lvl=50), f=("LP 24", 9000, 5), amp=(1, 1000, 100, 300), fxs=[rev("Room", 1.5, 15)],
  tags=T("FX, Percussion", "Organic, Dark", "Tense, Threatening", "Sound Effect, Rhythm", "Moderate", "Sample-based, Layered"))
P("Cloth and Blade", "Cloth swishes and a blade scrape: a fight in the shadows.",
  a=one("Foley/Cloth Swish"), b=one("Foley/Blade Scrape", lvl=50), f=("LP 24", 12000, 5), amp=(1, 1200, 100, 300),
  tags=T("FX", "Organic, Metallic", "Tense", "Sound Effect", "Moderate", "Sample-based, Layered"))

# ---- Strings / Vox --------------------------------------------------------------------------------------------------
category("STR")
P("Tension Wire", "A tension strings drone with a bowed rail on top: the moment before.",
  a=loop("Drones/Tension Strings Drone"), b=one("Metals/Singing Rail", lvl=35, semi=12), f=("LP 12", 5000, 8), amp=(1500, 2000, 100, 3000),
  fxs=[rev("Hall", 5.0, 30)], tags=T("Strings, Texture", "Dark, Haunting", "Tense, Threatening", "Atmosphere, Drone", "Moderate", "Sample-based, Layered"))
P("Bowed Bell Strings", "A bowed bell sustained like a string section, slow and pure.",
  a=one("Metals/Bowed Bell"), f=("LP 12", 6000, 8), amp=(600, 2000, 100, 2500),
  fxs=[rev("Hall", 6.0, 32)], tags=T("Strings, Bells", "Ethereal, Metallic", "Sad, Spiritual", "Chords, Atmosphere", "Soft", "Sample-based"))
category("VOX")
P("Monk Choir", "Monks chanting 'oo' with a bass voice under them.",
  a=W("Vocal/Monk Oo", pos=40, uni=4, det=12), b=W("Vocal/Bass Voice Ah", pos=40, lvl=50, semi=-12), f=("LP 12", 3000, 8), amp=(700, 2000, 100, 2500),
  fxs=[rev("Hall", 6.0, 32)], tags=T("Choir", "Dark, Haunting", "Spiritual", "Chords", "Soft", "Wavetable, Formant"))
P("Demon Choir", "A demon vox table, distorted, in a cathedral: the choir of the damned.",
  a=W("Vocal/Demon Vox", pos=40, uni=4, det=15), f=("LP 24", 4000, 15), amp=(400, 2000, 100, 2500),
  fxs=[dist("RAT", 3, 5, -8), rev("Hall", 6.0, 30)], tags=T("Choir", "Aggressive, Haunting, Distorted", "Threatening, Apocalyptic", "Chords, Atmosphere", "Heavy", "Wavetable, Formant, Distortion"))
P("Growl Brass", "Growl vox and a low horn table: brass that snarls.",
  a=W("Vocal/Growl Vox", pos=40, uni=3, det=12), b=W("Dark/Low Horn Table", pos=50, lvl=50), f=("LP 24", 3000, 15, 30), amp=(30, 1500, 90, 800),
  fxs=[rev("Hall", 3.0, 20)], tags=T("Brass, Choir", "Aggressive, Powerful", "Epic, Threatening", "Chords, Melody", "Strong", "Wavetable, Formant"))
