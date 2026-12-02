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

// 5150 II: 6.43 dB from the captures as drawn, 5.95 dB fitted
fit ("5150 II", [] (TubeCircuit& c)
{
    c.pre = { tri (186551, 6810.32, 4.91127e-07, 0.64, 7846.38, 24990.3, 2.2e-08, 1e+06), pot (280.453), tri (84795.9, 4242.64, 2.3083e-07, 0.68, 5884.78, 29400.4, 2.2e-08, 1e+06), tri (84795.9, 110309, 0, 0.72, 4577.05, 33075.4, 2.2e-08, 470000), tri (84795.9, 4242.64, 4.91127e-07, 0.75, 3923.19, 29400.4, 2.2e-08, 1e+06), tri (84795.9, 4242.64, 0, 0.78, 3923.19, 29400.4, 2.2e-08, 1e+06), toneStack() };
    c.stack = { 250000, 1e+06, 25000, 62844.2, 2.56548e-10, 2.12355e-08, 2.09456e-08 };
    c.piGain = 23.9701; c.nfb = 0.0469259; c.taperK = 4.26049; c.inputDb = -1.00609;
    c.spkRes = 79.113; c.spkResOhm = 25.1962; c.spkLe = 0.000397801; c.otHigh = 15500.8;
    c.biasPct = 70.6836; c.bNoLoad = 502.745; c.gridK = 1.07093;
    c.voiceLowDb = -8.62782; c.voiceMidHz = 1013.23; c.voiceMidDb = 0.588644; c.voiceHighDb = -6.98888;
});

// Brit 800 6550: 6.56 dB from the captures as drawn, 5.65 dB fitted
fit ("Brit 800 6550", [] (TubeCircuit& c)
{
    c.pre = { tri (107236, 2934.81, 1.73448e-06, 0.68, 11483.2, 29796.3, 2.2e-08, 1e+06), net (470000, 1e+06, 470), pot (103.228), tri (107236, 11360.9, 0, 0.72, 11483.2, 131454, 2.2e-08, 1e+06), net (470000, 470000, 470), tri (107236, 931.593, 1.73448e-06, 0.76, 11483.2, 210327, 2.2e-08, 1e+06), follower (100000, 0.8, 100000), toneStack() };
    c.stack = { 220000, 1e+06, 22000, 23818.5, 2.84959e-10, 2.8803e-08, 6.22254e-08 };
    c.piGain = 18.5101; c.nfb = 0.0378983; c.taperK = 3.78801; c.inputDb = -0.164951;
    c.spkRes = 62.8875; c.spkResOhm = 33.1014; c.spkLe = 0.000952402; c.otHigh = 17103.8;
    c.biasPct = 51.6217; c.bNoLoad = 446.49; c.gridK = 0.252341;
    c.voiceLowDb = -3.69796; c.voiceMidHz = 687.859; c.voiceMidDb = -0.73772; c.voiceHighDb = -0.26429;
});

// Blackmore: 5.46 dB from the captures as drawn, 5.43 dB fitted
fit ("Blackmore", [] (TubeCircuit& c)
{
    c.pre = { tri (95582.3, 2198.48, 6.68557e-07, 0.64, 15702.5, 21670.2, 2.2e-08, 1e+06), pot (322.072), tri (95582.3, 1963.91, 3.14222e-07, 0.68, 11776.9, 25494.4, 2.2e-08, 1e+06), tri (95582.3, 24003.3, 0, 0.71, 9159.82, 28681.2, 2.2e-08, 470000), tri (95582.3, 1636.59, 6.68557e-07, 0.75, 7851.27, 25494.4, 2.2e-08, 1e+06), follower (100000, 0.8, 100000), toneStack() };
    c.stack = { 250000, 1e+06, 25000, 42105.9, 2.62145e-10, 3.51339e-08, 2.67081e-08 };
    c.piGain = 13.5; c.nfb = 0.0351585; c.taperK = 5.36703; c.inputDb = 4.34097;
    c.spkRes = 83.9385; c.spkResOhm = 37.8693; c.spkLe = 0.000554971; c.otHigh = 20782.8;
    c.biasPct = 64.2027; c.bNoLoad = 458.191; c.gridK = 0.255503;
    c.voiceLowDb = -4.12692; c.voiceMidHz = 498.131; c.voiceMidDb = 1.92958; c.voiceHighDb = -2.12458;
});

// Terror: 10.74 dB from the captures as drawn, 7.71 dB fitted
fit ("Terror", [] (TubeCircuit& c)
{
    c.pre = { tri (77256.2, 6509.51, 1.53316e-05, 0.7, 15651.9, 30209.7, 2.2e-08, 1e+06), pot (48.8323), tri (77256.2, 4242.64, 4.73886e-07, 0.74, 11738.9, 35540.8, 2.2e-08, 1e+06), tri (77256.2, 2319.31, 1.53316e-05, 0.78, 10434.6, 35540.8, 2.2e-08, 1e+06), toneStack() };
    c.stack = { 250000, 250000, 25000, 86870.5, 2.72191e-10, 2.52742e-08, 2.33042e-08 };
    c.piGain = 24.534; c.nfb = 0.0195826; c.taperK = 7.1; c.inputDb = -10.8884;
    c.spkRes = 83.4638; c.spkResOhm = 20.0392; c.spkLe = 0.000167468; c.otHigh = 17372.4;
    c.biasPct = 76.2692; c.bNoLoad = 326.664; c.gridK = 1.30356;
    c.voiceLowDb = -2.50469; c.voiceMidHz = 831.183; c.voiceMidDb = 0.700178; c.voiceHighDb = -5.10104;
});

// Bassman 50: 6.42 dB from the captures as drawn, 5.81 dB fitted
fit ("Bassman 50", [] (TubeCircuit& c)
{
    c.pre = { tri (89386.7, 3309.15, 2.44294e-05, 0.72, 20072.6, 9011.98, 2.2e-08, 1e+06), toneStack(), pot (54.8867), tri (89386.7, 2169.18, 2.14979e-05, 0.78, 20072.6, 10602.3, 2.2e-08, 1e+06), divider (0.5) };
    c.stack = { 250000, 1e+06, 10000, 98111.6, 1.36868e-10, 6.38485e-08, 1.32936e-07 };
    c.piGain = 12.4912; c.nfb = 0.0673051; c.taperK = 3.6072; c.inputDb = -0.0281649;
    c.spkRes = 96.3843; c.spkResOhm = 25.7174; c.spkLe = 0.000252029; c.otHigh = 14971.3;
    c.biasPct = 52.7321; c.bNoLoad = 448.328; c.gridK = 1.17685;
    c.voiceLowDb = -6.63001; c.voiceMidHz = 773.583; c.voiceMidDb = 0.616783; c.voiceHighDb = -7.51194;
});

// Recto Modern Pre: 6.71 dB from the captures as drawn, 5.67 dB fitted
fit ("Recto Modern Pre", [] (TubeCircuit& c)
{
    c.pre = { tri (83465.5, 5659.73, 5.62108e-07, 0.64, 7359.66, 32006.2, 2.2e-08, 1e+06), pot (160.975), tri (83465.5, 4242.64, 3.82233e-07, 0.68, 5519.74, 37654.3, 2.2e-08, 1e+06), tri (83465.5, 110309, 0, 0.71, 4293.13, 42361.1, 2.2e-08, 470000), tri (83465.5, 4242.64, 3.82233e-07, 0.74, 3679.83, 37654.3, 2.2e-08, 1e+06), tri (83465.5, 4242.64, 0, 0.77, 3679.83, 37654.3, 2.2e-08, 1e+06), follower (100000, 0.8, 100000), toneStack() };
    c.stack = { 250000, 1e+06, 25000, 45365.5, 4.92167e-10, 2.40057e-08, 2.48436e-08 };
    c.piGain = 32.9449; c.nfb = 0.0306242; c.taperK = 6.00077; c.inputDb = 2.6035;
    c.spkRes = 84.2218; c.spkResOhm = 26.4998; c.spkLe = 0.000237385; c.otHigh = 20972.3;
    c.biasPct = 60.6921; c.bNoLoad = 491.4; c.gridK = 0.605439;
    c.voiceLowDb = -0.493068; c.voiceMidHz = 1111.8; c.voiceMidDb = -2.35512; c.voiceHighDb = -1.96572;
});

// German Ch4 Pre: 6.14 dB from the captures as drawn, 5.74 dB fitted
fit ("German Ch4 Pre", [] (TubeCircuit& c)
{
    c.pre = { tri (100249, 3527.86, 9.68557e-07, 0.64, 9726.95, 35761.1, 2.2e-08, 1e+06), pot (189.476), tri (100249, 1750.96, 6.58619e-07, 0.68, 7295.21, 42071.8, 2.2e-08, 1e+06), tri (100249, 45525.1, 0, 0.71, 5674.05, 47330.8, 2.2e-08, 470000), tri (100249, 1750.96, 6.58619e-07, 0.74, 4863.47, 42071.8, 2.2e-08, 1e+06), tri (100249, 1750.96, 0, 0.77, 4863.47, 42071.8, 2.2e-08, 1e+06), follower (100000, 0.8, 100000), toneStack() };
    c.stack = { 250000, 1e+06, 25000, 62269.2, 2.92361e-10, 1.88882e-08, 2.65136e-08 };
    c.piGain = 24.4051; c.nfb = 0.02162; c.taperK = 5.03171; c.inputDb = 2.74835;
    c.spkRes = 76.9426; c.spkResOhm = 72.4148; c.spkLe = 0.0003783; c.otHigh = 19275.8;
    c.biasPct = 66.6376; c.bNoLoad = 486.956; c.gridK = 0.457823;
    c.voiceLowDb = 1.86143; c.voiceMidHz = 1034.56; c.voiceMidDb = 4.00257; c.voiceHighDb = -3.16482;
});

// level matches after fitting
fit ("Lead 5", [] (TubeCircuit& c) { c.trimDb -= 2.0; });
fit ("Chime 30", [] (TubeCircuit& c) { c.trimDb += 1.2; });
fit ("Bassman 50", [] (TubeCircuit& c) { c.trimDb += 4.0; });
fit ("Terror", [] (TubeCircuit& c) { c.trimDb -= 2.8; });
fit ("Brit 800 6550", [] (TubeCircuit& c) { c.trimDb -= 2.6; });
fit ("Blackmore", [] (TubeCircuit& c) { c.trimDb -= 2.6; });
fit ("5150 II", [] (TubeCircuit& c) { c.trimDb -= 1.8; });
fit ("Recto Modern Pre", [] (TubeCircuit& c) { c.trimDb += 7.0; });

// the preamps heard alone, matched
fit ("Blackface Clean", [] (TubeCircuit& c) { c.preOutDb -= -16.1; });
fit ("Tweed Bass", [] (TubeCircuit& c) { c.preOutDb -= -9.7; });
fit ("Chime 30", [] (TubeCircuit& c) { c.preOutDb -= -12.2; });
fit ("Class A 15", [] (TubeCircuit& c) { c.preOutDb -= -10.9; });
fit ("Plexi 100", [] (TubeCircuit& c) { c.preOutDb -= -2.9; });
fit ("Brit 800", [] (TubeCircuit& c) { c.preOutDb -= -2.7; });
fit ("Smooth OD", [] (TubeCircuit& c) { c.preOutDb -= -6.4; });
fit ("Mark Lead", [] (TubeCircuit& c) { c.preOutDb -= 3.7; });
fit ("Lead 5", [] (TubeCircuit& c) { c.preOutDb -= -1.3; });
fit ("Rect", [] (TubeCircuit& c) { c.preOutDb -= -1.6; });
fit ("Bassman 50", [] (TubeCircuit& c) { c.preOutDb -= -14.6; });
fit ("Terror", [] (TubeCircuit& c) { c.preOutDb -= -4.2; });
fit ("Brit 800 6550", [] (TubeCircuit& c) { c.preOutDb -= 3.4; });
fit ("Blackmore", [] (TubeCircuit& c) { c.preOutDb -= -0.4; });
fit ("5150 II", [] (TubeCircuit& c) { c.preOutDb -= -2.2; });
fit ("Recto Modern Pre", [] (TubeCircuit& c) { c.preOutDb -= -8.0; });
fit ("German Ch4 Pre", [] (TubeCircuit& c) { c.preOutDb -= -2.0; });
