# Rigsmith

A standalone Windows guitar rig built around **Neural Amp Modeler**, with a flexible routing system and a VST3 host — shipped as both **`Rigsmith.exe`** and **`Rigsmith.vst3`** from one codebase.

![Sweeping a JCM800 between two captures (47% / 53%), with Gain, the IN / OUT meters and the rig map under the graph](docs/screenshot-sweep.png)

![The bottom panel for a reverb: the display with IN / OUT meters beside it, Type along the top and the knobs underneath](docs/screenshot-panel.png)

![A Marshall JCM800 with five captures as one row in the library, opened up; the Capture knob in the bottom panel and the small knob on the card switch between them](docs/screenshot-captures.png)

![Amps grouped by type in the library, an Amp + Cab model with the cab IR switched off automatically](docs/screenshot-gear.png)

![The Dual Amp Rig starting point: gate, drive, two NAM + IR paths, then chorus, delay and reverb, with a + on every wire and dice icons in the library](docs/screenshot-dual.png)

![A delay selected: name, icon row and echo display on the left, every control on the right](docs/screenshot-v3.png)

![The OUT block selected: stereo meters, limiter gain reduction and history, master, width and brickwall ceiling](docs/screenshot-io.png)

![A Tuner block in the rig, with strobe, cents needle and reference pitch](docs/screenshot-tuner.png)

![A randomised rig: three NAM amps with their cabs in parallel, then delay and shimmer reverb](docs/screenshot-random.png)

## New in 0.42

- For the family: `Engine/Judge.h`, the ears of Synsmith's and Kitsmith's dice (punch, hiss, dullness, movement, and what you have liked).
- Samples: a long note that swells and fades is a tone, not a hit or a loop. Folders are listened to again once.
- Motion's convolutions are handed over safely between threads.

## New in 0.40

Rigsmith, [Synsmith](https://github.com/brown111723/synsmith) and [Kitsmith](https://github.com/brown111723/kitsmith) hear
each other. In [Tracksmith](https://github.com/brown111723/tracksmith), or any host that runs them in one program:

- **Match**, next to the dice: makes the rig belong with another track. Your amp stays. In front of it goes the other sound's
  kind of dirt; after it, what the other is made of, ringing to your playing, and its room; at the end, an EQ that leaves it
  space. The left of the button is a hint of it, the right a distant cousin with another amp. One step to undo.
- **Your tone is a sound too**: Match in Synsmith or Kitsmith makes a bass, a pad or a drum kit out of your guitar's own tone,
  from what you played last.
- **Track A and Track B**, two new modulation sources: another track, live. Its loudness or its hits move any knob. From a
  Kitsmith, one drum by itself.
- **Make room**: everything here dips while Track A plays. No threshold to set, and it stays when you change the preset.
- **Resonator**, a new effect: a modelled object that rings to what goes through it - a sheet of steel, a gong, a bridge cable,
  a chain, a drum skin, a drain - tuned to a note or a chord. Or rung by another track.

## New in 0.28

- **Synsmith's library: 302 patches** in 13 categories (Industrial & Mechanical, Cinematic & Hybrid, Metal & Heavy Rock,
  Dark & Atmospheric, Bass & Low-End, Leads, Pads, Keys, Plucks & Sequences, Guitars & Organic, Sound Effects,
  Strings, Choirs / Brass / Winds), using all four oscillator configurations. Each one has an ID, a description and
  tags (instrument, character, mood, role, intensity, sound design, oscillators), and its level is calibrated against
  the rest. They're written in `Tools/keys` (`keysgen.py` checks the sources, tags and near-duplicates, then writes
  `Source/Engine/KeysLibrary.inc`); `RigsmithTests --keys` plays every one, `--calibrate-keys` sets their levels.
- **24 new designed sounds** in Synsmith's banks: Karplus-Strong guitars (metal chug, power chord, clean, nylon,
  twelve-string, ebow), modal metals, industrial loops, risers and impacts, formant choirs.
- **Effect presets named after their model** ("Plate: Vocal", "Shimmer: Heavenly") and panels titled "Reverb - Plate".
- **Reverb**: shimmer pitch (octave, fifth, octave + fifth, octave down) and freeze; Valhalla-style Shimmer
  (feedback) and Supermassive models; new presets in the spirit of Valhalla and Blackhole.
- **Acoustic Sim** rebuilt on synthesised body impulse responses (air resonance, top modes and a dense ring of higher
  modes, heard by two mics), with the pickup's hump undone and a new Pick Attack knob.

## New in 0.26

- **Punish**: a crushed, compressed and saturated copy under the sound, the sound itself leaning into a soft clip as
  it gets heavier. Weight and aggression for scoring synths and drums.
- **Motion**: tempo-synced 16-step patterns (pulses, trance gates, gallops, stutters, swells) that pulse the
  volume, throw the sound across the stereo and open a filter with each step.
- **Paulstretch** on Synsmith's sample oscillators: any sample stretched 2x to 32x without changing its pitch,
  grainy, smooth or washed, into a texture or a pad (it's rebuilt when the sound loads again).
- **More sounds in Synsmith's banks**: organ, spiccato and tremolo strings, contrabass pizzicato, tuba and horn
  staccato, trombone growl and fall, timpani, gong, brake drum, big drum, bass drum, cymbal swell; eight stretched
  textures; eight designed scoring sounds. Ten new **Scoring** patches use them (Industrial Pulse, Brass Blast,
  Frozen Strings, Gong Cloud, Reese Menace, Tension Gate, Dark Voices, Metal Ostinato, Sub Impact, Organ of Doom).
- The **Scene** parameter follows the host however it's moved (automation lanes that set it quietly included).
- No stuck notes when the voice mode or a one-shot sample changes under held keys.

## New in 0.25

- **Sends and returns, anywhere**: a **Send** block copies the signal at that point to one of four buses (it carries on, or stops there like an amp's FX send); a **Return** block brings a bus back in anywhere else in the rig, added or in place of the signal. Send from one path of a split and return into the other, or into another amp's power section.
- **FX loops on the Tube Amp**: right-click it, **Open an FX loop**: it becomes its preamp, then its power amp, with your effects between. Or send the preamp to a bus and return it into another amp's power section.
- **Tube Amp, cleaner and level-matched**: no mains hum unless you turn Hum up; no more motorboating or idle noise at high gain (the preamp's supply is decoupled as real amps do, and the valve curves are worked in double precision); **Match Input** (on by default) lifts the amp to your guitar's loudness as you play, then holds it.
- The default rig uses the Tube Amp (a NAM block with no capture picked played the guitar dry).

## New in 0.23 and 0.24

- **Tube Amp**: a new amp built part by part and solved as a circuit every sample, 4x oversampled. Every preamp valve is a real stage (plate load, cathode resistor and bypass cap, grid current through the source impedance charging the coupling cap, so it blocks and recovers as the real thing does), cathode followers, the amp's actual tone stack, a long-tailed-pair phase inverter, push-pull power valves (fixed or cathode biased) on an output transformer that saturates, driving a speaker's impedance (its resonance and voice coil) with negative feedback that Presence and Depth shape, and a power supply whose rectifier and filter caps sag under every stage's real current.
  - **Ten amps**: Blackface Clean, Tweed Bass, Chime 30, Class A 15, Plexi 100, Brit 800, Smooth OD, Mark Lead, Lead 5, Rect.
  - **Pages** like a modeller's: Basic, Preamp (valve type, input trim and boost, cathode bypass, bright cap, preamp bias, blocking, low / high cut), Power Amp (valve type, bias, negative feedback, transformer match, presence and depth frequencies), Supply (rectifier, sag, B+, filter caps, hum), Speaker (resonance, its amount, voice coil, transformer drive, low and high), EQ and Dynamics.
- **Fitted to the real amps**: Brit 800, Lead 5, Chime 30, 5150 II, Brit 800 6550, Blackmore, Terror and Bassman 50 have their parts fitted to NAM captures of the real amps (gain sweeps at known settings): `RigsmithTests x --fit <job>` plays tones and strums through the captures and the Tube Amp and moves the circuit until their harmonics, compression and spectrum agree.
- **Swappable sections**: Preamp (on the Preamp page) and Power Amp (on the Power Amp page) are separate choices: a Rectifier preamp into a Plexi's EL34s, a Blackface preamp into 6550s. Two preamps fitted from preamp-only captures (Recto Modern Pre, German Ch4 Pre). **Sections** on the Basic page plays the full amp, the preamp alone (an FX send) or the power amp alone (after another preamp or pedal). The dice swap preamps, power sections, valves and rectifiers too.
- **A/B Compare** (a split mode): every path runs, one is heard at a time at the same loudness as path A (learnt as you play), so the louder one doesn't win. **Blind test** shuffles the paths behind X, Y... until you press Reveal. Put the Tube Amp on one path and a NAM capture on the other.

## New in 0.16

- **Synsmith**: the same engine as an instrument (built into Tracksmith). MIDI in, and two new sound sources in front of the effects instead of an amp:
  - **Synth**: two wavetable oscillators (ten built-in tables, or load your own Serum-style .wav), unison up to 8 with detune and spread, a sub and noise, a filter (LP 12/24, band, high, notch) with drive, key tracking and envelope amount, an amp envelope and a second envelope that sweeps the wavetables and the filter. Poly, mono or legato with glide. Its display draws the table in perspective, the frame playing lit.
  - **Sampler**: a sound played **Classic** (pitched, looped or once), **Stretch** (time-stretched: the speed through the sound is its own knob, the pitch follows the keys) or **Granular** (grain size, density, spray, pitch spread, stereo). Six sounds of its own, or anything from your **sample library folders** (Settings).
  - Layers: put sources on the paths of a split (up to four). Modulation, scenes, presets, block presets and the dice all work as on a guitar rig; the dice roll sources and layers instead of amps. Fifteen patches to start from.
- **Flatter knobs** everywhere: a value ring in the block's colour round a flat cap, on the panel and on the cards.

## New in 0.15

- **80 style presets**, all built in (no captures or IRs needed), mostly rock: Classic Rock, Hard Rock, Blues Rock, Punk & Grunge, Alternative & Indie, Metal, Modern Rock, Southern & Country, Clean & Jazz, Funk & Pop, Ambient & Shoegaze, Psych & Surf, and Bass. Each is a whole rig (gate, pedals, one of the built-in amps, a cabinet, modulation, delay, reverb) with four scenes: **Rhythm**, **Lead** (a boost in front of the amp and a little more level), **Clean** (the drive pedals off) and **Dry** (no modulation, delay or reverb). They're in the preset menu under **Style presets**, and Page Up / Down steps through them after the starting points.

## New in 0.14

**A built-in amp.** 26 amps in one Amp block, each modelled as its circuit is built: triode preamp stages that clip, compress and bias-shift as they're pushed, each amp's real passive tone stack (the Fender / Marshall / Vox "FMV" stack with that amp's parts, so the knobs interact as they do on the amp), and a push-pull power amp with negative feedback, Presence and Depth working through it, sag and its output transformer. 4x oversampled, about 1.5-2% of one core.

- **Clean:** Fender '65 Twin Reverb, '65 Deluxe Reverb, Vox AC30 Top Boost, Roland JC-120, Dumble Overdrive Special
- **Crunch:** Fender '59 Bassman, Marshall JTM45, 1959 Super Lead "Plexi", JCM800 2203, Hiwatt DR103, Orange Rockerverb 50
- **High gain:** Friedman BE-100, Mesa/Boogie Mark IIC+ and Dual Rectifier, Soldano SLO-100, Peavey 5150, EVH 5150III, Bogner Uberschall, ENGL Powerball, Diezel VH4
- **Bass:** Ampeg SVT-CL and B-15N, Gallien-Krueger 800RB, Orange AD200
- **Studio:** every control (Gain, Bass, Mid, Treble, Presence, Depth, Master, Bright, Tight, Sag) with a choice of tone stack

Each amp shows only its own knobs, with its own names (Pre-amp, Lead Drive, Resonance, Cut...) and its switches (Bright, Jumped inputs, Rectifier Raw / Vintage / Modern, the IIC+'s graphic EQ V, the SVT's Ultra Lo / Hi). Every amp and switch is level-matched at its stock settings; 33 presets. With no NAM captures in your library the starting rigs use it, so Rigsmith sounds like a rig the first time you play.

**Inputs and outputs per split path.** Each path of a split has an **In** and an **Out** picker. In: the signal arriving at the split, or any input of your audio interface (Input 1-8, or a stereo pair). Out: back into the rig, or straight to Out 3/4, 5/6 or 7/8 (or both). So one Rigsmith can run a guitar and a bass, or an acoustic and a vocal mic, side by side. The standalone app now offers up to 8 inputs and 8 outputs (switch them on in Audio/MIDI Settings); the plug-in has an optional second stereo input and three optional extra stereo outputs for separate DAW tracks.

**Acoustic and vocal blocks** (in the new Acoustic & Vocal group):

- **Acoustic Sim:** your electric as a dreadnought, jumbo, small-body, parlour, nylon-string, 12-string (with the octave strings) or resonator
- **Acoustic Preamp / DI:** for an acoustic's own pickup: EQ, a feedback notch, a body image for piezos, a compressor and polarity. Models: LR Baggs Venue DI, Fishman Platinum Pro EQ and Aura Spectrum DI, Grace Design Felix, Radial PZ-Pre
- **Vocal Strip:** mic gain, low cut, tube warmth, one-knob compressor, de-esser, body / presence / air, gate. Models: Neve 1073, API 512c + 550A, SSL 4000 E, Avalon VT-737sp, UA 610
- **De-Esser**, **Pitch Correct** (key and scale; slow and natural to the instant robot) and **Harmonizer** (one or two voices a 3rd, 4th, 5th, 6th or octave away, in key)

**New starting rigs:** Acoustic Rig, Electric to Acoustic, Vocal Rig, Guitar + Vocal (2 inputs), Guitar + Bass (2 inputs).

**Fixed.** The delay's Low Cut and High Cut now shape every repeat (they only acted on the feedback, so at low Feedback they did nearly nothing); Spread is now the Ping-Pong width (it did nothing in Ping-Pong) and is hidden in the modes where it can't do anything. Harmonic tremolo now pans in stereo. The pitch block hides Semitones and Detune in modes that don't use them. A new test turns every knob a panel shows, on every block, model and mode (1,300 of them), and checks each one changes the sound.

## New in 0.13

**A new look.** Near-black, one accent colour, and gear that looks like what it is: stompboxes are tall with their knobs, name and footswitch; amp heads are wide with a grille; cabinets show their speakers. Inter, IBM Plex Mono and Michroma are built in, so it looks the same on every machine. Pick the accent in the menu (Amber, Ember, Gold, Ice, Mint, Violet, Silver).

![The Classic Rig in 0.13: pedals, an amp head with its grille, a cab with its speaker](docs/screenshot-013-rig.png)

- **Turn knobs right on the rig.** Every card shows its block's own knobs where they're set (they move with modulation too). Drag one up or down to turn it, Shift for fine, double-click to reset - no need to open the panel.
- **A line of light under each block** shows the signal leaving it, so you can see where a rig goes quiet or clips.
- **Nothing selected? The master is there.** The bottom panel shows the output meters, master volume, width and limiter whenever no block is selected.

**Cabinet block: a cab and a mic with no IR file.** Ten guitar cabs (1x12 Blackface and Tweed, 2x12 Alnico Blue, Jazz Clean and Creamback, 4x10 Tweed, 4x12 Greenback, Vintage 30 and T75, 1x12 EVM Thiele), five bass cabs (8x10 Fridge, 4x10 with a horn, 1x15 Flip-top, 2x15, 2x12 Neo) and five mics (57, 421, ribbon 121, condenser 87, bass dynamic). **Drag the mic** on the speaker: across the cone goes from bright on the dust cap to dark at the edge, up pulls it back from the grille (less proximity bass). Room adds early reflections. It's built from filters, so it has no latency and costs almost nothing; a captured IR of one particular cab still has more of that cab's fine detail. With no IRs in your library, the starting points now use it, so there's a speaker from the first note.

![The Cabinet block: the speaker with the mic on it, beside its response](docs/screenshot-013-cab.png)

**Bass.**
- The **GUITAR / BASS** switch in the top bar: Bass moves the tuner to a bass tuning, and new cabinets and the dice reach for bass cabs and bass drives.
- **Bass Preamp / Drive**: ten models - Tech 21 SansAmp Bass Driver DI, Darkglass Microtubes B3K, B7K Ultra and Alpha-Omega, Ampeg SVT preamp, MXR M80 Bass D.I.+, EHX Bass Big Muff Pi, Boss ODB-3, Aguilar Tone Hammer, Maestro Brassmaster - each with its own knobs and switch (Grunt, Ultra Lo / Hi, Color, AGS...). Everything below the model's crossover also passes clean, so the bottom stays solid under the grit, and each starts with some clean blend.
- Two all-built-in starting points: **Bass Rig** (compressor, octave, B7K, Bass Muff, SVT preamp, 8x10, chorus, with Clean / Grit / Fuzz / Chorus scenes) and **Bass Bi-Amp Rig** (clean lows and driven highs on a crossover split).
- Tunings for 4-string (standard, drop D, Eb, D), 5-string and 6-string bass; in tests the poly tuner reads a strummed 5-string to within a cent.
- Bass presets on the compressor, chorus, wah (envelope funk) and octaver.

![The Bass Rig starting point](docs/screenshot-013-bass.png)

**Sound, measured.** Every block, model, pedal voice and cabinet (259 of them) is now played a strummed guitar or bass and checked against a target level, and that check is part of the test suite:
- Overdrive models used to come out anywhere from 7 to 14 dB above bypass at their stock settings (some presets 18 dB). Every overdrive, distortion and fuzz model is now about 4 dB up - a drive pedal's usual place - whichever one you pick.
- **Clean Blend** on the drive pedals now blends at its own level (the model's make-up gain used to turn the clean signal down with the distortion).
- The compressor's auto make-up is worked out at a real playing level, not at full scale (it ran about 7 dB hot).
- Chorus and flanger sit at the same level at any Mix (they were 3 dB loud); tremolo, phaser and Uni-Vibe make up the level their dips take away.
- Asymmetric pedals (SD-1, OD-1, OCD) no longer leave a DC offset.
- Rigs and presets saved by earlier versions keep the levels they were saved with; a block switches to the new levels when you pick a model or preset on it.

**CPU.**
- NAM models run with the same fast activation functions the Neural Amp Modeler plug-in itself uses: a standard WaveNet capture went from about 22% of a core to under 7% here (LSTM and A2 captures change less).
- The rig view repaints only the cards that changed, instead of the whole rig many times a second.

**Safety net.** Nothing that isn't a number can leave a block any more (it used to be possible for two unusual NAM captures in a row to overflow, and the result would then live on in every delay and reverb after them), and a NAM capture is never driven beyond +18 dBFS.

**Fixed.** The drive pedals' filter-update check wrote three values past the end of a small array (harmless in practice, but wrong). The poly tuner no longer lets strings a fourth apart pull each other's readings (4 x E and 3 x A are the same note).

## Features

**Amp & cab**
- **NAM built in** (NeuralAmpModelerCore): WaveNet, LSTM, ConvNet, A2 and more. Drop a `.nam` file on a block, or double-click it.
- Automatic **resampling** when a model's rate differs from your interface (e.g. a 48 kHz model at 44.1 or 96 kHz).
- **Loudness normalisation** so models are level-matched, plus a post-amp tone stack (bass, middle, treble, presence).
- **Gain** works like an amp's gain knob: it drives the capture harder (5 is as captured, 10 is +24 dB). When a capture loads, Rigsmith plays a short strum through it at several drive levels and learns how its volume follows the drive, then trims the output to match, so mostly the drive changes, not the volume (the panel shows the drive and the trim).
- **IN / OUT meters** on every block, beside its display, with the live level in dBFS and a handle on each to trim it (double-click for 0 dB). On a NAM block they're its Input and Output.
- **Cab IR loader** with low/high cut, mix and level.

**Routing**
- **Splits with up to 6 paths**, nestable to any depth — a split inside a path inside a split.
- Four split modes:
  - **Split %**: one signal shared out; moving one path rebalances the others so the total stays 100%.
  - **Parallel**: every path gets the full signal, with optional auto gain compensation.
  - **Crossover**: Linkwitz-Riley band split (lows / mids / highs), allpass-compensated so it sums flat.
  - **Stereo L/R**: classic wide dual-amp rig.
- Per-path **level, pan, polarity flip, mute and solo**.
- **Automatic latency alignment**: paths with different plug-in latency stay in time, so blends don't comb-filter.
- Wire thickness shows how much signal each path carries.

**TONE3000** (the free community library of NAM captures and IRs)
- The **TONE3000** tab in the library: sign in with your free TONE3000 account, then **Browse TONE3000** opens their catalog in your browser. Pick a tone and it downloads and loads straight into the rig.
- Your **Favorites**, **Downloaded**, **Created** and **Trending** tones are listed in Rigsmith; click one to load it. For packs with several captures you pick one, or download them all.
- Also in the **+** menu and a block's **Replace** menu ("Browse TONE3000...").
- Downloads go to a `TONE3000\<type>\<tone>` folder inside your first NAM folder (IRs: inside your first IR folder), or anywhere you choose in Settings, with a `tone3000.json` beside them so the library knows the type and credits the creator. The cards show the tone's name, "by <creator>" and a T3K mark.
- A2 captures are requested by default (TONE3000's recommendation); choose A1 in Settings if you prefer. Rigsmith plays both.
- TONE3000 asks apps for a free publishable key. Builds made with one (the `T3K_PUBLISHABLE_KEY` repository secret) have it built in; otherwise paste yours in the TONE3000 tab or Settings (tone3000.com > Settings > API Keys).

**Captures grouped by gear**
- A piece of gear with many captures is **one row**: "Marshall JCM800 Zakk Wylde Signature - 12 captures", not twelve files. Rigsmith reads what each `.nam` says about itself (`gear_make`, `gear_model`, `gear_type`, `tone_type`, `name`, `modeled_by`, as written by the NAM trainer and TONE3000), wherever the file is. Click the arrow to see each capture.
- Gear sits under a heading per type (click a heading to fold it). Filter by **type** (amp heads, pedals...) and **tone** (clean, crunch, hi-gain, metal, 2000s...). Search finds gear, makers, tone types, creators and individual captures.
- On a NAM block the big **Capture** knob **sweeps** through the captures of that gear: between two captures both run and blend (each level-matched), so turning it morphs smoothly from one to the next. Right-click to jump to one or MIDI-learn it (an expression pedal from clean to crunch), and it's saved per scene. The card has a small knob for the same thing. The arrows step to the next piece of gear.
- **Edit captures...** chooses which captures are in the sweep and in what order: tick the ones you want (say clean, crunch and lead out of ten), drag or use the arrows to reorder. Names are shortened to what tells them apart, with every other capture of the same gear listed under the gear's name.
- **What you drop is what you get**: a whole folder (from Explorer) loads every capture in it; a few captures picked in the library (Ctrl / Shift-click) or in the file window load just those. Drop captures on a block that already has some and it asks: **Replace**, or **Add to the sweep**, so you can sweep across different amps for hybrids. Drop them on the Capture knob (on the block or in the panel) and they're simply added. Folders always replace.
- **IRs sweep too**: an IR block can hold several cabs (or rooms) and blend between them the same way.
- The metadata is read from the start or the end of the file, so A1 and A2 captures both work, and remembered in `Rigsmith.captures` next to the ini so big libraries open quickly.
- The dice give every piece of gear the same chance, then pick any one of its captures.

**Captures sorted by type**
- Models and IRs are grouped and colour-coded: **Amp head**, **Amp + Cab** (gold and teal), **Pedal**, **Outboard**, **Cabinet**, **Space**, **Experimental**.
- The type comes from TONE3000 (for downloads), the model's own metadata (`gear_type`, set when it was trained), or folder and file names ("Full Rigs", "Pedals", "Rooms"...).
- **Amp + Cab** captures already include a cabinet, so a cab IR after one switches itself off (**Auto off** on its card) and comes back when you change to an amp head. Untick **Switch off after an Amp + Cab model** on the IR to keep it.
- A pedal capture is a drive: it's coloured as one, double-clicking it puts it before the amp, and the dice can pick it for the drive slot. Space IRs can be the dice's reverb. The dice never put a cab after an Amp + Cab capture.

**Built-in effects** (23 + tuner), each with a live FabFilter-style display of what its knobs are doing
- Dynamics: noise gate, compressor (soft knee, auto makeup, blend), limiter, expander, transient shaper, auto swell
- **Overdrive** (10 pedals in one block, 4x oversampled): Ibanez Tube Screamer (TS808 / TS9), Klon Centaur, Boss SD-1, Fulltone OCD (LP / HP), Paul Cochrane Timmy (three clipping modes), EHX Soul Food, JHS Morning Glory (Lo / Hi), Boss OD-1, Analogman King of Tone (OD / Distortion / Boost), Greer Lightspeed. Pick the model in the block; its knobs and switch take the pedal's own names, plus a Clean Blend
- **Distortion** (10 pedals): Boss DS-1 (and DS-1W Ultra), Pro Co RAT 2 (and Turbo RAT, You Dirty RAT), Ibanez Tube Screamer, EHX Big Muff Pi (Ram's Head / NYC / Triangle), Boss MT-2 Metal Zone (parametric mid), Boss HM-2 (and HM-2W), Marshall Shredmaster, Fulltone OCD, MXR Distortion+, Friedman BE-OD (tight, presence). Each circuit is modelled in its own way: op-amp feedback clipping with the TS mid hump, diodes / LEDs / germanium to ground, the RAT's gain-dependent bandwidth and Filter, the Big Muff's two stages and scooped tone stack, the HM-2's resonant colour boosts...
- **Every effect has models** (118 across 16 blocks): pick a famous unit from the block's Model list and it starts from that unit's settings, shows only the knobs the real one has (with its names: Sensitivity, Dwell, Regen, Repeat Rate...) and adds its character (a BBD's dark top end, a tube preamp's grit). **Studio** (model 0) is always there with every control. A few: Boss NS-2, ISP Decimator (and keyed G String), Fortin Zuul, Gatey Watey; MXR Dyna Comp, Boss CS-3, Keeley Compressor Plus, Wampler Ego, Cali76 / 1176, LA-2A, SSL G-Bus; Fuzz Face (germanium / silicon), Tone Bender MkII, Maestro FZ-1, Super-Fuzz, Octavia, Fuzz Factory; Rangemaster, EP Booster, Micro Amp; Boss CE-1 / CE-2, Dimension D, Small Clone, TC SCF, JC-120; MXR flanger, Electric Mistress, A/DA; Phase 90, Small Stone, Bi-Phase; Fender opto / Vox bias / brownface harmonic tremolo; Uni-Vibe and clones; Leslie 122 / 147, Vibratone; Echoplex EP-3, Space Echo, DM-2, Memory Man, Carbon Copy, TC 2290; Fender '63 spring, EMT 140, Lexicon 224 / 480L, BigSky, Blackhole; Whammy, POG, OC-2, H910
- Fuzz (with octave), clean boost, bit crusher
- EQ & filter: studio EQ with **draggable bands**; **Wah** with five models (Dunlop Cry Baby GCB95, Vox V847A, Cry Baby 535Q Multi-Wah with six ranges, Q and boost, Morley Bad Horsie with switchless auto-engage, Xotic XW-1 with bias, bass, treble and Q), as a pedal, envelope or LFO wah
- Modulation: Dimension (wide and thick with no reverb, unchanged in mono), chorus, flanger, phaser, tremolo (incl. harmonic), Uni-Vibe, rotary speaker
- Time: delay (digital / tape / ping-pong / dual, with ducking), reverb (room / hall / plate / spring / shimmer)
- Pitch: octave down / up, pitch shift, doubler
- Utility: tuner, volume / pan
- **Hold**: press it and the chord that is ringing goes on for ever while you play over it, as an endless string, a dark choir, a slow machine or frozen air. By its switch, the H key, a sustain pedal or any foot switch
- **Ghost**: another track speaks through this one, band by band: a voice in a guitar, a kit's rhythm in a pad
- **A range on every effect**: two handles over the live sound say which part of it goes in, low to high; the rest goes past untouched. And **Hits** or **Sustain**: only the attack of each note, or only what rings after it. The headphones play the range by itself
- **They sleep**: an effect with nothing coming in and nothing left ringing costs almost nothing until you play
- Displays: filter curves over a live pre/post spectrum, compressor transfer curves with the signal riding on them, waveshaper curves, LFO shapes, echo taps, reverb decay

**Starting points** (top of the preset menu, and first in Page Up / Down)
- **Init**: gate, amp, cab.
- **Classic Rig**: gate → overdrive → NAM amp → cab IR → chorus → delay → plate reverb, the standard pedalboard order.
- **Dual Amp Rig**: the same, with a split into two NAM + IR paths in parallel (panned a little apart, auto gain on the sum).
- They keep the amp and cab you have loaded, or use the first ones in your library (the second amp is the next model in the same folder). Scenes come ready: **Clean**, **Crunch**, **Lead** and **Dry**.

**Randomise** (dice icons)
- **Whole rig** (dice, top bar; right-click for options): dynamics, drives, NAM amps picked from your model folders, cabs from your IR folders, modulation, delays and reverbs, sometimes as a 2- or 3-amp split. Musical ranges, levels never randomised.
- **Lock** blocks you like and they survive every roll: every card has a padlock next to its dice, dim when unlocked and lit when locked (or right-click the block).
- **The die on each library row** says what the dice can pick: click it to dim it, and that audio-repair plug-in, test model, noisy IR or built-in effect is never chosen. It only affects the dice; the item still loads and plays as normal. A gear row's die covers all its captures (half-lit when only some are in). Shift/Ctrl-click to change several at once, right-click for a whole folder, type or manufacturer, or search and use **"x / y in dice"** to change everything shown. Saved in `Rigsmith.ini`.
- **Dice on each block** (bottom-right of its card): swaps it for a random block of the same kind (a delay becomes another delay or a delay plug-in, a NAM amp gets another model).
- **Dice in the bottom panel**: randomises the selected block's settings.
- More in the top dice's right-click menu: new blocks in the same layout, randomise every block's settings, include plug-ins, allow splits.
- Everything is one **undo** step (Ctrl+Z / Ctrl+Y, also the arrows in the top bar).

**Workflow**
- **Gain compensation** (Auto) on any block: it measures loudness in vs out while you play, then holds one fixed level match (no pumping). It measures again when you change the block's settings; right-click the button to measure now. The match is saved with the preset. Best for drives, compressors, EQs and plug-ins; on NAM amps use **Normalize** instead (steadier, and instant when you change capture). The panel says so if both are on.
- **Block presets**: save, load and init any block's settings (bookmark icon). Stored in `Documents\Rigsmith\Block Presets`, or wherever you choose in Settings.
- **Drag to replace**: drop a block, model, IR or plug-in onto the middle of another block to replace it (two blocks swap places); drop near its edge to insert instead.
- **Replace** from the right-click menu too, keeping scenes and footswitch mappings.
- Step through your gear (or IRs in a folder) with the `<` `>` buttons.
- **Plug-in parameters in the panel**: every automatable parameter appears as a knob; right-click to pin your favourites.
- **Auto-categorised, colour-coded plug-ins** (Dynamics, Drive, Amp, Cab, EQ, Filter, Modulation, Delay, Reverb, Pitch).
- **Built-in tab** in the library lists every built-in effect by category: drag one onto the rig (or onto a block to replace it), or double-click to add it after the selected block.
- **Rename scenes** by double-clicking them (Enter keeps it, Esc cancels).
- **Audio status** in the top bar: sample rate, buffer, latency, plug-in delay compensation and a CPU meter.
- **Add anywhere**: a small **+** sits on the wire before every block, as well as the big one at the end of each chain.
- **Remembered folders**: several NAM, IR and plug-in folders, set once in **Menu → Settings & folders**.
- **`Rigsmith.ini`** holds your folders, preferences and randomise ticks, and is read every time Rigsmith starts. Rigsmith looks for it next to `Rigsmith.exe` first (a **portable** copy), then in `%APPDATA%\Rigsmith\`, and creates it there if neither exists. Settings has **Show Rigsmith.ini** and **Make this copy portable** buttons. It's plain text, so it's safe to edit or back up. Older settings are brought across automatically.
- **The dice stay quick**: a roll shows a "Rolling the dice" card, uses only built-in blocks and your NAM / IR library unless you tick *Use VST plug-ins too*, and even then only picks plug-ins that have loaded in Rigsmith in under 2.5 s before (two at most per roll). A plug-in that ever hangs or crashes Rigsmith while loading is remembered and never picked by the dice.
- **Library loading with progress**: after changing your NAM / IR folders, Rigsmith reads the new library in the background with a progress card (only slow the first time; it's cached in `Rigsmith.captures`).
- **First start** (no `Rigsmith.ini`) walks you through it: the Audio/MIDI settings, then your folders (NAM models, IRs, presets, TONE3000 downloads), then asks before scanning your VST3 folders.
- **Safe start**: if Rigsmith ever fails to open (a plug-in or session that hangs), the next start opens with a fresh rig and no plug-in scan, keeps the last session so you can load it again (**Menu > Session state**), and `Rigsmith.log` beside `Rigsmith.ini` shows what it was doing (**Menu > Session state > Show Rigsmith.log**).
- **Crash-safe plug-in scanning, one exe**: plug-ins are scanned inside Rigsmith (no second process, nothing for antivirus to object to). Each one is written in `Rigsmith.ini` (`[Plug-ins] Scanning=`) before it's touched, so if one crashes Rigsmith (or the DAW), the next start finds it, moves it to `[Skipped Plug-ins]` and never scans it again (menu > **Retry skipped plug-ins** to try again). Rigsmith never scans, loads or lists itself.
- **Plug-in scanning**: the first run scans for plug-ins. After that, Rigsmith opens straight away with the remembered list, unless you tick **Look for new plug-ins every time Rigsmith opens** (or click **Scan**).
- Every dB readout is shown to one decimal place.
- **Rig map**: when the rig is longer than the window, a small miniature of it floats at the bottom of the graph; click or drag on it to jump anywhere.
- **Tooltips** are off by default: the speech-bubble button in the top bar (or the menu) turns them on.
- The standalone's audio settings and session save / load are in the menu (no separate Options button).
- **More room**: drag the bar above the bottom panel to make it taller (double-click toggles), hide the library (`L`), and go **full screen** (`F11`, or open full screen every time in Settings).
- **Init** is always the first preset; Page Up / Down steps from Init through your presets.

**Modulation** (the bar under the rig: click it, the wave button in the top bar, or `M`)
- **Out of the way until you want it**: closed, it's a slim bar that still shows which sources are busy, with a live meter each.
- **Nine sources**: three **LFOs** (sine, triangle, saws, square, sample & hold, smooth drift; free in Hz or synced from 4 bars to 1/16 triplets; bipolar or unipolar; restart on every pick), three **envelopes** (ADSR, triggered by your picking, with a threshold), a 16-step **sequencer** (draw the steps, glide, synced or free), **LEVEL** (follows how hard you play, between a floor and a ceiling) and **PITCH** (follows the note you play, between a low and a high note).
- **Drag a source onto any knob** of any built-in block, an amp's Capture sweep (an envelope morphing clean into crunch as you dig in), or another source's knob: an envelope can speed up an LFO, an LFO can sweep the sequencer's glide. Right-click any knob for **Modulate with** and the routes into it.
- **The knob stays where you put it**: rings round it show how far each source can move it, and a dot shows where the sound is right now. Presets, the dice and undo all keep the knob's own setting.
- **Where it goes**: each source's chip has a live trace, and the editor shows what it's doing right now. On the right, every knob the selected source moves, with a depth bar (-100..+100%, drag; the white line is what it's adding right now) and a remove button; click one to jump to that block. **All** lists every modulation in the rig, grouped by source (nine sources for the whole rig, each driving as many knobs as you like, on any blocks).
- Synced sources follow the DAW's tempo and bar position in the plug-in; in the app they use the tempo set in the MOD panel. Routes and source settings are saved with the preset. (Hosted VST3 parameters can't be modulated yet; MIDI-learn them instead.)

**Noise gate** (Basic / Advanced, after Boz Digital's Gatey Watey)
- **Basic**: Threshold, Release, Range.
- **Advanced**: attack, hold and hysteresis (separate open and close thresholds); a **key filter** (low cut so palm-mutes don't hold it open, high cut so hiss doesn't); key from **this signal** or the **rig input** (put the gate after a high-gain amp and key it from your clean guitar, like a Decimator); up to 10 ms **lookahead** so it opens before the pick; and **dual band**: a crossover, with separate ranges so the highs (hiss) close further than the lows; **key listen** to hear what the gate hears.
- A scrolling scope shows the key level, the open and close thresholds (drag the threshold line), the gain, and a lane lit while the gate is open.

**Starting points**
- Every built-in block has **factory presets** (5 to 13 each, around 200 in all) from classic, well-known settings: a slapback, the Edge's dotted eighth, a Tube Screamer push into a dirty amp, a Big Muff, a Phase 90, a Leslie on slow, a surf spring, a shimmer, a Decimator-style keyed gate... Open them from the bookmark icon in the panel (or **Block presets...** on the right-click menu). They change the block in place, so modulation and MIDI mappings stay, and Ctrl+Z undoes them.
- **Panels read the same way on every block**: the input / gain / drive knob first, then the mix, the output level last (built-in effects, NAM, IRs and hosted plug-ins alike).
- **Split here** (right-click a block): wraps it in a split with the block on path A and the other paths empty, or copies it onto both paths so you can change one. Adding a split from the **+** menu gives empty paths to fill however you like; the dice still build full dual-amp splits.

**Hosting & live use**
- Hosts any **VST3** effect (and VST2 in builds made with the VST2 SDK; see below). Plug-in state is saved in your presets, and a missing plug-in keeps its settings until you reinstall it.
- **Scenes A–D**: per-scene bypass, path levels and mutes, with click-free crossfades.
- **MIDI learn** for footswitches and expression pedals: scenes, bypass, path levels, an A/B amp blend, the capture sweep, any knob, next/previous preset, tuner and master volume. Program Change selects presets. Esc or the x on the message cancels.
- **Tuner**: the tuning fork in the top bar opens a full-screen tuner (`T`) with a **polyphonic** mode, PolyTune-style: strum all the open strings and see each one's tuning at once (Auto switches between that and the single-note tuner). Standard, Eb, D, Drop D / C# / C / B, DADGAD, Open G / D / E, 7-string and bass tunings, A = 430-450 Hz. It and **Tuner** is also a block you can put anywhere in the rig, with a strobe, a cents needle, a steadiness history, mute and a 430–450 Hz reference.
- Presets are `.rig` files in `Documents\Rigsmith\Presets` (sub-folders show up as banks). **Settings > Where Rigsmith saves things** moves rig presets, block presets and TONE3000 downloads wherever you like; **Keep presets with my NAM models** puts them all in your NAM folder, and your existing presets can move with them.
- **Click IN or OUT** for the input / output panel: stereo peak + RMS meters with peak hold and clip counters, and a level history.
  - Input: gain, balance, source (input 1, input 2, summed or stereo) and polarity flip.
  - Output: master, balance, stereo width (down to mono), and a zero-latency **brickwall limiter** with ceiling and release controls, a gain-reduction meter and a limiting history.

## Download

Every push builds on GitHub Actions. Open the **Actions** tab, pick the latest run, and download **Rigsmith-Windows**. It contains:

- **`Rigsmith-x.y.z-Setup.exe`**: installs the app, adds a Start-menu shortcut and puts the VST3 in `C:\Program Files\Common Files\VST3`.
- **`Rigsmith-x.y.z-windows.zip`**: a portable copy of `Rigsmith.exe` and `Rigsmith.vst3`.

To publish a GitHub Release, push a tag:

```
git tag v0.10.1 && git push origin v0.10.1
```

## Quick start

1. Run Rigsmith. Open **Menu → Audio / MIDI settings**, choose your interface's **ASIO** driver (or WASAPI) and set a small buffer (64–128 samples).
2. Choose your guitar input under **Menu → Guitar input** (input 1 by default).
3. Open **Menu → Settings & folders** and add the folders holding your `.nam` models, IRs and plug-ins. They're remembered from then on. Free models are on [TONE3000](https://www.tone3000.com).
4. Drag a model onto the **NAM Amp** block and an IR onto **Cab IR**.
5. Click **+** anywhere in the chain to add blocks, splits or VST3s. Scan for VST3s first with **Library → VST3 → Scan…**.

### Working with the rig

| Action | How |
|---|---|
| Bypass a block | Click its footswitch, or select it and press `Space` |
| Turn a knob | Drag it on the block's card or in the panel (`Shift` = fine, double-click = reset) |
| Move the mic on a Cabinet | Drag it on the speaker in the panel |
| Reorder a block | Drag it, including into or out of a split's paths |
| Set a path's level | Drag its coloured pill up or down, or use the inspector |
| Mute a path | Double-click its pill |
| More options | Right-click any block, pill, scene or knob |
| MIDI learn | Right-click a control, choose **MIDI learn**, then press a footswitch or move a pedal |
| Switch scenes | Keys `1`–`4` |
| Change presets | `Page Up` / `Page Down` (Init and the starting points, the style presets, then yours) |
| Add a block between two others | Click the small **+** on the wire |
| Save | `Ctrl+S` |
| Tuner | `T` |
| Undo / redo | `Ctrl+Z` / `Ctrl+Y` |
| Randomise selected block / its type / whole rig | `R` / `Shift+R` / `Ctrl+Shift+R` |
| Library / full screen | `L` / `F11` |

### VST2

Steinberg no longer licenses the VST2 SDK, so public builds host VST3 only (most current plug-ins ship a VST3). If you have the SDK (it's inside VST3 SDK zips up to 3.6.x), either:

- build locally with `-DRIGSMITH_VST2_SDK=<folder containing pluginterfaces/vst2.x>`, or
- add a repository secret named `VST2_SDK_URL` pointing at a zip of it, and CI will build with VST2 hosting.

VST2 folders then show up in Settings alongside VST3.

## Building from source

Requirements: CMake 3.25+ and Visual Studio 2022 or later with the C++ workload. JUCE 9 and NeuralAmpModelerCore are downloaded automatically.

```
cmake -S . -B build -A x64
cmake --build build --config Release --target Rigsmith_Standalone Rigsmith_VST3
```

The outputs land in `build/Rigsmith_artefacts/Release/Standalone` and `.../VST3`.

Headless engine tests run on Linux or Windows:

```
cmake -S . -B build -DRIGSMITH_TESTS=ON
cmake --build build --target RigsmithTests
build/RigsmithTests_artefacts/Release/RigsmithTests build/_deps/namcore-src/example_models
```

## Project layout

```
Source/
  Engine/   audio graph: Node, Chain, Split, NAM/IR blocks, the built-in effects (Fx.cpp, Pedals.cpp, Cab.cpp, Dsp.h),
            VST3 hosting, scenes, MIDI, presets, undo, randomiser, tuner (no UI code)
  UI/       look & feel, icons, graph view, inspector + effect displays, I/O panel, library, settings, header
  PluginProcessor.*  /  PluginEditor.*   JUCE glue shared by the exe and the VST3
Tests/      headless engine tests; Bench.cpp measures CPU (--bench) and levels (--audit, --calibrate)
installer/  Inno Setup script used by CI
```

## Licence

Rigsmith is released under the **GNU AGPLv3** (see `LICENSE`), because it's built on the open-source edition of [JUCE](https://juce.com), which is AGPLv3. Distributing a closed-source build would require a commercial JUCE licence.

NeuralAmpModelerCore is © Steven Atkinson, MIT licence. The built-in typefaces - Inter, IBM Plex Mono and Michroma - are under the SIL Open Font License (see `Resources/fonts`). The TONE3000 sign-in code is adapted from TONE3000's MIT-licensed API examples (github.com/tone-3000/api); TONE3000 is a trademark of its owners, and tones belong to their creators under the licence shown on each tone. VST is a registered trademark of Steinberg Media Technologies GmbH.

Synsmith's banks are public domain (CC0): the Adventure Kid Waveforms (AKWF) by Kristoffer Ekstrand, the Versilian Community Sample Library (VSCO 2 CE) by Versilian Studios, and sounds designed for Synsmith. See `Resources/keys`.
