#include "Synth.h"

/** Synsmith's designed sources: wavetables and sounds made here in code (nothing to download), in the banks
    beside the recorded ones - "Metal/Bell Plate", "Foley/Chain Rattle" - for the oscillators, the Sampler, the
    Synth Engine and Kitsmith. Dark, heavy and rhythmic first: metals and clangs, impacts, foley, drones, risers,
    machines, growling and folded tables. Each is rendered the first time it's asked for, then cached. */
namespace rig::keys
{
namespace
{
constexpr double tau = juce::MathConstants<double>::twoPi;
constexpr int F = 32, N = 2048;
constexpr double SR = 48000.0;

enum Kind
{
    // tables
    tHarm, tMetal, tVowel, tFold, tCrush, tSync, tFm, tDist, tPd, tNoise, tOrgan, tGrowlVox,
    // sounds
    sModal, sClang, sImpact, sChain, sScrape, sWhoosh, sRiser, sFall, sRevSwell, sGlitch, sBraam, sDrone, sHum, sMachine,
    sStatic, sPluck, sBowed, sSubHit, sKnock, sGlass, sGravel, sSteam
};

struct Spec { const char* category; const char* name; Kind kind; float a, b, c, d; int seed; int root; };

std::vector<Spec> buildSpecs()
{
    std::vector<Spec> v;
    auto T = [&] (const char* cat, const char* name, Kind k, float a, float b, float c, float d, int seed = 1) { v.push_back ({ cat, name, k, a, b, c, d, seed, 60 }); };
    auto S = [&] (const char* cat, const char* name, Kind k, float a, float b, float c, float d, int seed = 1, int root = 60) { v.push_back ({ cat, name, k, a, b, c, d, seed, root }); };

    //--- wavetables (32 frames, morphed by Position) -----------------------------------------------------
    // Dark: harmonic spectra tilting darker or brighter, odd / even, a resonant peak
    T ("Dark", "Ashen Harmonics", tHarm, 2.2f, 0.9f, 0.5f, 0, 1);
    T ("Dark", "Hollow Odd", tHarm, 1.6f, 0.8f, 1.0f, 0, 2);
    T ("Dark", "Even Glow", tHarm, 1.8f, 1.0f, 0.0f, 0, 3);
    T ("Dark", "Velvet Dusk", tHarm, 3.0f, 1.6f, 0.4f, 6, 4);
    T ("Dark", "Black Choir Harm", tHarm, 2.0f, 1.2f, 0.6f, 9, 5);
    T ("Dark", "Low Resonance", tHarm, 2.6f, 1.1f, 0.5f, 4, 6);
    T ("Dark", "Mourning Bell Harm", tHarm, 1.4f, 0.7f, 0.3f, 13, 7);
    T ("Dark", "Smoke Peak", tHarm, 2.4f, 1.4f, 0.7f, 18, 8);
    T ("Dark", "Buried Saw", tHarm, 2.8f, 0.6f, 0.5f, 0, 9);
    T ("Dark", "Grey Square", tHarm, 2.5f, 0.8f, 1.0f, 3, 10);
    T ("Dark", "Cathedral Drawbars", tOrgan, 0, 0, 0, 0, 11);
    T ("Dark", "Funeral Organ", tOrgan, 1, 0, 0, 0, 12);
    T ("Dark", "Brass Formant", tOrgan, 2, 0, 0, 0, 13);
    T ("Dark", "Low Horn Table", tOrgan, 3, 0, 0, 0, 14);
    T ("Dark", "Reed Stack", tOrgan, 4, 0, 0, 0, 15);
    T ("Dark", "Pipe Organ Full", tOrgan, 5, 0, 0, 0, 16);
    // Metal: inharmonic spectra folded into the table's harmonics (bells, plates, pipes, gongs)
    T ("Metal", "Bell Plate", tMetal, 0.12f, 0.5f, 0.6f, 0.4f, 21);
    T ("Metal", "Iron Pipe", tMetal, 0.04f, 0.2f, 0.4f, 0.6f, 22);
    T ("Metal", "Gong Body", tMetal, 0.3f, 0.8f, 0.7f, 0.3f, 23);
    T ("Metal", "Anvil Ring", tMetal, 0.22f, 0.4f, 0.3f, 0.8f, 24);
    T ("Metal", "Steel Drum Table", tMetal, 0.08f, 0.3f, 0.5f, 0.5f, 25);
    T ("Metal", "Rusted Chime", tMetal, 0.18f, 0.9f, 0.5f, 0.7f, 26);
    T ("Metal", "Tin Can", tMetal, 0.35f, 0.6f, 0.2f, 0.9f, 27);
    T ("Metal", "Glass Partial", tMetal, 0.06f, 0.1f, 0.8f, 0.9f, 28);
    T ("Metal", "Brake Rotor", tMetal, 0.28f, 0.7f, 0.4f, 0.5f, 29);
    T ("Metal", "Cymbal Shimmer Table", tMetal, 0.45f, 1.0f, 0.9f, 1.0f, 30);
    T ("Metal", "Tuned Rebar", tMetal, 0.02f, 0.15f, 0.5f, 0.4f, 31);
    T ("Metal", "Tam Tam Swell", tMetal, 0.5f, 0.9f, 1.0f, 0.2f, 32);
    T ("Metal", "Struck Girder", tMetal, 0.25f, 0.5f, 0.35f, 0.7f, 33);
    T ("Metal", "Industrial Bell", tMetal, 0.15f, 0.6f, 0.55f, 0.6f, 34);
    // Vocal: vowels sweeping over a voice
    T ("Vocal", "Choir Ah Oh", tVowel, 0, 3, 110, 0.5f, 41);
    T ("Vocal", "Monk Oo", tVowel, 4, 3, 80, 0.3f, 42);
    T ("Vocal", "Ghost Ee Ah", tVowel, 2, 0, 220, 0.7f, 43);
    T ("Vocal", "Throat Uh", tVowel, 3, 4, 65, 0.4f, 44);
    T ("Vocal", "Siren Eh Ee", tVowel, 1, 2, 330, 0.8f, 45);
    T ("Vocal", "Chant Oh Ah", tVowel, 3, 0, 98, 0.5f, 46);
    T ("Vocal", "Whisper Air", tVowel, 2, 1, 440, 1.0f, 47);
    T ("Vocal", "Bass Voice Ah", tVowel, 0, 4, 55, 0.35f, 48);
    T ("Vocal", "Growl Vox", tGrowlVox, 0.3f, 0.6f, 0, 0, 49);
    T ("Vocal", "Demon Vox", tGrowlVox, 0.7f, 1.0f, 0, 0, 50);
    T ("Vocal", "Robot Vowels", tGrowlVox, 0.5f, 0.2f, 1, 0, 51);
    T ("Vocal", "Choir Formant Saw", tVowel, 0, 2, 147, 0.6f, 52);
    // Aggressive: folded, driven, FM growls and sync sweeps
    T ("Aggressive", "Fold Sine", tFold, 0, 6, 0, 0, 61);
    T ("Aggressive", "Fold Triangle", tFold, 1, 8, 0.1f, 0, 62);
    T ("Aggressive", "Fold Saw", tFold, 2, 5, 0.2f, 0.3f, 63);
    T ("Aggressive", "West Coast", tFold, 0, 10, 0.35f, 0.2f, 64);
    T ("Aggressive", "Buchla Bite", tFold, 1, 12, 0.5f, 0.1f, 65);
    T ("Aggressive", "Cut Fold", tFold, 2, 9, 0.0f, 0.6f, 66);
    T ("Aggressive", "Tanh Saw", tDist, 0, 12, 0, 0, 67);
    T ("Aggressive", "Hard Clip Square", tDist, 1, 16, 0.2f, 1, 68);
    T ("Aggressive", "Asym Grind", tDist, 0.5f, 20, 0.6f, 0, 69);
    T ("Aggressive", "Rectified", tDist, 0.3f, 8, 1.0f, 2, 70);
    T ("Aggressive", "Chainsaw Table", tDist, 0.8f, 24, 0.3f, 1, 71);
    T ("Aggressive", "Overdriven Organ", tDist, 0.2f, 10, 0.1f, 0, 72);
    T ("Aggressive", "FM Growl 1:1", tFm, 1, 6, 0.0f, 0, 73);
    T ("Aggressive", "FM Growl 1:2", tFm, 2, 7, 0.2f, 0, 74);
    T ("Aggressive", "FM Snarl 2:3", tFm, 1.5f, 9, 0.4f, 1, 75);
    T ("Aggressive", "FM Metal 1:3.5", tFm, 3.5f, 8, 0.1f, 0, 76);
    T ("Aggressive", "FM Feedback Saw", tFm, 1, 3, 1.0f, 0, 77);
    T ("Aggressive", "FM Reese Body", tFm, 0.5f, 5, 0.5f, 1, 78);
    T ("Aggressive", "FM Bark", tFm, 4, 10, 0.3f, 1, 79);
    T ("Aggressive", "FM Doom", tFm, 0.25f, 12, 0.6f, 0, 80);
    T ("Aggressive", "Sync Saw Sweep", tSync, 0, 8, 0, 0, 81);
    T ("Aggressive", "Sync Square Sweep", tSync, 1, 6, 0, 0, 82);
    T ("Aggressive", "Sync Tri Scream", tSync, 2, 12, 0.5f, 0, 83);
    T ("Aggressive", "Sync Windowed", tSync, 0, 10, 1, 0, 84);
    T ("Aggressive", "Sync Lead Hard", tSync, 1, 16, 0.3f, 0, 85);
    T ("Aggressive", "Sync Sine Bite", tSync, 3, 7, 0.6f, 0, 86);
    // Digital: crushed, phase-distorted, noise spectra
    T ("Digital", "Crushed Saw", tCrush, 0, 8, 2, 1, 91);
    T ("Digital", "Crushed Sine", tCrush, 1, 10, 1, 2, 92);
    T ("Digital", "Bit Rot", tCrush, 2, 6, 1, 8, 93);
    T ("Digital", "Sample Hold Square", tCrush, 3, 12, 3, 16, 94);
    T ("Digital", "Lo-Fi Organ", tCrush, 4, 7, 2, 4, 95);
    T ("Digital", "Broken DAC", tCrush, 0, 5, 1, 24, 96);
    T ("Digital", "PD Saw", tPd, 0, 1, 0, 0, 97);
    T ("Digital", "PD Pulse", tPd, 1, 1, 0, 0, 98);
    T ("Digital", "PD Resonant", tPd, 2, 1, 0, 0, 99);
    T ("Digital", "PD Double Sine", tPd, 3, 1, 0, 0, 100);
    T ("Digital", "PD Saw Pulse", tPd, 4, 1, 0, 0, 101);
    T ("Digital", "PD Res Trapezoid", tPd, 5, 1, 0, 0, 102);
    T ("Digital", "Noise Spectrum Dark", tNoise, 1.8f, 0, 0, 0, 103);
    T ("Digital", "Noise Spectrum Bright", tNoise, 0.6f, 0, 0, 0, 104);
    T ("Digital", "Noise Comb", tNoise, 1.2f, 1, 0, 0, 105);
    T ("Digital", "Noise Formant", tNoise, 1.4f, 2, 0, 0, 106);
    T ("Digital", "Static Bloom", tNoise, 1.0f, 3, 0, 0, 107);
    T ("Digital", "Random Partials", tNoise, 1.5f, 4, 0, 0, 108);
    T ("Digital", "Data Burst", tNoise, 0.8f, 5, 0, 0, 109);
    T ("Digital", "Spectral Scan", tNoise, 1.1f, 6, 0, 0, 110);
    T ("Digital", "Pulse Train", tCrush, 5, 4, 4, 1, 111);
    T ("Digital", "Stepped Ramp", tCrush, 6, 3, 2, 1, 112);
    T ("Dark", "Sub Octaves", tHarm, 3.5f, 2.5f, 0.0f, 0, 113);
    T ("Dark", "Velour Pad Table", tHarm, 2.0f, 1.3f, 0.35f, 7, 114);
    T ("Metal", "Hammered Sheet", tMetal, 0.4f, 0.75f, 0.45f, 0.85f, 115);
    T ("Metal", "Chain Link Table", tMetal, 0.33f, 0.95f, 0.25f, 0.95f, 116);
    T ("Vocal", "Choir Ee Oo", tVowel, 2, 4, 196, 0.55f, 117);
    T ("Vocal", "Bass Chant Oo", tVowel, 4, 0, 49, 0.3f, 118);
    T ("Aggressive", "Fold Pulse", tFold, 3, 7, 0.4f, 0.2f, 119);
    T ("Aggressive", "Distorted Bell", tDist, 0.9f, 14, 0.4f, 0, 120);
    T ("Digital", "8-Bit Choir", tCrush, 7, 4, 3, 2, 121);
    T ("Digital", "Granular Grit", tNoise, 1.3f, 7, 0, 0, 122);

    //--- sounds (48 kHz, rendered on first use) ----------------------------------------------------------
    // Metals: pitched struck metal, playable across the keys (root C3)
    S ("Metals", "Struck Plate", sModal, 0, 3.0f, 0.6f, 0.4f, 201);
    S ("Metals", "Tubular Bell", sModal, 1, 5.0f, 0.5f, 0.3f, 202);
    S ("Metals", "Pipe Strike", sModal, 2, 2.0f, 0.7f, 0.5f, 203);
    S ("Metals", "Gong Low", sModal, 3, 7.0f, 0.4f, 0.4f, 204, 48);
    S ("Metals", "Glass Bowl", sModal, 4, 6.0f, 0.8f, 0.1f, 205);
    S ("Metals", "Anvil Tone", sModal, 5, 2.5f, 0.6f, 0.8f, 206);
    S ("Metals", "Brake Drum Tone", sModal, 6, 1.5f, 0.5f, 0.7f, 207);
    S ("Metals", "Rebar Ring", sModal, 2, 4.0f, 0.4f, 0.3f, 208);
    S ("Metals", "Iron Bell", sModal, 1, 4.0f, 0.35f, 0.5f, 209);
    S ("Metals", "Steel Pan Dark", sModal, 7, 2.0f, 0.4f, 0.2f, 210);
    S ("Metals", "Chime Cluster", sModal, 4, 3.5f, 0.9f, 0.2f, 211);
    S ("Metals", "Tam Tam", sModal, 3, 9.0f, 0.6f, 0.6f, 212, 41);
    S ("Metals", "Bowed Cymbal", sBowed, 0.8f, 6.0f, 0.7f, 0, 213);
    S ("Metals", "Bowed Saw Blade", sBowed, 0.4f, 6.0f, 0.5f, 0, 214);
    S ("Metals", "Bowed Bell", sBowed, 0.2f, 7.0f, 0.4f, 0, 215);
    S ("Metals", "Singing Rail", sBowed, 0.6f, 6.0f, 0.3f, 0, 216, 48);
    // Clangs: unpitched struck metal and junk
    S ("Clangs", "Junk Clang", sClang, 0.5f, 1.2f, 0.4f, 0.3f, 221);
    S ("Clangs", "Sheet Metal Hit", sClang, 0.8f, 1.8f, 0.6f, 0.2f, 222);
    S ("Clangs", "Dumpster Slam", sClang, 0.3f, 1.0f, 0.3f, 0.8f, 223);
    S ("Clangs", "Pipe Drop", sClang, 0.6f, 2.2f, 0.7f, 0.1f, 224);
    S ("Clangs", "Locker Bang", sClang, 0.4f, 0.8f, 0.5f, 0.6f, 225);
    S ("Clangs", "Bolt Hit", sClang, 0.9f, 0.6f, 0.8f, 0.4f, 226);
    S ("Clangs", "Girder Strike", sClang, 0.2f, 2.8f, 0.4f, 0.5f, 227);
    S ("Clangs", "Hatch Slam", sClang, 0.35f, 1.4f, 0.3f, 0.9f, 228);
    S ("Clangs", "Wrench Drop", sClang, 0.7f, 1.0f, 0.9f, 0.2f, 229);
    S ("Clangs", "Cage Rattle", sChain, 0.6f, 1.5f, 0.5f, 0.7f, 230);
    // Impacts: booms, hits and slams with sub
    S ("Impacts", "Trailer Boom", sImpact, 55, 2.5f, 0.6f, 0.3f, 241, 36);
    S ("Impacts", "Concrete Slam", sImpact, 80, 1.2f, 0.4f, 0.7f, 242, 36);
    S ("Impacts", "Sub Drop Hit", sImpact, 45, 3.0f, 0.3f, 0.2f, 243, 36);
    S ("Impacts", "Steel Door Hit", sImpact, 70, 1.6f, 0.8f, 0.5f, 244, 36);
    S ("Impacts", "Thunder Crack", sImpact, 50, 4.0f, 0.5f, 0.9f, 245, 36);
    S ("Impacts", "Distorted Kick Hit", sImpact, 60, 0.9f, 0.2f, 1.0f, 246, 36);
    S ("Impacts", "War Drum Boom", sImpact, 65, 2.0f, 0.5f, 0.4f, 247, 36);
    S ("Impacts", "Building Collapse", sImpact, 40, 5.0f, 0.7f, 0.8f, 248, 36);
    S ("Impacts", "Dark Hit", sImpact, 52, 2.2f, 0.4f, 0.6f, 249, 36);
    S ("Impacts", "808 Slam", sSubHit, 0.6f, 1.6f, 0.4f, 0, 250, 36);
    S ("Impacts", "Distorted 808", sSubHit, 0.9f, 1.4f, 0.9f, 0, 251, 36);
    S ("Impacts", "Sub Bass Hit", sSubHit, 0.3f, 2.0f, 0.2f, 0, 252, 36);
    // Foley: chains, scrapes, knocks, glass, gravel, steam, whooshes
    S ("Foley", "Chain Rattle", sChain, 0.5f, 2.0f, 0.6f, 0.4f, 261);
    S ("Foley", "Chain Drag", sChain, 0.3f, 3.0f, 0.4f, 0.2f, 262);
    S ("Foley", "Metal Scrape Long", sScrape, 0.6f, 3.0f, 0.5f, 0.4f, 263);
    S ("Foley", "Blade Scrape", sScrape, 0.9f, 1.5f, 0.7f, 0.2f, 264);
    S ("Foley", "Rust Grind", sScrape, 0.3f, 2.5f, 0.3f, 0.8f, 265);
    S ("Foley", "Wood Knock", sKnock, 0.4f, 0, 0, 0, 266);
    S ("Foley", "Door Thud", sKnock, 0.15f, 1, 0, 0, 267);
    S ("Foley", "Bone Crack", sKnock, 0.8f, 2, 0, 0, 268);
    S ("Foley", "Skull Knock", sKnock, 0.6f, 3, 0, 0, 269);
    S ("Foley", "Glass Shatter", sGlass, 1.0f, 1.5f, 0, 0, 270);
    S ("Foley", "Glass Crunch", sGlass, 0.5f, 0.8f, 0, 0, 271);
    S ("Foley", "Gravel Step", sGravel, 0.4f, 0.4f, 0, 0, 272);
    S ("Foley", "Rubble Fall", sGravel, 0.8f, 2.5f, 0, 0, 273);
    S ("Foley", "Steam Burst", sSteam, 0.5f, 1.5f, 0, 0, 274);
    S ("Foley", "Pressure Release", sSteam, 0.9f, 2.5f, 0, 0, 275);
    S ("Foley", "Whoosh Short", sWhoosh, 0.6f, 0.5f, 0, 0, 276);
    S ("Foley", "Whoosh Heavy", sWhoosh, 1.4f, 0.4f, 0, 0, 277);
    S ("Foley", "Cloth Swish", sWhoosh, 0.35f, 0.6f, 1, 0, 278);
    S ("Foley", "Sword Draw", sScrape, 1.0f, 1.0f, 0.9f, 0.0f, 279);
    S ("Foley", "Footstep Heavy", sKnock, 0.25f, 4, 0, 0, 280);
    // Drones: long, dark, loopable (set the oscillator to Loop)
    S ("Drones", "Abyss Drone", sDrone, 0.2f, 0, 0.3f, 0, 301, 36);
    S ("Drones", "Machine Room", sDrone, 0.5f, 1, 0.5f, 0, 302, 36);
    S ("Drones", "Haunted Choir Drone", sDrone, 0.4f, 2, 0.6f, 0, 303, 48);
    S ("Drones", "Wind Tunnel", sDrone, 0.7f, 3, 0.4f, 0, 304, 48);
    S ("Drones", "Black Hole", sDrone, 0.1f, 4, 0.2f, 0, 305, 36);
    S ("Drones", "Rust Hum", sDrone, 0.3f, 5, 0.5f, 0, 306, 36);
    S ("Drones", "Tension Strings Drone", sDrone, 0.6f, 6, 0.7f, 0, 307, 48);
    S ("Drones", "Reactor Core", sDrone, 0.5f, 7, 0.6f, 0, 308, 36);
    S ("Drones", "Power Hum", sHum, 50, 0.6f, 0, 0, 309, 31);
    S ("Drones", "Transformer Buzz", sHum, 60, 1.0f, 0, 0, 310, 35);
    S ("Drones", "Dark Matter", sDrone, 0.25f, 8, 0.4f, 0, 311, 36);
    S ("Drones", "Glacier", sDrone, 0.8f, 9, 0.8f, 0, 312, 60);
    // Risers & FX: build-ups, falls, reverse swells, glitches, braams
    S ("Risers & FX", "Noise Riser 4s", sRiser, 4.0f, 0, 0, 0, 321);
    S ("Risers & FX", "Tension Riser 8s", sRiser, 8.0f, 1, 0, 0, 322);
    S ("Risers & FX", "Screaming Riser", sRiser, 5.0f, 2, 0, 0, 323);
    S ("Risers & FX", "Downlifter", sFall, 3.0f, 0, 0, 0, 324);
    S ("Risers & FX", "Sub Fall", sFall, 2.5f, 1, 0, 0, 325);
    S ("Risers & FX", "Reverse Swell", sRevSwell, 2.0f, 0, 0, 0, 326);
    S ("Risers & FX", "Reverse Metal", sRevSwell, 2.5f, 1, 0, 0, 327);
    S ("Risers & FX", "Reverse Boom", sRevSwell, 1.6f, 2, 0, 0, 328);
    S ("Risers & FX", "Glitch Stutter", sGlitch, 0.5f, 0, 0, 0, 329);
    S ("Risers & FX", "Data Glitch", sGlitch, 0.8f, 1, 0, 0, 330);
    S ("Risers & FX", "Braam Low", sBraam, 0.5f, 3.5f, 0.6f, 0, 331, 36);
    S ("Risers & FX", "Braam Dirty", sBraam, 0.9f, 3.0f, 1.0f, 0, 332, 36);
    S ("Risers & FX", "Horn of Doom", sBraam, 0.7f, 4.0f, 0.8f, 0, 333, 41);
    S ("Risers & FX", "Inception Horn", sBraam, 0.4f, 5.0f, 0.5f, 0, 334, 36);
    // Industrial: machines, servos, static
    S ("Industrial", "Piston Machine", sMachine, 2.0f, 0, 0, 0, 341, 48);
    S ("Industrial", "Conveyor Clank", sMachine, 3.0f, 1, 0, 0, 342, 48);
    S ("Industrial", "Turbine Spin", sMachine, 8.0f, 2, 0, 0, 343, 48);
    S ("Industrial", "Servo Whine", sMachine, 0.5f, 3, 0, 0, 344, 60);
    S ("Industrial", "Radio Static", sStatic, 0.5f, 0, 0, 0, 345);
    S ("Industrial", "Geiger Crackle", sStatic, 0.9f, 1, 0, 0, 346);
    S ("Industrial", "Broken Speaker", sStatic, 0.3f, 2, 0, 0, 347);
    S ("Industrial", "Hydraulic Press", sMachine, 1.0f, 4, 0, 0, 348, 48);
    // Dark Instruments: plucks and tones made for dark music
    S ("Dark Instruments", "Dark Pluck", sPluck, 0.3f, 2.5f, 0.2f, 0, 361);
    S ("Dark Instruments", "Iron String", sPluck, 0.6f, 4.0f, 0.5f, 0, 362);
    S ("Dark Instruments", "Muted Steel", sPluck, 0.2f, 0.8f, 0.6f, 0, 363);
    S ("Dark Instruments", "Koto of Ash", sPluck, 0.5f, 3.0f, 0.3f, 0, 364);
    S ("Dark Instruments", "Distorted Pluck", sPluck, 0.7f, 1.5f, 0.9f, 0, 365);
    S ("Dark Instruments", "Bass Pluck Grit", sPluck, 0.4f, 1.8f, 0.7f, 0, 366, 36);
    S ("Dark Instruments", "Bowed Iron", sBowed, 0.3f, 5.0f, 0.6f, 0, 367);
    S ("Dark Instruments", "Glass Harmonica", sBowed, 0.1f, 5.0f, 0.2f, 0, 368, 72);
    return v;
}

const std::vector<Spec>& specs() { static const auto s = buildSpecs(); return s; }

//==============================================================================
// tables
float sawf (double x) { return (float) (2.0 * (x - std::floor (x)) - 1.0); }
float trif (double x) { const double p = x - std::floor (x); return (float) (1.0 - 4.0 * std::abs (p - 0.5)); }
float sqf (double x) { return x - std::floor (x) < 0.5 ? 1.0f : -1.0f; }
float shape (int k, double x)
{
    switch (k)
    {
        case 0: return (float) std::sin (tau * x);
        case 1: return trif (x + 0.25);
        case 2: return sawf (x + 0.5);
        case 3: return sqf (x);
        default: return 0.5f * sawf (x + 0.5) + 0.5f * (float) std::sin (tau * x);
    }
}

using Frames = std::vector<std::vector<float>>;
Frames blank() { return Frames ((size_t) F, std::vector<float> ((size_t) N, 0.0f)); }

void addPartial (std::vector<float>& f, int h, float a, float phase = 0.0f)
{
    if (h < 1 || h > 512 || std::abs (a) < 1.0e-6f) return;
    for (int i = 0; i < N; ++i) f[(size_t) i] += a * (float) std::sin (tau * h * i / N + phase);
}

Frames makeTable (const Spec& s)
{
    auto fr = blank();
    juce::Random rng (s.seed * 7919);
    for (int f = 0; f < F; ++f)
    {
        const float t = (float) f / (F - 1);
        auto& o = fr[(size_t) f];
        switch (s.kind)
        {
            case tHarm:
            {
                const float tilt = s.a + (s.b - s.a) * t;
                for (int h = 1; h <= 128; ++h)
                {
                    float a = std::pow ((float) h, -tilt);
                    a *= h % 2 == 1 ? 1.0f : 1.0f - s.c;                  // c: odd only at 1
                    if (s.d > 0) a *= 1.0f + 3.0f * std::exp (-0.5f * juce::square (((float) h - s.d * (0.6f + t)) / 2.0f));
                    addPartial (o, h, a);
                }
                break;
            }
            case tOrgan:
            {
                static const float regs[6][4][9] {
                    { { 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, .5f, 0, .3f, 0, 0, 0, 0, 0 }, { 1, .7f, .5f, .5f, .2f, 0, .1f, 0, 0 }, { 1, .9f, .8f, .7f, .5f, .3f, .4f, .2f, .2f } },
                    { { 1, .2f, 0, .1f, 0, 0, 0, 0, 0 }, { 1, 0, .6f, 0, .4f, 0, .2f, 0, 0 }, { 1, .4f, .8f, 0, .6f, 0, .4f, 0, .2f }, { 1, .3f, 1, .2f, .8f, .1f, .6f, .1f, .4f } },
                    { { 1, .8f, .5f, .3f, .1f, 0, 0, 0, 0 }, { 1, 1, .8f, .6f, .4f, .2f, .1f, 0, 0 }, { .8f, 1, 1, .8f, .6f, .4f, .3f, .2f, .1f }, { .6f, .9f, 1, 1, .9f, .7f, .6f, .5f, .4f } },
                    { { 1, .4f, .2f, .05f, 0, 0, 0, 0, 0 }, { 1, .6f, .4f, .2f, .1f, 0, 0, 0, 0 }, { 1, .8f, .6f, .4f, .2f, .1f, 0, 0, 0 }, { 1, 1, .8f, .6f, .4f, .3f, .2f, .1f, 0 } },
                    { { .3f, 1, .6f, .8f, .4f, .5f, .3f, .3f, .2f }, { .3f, .9f, .9f, .7f, .7f, .5f, .5f, .4f, .4f }, { .2f, .7f, 1, .9f, .9f, .8f, .7f, .6f, .6f }, { .2f, .5f, .8f, 1, 1, 1, .9f, .8f, .8f } },
                    { { 1, 1, 1, 0, 0, 0, 0, 0, 0 }, { 1, 1, 1, 1, .5f, 0, 0, 0, 0 }, { 1, 1, 1, 1, 1, .8f, .6f, 0, 0 }, { 1, 1, 1, 1, 1, 1, 1, .8f, .8f } } };
                const auto& reg = regs[juce::jlimit (0, 5, (int) s.a)];
                const float p = t * 3.0f;
                const int a = juce::jmin (2, (int) p);
                static const int harm[9] { 1, 2, 3, 4, 5, 6, 8, 10, 12 };
                for (int k = 0; k < 9; ++k)
                {
                    const float g = reg[a][k] + (reg[a + 1][k] - reg[a][k]) * (p - (float) a);
                    addPartial (o, harm[k], g / (float) harm[k] * 1.5f);
                }
                break;
            }
            case tMetal:
            {
                // partials at k^(1+stretch) (a), spread by the seed (b), the top falling away (c), brighter along the table (d)
                juce::Random pr (s.seed);
                for (int k = 1; k <= 24; ++k)
                {
                    const float ratio = std::pow ((float) k, 1.0f + s.a) * (1.0f + s.b * 0.08f * (pr.nextFloat() - 0.5f));
                    const int h = juce::jlimit (1, 400, juce::roundToInt (ratio * 2.0f));
                    float a = std::pow ((float) k, -0.9f + s.c * 0.6f) * (0.5f + 0.5f * pr.nextFloat());
                    a *= std::exp (-(float) k * (1.0f - t) * (1.2f - s.d) * 0.25f);
                    addPartial (o, h, a, pr.nextFloat() * 6.28f);
                }
                addPartial (o, 1, 0.25f * (1.0f - t));
                break;
            }
            case tVowel:
            case tGrowlVox:
            {
                static const float fmt[5][3] { { 800, 1150, 2900 }, { 400, 1600, 2700 }, { 280, 2250, 2900 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
                int va = (int) s.a, vb = (int) s.b;
                float f0 = s.c, bright = s.d;
                if (s.kind == tGrowlVox) { va = (f * 5 / F) % 5; vb = (va + 2) % 5; f0 = s.c > 0 ? 160.0f : 90.0f; bright = 0.6f; }
                const float fr2 = s.kind == tGrowlVox ? (float) (f % (F / 5)) / (float) (F / 5) : t;
                for (int h = 1; h <= 200; ++h)
                {
                    const float hz = f0 * (float) h;
                    if (hz > 12000.0f) break;
                    float g = 0.0f;
                    for (int k = 0; k < 3; ++k)
                    {
                        const float fq = fmt[va][k] + (fmt[vb][k] - fmt[va][k]) * fr2;
                        const float bw = 70.0f + 50.0f * (float) k + 60.0f * bright;
                        g += std::exp (-0.5f * juce::square ((hz - fq) / bw)) / (1.0f + (float) k * (1.0f - bright));
                    }
                    if (s.kind == tGrowlVox) g *= 1.0f + s.b * 2.0f * (float) ((h * 7) % 3 == 0);
                    addPartial (o, h, g / std::sqrt ((float) h) + 0.002f / (float) h);
                }
                if (s.kind == tGrowlVox && s.a > 0)
                {
                    // growl: a fold over the vowel
                    float pk = 0.0f;
                    for (auto x : o) pk = juce::jmax (pk, std::abs (x));
                    for (auto& x : o) x = std::sin ((x / juce::jmax (1.0e-6f, pk)) * (1.0f + 4.0f * s.a));
                }
                break;
            }
            case tFold:
            {
                const float amt = 1.0f + (s.b - 1.0f) * t;
                for (int i = 0; i < N; ++i)
                {
                    const double x = (double) i / N;
                    float y = shape ((int) s.a, x) * amt + s.c;
                    y = (float) std::sin (y * juce::MathConstants<float>::halfPi);   // a sine folder
                    o[(size_t) i] = y;
                }
                if (s.d > 0) { float lp = 0; for (int pass = 0; pass < 2; ++pass) for (auto& x : o) { lp += (1.0f - s.d * 0.9f) * (x - lp); x = lp; } }
                break;
            }
            case tDist:
            {
                const float drive = 1.0f + (s.b - 1.0f) * t;
                for (int i = 0; i < N; ++i)
                {
                    const double x = (double) i / N;
                    float y = (1.0f - s.a) * sawf (x + 0.5) + s.a * sqf (x);
                    y = y * drive + s.c;
                    y = (int) s.d == 0 ? std::tanh (y) : (int) s.d == 1 ? juce::jlimit (-1.0f, 1.0f, y) : std::abs (std::tanh (y)) * 2.0f - 1.0f;
                    o[(size_t) i] = y;
                }
                break;
            }
            case tFm:
            {
                const double index = 0.2 + (s.b - 0.2) * t;
                double fb = 0.0;
                for (int pass = 0; pass < 2; ++pass)
                    for (int i = 0; i < N; ++i)
                    {
                        const double x = (double) i / N;
                        const double mod = std::sin (tau * s.a * x + s.c * 2.5 * fb);
                        fb = mod;
                        const double ph = x + index * mod / tau;
                        o[(size_t) i] = (int) s.d == 0 ? (float) std::sin (tau * ph) : sawf (ph + 0.5) * 0.8f;
                    }
                break;
            }
            case tSync:
            {
                const double ratio = 1.0 + (s.b - 1.0) * t;
                for (int i = 0; i < N; ++i)
                {
                    const double x = (double) i / N;
                    float y = shape ((int) s.a, x * ratio);
                    if (s.c > 0) y *= (float) (1.0 - s.c * x);
                    o[(size_t) i] = y;
                }
                break;
            }
            case tCrush:
            {
                const float bits = s.b + (s.c - s.b) * t;
                const float levels = std::pow (2.0f, bits);
                const int hold = juce::jmax (1, (int) (s.d * (0.5f + t)));
                float held = 0.0f;
                for (int i = 0; i < N; ++i)
                {
                    const double x = (double) i / N;
                    float y;
                    switch ((int) s.a)
                    {
                        case 5: y = (x - std::floor (x * 8.0) / 8.0) < 0.03 + 0.08 * t ? 1.0f : -0.2f; break;   // pulse train
                        case 6: y = (float) (std::floor (x * (4.0 + 12.0 * t)) / (4.0 + 12.0 * t)) * 2.0f - 1.0f; break;
                        case 7: y = 0.6f * (float) std::sin (tau * x) + 0.4f * (float) std::sin (tau * 3.0 * x + t * 3.0); break;
                        default: y = shape ((int) s.a, x); break;
                    }
                    if (i % hold == 0) held = std::round (y * levels) / levels;
                    o[(size_t) i] = held;
                }
                break;
            }
            case tPd:
            {
                // Casio CZ-style phase distortion: a cosine read through a bent phase
                const float d = 0.02f + 0.96f * t;
                for (int i = 0; i < N; ++i)
                {
                    const double x = (double) i / N;
                    double ph = x;
                    const int k = (int) s.a;
                    if (k == 0 || k == 4) ph = x < d * 0.5 ? x / (d) : 0.5 + (x - d * 0.5) / (2.0 * (1.0 - d * 0.5));            // saw
                    if (k == 1 || k == 4) ph = x < 0.5 ? juce::jmin (0.5, x / juce::jmax (0.02, 1.0 - d)) : 0.5 + juce::jmin (0.5, (x - 0.5) / juce::jmax (0.02, 1.0 - d));   // pulse
                    if (k == 3) ph = std::fmod (x * 2.0, 1.0) * (1.0 - d) + x * d;
                    float y = -(float) std::cos (tau * ph);
                    if (k == 2 || k == 5) y = (float) (-std::cos (tau * std::fmod (x * (1.0 + 7.0 * t), 1.0))) * (float) (k == 2 ? 1.0 - x : juce::jmin (1.0, 2.0 - 2.0 * x));   // resonant
                    o[(size_t) i] = y;
                }
                break;
            }
            case tNoise:
            default:
            {
                // random spectra: dark .. bright, combed or formant-shaped, morphing
                juce::Random pr (s.seed);
                for (int h = 1; h <= 160; ++h)
                {
                    float a = (0.2f + pr.nextFloat()) * std::pow ((float) h, -s.a + 0.5f * t);
                    const int k = (int) s.b;
                    if (k == 1) a *= (h % (3 + f / 6)) == 0 ? 2.0f : 0.2f;
                    if (k == 2) a *= 1.0f + 4.0f * std::exp (-0.5f * juce::square (((float) h - (8.0f + 30.0f * t)) / 3.0f));
                    if (k == 3) a *= pr.nextFloat() < 0.2f + 0.6f * t ? 1.0f : 0.0f;
                    if (k == 5) a *= ((h + f) % 4 == 0) ? 1.5f : 0.4f;
                    if (k == 6) a *= std::exp (-0.5f * juce::square (((float) h - 160.0f * t) / 12.0f)) + 0.05f;
                    if (k == 7) a *= pr.nextFloat() < 0.5f ? 1.0f : 0.1f;
                    addPartial (o, h, a, (float) (rng.nextFloat() * tau * (k == 4 ? t : 0.2f)));
                }
                break;
            }
        }
        // centre and normalise each frame
        float mean = 0.0f;
        for (auto x : o) mean += x;
        mean /= (float) N;
        float pk = 0.0f;
        for (auto& x : o) { x -= mean; pk = juce::jmax (pk, std::abs (x)); }
        if (pk > 1.0e-6f) for (auto& x : o) x /= pk;
    }
    return fr;
}

//==============================================================================
// sounds
struct Out
{
    juce::AudioBuffer<float> b;
    explicit Out (double seconds) : b (2, juce::jmax (64, (int) (seconds * SR))) { b.clear(); }
    int n() const { return b.getNumSamples(); }
    void add (int i, float l, float r) { if (i >= 0 && i < n()) { b.addSample (0, i, l); b.addSample (1, i, r); } }
};

float noise (juce::Random& r) { return r.nextFloat() * 2.0f - 1.0f; }
float hzOf (int note) { return 440.0f * std::pow (2.0f, (float) (note - 69) / 12.0f); }

/** Partials ringing from `at`: ratios and amplitudes, each its own decay, a little stereo. */
void ring (Out& o, int at, float f0, const std::vector<std::pair<float, float>>& parts, float decay, juce::Random& r, float bright = 0.5f)
{
    for (auto& [ratio, amp] : parts)
    {
        const float f = f0 * ratio;
        if (f > 18000.0f) continue;
        const float d = decay * std::pow (ratio, -0.45f - 0.4f * (1.0f - bright)) * (0.7f + 0.6f * r.nextFloat());
        const float ph = r.nextFloat() * 6.28f, pan = r.nextFloat() * 0.8f - 0.4f;
        const double w = tau * f / SR;
        for (int i = 0; at + i < o.n(); ++i)
        {
            const float t = (float) i / (float) SR;
            const float env = std::exp (-6.9f * t / d);
            if (env < 1.0e-4f) break;
            const float y = amp * env * (float) std::sin (ph + w * i) * juce::jmin (1.0f, t * 4000.0f);
            o.add (at + i, y * (1.0f - pan), y * (1.0f + pan));
        }
    }
}

std::vector<std::pair<float, float>> metalParts (int style, juce::Random& r)
{
    switch (style)
    {
        case 0: return { { 1, 1 }, { 1.59f, .7f }, { 2.14f, .6f }, { 2.3f, .5f }, { 2.65f, .4f }, { 2.92f, .35f }, { 3.16f, .3f }, { 3.5f, .25f }, { 4.1f, .2f }, { 4.6f, .15f } };   // plate
        case 1: return { { 1, 1 }, { 2.76f, .6f }, { 5.40f, .4f }, { 8.93f, .3f }, { 13.3f, .2f }, { 2.0f, .3f }, { 3.0f, .2f } };        // tubular bell
        case 2: return { { 1, 1 }, { 2.76f, .5f }, { 5.40f, .35f }, { 8.93f, .2f } };                                              // pipe (free bar)
        case 3: { std::vector<std::pair<float, float>> g; for (int k = 0; k < 24; ++k) g.push_back ({ 1.0f + k * 0.37f + r.nextFloat() * 0.2f, 0.8f / (1.0f + k * 0.3f) }); return g; }   // gong
        case 4: return { { 1, 1 }, { 2.32f, .5f }, { 4.25f, .35f }, { 6.63f, .25f }, { 9.38f, .15f } };                              // glass bowl
        case 5: return { { 1, 1 }, { 1.41f, .8f }, { 2.17f, .7f }, { 2.9f, .6f }, { 3.7f, .5f }, { 4.8f, .4f }, { 6.1f, .3f } };          // anvil
        case 6: return { { 1, 1 }, { 1.18f, .8f }, { 1.73f, .6f }, { 2.41f, .5f }, { 3.3f, .3f } };                                  // brake drum
        default: return { { 1, 1 }, { 2.0f, .6f }, { 3.0f, .3f }, { 4.2f, .2f }, { 5.4f, .1f } };                                    // steel pan
    }
}

void burstNoise (Out& o, int at, float len, float amp, float lpCoef, juce::Random& r)
{
    float l = 0, rr = 0;
    const int m = (int) (len * SR);
    for (int i = 0; i < m; ++i)
    {
        const float env = std::exp (-6.0f * (float) i / (float) m);
        l += lpCoef * (noise (r) - l); rr += lpCoef * (noise (r) - rr);
        o.add (at + i, amp * env * l, amp * env * rr);
    }
}

void tailNoise (Out& o, int from, float t60, float bright, float amp, juce::Random& r)
{
    float l = 0, rr = 0;
    for (int i = from; i < o.n(); ++i)
    {
        const float t = (float) (i - from) / (float) SR;
        const float env = std::exp (-6.9f * t / t60);
        const float a = juce::jlimit (0.02f, 0.95f, bright * std::exp (-t * 1.5f));
        l += a * (noise (r) - l); rr += a * (noise (r) - rr);
        o.add (i, amp * env * l, amp * env * rr);
    }
}

void drive (Out& o, float amount)
{
    if (amount <= 0.0f) return;
    const float g = 1.0f + amount * 8.0f;
    for (int c = 0; c < 2; ++c) { auto* d = o.b.getWritePointer (c); for (int i = 0; i < o.n(); ++i) d[i] = std::tanh (d[i] * g) / std::tanh (g); }
}

void lowpass (Out& o, float hzStart, float hzEnd)
{
    for (int c = 0; c < 2; ++c)
    {
        auto* d = o.b.getWritePointer (c);
        float s1 = 0, s2 = 0;
        for (int i = 0; i < o.n(); ++i)
        {
            const float t = (float) i / (float) o.n();
            const float fc = hzStart * std::pow (hzEnd / hzStart, t);
            const float a = 1.0f - std::exp (-(float) tau * fc / (float) SR);
            s1 += a * (d[i] - s1); s2 += a * (s1 - s2);
            d[i] = s2;
        }
    }
}

juce::AudioBuffer<float> makeSound (const Spec& s)
{
    juce::Random r (s.seed * 104729);
    const float f0 = hzOf (s.root);
    switch (s.kind)
    {
        case sModal:
        {
            Out o (s.b + 0.5f);
            burstNoise (o, 0, 0.004f + 0.01f * s.d, 0.4f * s.d, 0.5f + 0.4f * s.c, r);
            ring (o, 0, f0, metalParts ((int) s.a, r), s.b, r, s.c);
            return o.b;
        }
        case sBowed:
        {
            // a metal body excited by a bow: noise through its resonances, swelling in and sustained
            Out o (s.b);
            const auto parts = metalParts (s.a < 0.3f ? 1 : s.a < 0.5f ? 2 : s.a < 0.7f ? 5 : 0, r);
            for (auto& [ratio, amp] : parts)
            {
                const float f = f0 * ratio;
                if (f > 16000.0f) continue;
                Biquad bp; bp.setBandPass (SR, f, 60.0 + 200.0 * (1.0 - s.c));
                const float g = amp * 6.0f;
                for (int i = 0; i < o.n(); ++i)
                {
                    const float t = (float) i / (float) o.n();
                    const float env = juce::jmin (1.0f, t * 4.0f) * juce::jmin (1.0f, (1.0f - t) * 6.0f) * (0.85f + 0.15f * (float) std::sin (i * 0.00031));
                    const float x = noise (r);
                    const float y = (float) bp.process (x, 0) * g * env;
                    o.add (i, y, (float) bp.process (x, 1) * g * env);
                }
            }
            return o.b;
        }
        case sClang:
        {
            Out o (s.b + 0.6f);
            burstNoise (o, 0, 0.02f, 0.8f, 0.7f, r);
            std::vector<std::pair<float, float>> parts;
            for (int k = 0; k < 30; ++k) parts.push_back ({ 1.0f + r.nextFloat() * 18.0f * s.a, 0.3f + 0.7f * r.nextFloat() });
            ring (o, 0, 180.0f + 400.0f * s.c, parts, s.b, r, s.c);
            drive (o, s.d);
            return o.b;
        }
        case sImpact:
        {
            Out o (s.b + 0.5f);
            // sub: a sine falling from twice its pitch
            double ph = 0;
            for (int i = 0; i < o.n(); ++i)
            {
                const float t = (float) i / (float) SR;
                const float f = s.a * (1.0f + 1.5f * std::exp (-t * 18.0f));
                ph += tau * f / SR;
                const float y = 0.9f * std::exp (-t * 2.2f / s.b * 2.0f) * (float) std::sin (ph);
                o.add (i, y, y);
            }
            burstNoise (o, 0, 0.08f, 0.9f, 0.3f + 0.5f * s.c, r);   // the body
            burstNoise (o, 0, 0.012f, 0.6f, 0.95f, r);              // the crack
            tailNoise (o, (int) (0.02 * SR), s.b * 0.8f, 0.3f + 0.4f * s.c, 0.18f, r);
            drive (o, s.d * 0.7f);
            return o.b;
        }
        case sSubHit:
        {
            Out o (s.b);
            double ph = 0;
            for (int i = 0; i < o.n(); ++i)
            {
                const float t = (float) i / (float) SR;
                const float f = f0 * (1.0f + 2.0f * std::exp (-t * 30.0f));
                ph += tau * f / SR;
                float y = std::exp (-t * 3.0f / s.b * 1.2f) * (float) std::sin (ph);
                y = std::tanh (y * (1.0f + 6.0f * s.c)) * 0.9f;
                o.add (i, y, y);
            }
            burstNoise (o, 0, 0.006f, 0.5f * s.a, 0.9f, r);
            return o.b;
        }
        case sChain:
        {
            Out o (s.b + 0.3f);
            const int hits = (int) (40 + 160 * s.a);
            for (int k = 0; k < hits; ++k)
            {
                const int at = (int) (r.nextFloat() * s.b * (s.d > 0.5f ? std::pow (r.nextFloat(), 0.6f) : 1.0f) * SR);
                std::vector<std::pair<float, float>> p { { 1, .5f }, { 2.3f + r.nextFloat(), .3f }, { 4.1f + r.nextFloat(), .2f } };
                ring (o, at, 1500.0f + 4000.0f * r.nextFloat() * s.c, p, 0.04f + 0.08f * r.nextFloat(), r, 0.8f);
            }
            return o.b;
        }
        case sScrape:
        {
            Out o (s.b);
            Biquad bp;
            float lastF = -1;
            for (int i = 0; i < o.n(); ++i)
            {
                const float t = (float) i / (float) o.n();
                const float f = (800.0f + 3000.0f * s.a) * (1.0f + 0.5f * (float) std::sin (t * 9.0f + s.seed) + 0.3f * (float) std::sin (t * 23.0f));
                if (std::abs (f - lastF) > 20.0f) { bp.setBandPass (SR, f, 8.0 + 20.0 * s.c); lastF = f; }
                const float grain = r.nextFloat() < 0.002f + 0.01f * s.d ? 4.0f : 1.0f;
                const float env = juce::jmin (1.0f, t * 20.0f) * juce::jmin (1.0f, (1.0f - t) * 5.0f) * (0.7f + 0.3f * (float) std::sin (t * 40.0f));
                const float x = noise (r) * grain;
                o.add (i, (float) bp.process (x, 0) * env * 3.0f, (float) bp.process (x, 1) * env * 3.0f);
            }
            drive (o, s.d * 0.5f);
            return o.b;
        }
        case sWhoosh:
        {
            Out o (s.a);
            float l = 0, rr = 0;
            for (int i = 0; i < o.n(); ++i)
            {
                const float t = (float) i / (float) o.n();
                const float env = std::pow (std::sin (juce::MathConstants<float>::pi * std::pow (t, s.b)), 2.0f);
                const float a = 0.02f + 0.3f * env;
                l += a * (noise (r) - l); rr += a * (noise (r) - rr);
                const float pan = s.c > 0 ? 0.0f : t * 1.6f - 0.8f;
                o.add (i, env * l * (1.0f - pan), env * rr * (1.0f + pan));
            }
            return o.b;
        }
        case sRiser:
        case sFall:
        {
            Out o (s.a);
            double ph[5] {};
            float l = 0, rr = 0;
            for (int i = 0; i < o.n(); ++i)
            {
                float t = (float) i / (float) o.n();
                const float u = s.kind == sFall ? 1.0f - t : t;
                const float env = s.kind == sFall ? std::pow (1.0f - t, 1.5f) * juce::jmin (1.0f, t * 50.0f) : std::pow (t, 2.0f) * juce::jmin (1.0f, (1.0f - t) * 80.0f);
                const float a = 0.02f + 0.6f * u;
                l += a * (noise (r) - l); rr += a * (noise (r) - rr);
                float tone = 0.0f;
                if ((int) s.b != 0 || s.kind == sFall)
                {
                    const float base = (int) s.b == 1 && s.kind == sFall ? 40.0f : 110.0f;
                    for (int k = 0; k < 5; ++k)
                    {
                        const float f = base * std::pow (2.0f, u * ((int) s.b == 2 ? 4.0f : 2.5f)) * (1.0f + 0.006f * (float) (k - 2));
                        ph[k] += f / SR;
                        tone += sawf (ph[k]) * 0.2f;
                    }
                }
                o.add (i, env * (l * 0.7f + tone * 0.5f), env * (rr * 0.7f + tone * 0.5f));
            }
            if ((int) s.b == 2) drive (o, 0.5f);
            return o.b;
        }
        case sRevSwell:
        {
            Out o (s.a);
            if ((int) s.b == 0) tailNoise (o, 0, s.a * 0.7f, 0.6f, 0.8f, r);
            else if ((int) s.b == 1) ring (o, 0, 200.0f, metalParts (3, r), s.a * 0.8f, r, 0.6f);
            else { burstNoise (o, 0, 0.1f, 0.8f, 0.3f, r); tailNoise (o, 0, s.a * 0.6f, 0.3f, 0.5f, r); }
            for (int c = 0; c < 2; ++c) o.b.reverse (c, 0, o.n());
            return o.b;
        }
        case sGlitch:
        {
            // stutters of a noisy, pitched burst, faster and crushed
            Out o (1.2f);
            int at = 0, len = (int) (0.06 * SR);
            int k = 0;
            while (at < o.n() && k < 40)
            {
                const float f = 200.0f + 2000.0f * r.nextFloat();
                for (int i = 0; i < len && at + i < o.n(); ++i)
                {
                    float y = 0.6f * sqf (f * i / SR) * std::exp (-3.0f * (float) i / (float) len) + 0.3f * noise (r);
                    if ((int) s.b == 1) y = std::round (y * 4.0f) / 4.0f;
                    o.add (at + i, y, y * (k % 2 ? 0.6f : 1.0f));
                }
                at += len + (int) (r.nextFloat() * 0.02 * SR);
                len = juce::jmax ((int) (0.008 * SR), (int) (len * (0.75f + 0.2f * s.a)));
                ++k;
            }
            return o.b;
        }
        case sBraam:
        {
            Out o (s.b);
            double ph[7] {};
            for (int i = 0; i < o.n(); ++i)
            {
                const float t = (float) i / (float) o.n();
                const float env = juce::jmin (1.0f, t * 12.0f) * std::pow (1.0f - t, 0.8f);
                float y = 0.0f;
                for (int k = 0; k < 7; ++k)
                {
                    const float f = f0 * (k < 4 ? 1.0f : 2.0f) * (1.0f + 0.004f * (float) (k - 3));
                    ph[k] += f / SR;
                    y += sawf (ph[k]) * 0.18f;
                }
                // growl: amplitude flutter
                y *= 1.0f + s.a * 0.5f * (float) std::sin (tau * 9.0 * i / SR);
                o.add (i, y * env, y * env);
            }
            lowpass (o, 300.0f + 1200.0f * s.c, 2500.0f + 2500.0f * s.c);
            drive (o, s.c * 0.6f);
            return o.b;
        }
        case sDrone:
        {
            // dark sustained: noise through tuned resonances, slow beating, loopable (the ends cross-faded)
            Out o (8.0);
            const int k = (int) s.b;
            const float base = f0;
            static const float sets[10][5] { { 1, 1.5f, 2, 3, 4 }, { 1, 2, 2.5f, 4, 6 }, { 1, 1.25f, 1.5f, 2, 3 }, { 1, 3, 5, 7, 9 }, { 0.5f, 1, 1.5f, 2, 2.5f },
                                             { 1, 1.06f, 2, 2.12f, 4 }, { 1, 1.19f, 1.5f, 2, 2.38f }, { 1, 2, 3, 4, 5 }, { 0.5f, 0.75f, 1, 1.5f, 2 }, { 1, 2, 3, 5, 8 } };
            for (int p = 0; p < 5; ++p)
            {
                const float f = base * sets[k % 10][p];
                Biquad bp; bp.setBandPass (SR, f, 40.0 + 120.0 * s.c);
                const float g = 3.0f / (1.0f + (float) p * 0.5f);
                for (int i = 0; i < o.n(); ++i)
                {
                    const float beat = 0.75f + 0.25f * (float) std::sin (tau * (0.07 + 0.05 * p) * i / SR + p);
                    const float x = noise (r);
                    o.add (i, (float) bp.process (x, 0) * g * beat, (float) bp.process (x, 1) * g * beat);
                }
            }
            if (k == 1 || k == 7) { double ph = 0; for (int i = 0; i < o.n(); ++i) { ph += base * 0.5 / SR; const float y = 0.15f * trif (ph); o.add (i, y, y); } }
            tailNoise (o, 0, 1000.0f, 0.05f + 0.2f * s.a, 0.08f, r);
            // loop: the last second fades into the first
            const int xf = (int) SR;
            for (int c = 0; c < 2; ++c)
            {
                auto* d = o.b.getWritePointer (c);
                for (int i = 0; i < xf; ++i) { const float w = (float) i / (float) xf; d[i] = d[i] * w + d[o.n() - xf + i] * (1.0f - w); }
            }
            o.b.setSize (2, o.n() - xf, true);
            return o.b;
        }
        case sHum:
        {
            Out o (6.0);
            for (int h = 1; h <= 24; ++h)
            {
                const float a = (h % 2 ? 1.0f : 0.5f) / (float) h * (1.0f + s.b * (h > 6 ? 1.0f : 0.0f));
                double ph = r.nextFloat();
                for (int i = 0; i < o.n(); ++i) { ph += s.a * h / SR; const float y = a * 0.4f * (float) std::sin (tau * ph); o.add (i, y, y); }
            }
            drive (o, 0.2f + 0.5f * s.b);
            return o.b;
        }
        case sMachine:
        {
            Out o (4.0);
            const int k = (int) s.b;
            const float rate = s.a;   // events per second
            for (float at = 0.0f; at < 4.0f; at += 1.0f / rate)
            {
                const int i0 = (int) (at * SR);
                if (k == 0 || k == 4) { burstNoise (o, i0, 0.08f, 0.8f, 0.2f, r); ring (o, i0, 90.0f, { { 1, 0.6f }, { 1.6f, 0.3f } }, 0.2f, r, 0.3f); }
                if (k == 1) { ring (o, i0, 600.0f + 200.0f * r.nextFloat(), metalParts (6, r), 0.25f, r, 0.6f); burstNoise (o, i0, 0.03f, 0.5f, 0.6f, r); }
                if (k == 4) tailNoise (o, i0 + (int) (0.1 * SR), 0.4f, 0.4f, 0.1f, r);
            }
            if (k == 2 || k == 3)
            {
                double ph = 0;
                for (int i = 0; i < o.n(); ++i)
                {
                    const float t = (float) i / (float) SR;
                    const float f = k == 2 ? 80.0f * rate * (1.0f + 0.1f * (float) std::sin (t * 2.0f)) : 900.0f + 500.0f * (float) std::sin (t * 1.3f);
                    ph += f / SR;
                    const float y = (k == 2 ? 0.25f * sawf (ph) : 0.2f * sqf (ph)) + 0.05f * noise (r);
                    o.add (i, y, y);
                }
                lowpass (o, 3000.0f, 3000.0f);
            }
            return o.b;
        }
        case sStatic:
        {
            Out o (4.0);
            float l = 0;
            for (int i = 0; i < o.n(); ++i)
            {
                const float crackle = r.nextFloat() < 0.0005f + 0.004f * s.a ? noise (r) * 3.0f : 0.0f;
                l += 0.6f * (noise (r) - l);
                float y = ((int) s.b == 1 ? 0.0f : l * 0.25f) + crackle;
                if ((int) s.b == 2) y = std::tanh (y * 4.0f + 0.3f * (float) std::sin (tau * 120.0 * i / SR)) * 0.5f;
                o.add (i, y, y * 0.9f);
            }
            return o.b;
        }
        case sPluck:
        {
            // Karplus-Strong: a dark string, bright attack falling away, optional grit
            Out o (s.b);
            const int L = juce::jmax (2, (int) (SR / f0));
            std::vector<float> line ((size_t) L);
            for (auto& x : line) x = noise (r);
            float lp = 0;
            int p = 0;
            const float damp = 0.15f + 0.7f * s.a;
            const float fb = 0.990f + 0.009f * juce::jlimit (0.0f, 1.0f, s.b / 5.0f);
            for (int i = 0; i < o.n(); ++i)
            {
                const float y = line[(size_t) p];
                lp += damp * (y - lp);
                line[(size_t) p] = lp * fb;
                p = (p + 1) % L;
                o.add (i, y * 0.8f, y * 0.8f);
            }
            drive (o, s.c * 0.8f);
            return o.b;
        }
        case sKnock:
        {
            Out o (1.2f);
            const int k = (int) s.b;
            static const float pitch[5] { 400, 120, 900, 600, 80 };
            ring (o, 0, pitch[k % 5] * (0.8f + 0.4f * s.a), { { 1, 1 }, { 1.7f, .5f }, { 2.6f, .3f } }, 0.08f + 0.2f * (1.0f - s.a), r, s.a);
            burstNoise (o, 0, 0.01f + 0.03f * (1.0f - s.a), 0.7f, 0.3f + 0.6f * s.a, r);
            if (k == 4) { burstNoise (o, (int) (0.02 * SR), 0.15f, 0.3f, 0.1f, r); }
            return o.b;
        }
        case sGlass:
        {
            Out o (s.b + 0.5f);
            const int shards = (int) (30 + 120 * s.a);
            for (int k = 0; k < shards; ++k)
            {
                const int at = (int) (std::pow (r.nextFloat(), 1.5f) * s.b * SR);
                ring (o, at, 2000.0f + 6000.0f * r.nextFloat(), { { 1, .4f }, { 2.32f, .2f } }, 0.05f + 0.3f * r.nextFloat(), r, 0.9f);
            }
            burstNoise (o, 0, 0.05f, 0.6f, 0.9f, r);
            return o.b;
        }
        case sGravel:
        {
            Out o (s.b + 0.2f);
            const int grains = (int) (200 * s.a * (s.b + 0.5f));
            for (int k = 0; k < grains; ++k) burstNoise (o, (int) (r.nextFloat() * s.b * SR), 0.004f + 0.01f * r.nextFloat(), 0.4f * r.nextFloat(), 0.3f + 0.5f * r.nextFloat(), r);
            return o.b;
        }
        case sSteam:
        default:
        {
            Out o (s.b);
            float l = 0, rr = 0;
            for (int i = 0; i < o.n(); ++i)
            {
                const float t = (float) i / (float) o.n();
                const float env = juce::jmin (1.0f, t * 30.0f) * std::pow (1.0f - t, 0.5f + s.a);
                l += 0.85f * (noise (r) - l); rr += 0.85f * (noise (r) - rr);
                o.add (i, env * (noise (r) - l) * 0.7f, env * (noise (r) - rr) * 0.7f);
            }
            return o.b;
        }
    }
}
} // namespace

//==============================================================================
int numDesigned() { return (int) specs().size(); }

void designedEntries (std::vector<BankEntry>& out)
{
    for (int i = 0; i < (int) specs().size(); ++i)
    {
        const auto& s = specs()[(size_t) i];
        BankEntry e;
        e.sample = s.kind >= sModal;
        e.category = s.category;
        e.name = s.name;
        e.root = s.root;
        if (! e.sample) { e.frames = F; e.frameLen = N; }
        e.designed = i;
        out.push_back (e);
    }
}

std::vector<std::vector<float>> designedTable (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) specs().size())) return {};
    return makeTable (specs()[(size_t) index]);
}

bool readBankAudio (const BankEntry& e, juce::AudioBuffer<float>& out, double& rate)
{
    if (e.designed >= 0)
    {
        // rendered once, then shared
        static std::mutex m;
        static std::map<int, juce::AudioBuffer<float>> cache;
        const std::lock_guard<std::mutex> g (m);
        auto it = cache.find (e.designed);
        if (it == cache.end())
        {
            auto b = makeSound (specs()[(size_t) e.designed]);
            // no DC, a short fade at the end, the peak at -1 dB
            const int n = b.getNumSamples();
            const int fade = juce::jmin (n / 4, (int) (0.01 * SR));
            for (int c = 0; c < 2; ++c) b.applyGainRamp (c, n - fade, fade, 1.0f, 0.0f);
            const float pk = b.getMagnitude (0, n);
            if (pk > 1.0e-6f) b.applyGain (0.89f / pk);
            it = cache.emplace (e.designed, std::move (b)).first;
        }
        out.makeCopyOf (it->second);
        rate = SR;
        return true;
    }
    juce::FlacAudioFormat flac;
    std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (e.data, e.size, false), true));
    if (r == nullptr || r->lengthInSamples < 32) return false;
    const int len = (int) r->lengthInSamples;
    out.setSize (2, len);
    r->read (&out, 0, len, 0, true, true);
    if (r->numChannels < 2) out.copyFrom (1, 0, out, 0, 0, len);
    rate = r->sampleRate > 0 ? r->sampleRate : 32000.0;
    return true;
}
} // namespace rig::keys
