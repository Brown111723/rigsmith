from keysgen import *  # noqa: F401,F403

category("IND")

P("Industrial Machine", "A machine hum and a distorted wavetable locked together, pumping in sixteenths: the engine room of an industrial track.",
  a=W("Synth/Distorted", pos=35, uni=2, det=12), b=S("Designed/Machine Hum", lvl=55),
  f=("LP 24", 2200, 28, 25), amp=(3, 400, 90, 160), env2=(2, 260, 10, 200),
  fxs=[mot("Machine", "1/16", 75, filter=40), pun(35, "Smash", 45, 45), rev("Room", 1.2, 12)],
  tags=T("Synth, Texture", "Mechanical, Dirty, Metallic", "Threatening", "Rhythm, Sequence", "Heavy", "Hybrid, Sequenced, Distortion"))

P("Hydraulic Pressure", "Slow wavetable pressure building under a hissing steam layer; hold a low note and let the filter breathe.",
  a=W("Growl", pos=15, uni=3, det=18), b=S("Designed/Steam Hiss", lvl=30, smode="Loop", lxfade=40),
  f=("LP 24", 900, 40, 35, 30), amp=(120, 1000, 100, 700), env2=(1800, 2500, 60, 800), posenv=45,
  fxs=[dist("RAT", 4, 4, -10), rev("Hall", 2.8, 18)],
  mods=[lfo(1, "Triangle", 0.12, cutoff=0.25)],
  tags=T("Synth, Texture", "Mechanical, Dark, Dirty", "Tense, Threatening", "Drone, Atmosphere", "Strong", "Evolving, Hybrid, Modulated"))

P("Metal Grinder", "A folded saw ground against a metal scrape, the scrape pitched with the keys: harsh, unstable and alive.",
  a=W("Basic Shapes", pos=66, uni=4, det=25, ws="Fold", wsdrive=55), b=S("Designed/Metal Scrape", lvl=50),
  f=("Band 24", 1600, 45, 30, 40), amp=(5, 600, 85, 250), env2=(2, 500, 30, 300),
  fxs=[pun(50, "Fold", 55, 60), fla(0.15, 70, 65, 35), rev("Plate", 1.4, 14)],
  mods=[lfo(2, "S&H", 6, cutoff=0.3)],
  tags=T("Synth, Noise", "Metallic, Distorted, Aggressive", "Threatening", "Lead, Sound Effect", "Extreme", "Distortion, Resonance, Hybrid"))

P("Factory Floor", "A two-bar piston loop pitched under a hollow organ drone: an industrial bed to write over.",
  a=S("Designed/Piston Loop", smode="Loop", lxfade=0), b=W("Organ", pos=40, lvl=40, semi=-12),
  f=("LP 12", 4200, 15, 10), amp=(10, 800, 100, 400),
  fxs=[comp(-20, 4), dly("Tape", 375, 25, 15), rev("Room", 1.6, 18)],
  tags=T("Percussion, Texture", "Mechanical, Metallic", "Tense", "Rhythm, Background", "Moderate", "Sample-based, Sequenced, Hybrid"))

P("Mechanical Heart", "A slow pulse of sub and clank, heartbeat-gated, with a muffled resonance behind it.",
  a=W("Basic Shapes", pos=0, semi=-12), b=S("Designed/Anvil", lvl=35, smode="One-shot", semi=-12),
  f=("LP 24", 600, 30, 40), amp=(2, 900, 70, 300), env2=(1, 180, 0, 150), sub=40,
  fxs=[mot("Heartbeat", "1/8", 90, smooth=20), pun(25, "Crush", 35, 40), rev("Hall", 2.2, 16)],
  tags=T("Bass, Percussion", "Mechanical, Dark", "Tense, Mysterious", "Rhythm, Bassline", "Moderate", "Sequenced, Hybrid"))

P("Steel Crusher", "An anvil and a bit-reduced wave hit together and crushed: a metallic stab for hits and riffs.",
  a=S("Designed/Anvil", smode="One-shot"), b=W("Synth/Bit Reduced 1", pos=50, uni=2, det=20, lvl=55),
  f=("LP 24", 5200, 20, 40), amp=(1, 700, 0, 500), env2=(1, 220, 0, 200), velocity=80,
  fxs=[cru(6, 3, 60), pun(45, "Smash", 60, 55), rev("Plate", 1.3, 12)],
  tags=T("Percussion, Synth", "Metallic, Distorted, Aggressive", "Threatening", "Accent, Impact", "Heavy", "Bitcrushing, Distortion, Hybrid"))

P("Rusted Machinery", "A rust drone turning slowly over a grinding bass wave: old metal, still running.",
  a=S("Designed/Rust Drone"), b=W("Synth/Distorted", pos=60, lvl=40, semi=-12, uni=2, det=8),
  f=("LP 24", 1400, 25, 15), amp=(400, 1500, 100, 1500),
  fxs=[pha(0.08, 70, 50, 40), rev("Hall", 4.0, 26)],
  mods=[lfo(1, "Drift", 0.06, cutoff=0.3, bpos=0.2)],
  tags=T("Texture, Synth", "Dark, Metallic, Dirty", "Dark, Apocalyptic", "Drone, Atmosphere", "Strong", "Evolving, Hybrid, Modulated"))

P("Hydraulic Bass", "A mono bass whose growl opens and hisses like a piston on every note.",
  a=W("Growl", pos=10, semi=-12, uni=2, det=6), b=S("Designed/Steam Hiss", lvl=18, smode="Gate"),
  f=("LP 24", 500, 35, 55, 45, 30), amp=(2, 400, 90, 120), env2=(2, 320, 15, 150), posenv=55, sub=45, vmode="Mono", glide=30,
  fxs=[dist("RAT", 5, 4, -12, blend=30), comp(-16, 4)],
  tags=T("Bass, Synth", "Mechanical, Dirty, Aggressive", "Threatening", "Bassline", "Heavy", "Wavetable, Distortion, Glide"))

P("Machine Gun Pulse", "A bit-reduced chip wave stuttered at sixteenths: rapid, mechanical, relentless.",
  a=W("Synth/Chip 2", pos=40, uni=2, det=15), b=W("Synth/Bit Reduced 2", pos=70, lvl=45, semi=12),
  f=("LP 24", 3000, 30, 45), amp=(1, 200, 60, 80), env2=(1, 90, 0, 60),
  fxs=[mot("Stutter", "1/16", 100), cru(8, 2, 50), dly("Ping-Pong", 125, 20, 12)],
  tags=T("Synth", "Digital, Aggressive, Mechanical", "Tense", "Rhythm, Sequence", "Heavy", "Sequenced, Bitcrushing"))

P("Industrial Saw", "Six detuned saws through a waveshaper and a Metal Zone, opened by velocity: an industrial chord stack.",
  a=W("Basic Shapes", pos=66, uni=6, det=30, ws="Clip", wsdrive=45),
  b=W("Synth/Distorted", pos=20, lvl=45, semi=-12),
  f=("LP 24", 2600, 20, 30), amp=(3, 500, 85, 200), env2=(2, 400, 30, 200), velocity=70,
  fxs=[dist("Metal Zone", 4, 5, -14), eq(low=-2, mid=-3, high=2), rev("Room", 1.1, 10)],
  tags=T("Synth, Lead", "Distorted, Aggressive, Powerful", "Threatening", "Chords, Layer", "Heavy", "Unison, Distortion"))

P("Corrupted System", "A glitch sample and a hand-drawn wave arguing in random steps: the sound of a failing machine.",
  a=S("Designed/Glitch", smode="Loop"), b=W("Synth/Hand Drawn", pos=50, lvl=55),
  f=("Band", 2200, 40, 0), amp=(2, 500, 90, 200),
  fxs=[cru(5, 4, 45), mot("Broken", "1/16", 70, pan=60), dly("Digital", 180, 35, 18)],
  mods=[lfo(2, "S&H", 8, cutoff=0.4, bpos=0.4)],
  tags=T("FX, Synth", "Digital, Experimental, Dirty", "Futuristic, Tense", "Sound Effect, Rhythm", "Strong", "Bitcrushing, Modulated, Hybrid"))

P("Dark Reactor", "A deep sub drone with a hollow formant layer turning above it; a slow pulse runs through the core.",
  a=W("Formant", pos=20, uni=3, det=10), b=S("Designed/Machine Hum", lvl=40, semi=-12),
  f=("LP 24", 800, 30, 20), amp=(800, 2000, 100, 2000), env2=(3000, 4000, 50, 2000), posenv=40, sub=35,
  fxs=[trem(0.5, 35), rev("Hall", 5.0, 30)],
  mods=[lfo(1, "Sine", 0.07, apos=0.3)],
  tags=T("Texture, Pad", "Dark, Mechanical", "Threatening, Apocalyptic", "Drone, Atmosphere", "Strong", "Evolving, Hybrid"))

P("Metallic Tension", "Bowed metal and a high, beating sync wave: unresolved tension for the long moments.",
  a=S("Designed/Bowed Metal"), b=W("Sync", pos=40, lvl=30, semi=12, fine=8, uni=2, det=10),
  f=("HP 12", 300, 10), amp=(1200, 2000, 100, 2500),
  fxs=[dly("Tape", 500, 40, 20), rev("Hall", 6.0, 35)],
  mods=[lfo(1, "Triangle", 0.1, bpos=0.4)],
  tags=T("Texture", "Metallic, Haunting", "Tense, Mysterious", "Atmosphere, Drone", "Moderate", "Hybrid, Evolving"))

P("Heavy Machinery", "A grinding low wave and a piston loop: weight and motion under a heavy riff.",
  a=W("Synth/Distorted", pos=70, semi=-12, uni=3, det=10), b=S("Designed/Piston Loop", lvl=45),
  f=("LP 24", 1200, 25, 30, 50), amp=(4, 600, 95, 250), env2=(2, 350, 20, 200), sub=30,
  fxs=[pun(40, "Smash", 50, 40), comp(-18, 5), rev("Room", 1.0, 10)],
  tags=T("Bass, Texture", "Mechanical, Dirty, Powerful", "Threatening", "Bassline, Rhythm", "Heavy", "Hybrid, Distortion"))

P("Broken Circuit", "Video-game waves with hard sync, switching in random steps through a crusher: a short-circuit lead.",
  a=W("Synth/Video Game 2", pos=30, sync=45), b=W("Synth/Video Game 3", pos=60, lvl=40, semi=7),
  f=("LP 12", 4500, 30, 20), amp=(2, 300, 80, 150), env2=(1, 200, 20, 100), vmode="Legato", glide=20,
  fxs=[cru(7, 3, 55), dly("Ping-Pong", 250, 30, 15)],
  mods=[lfo(2, "S&H", 12, a_sync=0.3)],
  tags=T("Synth, Lead", "Digital, Experimental", "Futuristic", "Lead, Sound Effect", "Moderate", "Bitcrushing, Modulated"))

P("Mechanical Sequence", "A plucked metal wave gated in a machine pattern, echoes landing on the off-beats.",
  a=W("FM Bell", pos=40), b=S("Scoring/Metal Pluck", lvl=55, smode="One-shot"),
  f=("LP 24", 3500, 25, 45), amp=(1, 350, 0, 200), env2=(1, 250, 0, 150),
  fxs=[mot("Machine", "1/16", 60), dly("Ping-Pong", 375, 35, 22), rev("Room", 1.2, 14)],
  tags=T("Pluck, Synth", "Metallic, Mechanical", "Tense", "Sequence, Arpeggio", "Moderate", "Sequenced, FM, Hybrid"))

P("Steel Impact", "An anvil, a brake drum and a sub drop in one hit: industrial punctuation.",
  a=S("Designed/Anvil", smode="One-shot", semi=-12), b=S("Percussion/Brake Drum", lvl=70, smode="One-shot"),
  amp=(1, 1500, 0, 1500), sub=40, velocity=70,
  fxs=[pun(40, "Smash", 50, 50), rev("Hall", 2.8, 20)],
  tags=T("Percussion, FX", "Metallic, Powerful", "Threatening", "Impact, Accent", "Heavy", "Layered, Sample-based"))

P("Grinding Gears", "A slow phaser and a ring of gear-teeth noise over a rusted table: gears that never quite mesh.",
  a=W("Digital", pos=30, uni=2, det=14, fm=20, fmratio=3.5), b=S("Designed/Metal Scrape", lvl=35, semi=-12),
  f=("Comb +", 900, 55), amp=(30, 900, 90, 500),
  fxs=[pha(0.25, 80, 60, 55), pun(30, "Fold", 40, 50), rev("Plate", 1.8, 16)],
  mods=[lfo(1, "Saw Up", 0.5, cutoff=0.2)],
  tags=T("Texture, Synth", "Metallic, Mechanical, Experimental", "Tense", "Sound Effect, Layer", "Strong", "FM, Resonance, Hybrid"))

P("Industrial Drone", "A machine hum and a rust drone a fifth apart, slowly filtered: an endless low bed.",
  a=S("Designed/Machine Hum"), b=S("Designed/Rust Drone", lvl=60, semi=7),
  f=("LP 24", 1100, 25, 0), amp=(1500, 2000, 100, 3000),
  fxs=[pha(0.05, 60, 40, 35), rev("Hall", 6.0, 30)],
  mods=[lfo(1, "Drift", 0.05, cutoff=0.35)],
  tags=T("Texture", "Dark, Mechanical", "Apocalyptic, Dark", "Drone, Background", "Moderate", "Layered, Evolving, Sample-based"))

P("Nuclear Meltdown", "Everything at once: folded saws, a riser in the second oscillator, distortion and a cavernous plate.",
  a=W("Basic Shapes", pos=66, uni=7, det=40, ws="Fold", wsdrive=70), b=S("Designed/Riser", lvl=55, smode="One-shot"),
  f=("LP 24", 3200, 35, 40, 60), amp=(10, 1000, 100, 1200), env2=(4000, 1000, 100, 1000), posenv=30,
  fxs=[dist("HM-2", 6, 6, -16), pun(40, "Smash", 50, 50), rev("Hall", 4.0, 24)],
  tags=T("Synth, FX", "Distorted, Aggressive, Powerful", "Apocalyptic", "Transition, Lead", "Extreme", "Distortion, Unison, Hybrid"))

P("Piston Engine", "A tight, single-note sequence engine: a chip square gated in eighths with a clank on every downbeat.",
  a=W("Synth/Chip 1", pos=20), b=S("Designed/Piston Loop", lvl=40),
  f=("LP 24", 2400, 20, 30), amp=(1, 250, 70, 120), env2=(1, 180, 0, 120), vmode="Mono",
  fxs=[mot("Pulse 8ths", "1/8", 85), comp(-18, 4), rev("Room", 0.9, 10)],
  tags=T("Synth, Bass", "Mechanical, Digital", "Tense", "Sequence, Bassline", "Moderate", "Sequenced, Hybrid"))

P("Assembly Line", "Kalimba tines and chip blips, rhythmic and bright: a cleaner, almost playful industrial pattern.",
  a=S("Designed/Kalimba", smode="One-shot"), b=W("Synth/Chip 3", pos=40, lvl=35, semi=12),
  f=("LP 12", 6000, 10, 20), amp=(1, 600, 0, 300), env2=(1, 150, 0, 100),
  fxs=[mot("Triplet Feel", "1/8T", 60), dly("Ping-Pong", 250, 30, 20), rev("Room", 1.4, 16)],
  tags=T("Pluck, Mallets", "Mechanical, Bright", "Futuristic, Happy", "Sequence, Arpeggio", "Moderate", "Sequenced, Hybrid"))

P("Foundry Pad", "Bowed metal and a wide spectral pad: heat and shimmer over molten iron.",
  a=S("Designed/Bowed Metal"), b=W("Spectral", pos=40, uni=4, det=20, lvl=55),
  f=("LP 12", 3500, 15, 20), amp=(900, 2000, 100, 2000), env2=(3000, 3000, 70, 2000), posenv=40,
  fxs=[cho(0.3, 50, 35), rev("Shimmer", 6.0, 30, shimmer=25, shift="Fifth up")],
  tags=T("Pad, Texture", "Metallic, Ethereal", "Mysterious, Epic", "Atmosphere", "Moderate", "Hybrid, Shimmer, Evolving"))

P("Rivet Gun", "A short bit-crushed square with a sharp click: percussive and dry, for programmed industrial lines.",
  a=W("PWM", pos=60), b=S("Designed/Glitch", lvl=40, smode="One-shot"),
  f=("LP 24", 3800, 35, 55), amp=(1, 120, 0, 80), env2=(1, 90, 0, 60), sub=20,
  fxs=[cru(6, 2, 70), comp(-14, 6)],
  tags=T("Synth, Percussion", "Digital, Dirty", "Tense", "Rhythm, Accent", "Strong", "Bitcrushing, Hybrid"))

P("Conveyor", "A Machine-pattern bass and a hum that rises an octave on each note's envelope: moving freight.",
  a=W("Basic Shapes", pos=80, semi=-12, uni=2, det=10), b=S("Designed/Machine Hum", lvl=40, penv=12),
  f=("LP 24", 900, 30, 35), amp=(2, 500, 85, 150), env2=(2, 400, 0, 200), vmode="Mono",
  fxs=[mot("Machine", "1/16", 70), od("Tube Screamer", 6, 5, -6), comp(-18, 4)],
  tags=T("Bass", "Mechanical, Warm", "Tense", "Bassline, Rhythm", "Strong", "Sequenced, Hybrid"))

P("Iron Lung", "A breathing pad: breath noise and a vowel filter moving in and out on a slow cycle.",
  a=S("Designed/Breath Pad"), b=W("Formant", pos=60, lvl=40, uni=2, det=8),
  f=("Vowel O", 1200, 40), amp=(600, 1500, 100, 1500),
  fxs=[mot("Swell", "1/8", 50, smooth=80), rev("Hall", 3.5, 24)],
  mods=[lfo(1, "Sine", 0.18, cutoff=0.35)],
  tags=T("Texture, Pad", "Mechanical, Haunting", "Dark, Mysterious", "Atmosphere", "Moderate", "Formant, Hybrid, Modulated"))

P("Scrapyard", "Metal scrapes and anvil hits through a ring of comb resonance: found-sound percussion you can play.",
  a=S("Designed/Metal Scrape", smode="One-shot"), b=S("Designed/Anvil", lvl=60, smode="One-shot", semi=-7),
  f=("Comb -", 700, 60), amp=(1, 1200, 0, 900), velocity=75,
  fxs=[pun(35, "Smash", 50, 55), rev("Room", 1.8, 22)],
  tags=T("Percussion, FX", "Metallic, Experimental", "Tense", "Accent, Sound Effect", "Strong", "Resonance, Layered, Sample-based"))

P("Static Discharge", "A distorted FM tone with a spray of digital noise: sparks off a fault.",
  a=W("Synth/FM 2", pos=50, fm=40, fmratio=7, fmfb=30), noise=20,
  f=("HP 12", 600, 25), amp=(2, 300, 60, 200), env2=(1, 150, 0, 100),
  fxs=[cru(9, 6, 40), dist("DS-1", 5, 6, -12), dly("Digital", 90, 45, 15)],
  tags=T("Synth, FX", "Digital, Distorted, Experimental", "Futuristic", "Accent, Sound Effect", "Strong", "FM, Bitcrushing, Distortion"))

P("Turbine", "A hollow drone that spins faster as you hold it, its wavetable whirring under a phaser.",
  a=W("Harmonics", pos=10, uni=4, det=16), b=W("Spectral", pos=0, lvl=45, semi=12),
  f=("LP 24", 1800, 30), amp=(300, 1500, 100, 1500), env2=(6000, 2000, 100, 2000), posenv=80,
  fxs=[pha(0.6, 70, 50, 45), rev("Hall", 3.0, 22)],
  mods=[lfo(1, "Triangle", 0.4, apos=0.25)],
  tags=T("Texture, Synth", "Mechanical, Wide", "Tense, Futuristic", "Drone, Atmosphere", "Moderate", "Wavetable, Evolving, Modulated"))

P("Black Smoke", "A thick, low growl wrapped in Big Muff fuzz with a smoky reverb tail: slow and suffocating.",
  a=W("Growl", pos=60, uni=3, det=15, semi=-12), b=S("Textures/Growl Haze", lvl=40),
  f=("LP 24", 1000, 20, 20), amp=(80, 1200, 100, 900), env2=(800, 1500, 60, 800), posenv=30,
  fxs=[dist("Big Muff", 6, 3, -14), rev("Hall", 4.5, 22)],
  tags=T("Synth, Bass", "Dark, Dirty, Distorted", "Threatening, Dark", "Drone, Bassline", "Heavy", "Distortion, Hybrid"))

P("Clocktower Machine", "Mallet ticks and gear clanks in a dotted pattern: clockwork for trailers and tension cues.",
  a=S("Mallets/Xylophone", smode="One-shot"), b=S("Designed/Anvil", lvl=30, smode="One-shot", semi=12),
  amp=(1, 500, 0, 300),
  fxs=[mot("Dotted", "1/8", 70), dly("Ping-Pong", 333, 30, 18), rev("Hall", 2.0, 18)],
  tags=T("Mallets, Percussion", "Mechanical, Metallic", "Tense, Mysterious", "Sequence, Rhythm", "Moderate", "Sequenced, Layered"))

P("Signal Decay", "A sine and a bit-reduced wave crossfading as the note decays: a clean tone corrupting itself.",
  a=W("Basic Shapes", pos=0), b=W("Synth/Bit Reduced 2", pos=80, lvl=0),
  f=("LP 12", 5000, 10), amp=(5, 2000, 60, 800), env2=(10, 1800, 0, 600), posenv=-40,
  fxs=[cru(10, 2, 30), dly("Tape", 450, 35, 20), rev("Plate", 2.0, 18)],
  mods=[lfo(1, "Saw Down", 0.3, blvl=0.7, alvl=-0.4)],
  tags=T("Synth", "Digital, Experimental", "Melancholic, Futuristic", "Melody, Sound Effect", "Soft", "Bitcrushing, Modulated"))

P("Smelter", "A thick sustained power chord with molten metal underneath: industrial rock in one key.",
  a=S("Designed/Power Chord"), b=S("Designed/Bowed Metal", lvl=35, semi=-12),
  f=("LP 24", 4500, 10), amp=(5, 800, 90, 400),
  fxs=[pun(25, "Smash", 40, 45), rev("Room", 1.2, 12)],
  tags=T("Guitar, Texture", "Distorted, Metallic, Powerful", "Threatening", "Chords, Layer", "Heavy", "Layered, Sample-based, Distortion"))

P("Pneumatic", "Short hisses and thuds, chopped by an off-beat gate: an air-driven rhythm part.",
  a=S("Designed/Steam Hiss", smode="One-shot"), b=W("Basic Shapes", pos=0, semi=-24, lvl=60),
  f=("HP 12", 120, 10), amp=(1, 300, 0, 150), env2=(1, 80, 0, 50),
  fxs=[mot("Offbeat", "1/8", 80), comp(-16, 4), rev("Room", 0.8, 10)],
  tags=T("Percussion, Noise", "Mechanical", "Tense", "Rhythm", "Moderate", "Sequenced, Hybrid"))

P("Reactor Core", "A sustained, pulsing heat: a synced wave sweeping under a heartbeat gate and a crushed parallel layer.",
  a=W("Sync", pos=30, uni=3, det=18, sync=40), b=W("Synth/Overtones", pos=50, lvl=45, semi=-12),
  f=("LP 24", 1600, 35, 20), amp=(200, 1200, 100, 1000), env2=(4000, 3000, 70, 1000), posenv=50,
  fxs=[mot("Heartbeat", "1/8", 50), pun(30, "Crush", 40, 45), rev("Hall", 3.0, 20)],
  mods=[lfo(1, "Sine", 0.1, a_sync=0.4)],
  tags=T("Synth, Pad", "Dark, Powerful", "Tense, Apocalyptic", "Atmosphere, Drone", "Strong", "Wavetable, Sequenced, Modulated"))
