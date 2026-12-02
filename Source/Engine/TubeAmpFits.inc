// The Tube Amp's circuits fitted to NAM captures of the real amps (Tests/Fit.cpp, RigsmithTests --fit).
// Generated: edit by fitting again rather than by hand.

// Brit 800: 8.19 dB from the captures as drawn, 6.79 dB fitted
fit ("Brit 800", [] (TubeCircuit& c)
{
    c.pre = { tri (75858.5, 3206.01, 7.05948e-07, 0.68, 6792.1, 27550.3, 2.2e-08, 1e+06), net (470000, 1e+06, 470), pot (57.5624), tri (75858.5, 11196.9, 0, 0.72, 6792.1, 121545, 2.2e-08, 1e+06), net (470000, 470000, 470), tri (75858.5, 918.145, 7.05948e-07, 0.76, 6792.1, 194473, 2.2e-08, 1e+06), follower (100000, 0.8, 100000), toneStack() };
    c.stack = { 220000, 1e+06, 22000, 70849.8, 3.18026e-10, 1.41353e-08, 5.68333e-08 };
    c.piGain = 21.0269; c.nfb = 0.0299811; c.taperK = 4.20994; c.inputDb = -1.67892;
    c.spkRes = 50.7057; c.spkResOhm = 43.805; c.spkLe = 0.000209078; c.otHigh = 21576.2;
    c.biasPct = 71.7283; c.bNoLoad = 467.212; c.gridK = 0.0837054;
    c.voiceLowDb = -5.21391; c.voiceMidHz = 528.986; c.voiceMidDb = 1.97286; c.voiceHighDb = -0.038998;
});

// Lead 5: 6.88 dB from the captures as drawn, 6.18 dB fitted
fit ("Lead 5", [] (TubeCircuit& c)
{
    c.pre = { tri (180473, 5174.85, 5.39871e-07, 0.64, 15011.2, 18744, 2.2e-08, 1e+06), pot (109.796), tri (82033.1, 3078.32, 2.5374e-07, 0.68, 11258.4, 22051.8, 2.2e-08, 1e+06), tri (82033.1, 80036.4, 0, 0.72, 8756.52, 24808.3, 2.2e-08, 470000), tri (82033.1, 3078.32, 5.39871e-07, 0.75, 7505.59, 22051.8, 2.2e-08, 1e+06), tri (82033.1, 3078.32, 0, 0.78, 7505.59, 22051.8, 2.2e-08, 1e+06), toneStack() };
    c.stack = { 250000, 1e+06, 25000, 43676.9, 3.26058e-10, 1.90573e-08, 2.49159e-08 };
    c.piGain = 23.6717; c.nfb = 0.0306128; c.taperK = 4.76899; c.inputDb = 1.9072;
    c.spkRes = 75.3528; c.spkResOhm = 29.6446; c.spkLe = 0.00050665; c.otHigh = 17751.3;
    c.biasPct = 47.4749; c.bNoLoad = 476.247; c.gridK = 0.743947;
    c.voiceLowDb = -6.46279; c.voiceMidHz = 590.102; c.voiceMidDb = 0.0201321; c.voiceHighDb = -6.19511;
});

// Chime 30: 10.40 dB from the captures as drawn, 8.44 dB fitted
fit ("Chime 30", [] (TubeCircuit& c)
{
    c.pre = { tri (167176, 5606.87, 1.06652e-05, 0.7, 11503.9, 33834.1, 2.2e-08, 1e+06), tri (167176, 4242.64, 1.06652e-05, 0.74, 11503.9, 39804.9, 2.2e-08, 1e+06), follower (100000, 0.76, 100000), toneStack(), pot (75.5323), tri (75989, 4242.64, 0, 0.8, 11503.9, 39804.9, 2.2e-08, 1e+06) };
    c.stack = { 1e+06, 1e+06, 10000, 187501, 2.98991e-11, 3.02593e-08, 6.22254e-08 };
    c.piGain = 21.8972; c.nfb = 0; c.taperK = 6.10998; c.inputDb = -12;
    c.spkRes = 57.5488; c.spkResOhm = 38.5574; c.spkLe = 0.000491311; c.otHigh = 19346;
    c.biasPct = 86.5481; c.bNoLoad = 318.71; c.gridK = 0.180597;
    c.voiceLowDb = -5.78466; c.voiceMidHz = 1107; c.voiceMidDb = -0.141762; c.voiceHighDb = 6.02779;
});

// level matches after fitting
fit ("Lead 5", [] (TubeCircuit& c) { c.trimDb -= 2.0; });
fit ("Chime 30", [] (TubeCircuit& c) { c.trimDb += 1.2; });
