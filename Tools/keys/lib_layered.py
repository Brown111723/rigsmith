"""Multi-engine presets: two to four layers of different synthesis, each with its own effects, then the master
chain. Dark, heavy, rhythmic first (game and film scores, industrial, doom)."""
from keysgen import *  # noqa: F401,F403

# ---- Cinematic & Hybrid ------------------------------------------------------------------------
category("CIN")

LP("Titan Hit", "An anvil strike fused to a struck gong and a burst of ringing air: one note is a trailer hit.",
   [Lay("Linear Arithmetic", 85, e1=LA_ATTACK["Anvil"], e2=90, e3=30, e4=10, e5=35, e6=25, f=("LP 24", 6000, 10, 20), amp=(1, 1800, 0, 1500), level=-4),
    Lay("Modal", 70, e1=MATERIAL["Gong"], e2=85, e3=45, e4=40, e5=80, e6=20, e7=40, e8=50, tune=-12, f=("LP 12", 4000, 5), amp=(1, 6000, 0, 5000), level=-6),
    Lay("Noise / Resonator", 45, e1=30, e2=70, e3=40, e5=20, f=("Band", 900, 30, 30), amp=(1, 900, 0, 700), level=-10,
        fxs=[rev("Hall", 5.0, 45)])],
   fxs=[pun(40, "Smash", 60, 45), comp(-20, 5), rev("Hall", 3.5, 22)],
   tags=T("Percussion, FX", "Powerful, Metallic, Aggressive", "Epic, Threatening", "Impact", "Extreme", "Multi-Engine, Physical Model, Layered"))

LP("Desert Throat", "A low 'oo' from a buzzing throat over an overblown tube and desert wind: an ancient, enormous voice.",
   [Lay("Formant", 85, e1=VOWEL["U"], e2=25, e3=70, e4=30, e5=15, e6=20, e7=35, f=("LP 12", 2200, 10), amp=(900, 2000, 100, 2500), tune=-12, level=-5),
    Lay("Tube", 60, e1=70, e2=45, e3=40, e4=55, e5=50, e6=10, e7=45, e8=35, tune=-24, f=("LP 24", 900, 15), amp=(1400, 2000, 100, 2500), level=-8),
    Lay("Noise / Resonator", 40, e1=20, e2=40, e3=30, e6=30, e7=0, e8=80, f=("Band", 600, 20), amp=(2000, 2000, 100, 3000), level=-14)],
   fxs=[dly("Tape", 650, 30, 15), rev("Hall", 7.0, 38)],
   mods=[lfo(1, "Drift", 0.08, L1_e1=0.25), lfo(2, "Sine", 0.05, cutoff=0.2)],
   tags=T("Choir, Texture", "Dark, Haunting, Organic", "Mysterious, Epic", "Atmosphere, Background", "Moderate", "Multi-Engine, Formant, Physical Model"))

LP("Spice Choir", "A choir whose vowels drift from 'ah' to 'oh' over a shimmering additive halo: vast and ceremonial.",
   [Lay("Formant", 85, e1=VOWEL["A"], e2=55, e3=85, e4=15, e5=35, e6=55, e7=55, f=("LP 12", 5000, 5), amp=(700, 2000, 100, 2500), level=-5),
    Lay("Additive", 55, e1=80, e2=30, e3=55, e4=15, e6=60, e7=70, unison=3, detune=15, f=("HP 12", 400, 5), amp=(1500, 2000, 100, 3000), level=-10,
        fxs=[cho(0.3, 50, 40)])],
   fxs=[rev("Hall", 8.0, 42, shimmer=25)],
   mods=[lfo(1, "Triangle", 0.06, L1_e1=0.35)],
   tags=T("Choir, Pad", "Ethereal, Beautiful, Wide", "Spiritual, Epic", "Chords, Atmosphere", "Soft", "Multi-Engine, Formant, Shimmer"))

LP("Sandworm", "A sub saw, a crackling resonant rumble and a slowly orbiting terrain tone: something huge moving underground.",
   [Lay("Virtual Analog", 85, e1=0, e3=60, e6=20, e7=40, f=("LP 24", 400, 30, 30, 40), amp=(400, 2000, 100, 1800), vmode="Mono", tune=-12, level=4),
    Lay("Noise / Resonator", 50, e1=15, e2=75, e3=60, e5=45, e6=20, f=("LP 12", 1200, 20), amp=(800, 2000, 100, 2000), level=-2),
    Lay("Wave Terrain", 45, e1=60, e2=70, e5=40, e6=60, e7=30, f=("LP 24", 900, 25), amp=(1200, 2000, 100, 2000), tune=-12, level=-2)],
   fxs=[dist("RAT", 4, 3, -8), rev("Hall", 4.5, 25)],
   mods=[lfo(1, "Drift", 0.1, L3_e3=0.4, L3_e4=0.4)],
   tags=T("Bass, Texture", "Dark, Powerful, Dirty", "Threatening, Tense", "Bassline, Drone", "Heavy", "Multi-Engine, Distortion, Evolving"))

LP("Hellgate Brass", "Unison saws, an FM brass stab and a growling horn tube, all through a crushed wall: brass from below.",
   [Lay("Virtual Analog", 80, e1=0, e2=50, e6=25, e7=45, unison=5, detune=25, f=("LP 24", 1800, 20, 45, 35), amp=(15, 600, 85, 300), level=2),
    Lay("FM", 65, e1=ALG(1), e2=25, e3=25, e5=55, e6=35, e7=55, f=("LP 12", 3500, 10), amp=(5, 400, 70, 250), level=0),
    Lay("Tube", 50, e1=80, e2=30, e3=60, e4=70, e7=80, e8=60, tune=-12, f=("LP 24", 1400, 15), amp=(30, 500, 90, 300), level=-1)],
   fxs=[pun(45, "Annihilate", 70, 50), dist("Metal Zone", 3, 5, -10), rev("Hall", 3.0, 18)],
   tags=T("Brass, Synth", "Aggressive, Distorted, Powerful", "Apocalyptic, Epic", "Chords, Melody", "Extreme", "Multi-Engine, FM, Distortion"))

LP("Argent Furnace", "A ring-modulated clang and a folded sine pulse together, gated in sixteenths: a foundry in a cue.",
   [Lay("Ring / AM", 75, e1=55, e2=40, e3=20, e4=35, e7=30, f=("Band 24", 2400, 35, 30), amp=(1, 350, 40, 200), level=-6),
    Lay("Wavefolder", 70, e1=60, e2=40, e3=35, e4=30, e5=60, f=("LP 24", 3000, 20, 40), amp=(1, 400, 60, 250), level=-6,
        fxs=[cru(8, 2, 35)])],
   fxs=[mot("Machine", "1/16", 85, filter=35), pun(35, "Grind", 55, 50), rev("Room", 1.4, 12)],
   tags=T("Synth, Percussion", "Metallic, Mechanical, Aggressive", "Tense, Threatening", "Rhythm, Sequence", "Heavy", "Multi-Engine, Gated, Sequenced"))

# ---- Industrial & Mechanical --------------------------------------------------------------------
category("IND")

LP("Rust Choir Machine", "A scanned spring-ring drone with a mechanical vowel choir, chopped by a machine pattern.",
   [Lay("Scanned", 80, e1=60, e2=25, e3=30, e4=55, e5=20, e7=35, f=("LP 24", 2500, 20, 20), amp=(20, 1500, 90, 800), level=-6),
    Lay("Formant", 60, e1=VOWEL["O"], e2=70, e3=50, e6=60, e7=40, f=("LP 12", 3000, 10), amp=(40, 1500, 90, 800), level=-8)],
   fxs=[mot("Machine", "1/16", 75, filter=40, pan=40), pun(30, "Crush", 45, 45), rev("Plate", 1.8, 16)],
   mods=[lfo(2, "S&H", "1/8", L1_e8=0.3)],
   tags=T("Texture, Synth", "Mechanical, Metallic, Haunting", "Tense, Mysterious", "Rhythm, Atmosphere", "Strong", "Multi-Engine, Gated, Formant"))

LP("Grinder Ostinato", "A metallic FM pluck doubled by a stiff steel string: a sixteenth-note machine for action cues.",
   [Lay("FM", 80, e1=ALG(3), e2=60, e3=45, e4=70, e5=60, e6=25, e7=75, f=("LP 24", 4000, 20, 40), amp=(1, 250, 0, 150), level=6),
    Lay("String", 70, e1=15, e2=40, e3=75, e4=55, e5=45, e8=70, f=("LP 12", 5000, 10), amp=(1, 400, 0, 200), level=6)],
   fxs=[mot("Pulse 16ths", "1/16", 70), dist("RAT", 3, 6, -8), dly("Ping-Pong", 375, 25, 14)],
   tags=T("Pluck, Synth", "Metallic, Mechanical, Aggressive", "Tense", "Sequence, Rhythm", "Strong", "Multi-Engine, FM, Physical Model"))

LP("Hydraulic Lung", "A breathing tube, a hissing resonator and a mono sub that swell together like a press about to fire.",
   [Lay("Tube", 75, e1=75, e2=60, e3=25, e4=40, e5=55, e6=0, e7=30, f=("LP 12", 1800, 15), amp=(600, 1500, 100, 900), level=-6),
    Lay("Noise / Resonator", 55, e1=70, e2=35, e3=30, e5=15, e6=40, e7=50, f=("HP 12", 900, 15), amp=(300, 1500, 100, 800), level=-10),
    Lay("Virtual Analog", 70, e1=0, e3=80, f=("LP 24", 250, 10), amp=(400, 1500, 100, 800), vmode="Mono", tune=-12, level=-6)],
   fxs=[comp(-18, 4), rev("Room", 1.8, 18)],
   mods=[lfo(1, "Sine", 0.25, L1_e1=0.3, L2_e1=0.2)],
   tags=T("Texture, Bass", "Mechanical, Dark, Organic", "Tense, Threatening", "Drone, Background", "Moderate", "Multi-Engine, Physical Model, Layered"))

LP("Piston Choir", "Linear-arithmetic metal chugs on a vector sustain, pumping in eighths under a dark hall.",
   [Lay("Linear Arithmetic", 80, e1=LA_ATTACK["Metal Chug"], e2=85, e3=40, e4=35, e5=50, e6=25, f=("LP 24", 3200, 15, 30), amp=(1, 500, 60, 250), level=-6),
    Lay("Vector", 60, e1=60, e2=20, e3=40, e4=30, e6=60, e7=40, f=("LP 24", 1600, 20), amp=(5, 600, 80, 300), level=-8)],
   fxs=[mot("Pulse 8ths", "1/8", 80, smooth=15), pun(35, "Smash", 50, 40), rev("Hall", 2.5, 16)],
   tags=T("Synth, Percussion", "Mechanical, Dark, Powerful", "Tense, Apocalyptic", "Rhythm, Bassline", "Heavy", "Multi-Engine, Gated, Sample-based"))

# ---- Metal & Heavy Rock ---------------------------------------------------------------------------
category("MET")

LP("Demon Riff Engine", "Saturated saws, a resonant phase-distortion bark and a folded sub, mono and slammed: riffs at 200 bpm.",
   [Lay("Virtual Analog", 85, e1=0, e3=40, e6=10, e7=70, unison=3, detune=18, f=("LP 24", 2600, 25, 35, 50), amp=(1, 300, 80, 120), level=-6),
    Lay("Phase Distortion", 65, e1=20, e2=80, e3=60, f=("LP 12", 3500, 15), amp=(1, 250, 70, 120), level=-8),
    Lay("Wavefolder", 55, e1=70, e3=0, e5=70, e7=60, tune=-12, f=("LP 24", 900, 10), amp=(1, 300, 90, 120), level=-8)],
   fxs=[dist("Metal Zone", 5, 6, -12), pun(45, "Annihilate", 80, 55), eq(low=2, mid=-3, high=1)],
   tags=T("Synth, Lead", "Aggressive, Distorted, Dirty", "Apocalyptic, Triumphant", "Rhythm, Melody", "Extreme", "Multi-Engine, Distortion, Layered"))

LP("Djent Wall", "A plucked steel string with a palm-muted body, doubled by a gritty saw and gated tight.",
   [Lay("String", 85, e1=10, e2=35, e3=70, e4=40, e5=70, e8=85, tune=-12, f=("LP 24", 3500, 15, 30), amp=(1, 300, 30, 120), level=3),
    Lay("Virtual Analog", 55, e1=0, e7=55, f=("LP 24", 1800, 20, 40), amp=(1, 250, 50, 100), tune=-12, level=-1)],
   fxs=[comp(-22, 6), pun(50, "Grind", 75, 60), dist("RAT", 5, 5, -10)],
   tags=T("Guitar, Synth", "Aggressive, Distorted, Metallic", "Apocalyptic", "Rhythm, Accent", "Extreme", "Multi-Engine, Physical Model, Distortion"))

# ---- Dark & Atmospheric ---------------------------------------------------------------------------
category("DRK")

LP("Autumn Dusk", "A softly bowed string, a dim additive pad and a whispered vowel, slow and grey: melancholy at the window.",
   [Lay("String", 75, e1=30, e2=85, e3=40, e5=55, e6=70, f=("LP 12", 2600, 8), amp=(600, 2000, 100, 2500), level=-6),
    Lay("Additive", 55, e1=40, e2=70, e3=40, e7=50, f=("LP 12", 1800, 5), amp=(1500, 2000, 100, 3000), level=-10),
    Lay("Formant", 35, e1=VOWEL["O"], e3=30, e4=60, e8=70, f=("LP 12", 2000, 5), amp=(2000, 2000, 100, 3000), level=-14)],
   fxs=[dly("Tape", 520, 35, 18), rev("Hall", 6.5, 36)],
   tags=T("Strings, Pad", "Dark, Emotional, Beautiful", "Melancholic, Sad", "Chords, Atmosphere", "Soft", "Multi-Engine, Physical Model, Layered"))

LP("Broadcast Hymn", "A whispering choir, crackling resonant noise and a slowly morphing scanned tone: a broken broadcast hymn.",
   [Lay("Formant", 70, e1=VOWEL["A"], e3=60, e4=40, e6=30, e8=55, f=("LP 12", 3000, 8), amp=(800, 2000, 100, 2500), level=-7),
    Lay("Noise / Resonator", 45, e1=35, e2=65, e5=60, e6=25, f=("Band", 1500, 25), amp=(1000, 2000, 100, 2500), level=-12,
        fxs=[cru(9, 3, 40)]),
    Lay("Scanned", 55, e1=35, e2=20, e4=30, e6=40, e8=60, f=("LP 24", 2000, 15), amp=(1500, 2000, 100, 3000), level=-9)],
   fxs=[pha(0.07, 60, 40, 35), rev("Hall", 7.0, 40)],
   tags=T("Choir, Texture", "Haunting, Experimental, Dark", "Mysterious, Spiritual", "Atmosphere, Background", "Subtle", "Multi-Engine, Formant, Bitcrushing"))

LP("Spiral Keys", "A dirty FM electric piano with a crackling noise bed and a crushed tail: broken, intimate industrial keys.",
   [Lay("FM", 85, e1=ALG(5), e2=25, e3=55, e4=25, e5=40, e6=10, e7=60, f=("LP 12", 4500, 8), amp=(1, 1800, 30, 700), velocity=70, level=-6),
    Lay("Noise / Resonator", 35, e1=25, e2=30, e5=80, e6=50, e7=0, f=("LP 12", 2500, 5), amp=(1, 3000, 60, 1500), level=-18)],
   fxs=[cru(10, 2, 35), od("Tube Screamer", 4, 5, -4), dly("Tape", 430, 30, 18), rev("Plate", 2.2, 20)],
   tags=T("Electric Piano, Keys", "Dirty, Vintage, Haunting", "Melancholic, Mysterious", "Chords, Melody", "Moderate", "Multi-Engine, FM, Bitcrushing"))

LP("Black Glass", "Struck glass over a stretched additive shimmer: cold, brittle and very far away.",
   [Lay("Modal", 80, e1=MATERIAL["Glass"], e2=70, e3=65, e4=25, e5=45, e6=30, e8=50, f=("HP 12", 300, 5), amp=(1, 4000, 0, 3500), level=-6),
    Lay("Additive", 50, e1=70, e2=40, e4=55, e6=60, f=("LP 12", 6000, 5), amp=(800, 3000, 60, 3500), level=-12)],
   fxs=[dly("Ping-Pong", 560, 40, 22), rev("Hall", 8.0, 44, shimmer=20)],
   tags=T("Bells, Texture", "Glassy, Dark, Ethereal", "Mysterious, Sad", "Melody, Atmosphere", "Subtle", "Multi-Engine, Physical Model, Shimmer"))

# ---- Bass & Low-End ---------------------------------------------------------------------------------
category("BAS")

LP("Reaper Bass", "A mono saw, an FM growl an octave up and a folded sub, glued and distorted: the bass of a boss fight.",
   [Lay("Virtual Analog", 85, e1=0, e3=50, e7=40, f=("LP 24", 700, 30, 45, 40), amp=(1, 400, 90, 120), level=-5),
    Lay("FM", 55, e1=ALG(2), e2=25, e5=55, e6=45, e7=50, tune=12, f=("LP 24", 1800, 20, 30), amp=(1, 300, 70, 120), level=-10),
    Lay("Wavefolder", 60, e1=40, e5=80, e7=70, f=("LP 24", 300, 5), amp=(1, 400, 100, 120), level=-8)],
   fxs=[dist("RAT", 5, 4, -10, blend=40), comp(-16, 4)],
   tags=T("Bass, Synth", "Aggressive, Dirty, Powerful", "Apocalyptic, Threatening", "Bassline", "Heavy", "Multi-Engine, FM, Distortion"))

LP("Leviathan Sub", "A clean sine sub with a ring-modulated grit layer that only bites when you play hard.",
   [Lay("Virtual Analog", 90, e1=100, e3=40, f=("LP 24", 200, 5), amp=(2, 600, 100, 200), level=4),
    Lay("Ring / AM", 50, e1=40, e2=50, e3=30, e4=40, e7=40, f=("LP 24", 1400, 20, 40), amp=(1, 300, 40, 150), velocity=100, level=-2)],
   fxs=[comp(-18, 5), dist("RAT", 2, 4, -4, blend=25)],
   tags=T("Bass", "Dark, Powerful, Clean", "Threatening", "Bassline", "Strong", "Multi-Engine, Layered"))

LP("Industrial Reese", "A vector reese, detuned saws and a crushed grind under them, slowly breathing: wide, ugly and huge.",
   [Lay("Vector", 75, e1=70, e2=40, e3=30, e4=10, e5=60, f=("LP 24", 1100, 25, 20), amp=(5, 800, 100, 300), level=-6),
    Lay("Virtual Analog", 65, e1=0, e6=20, unison=4, detune=35, f=("LP 24", 900, 20), amp=(5, 800, 100, 300), level=-8)],
   fxs=[pun(40, "Grind", 60, 45), cho(0.15, 40, 30), comp(-16, 4)],
   mods=[lfo(1, "Sine", 0.12, cutoff=0.25, L1_e1=0.3)],
   tags=T("Bass, Synth", "Dirty, Wide, Dark", "Threatening, Tense", "Bassline", "Heavy", "Multi-Engine, Unison, Modulated"))

# ---- Leads & Synths ---------------------------------------------------------------------------------
category("LED")

LP("Razor Choir Lead", "A resonant phase-distortion lead with a vocal formant edge riding on top, mono with glide.",
   [Lay("Phase Distortion", 85, e1=30, e2=75, e3=70, e4=15, e5=40, f=("LP 24", 4000, 25, 30), amp=(3, 600, 85, 300), vmode="Legato", glide=60, level=2),
    Lay("Formant", 45, e1=VOWEL["E"], e2=70, e7=80, f=("HP 12", 600, 10), amp=(10, 600, 85, 300), vmode="Legato", glide=60, level=-4)],
   fxs=[dist("Metal Zone", 3, 6, -10), dly("Ping-Pong", 375, 35, 20), rev("Plate", 1.8, 14)],
   tags=T("Lead, Synth", "Aggressive, Bright, Distorted", "Apocalyptic, Triumphant", "Lead, Solo", "Strong", "Multi-Engine, Glide, Distortion"))

LP("Wraith Lead", "A breathy tube voice doubled by a ghostly vowel, wandering slightly in pitch through long echoes.",
   [Lay("Tube", 80, e1=55, e2=40, e3=25, e5=45, e6=35, e8=60, f=("LP 12", 5000, 8), amp=(40, 800, 90, 600), vmode="Legato", glide=90, level=-6),
    Lay("Formant", 45, e1=VOWEL["U"], e3=20, e4=50, e5=40, e8=40, f=("LP 12", 3000, 5), amp=(80, 800, 90, 600), vmode="Legato", glide=90, level=-12)],
   fxs=[dly("Tape", 480, 45, 28), rev("Hall", 4.5, 30)],
   tags=T("Lead", "Haunting, Ethereal, Organic", "Mysterious, Sad", "Melody, Solo", "Soft", "Multi-Engine, Physical Model, Glide"))

# ---- Pads & Evolving Textures ---------------------------------------------------------------------
category("PAD")

LP("Ash Field", "Three slow engines - a drifting terrain, an additive glow and a scanned ring - never quite the same twice.",
   [Lay("Wave Terrain", 70, e1=40, e2=55, e5=30, e6=70, e8=30, f=("LP 24", 2200, 15), amp=(2000, 3000, 100, 4000), level=-8),
    Lay("Additive", 55, e1=50, e2=55, e4=20, e6=40, e7=70, unison=3, detune=12, f=("LP 12", 3000, 5), amp=(2500, 3000, 100, 4000), level=-10),
    Lay("Scanned", 45, e1=45, e2=15, e4=25, e5=30, e8=70, f=("LP 24", 1800, 10), amp=(3000, 3000, 100, 4000), level=-12)],
   fxs=[cho(0.2, 45, 35), rev("Hall", 8.0, 45)],
   mods=[lfo(1, "Drift", 0.05, L1_e3=0.4, L1_e4=0.4), lfo(2, "Triangle", 0.03, L2_e2=0.3)],
   tags=T("Pad, Texture", "Dark, Wide, Ethereal", "Melancholic, Mysterious", "Atmosphere, Chords", "Soft", "Multi-Engine, Evolving, Modulated"))

LP("Frozen Horizon", "A bowed string section of one, an icy additive pad and a thin wind, held still in a huge space.",
   [Lay("String", 70, e1=35, e2=90, e3=55, e6=80, e7=30, f=("LP 12", 3500, 5), amp=(900, 2000, 100, 3000), level=1),
    Lay("Additive", 60, e1=75, e2=35, e3=70, e6=70, f=("HP 12", 500, 5), amp=(1800, 2000, 100, 3500), level=-2),
    Lay("Noise / Resonator", 30, e1=60, e2=30, e8=90, f=("HP 12", 2000, 5), amp=(2500, 2000, 100, 3500), level=-10)],
   fxs=[rev("Hall", 9.0, 48, shimmer=15)],
   tags=T("Pad, Strings", "Ethereal, Beautiful, Wide", "Peaceful, Sad", "Chords, Atmosphere", "Subtle", "Multi-Engine, Physical Model, Shimmer"))

# ---- Plucks, Sequences & Rhythmic -----------------------------------------------------------------
category("PLK")

LP("Iron Sequencer", "A struck steel plate and a hard FM blip, gated in dotted eighths: a cold arpeggio engine.",
   [Lay("Modal", 80, e1=MATERIAL["Plate"], e2=40, e3=70, e4=30, e5=80, e6=50, f=("LP 24", 6000, 10), amp=(1, 600, 0, 300), level=-6),
    Lay("FM", 60, e1=ALG(4), e2=50, e3=35, e5=45, e7=80, f=("LP 24", 4000, 15, 35), amp=(1, 200, 0, 120), level=-9)],
   fxs=[mot("Dotted", "1/16", 60), dly("Ping-Pong", 375, 40, 22), rev("Room", 1.5, 14)],
   tags=T("Pluck, Bells", "Metallic, Mechanical, Bright", "Tense", "Sequence, Rhythm", "Moderate", "Multi-Engine, Physical Model, FM"))

# ---- Sound Effects & Transitions --------------------------------------------------------------------
category("SFX")

LP("War Horn Rise", "An overblown horn and a rising wall of resonant air that swell together over four bars: the call before the battle.",
   [Lay("Tube", 80, e1=85, e2=50, e3=55, e4=80, e7=70, e8=55, tune=-12, f=("LP 24", 800, 20, 60), amp=(3000, 2000, 100, 2500), env2=(6000, 1000, 100, 2000), level=6),
    Lay("Noise / Resonator", 60, e1=50, e2=60, e3=45, e6=35, f=("Band", 500, 30, 70), amp=(4000, 2000, 100, 2500), env2=(6000, 1000, 100, 2000), level=2)],
   fxs=[dist("RAT", 3, 5, -8), rev("Hall", 6.0, 35)],
   tags=T("Brass, FX", "Powerful, Dark, Organic", "Epic, Threatening", "Transition, Sound Effect", "Heavy", "Multi-Engine, Physical Model, Evolving"))

# ---- Keys / Guitars ------------------------------------------------------------------------------
category("KEY")

LP("Hollow Upright", "A sampled piano hammer on a struck-bar body: a piano heard through the walls of an empty house.",
   [Lay("Linear Arithmetic", 85, e1=LA_ATTACK["Upright Piano"], e2=85, e3=60, e4=0, e5=40, e6=40, f=("LP 12", 3500, 5), amp=(1, 3000, 20, 1500), level=-6),
    Lay("Modal", 55, e1=MATERIAL["Bar"], e2=55, e3=40, e5=30, e6=55, f=("LP 12", 2500, 5), amp=(1, 3000, 0, 1500), level=-10)],
   fxs=[dly("Tape", 600, 30, 16), rev("Hall", 4.0, 32)],
   tags=T("Piano, Keys", "Haunting, Vintage, Organic", "Melancholic, Nostalgic", "Melody, Chords", "Soft", "Multi-Engine, Physical Model, Sample-based"))

category("GTR")

LP("Ghost Sitar", "A buzzing waveguide string with a sympathetic second string and a ring-mod shimmer: a drone from far away.",
   [Lay("String", 85, e1=20, e2=80, e3=70, e4=30, e5=40, e7=60, e8=40, f=("LP 12", 5000, 10), amp=(1, 3000, 40, 1800), level=-6),
    Lay("Ring / AM", 35, e1=65, e2=20, e3=60, e6=30, f=("Band", 2500, 20), amp=(5, 2000, 30, 1500), level=-16)],
   fxs=[dly("Tape", 400, 40, 22), rev("Hall", 4.5, 30)],
   tags=T("Guitar, Texture", "Organic, Haunting, Metallic", "Mysterious, Spiritual", "Melody, Drone", "Moderate", "Multi-Engine, Physical Model, Layered"))
