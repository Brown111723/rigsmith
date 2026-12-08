# Keysmith banks

`KeysmithBanks.bin` is built into Rigsmith / Keysmith (see `keys::banks()` in `Source/Engine/Synth.cpp`).

- **Wavetables**: 2,147 single-cycle waveforms from the **Adventure Kid Waveforms (AKWF)** collection by
  Kristoffer Ekstrand, each family made into one morphable table (up to 64 frames). Public domain (CC0 1.0):
  https://github.com/KristofferKarlAxelEkstrand/AKWF-FREE
- **Instruments** (for the Sampler): one pitched note each of 24 orchestral and keyboard instruments from the
  **Versilian Community Sample Library (VSCO 2 CE)** by Versilian Studios, trimmed to about 3 seconds, mono,
  32 kHz FLAC, the root note measured from the audio. Public domain (CC0 1.0):
  https://github.com/sgossner/VSCO-2-CE

- **More instruments** (v0.26): organ, spiccato and tremolo strings, contrabass pizzicato, tuba and horn staccato,
  trombone growl and fall, timpani, gong, brake drum, big drum, bass drum and a cymbal swell, from VSCO 2 CE as above.
- **Textures**: eight of those stretched with Paulstretch (frozen cellos, organ smear, growl haze, gong cloud,
  cymbal wash, glass bells, timpani rumble, low strings drone): made for Keysmith, CC0 like their sources.
- **Scoring**: eight designed sounds rendered for Keysmith (industrial bass, brass blast, reese growl, metal pluck,
  dark pulse, sub boom, tension pad, dark voices): made for Keysmith, CC0.

- **Designed** (v0.28): 24 sounds rendered for Keysmith from scratch by `build_designed.py` (no recordings):
  Karplus-Strong guitars (metal chug, power chord, grind bass, clean, nylon, twelve-string, ebow), a dulcimer and a
  kalimba, modal metals (anvil, bowed metal, metal scrape), industrial loops (machine hum, piston loop, steam hiss, rust
  drone), transitions (riser, downlifter, impact, sub drop, glitch), formant choirs ("ah", "oo") and a breath pad.
  Made for Keysmith, CC0.

Format (little endian): `KSB1`, u32 count, then per entry u8 kind (0 table, 1 sample), u16+UTF-8 category,
u16+UTF-8 name; a table: u16 frames, u16 frame length, int16 samples; a sample: u8 root note, u32 size, FLAC bytes.
