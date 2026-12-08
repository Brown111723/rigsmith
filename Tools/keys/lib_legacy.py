"""The 28 patches built in code (KeysPatches.cpp), in their original order: their numbers never change, so
projects that saved a Sound by number still open on the same one."""
from keysgen import legacy, T

legacy("Piano", "KEY", "A sampled upright, damped and honest, in a small room: the starting point for anything played.",
       "Sample: Upright Piano", "", "Single Sample",
       T("Piano, Keys", "Warm, Organic", "Intimate, Peaceful", "Chords, Melody", "Soft", "Sample-based"))
legacy("Electric Piano", "KEY", "FM tines with a soft bark when pushed, trembling gently through a plate.",
       "Wavetable: FM Bell", "", "Single Wavetable",
       T("Electric Piano, Keys", "Warm, Vintage", "Nostalgic, Peaceful", "Chords", "Soft", "FM, Modulated"))
legacy("Organ", "KEY", "Drawbar organ through a slow rotary speaker: gospel warmth that leans into grit when you dig in.",
       "Wavetable: Organ", "", "Single Wavetable",
       T("Organ, Keys", "Warm, Vintage", "Nostalgic, Spiritual", "Chords", "Moderate", "Wavetable, Modulated"))
legacy("Strings", "STR", "An analogue string machine: wide unison saws with an octave on top, a slow bow and a big hall.",
       "Wavetable: Basic Shapes", "Wavetable: Basic Shapes", "Dual Wavetable",
       T("Synth, Strings, Pad", "Warm, Vintage, Wide", "Nostalgic, Hopeful", "Chords, Background", "Moderate", "Analog, Unison"))
legacy("Bass", "BAS", "A round, solid mono bass with a sub underneath and a short filter snap.",
       "Wavetable: Basic Shapes", "", "Single Wavetable",
       T("Synth, Bass", "Warm, Clean", "Peaceful", "Bassline", "Moderate", "Analog, Filtering"))
legacy("Industrial Pulse", "IND", "A dark sampled pulse over a driven industrial bass, chopped into sixteenths and crushed in parallel.",
       "Sample: Dark Pulse", "Sample: Industrial Bass", "Dual Sample",
       T("Bass, Synth", "Dark, Dirty, Mechanical", "Threatening, Tense", "Rhythm, Sequence", "Heavy", "Sample-based, Sequenced, Distortion"))
legacy("Brass Blast", "CIN", "A designed brass blast with a growling trombone under it, punished into a trailer-sized stab.",
       "Sample: Brass Blast", "Sample: Trombone Growl", "Dual Sample",
       T("Brass", "Powerful, Dirty", "Epic", "Accent, Impact", "Heavy", "Layered, Distortion"))
legacy("Frozen Strings", "STR", "Cellos stretched into ice, a low string drone beneath, held in a long hall.",
       "Sample: Frozen Cellos", "Sample: Low Strings Drone", "Dual Sample",
       T("Strings, Cello", "Dark, Haunting", "Melancholic, Sad", "Atmosphere, Drone", "Soft", "Stretched, Layered"))
legacy("Gong Cloud", "DRK", "A gong stretched into a cloud with a cymbal wash, swelling and breathing in time.",
       "Sample: Gong Cloud", "Sample: Cymbal Wash", "Dual Sample",
       T("Percussion, Texture", "Metallic, Ethereal", "Mysterious, Dark", "Atmosphere, Drone", "Moderate", "Stretched, Sequenced"))
legacy("Reese Menace", "BAS", "A detuned reese, low-passed and gliding, chewed up by distortion and a crushed parallel layer.",
       "Sample: Reese Growl", "", "Single Sample",
       T("Bass, Synth", "Dark, Distorted, Aggressive", "Threatening", "Bassline", "Heavy", "Distortion, Glide, Unison"))
legacy("Tension Gate", "CIN", "A tense pad sliced by a trance gate and thrown between the speakers.",
       "Sample: Tension Pad", "", "Single Sample",
       T("Pad, Synth", "Dark, Modern", "Tense", "Rhythm, Atmosphere", "Moderate", "Gated, Sequenced"))
legacy("Dark Voices", "VOX", "Low voices over a smeared organ: a choir heard from the next room of a cathedral.",
       "Sample: Dark Voices", "Sample: Organ Smear", "Dual Sample",
       T("Choir, Organ", "Dark, Haunting", "Mysterious, Spiritual", "Atmosphere", "Soft", "Layered, Stretched"))
legacy("Metal Ostinato", "PLK", "A metal pluck over glass bells, galloping in sixteenths with ping-pong echoes.",
       "Sample: Metal Pluck", "Sample: Glass Bells", "Dual Sample",
       T("Bells, Percussion", "Metallic, Bright", "Tense", "Sequence, Rhythm", "Strong", "Sequenced, Layered"))
legacy("Sub Impact", "SFX", "A sub boom and a big drum, punished and thrown into a hall: the hit at the end of the trailer.",
       "Sample: Sub Boom", "Sample: Big Drum", "Dual Sample",
       T("Percussion, FX", "Dark, Powerful", "Epic, Apocalyptic", "Impact", "Extreme", "Layered, Distortion"))
legacy("Organ of Doom", "DRK", "A church organ with the pedal an octave below, filling a vast stone hall.",
       "Sample: Organ", "Sample: Organ Pedal", "Dual Sample",
       T("Organ", "Dark, Powerful", "Threatening, Spiritual", "Chords", "Strong", "Layered, Sample-based"))
legacy("Init Synth", "LED", "A plain starting point: one saw, a gentle filter and a little room.",
       "Wavetable: Basic Shapes", "Wavetable: PWM", "Dual Wavetable",
       T("Synth", "Clean", "Peaceful", "Lead, Layer", "Subtle", "Analog, Wavetable"))
legacy("Lead", "LED", "A wide supersaw lead with a synced edge, legato glide and ping-pong echoes.",
       "Wavetable: Basic Shapes", "Wavetable: Sync", "Dual Wavetable",
       T("Synth, Lead", "Bright, Modern, Wide", "Triumphant", "Lead, Melody", "Strong", "Unison, Glide"))
legacy("Pad", "PAD", "Harmonics and formants slowly opening under a chorus and a long hall.",
       "Wavetable: Harmonics", "Wavetable: Formant", "Dual Wavetable",
       T("Synth, Pad", "Warm, Wide", "Dreamy, Peaceful", "Atmosphere, Chords", "Soft", "Evolving, Wavetable, Formant"))
legacy("Glass Grains", "PAD", "A glass pad scattered into grains, echoing into a shimmer.",
       "Sample: Glass Pad", "", "Single Sample",
       T("Texture, Pad", "Glassy, Ethereal", "Dreamy", "Atmosphere", "Soft", "Granular, Shimmer"))
legacy("Layered Keys", "KEY", "Felt piano with a soft wavetable layer underneath and a little chorus.",
       "Sample: Felt Keys", "Wavetable: Basic Shapes", "Sample + Wave",
       T("Piano, Synth", "Warm", "Intimate, Nostalgic", "Chords", "Soft", "Layered, Hybrid"))
legacy("Choir Stretch", "VOX", "Airy voices time-stretched into a slow-moving choir pad.",
       "Sample: Choir Air", "", "Single Sample",
       T("Choir", "Ethereal, Haunting", "Spiritual, Dreamy", "Atmosphere", "Soft", "Stretched"))
legacy("Bell Layers", "KEY", "Sampled bell tines with an FM bell an octave up, echoing through a hall.",
       "Sample: Bell Tines", "Wavetable: FM Bell", "Sample + Wave",
       T("Bells, Keys", "Bright, Glassy", "Hopeful, Dreamy", "Melody", "Moderate", "Layered, FM"))
legacy("Growl Bass", "BAS", "A growling wavetable bass, its position swept by the envelope, gliding mono.",
       "Wavetable: Growl", "", "Single Wavetable",
       T("Synth, Bass", "Dirty, Aggressive", "Tense", "Bassline", "Strong", "Wavetable, Glide, Filtering"))
legacy("Pluck", "PLK", "A bright synthetic pluck with a quick filter, echoing in ping-pong.",
       "Sample: Pluck", "", "Single Sample",
       T("Pluck, Synth", "Bright, Clean", "Happy", "Arpeggio, Melody", "Moderate", "Sample-based, Feedback"))
legacy("Two-Engine Atmos", "PAD", "A stretched choir and a moving spectral table, opening over seconds into a shimmer.",
       "Sample: Choir Air", "Wavetable: Spectral", "Sample + Wave",
       T("Choir, Texture", "Ethereal, Wide", "Mysterious, Dreamy", "Atmosphere", "Soft", "Stretched, Evolving, Shimmer, Hybrid"))
legacy("Cello Ensemble", "STR", "Sampled cellos looped into a sustained section with a gentle attack.",
       "Sample: Cellos", "", "Single Sample",
       T("Cello, Strings", "Warm, Organic, Emotional", "Melancholic", "Melody, Chords", "Moderate", "Sample-based"))
legacy("FM Keys", "KEY", "A two-operator FM keyboard: bell on the attack, body underneath, chorus and plate.",
       "Wavetable: Basic Shapes", "", "Single Wavetable",
       T("Electric Piano, Keys", "Bright, Digital, Vintage", "Nostalgic", "Chords", "Moderate", "FM"))
legacy("Harmonic Pad", "PAD", "Odd harmonics through a vowel filter: a hollow, singing pad.",
       "Wavetable: Basic Shapes", "", "Single Wavetable",
       T("Synth, Pad", "Warm, Ethereal", "Peaceful, Dreamy", "Atmosphere", "Soft", "Formant, Unison"))
