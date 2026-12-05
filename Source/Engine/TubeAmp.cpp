#include "TubeAmp.h"

namespace rig
{
namespace
{
constexpr double halfPi = juce::MathConstants<double>::halfPi;
constexpr double twoPi = juce::MathConstants<double>::twoPi;

StackParts stackParts (double R1, double R2, double R3, double R4, double C1p, double C2n, double C3n)
{
    return { R1, R2, R3, R4, C1p * 1e-12, C2n * 1e-9, C3n * 1e-9 };
}

// preamp parts
AmpElement tri (double rp, double rk, double ck, double bFrac, double lpHz = 0, double rs = 40e3, double cc = 22e-9, double rg = 1e6)
{
    AmpElement e; e.kind = AmpElement::Triode;
    e.rp = rp; e.rk = rk; e.ck = ck; e.bFrac = bFrac; e.lpHz = lpHz; e.rs = rs; e.cc = cc; e.rg = rg;
    return e;
}
AmpElement follower (double rk, double bFrac, double rs = 100e3)
{
    AmpElement e; e.kind = AmpElement::Follower; e.rk = rk; e.bFrac = bFrac; e.rs = rs; e.ck = 0;
    return e;
}
AmpElement pot (double brightPf = 0) { AmpElement e; e.kind = AmpElement::GainPot; e.brightC = brightPf * 1e-12; return e; }
/** A fixed network: a series resistor, bridged by a cap, into a load (a mixing resistor, a "470k / 470p"). */
AmpElement net (double rSeries, double rLoad, double capPf)
{
    AmpElement e; e.kind = AmpElement::GainPot; e.fixedNet = true; e.rSeries = rSeries; e.rLoad = rLoad; e.brightC = capPf * 1e-12;
    return e;
}
AmpElement divider (double r) { AmpElement e; e.kind = AmpElement::Divider; e.ratio = r; return e; }
AmpElement toneStack() { AmpElement e; e.kind = AmpElement::Stack; return e; }

/** atan for x >= 0, to about 1e-5 (the plate's knee, many times a sample). */
inline double atanPos (double x) noexcept
{
    const bool inv = x > 1.0;
    const double z = inv ? 1.0 / x : x, z2 = z * z;
    const double a = z * (0.99997726 + z2 * (-0.33262347 + z2 * (0.19354346 + z2 * (-0.11643287 + z2 * (0.05265332 + z2 * -0.01172120)))));
    return inv ? halfPi - a : a;
}

inline double fastTanhD (double x) noexcept
{
    x = juce::jlimit (-12.0, 12.0, x);
    const double e = std::exp (2.0 * x);
    return (e - 1.0) / (e + 1.0);
}

/** A log (audio) pot's attenuation at a rotation of 0..1: 10% of the signal at half way. */
double audioTaper (double p, double k = 4.6) noexcept
{
    p = juce::jlimit (0.0, 1.0, p);
    return (std::exp (k * p) - 1.0) / (std::exp (k) - 1.0);
}

struct Tables
{
    std::vector<Table2D> tri, core, scr;
};

const Tables& tables()
{
    static const Tables t = []
    {
        Tables x;
        for (auto& c : TubeAmpBlock::preampTubes())
        {
            Table2D tab;
            tab.build (301, 0.0f, 600.0f, 401, -34.0f, 6.0f, [&c] (double vpk, double vgk) { return c.triode (vpk, vgk); });
            x.tri.push_back (std::move (tab));
        }
        for (auto& c : TubeAmpBlock::powerTubes())
        {
            Table2D core, scr;
            core.build (381, -160.0f, 30.0f, 151, 0.0f, 600.0f, [&c] (double g1, double g2) { return c.pentodeCore (g1, g2); });
            scr.build (381, -160.0f, 30.0f, 151, 0.0f, 600.0f, [&c] (double g1, double g2) { return c.screen (g1, g2); });
            x.core.push_back (std::move (core));
            x.scr.push_back (std::move (scr));
        }
        return x;
    }();
    return t;
}

struct Rectifier { const char* name; double r, drop; };
const Rectifier rectifiers[] = { { "Solid state", 30, 2 }, { "GZ34", 120, 18 }, { "5U4", 250, 45 }, { "5Y3", 330, 55 } };

const char* idOf (int p)
{
    static const char* ids[] = {
        "model", "page",
        "gain", "bass", "mid", "treble", "presence", "depth", "master", "level", "bright",
        "pretube", "intrim", "boost", "cathode", "brightcap", "prebias", "blocking", "lowcut", "hicut",
        "powertube", "match", "bias", "nfb", "presfreq", "depthfreq",
        "rect", "sag", "bplus", "recovery", "hum",
        "spkres", "spkresamt", "spkhf", "xdrive", "xlow", "xhigh",
        "eqlow", "eqlomid", "eqhimid", "eqhigh",
        "comp", "gate",
        "preamp", "poweramp", "section",
        "matchin", "learned" };
    static_assert (sizeof (ids) / sizeof (ids[0]) == TubeAmpBlock::numTubeParams);
    return ids[p];
}
} // namespace

//==============================================================================
double TubeCurve::triode (double vpk, double vgk) const noexcept
{
    if (vpk <= 0.0) return 0.0;
    const double a = kp * (1.0 / mu + vgk / std::sqrt (kvb + vpk * vpk));
    const double e1 = vpk / kp * (a > 30.0 ? a : std::log1p (std::exp (a)));
    return e1 > 0.0 ? 2.0 * std::pow (e1, ex) / kg1 : 0.0;
}

double TubeCurve::pentodeCore (double vg1k, double vg2k) const noexcept
{
    vg2k = juce::jmax (1.0, vg2k);
    const double a = kp * (1.0 / mu + vg1k / vg2k);
    const double e1 = vg2k / kp * (a > 30.0 ? a : std::log1p (std::exp (a)));
    return e1 > 0.0 ? 2.0 * std::pow (e1, ex) / kg1 : 0.0;
}

double TubeCurve::screen (double vg1k, double vg2k) const noexcept
{
    const double e = vg1k + juce::jmax (0.0, vg2k) / mu;
    return e > 0.0 ? std::pow (e, ex) / kg2 : 0.0;
}

void Table2D::build (int nx_, float x0_, float x1, int ny_, float y0_, float y1, const std::function<double (double, double)>& f)
{
    nx = nx_; ny = ny_; x0 = x0_; y0 = y0_;
    sx = (double) (nx - 1) / ((double) x1 - x0); sy = (double) (ny - 1) / ((double) y1 - y0);
    v.resize ((size_t) nx * (size_t) ny);
    for (int j = 0; j < ny; ++j)
        for (int i = 0; i < nx; ++i)
            v[(size_t) j * (size_t) nx + (size_t) i] = f (x0 + i / sx, y0 + j / sy);
}

//==============================================================================
const std::vector<TubeCurve>& TubeAmpBlock::preampTubes()
{
    static const std::vector<TubeCurve> v = []
    {
        std::vector<TubeCurve> t;
        auto add = [&t] (const char* n, double mu, double ex, double kg1, double kp, double kgc)
        {
            TubeCurve c; c.name = n; c.mu = mu; c.ex = ex; c.kg1 = kg1; c.kp = kp; c.kvb = 300; c.kgc = kgc;
            t.push_back (c);
        };
        add ("12AX7", 100, 1.4, 1060, 600, 2.0e-4);
        add ("12AT7", 60, 1.35, 520, 300, 3.0e-4);
        add ("12AY7", 44, 1.35, 1300, 300, 3.0e-4);
        add ("5751", 70, 1.4, 2400, 600, 2.0e-4);
        add ("12AU7", 21.5, 1.3, 1180, 84, 4.0e-4);
        return t;
    }();
    return v;
}

const std::vector<TubeCurve>& TubeAmpBlock::powerTubes()
{
    static const std::vector<TubeCurve> v = []
    {
        std::vector<TubeCurve> t;
        auto add = [&t] (const char* n, double mu, double ex, double kg1, double kg2, double kp, double kvb, double pmax)
        {
            TubeCurve c; c.name = n; c.mu = mu; c.ex = ex; c.kg1 = kg1; c.kg2 = kg2; c.kp = kp; c.kvb = kvb; c.pmax = pmax; c.kgc = 6e-4;
            t.push_back (c);
        };
        add ("EL34", 11, 1.35, 650, 4200, 60, 24, 25);
        add ("6L6", 8.7, 1.35, 1460, 4500, 48, 12, 30);
        add ("EL84", 11.5, 1.35, 1000, 3000, 50, 20, 12);
        add ("6V6", 10, 1.35, 1700, 4800, 40, 12, 14);
        add ("KT88", 8.8, 1.35, 730, 4200, 32, 16, 42);
        add ("KT66", 8.5, 1.35, 1000, 4500, 40, 15, 25);
        return t;
    }();
    return v;
}

//==============================================================================
const std::vector<TubeAmpModel>& TubeAmpBlock::models()
{
    static const std::vector<TubeAmpModel> v = []
    {
        std::vector<TubeAmpModel> m;
        auto add = [&m] (const char* section, const char* name, const char* aka, TubeCircuit c, std::vector<std::pair<juce::String, float>> stock)
        {
            m.push_back ({ name, aka, section, std::move (c), std::move (stock) });
        };
        enum { AX7, AT7, AY7, T5751, AU7 };
        enum { EL34, L6, EL84, V6, KT88, KT66 };
        enum { SS, GZ34, U4, Y3 };

        { // Fender AB763 Twin Reverb: stack on the first plate, then the volume, a second stage, 12AT7 PI, 4x6L6
            TubeCircuit c;
            c.pre = { tri (100e3, 1.5e3, 25e-6, 0.72, 0, 34e3), toneStack(), pot (120), tri (100e3, 1.5e3, 22e-6, 0.78), divider (0.45) };
            c.stack = stackParts (250e3, 250e3, 10e3, 100e3, 250, 100, 47);
            c.powerTube = L6; c.rect = SS; c.piGain = 16; c.piSwing = 70; c.tubes = 4; c.raa = 2000; c.biasPct = 60;
            c.nfb = 0.06; c.presHz = 3000; c.bNoLoad = 470; c.c1 = 70e-6; c.trimDb = 7.9; c.watts = 85;
            c.spkRes = 85; c.spkResOhm = 30; c.otLow = 25; c.otHigh = 16000; 
            add ("Clean", "Blackface Clean", "Twin Reverb", c, { { "gain", 4.0f }, { "bass", 4.0f }, { "mid", 5.0f }, { "treble", 6.5f }, { "presence", 4.0f }, { "depth", 4.0f }, { "master", 6.0f } });
        }
        { // Fender 5F6-A Bassman: first stage, volume, second stage, cathode follower driving the stack, 2x5881, GZ34
            TubeCircuit c;
            c.pre = { tri (100e3, 820, 25e-6, 0.72, 0, 34e3), pot (0), tri (100e3, 820, 0, 0.78), follower (100e3, 0.8) , toneStack() };
            c.stack = stackParts (250e3, 1e6, 25e3, 56e3, 250, 20, 20);
            c.powerTube = L6; c.rect = GZ34; c.piGain = 25; c.piSwing = 55; c.tubes = 2; c.raa = 2000; c.biasPct = 75;
            c.nfb = 0.07; c.presHz = 3000; c.bNoLoad = 440; c.c1 = 40e-6; c.trimDb = 4.1; c.watts = 40;
            c.spkRes = 75; c.spkResOhm = 35; c.otLow = 40; c.otHigh = 12000;
            add ("Crunch", "Tweed Bass", "'59 Bassman", c, { { "gain", 5.5f }, { "bass", 4.0f }, { "mid", 6.0f }, { "treble", 6.0f }, { "presence", 5.0f }, { "depth", 4.0f }, { "master", 6.0f } });
        }
        { // Vox AC30 Top Boost: two stages and a follower into the Vox stack, the volume, a third stage; 4xEL84
          // cathode biased, no negative feedback, GZ34
            TubeCircuit c;
            c.pre = { tri (220e3, 1.5e3, 25e-6, 0.7, 0, 34e3), tri (220e3, 1.5e3, 25e-6, 0.74), follower (100e3, 0.76), toneStack(), pot (0), tri (100e3, 1.5e3, 0, 0.8) };
            c.stack = stackParts (1e6, 1e6, 10e3, 100e3, 50, 22, 22); c.fixedMid = 0.5;
            c.powerTube = EL84; c.rect = GZ34; c.piGain = 27; c.piSwing = 45; c.tubes = 4; c.raa = 3400; c.cathodeBias = true; c.biasPct = 85;
            c.nfb = 0.0; c.presHz = 2500; c.bNoLoad = 330; c.c1 = 32e-6; c.trimDb = -3.0; c.watts = 30;
            c.spkRes = 75; c.spkResOhm = 55; c.otLow = 45; c.otHigh = 13000;
            add ("Crunch", "Chime 30", "AC30 Top Boost", c, { { "gain", 5.0f }, { "bass", 4.5f }, { "treble", 6.0f }, { "presence", 6.0f }, { "depth", 3.0f }, { "master", 6.0f } });
        }
        { // Vox AC15 style: one stage, volume, second stage, cut; 2xEL84 cathode biased, no NFB
            TubeCircuit c;
            c.pre = { tri (220e3, 1.5e3, 25e-6, 0.72, 0, 34e3), pot (0), tri (100e3, 1.5e3, 25e-6, 0.78), follower (100e3, 0.8), toneStack() };
            c.stack = stackParts (1e6, 1e6, 10e3, 100e3, 50, 22, 22); c.fixedMid = 0.55;
            c.powerTube = EL84; c.rect = GZ34; c.piGain = 27; c.piSwing = 45; c.tubes = 2; c.raa = 8000; c.cathodeBias = true; c.biasPct = 90;
            c.nfb = 0.0; c.presHz = 2500; c.bNoLoad = 300; c.c1 = 32e-6; c.trimDb = -2.3; c.watts = 15;
            c.spkRes = 80; c.spkResOhm = 45; c.otLow = 55; c.otHigh = 11000;
            add ("Crunch", "Class A 15", "AC15", c, { { "gain", 6.0f }, { "bass", 5.0f }, { "treble", 6.0f }, { "presence", 5.5f }, { "depth", 3.0f }, { "master", 6.0f } });
        }
        { // Marshall 1959 Super Lead: first stage (partly bypassed), volume with the bright cap, mixing
          // resistor, second stage, follower, stack; 4xEL34
            TubeCircuit c;
            c.pre = { tri (100e3, 820, 0.68e-6, 0.7, 0, 34e3), pot (330), divider (0.5), tri (100e3, 820, 0, 0.76), follower (100e3, 0.8), toneStack() };
            c.stack = stackParts (220e3, 1e6, 22e3, 33e3, 500, 22, 22);
            c.powerTube = EL34; c.rect = SS; c.piGain = 27; c.piSwing = 55; c.tubes = 4; c.raa = 1700; c.biasPct = 65;
            c.nfb = 0.045; c.presHz = 2500; c.bNoLoad = 470; c.c1 = 50e-6; c.trimDb = -2.7; c.watts = 100;
            c.spkRes = 75; c.spkResOhm = 40; c.otLow = 30; c.otHigh = 14000;
            add ("Crunch", "Plexi 100", "1959 Super Lead", c, { { "gain", 7.0f }, { "bass", 4.0f }, { "mid", 7.0f }, { "treble", 6.0f }, { "presence", 5.0f }, { "depth", 5.0f }, { "master", 6.0f } });
        }
        { // Marshall JCM800 2203: first stage, gain pot, the cold 10k stage, a third stage, follower, stack
            TubeCircuit c;
            // V1a, the 470k / 470p into the gain pot, V1b cold (10k, unbypassed), the 470k / 470p into
            // V2a's 470k leak, V2b following into the stack
            c.pre = { tri (100e3, 2.7e3, 0.68e-6, 0.68, 0, 34e3), net (470e3, 1e6, 470), pot (0), tri (100e3, 10e3, 0, 0.72, 0, 150e3, 22e-9, 1e6),
                      net (470e3, 470e3, 470), tri (100e3, 820, 0.68e-6, 0.76, 0, 240e3, 22e-9, 1e6), follower (100e3, 0.8), toneStack() };
            c.stack = stackParts (220e3, 1e6, 22e3, 33e3, 470, 22, 22);
            c.powerTube = EL34; c.rect = SS; c.piGain = 27; c.piSwing = 55; c.tubes = 4; c.raa = 1700; c.biasPct = 65;
            c.nfb = 0.045; c.presHz = 2500; c.bNoLoad = 470; c.c1 = 50e-6; c.trimDb = -1.9; c.watts = 100;
            c.spkRes = 75; c.spkResOhm = 40; c.otLow = 30; c.otHigh = 14000;
            add ("Lead", "Brit 800", "JCM800 2203", c, { { "gain", 6.5f }, { "bass", 4.0f }, { "mid", 6.5f }, { "treble", 6.0f }, { "presence", 5.5f }, { "depth", 5.0f }, { "master", 5.0f } });
        }
        { // Dumble Overdrive Special: clean stage into the stack, then the drive: two more stages
            TubeCircuit c;
            c.pre = { tri (100e3, 1.5e3, 25e-6, 0.68, 0, 34e3), toneStack(), pot (0), tri (100e3, 1.5e3, 0.68e-6, 0.72, 9000),
                      tri (100e3, 1.8e3, 0.68e-6, 0.76, 7000), divider (0.35) };
            c.stack = stackParts (250e3, 250e3, 25e3, 100e3, 500, 22, 22);
            c.powerTube = L6; c.rect = SS; c.piGain = 25; c.piSwing = 60; c.tubes = 4; c.raa = 2000; c.biasPct = 60;
            c.nfb = 0.07; c.presHz = 3500; c.bNoLoad = 460; c.c1 = 70e-6; c.trimDb = 1.0; c.watts = 100;
            c.spkRes = 80; c.spkResOhm = 30; c.otLow = 25; c.otHigh = 15000;
            add ("Lead", "Smooth OD", "Overdrive Special", c, { { "gain", 6.0f }, { "bass", 4.5f }, { "mid", 6.0f }, { "treble", 5.0f }, { "presence", 4.5f }, { "depth", 4.0f }, { "master", 5.0f } });
        }
        { // Mesa Mark IIC+ lead: stack early, lead drive, a cold clipper, then two more stages
            TubeCircuit c;
            c.pre = { tri (150e3, 1.5e3, 25e-6, 0.66, 0, 34e3), toneStack(), pot (180), tri (100e3, 1.5e3, 0.47e-6, 0.7, 8000),
                      tri (100e3, 22e3, 0, 0.73, 6000, 45e3, 22e-9, 470e3), tri (100e3, 1.5e3, 0.68e-6, 0.76, 6000), follower (100e3, 0.8) };
            c.stack = stackParts (250e3, 250e3, 25e3, 100e3, 250, 100, 47);
            c.powerTube = L6; c.rect = SS; c.piGain = 27; c.piSwing = 60; c.tubes = 4; c.raa = 2000; c.biasPct = 60;
            c.nfb = 0.05; c.presHz = 3000; c.bNoLoad = 480; c.c1 = 70e-6; c.trimDb = -4.6; c.watts = 100;
            c.spkRes = 80; c.spkResOhm = 35; c.otLow = 30; c.otHigh = 13000;
            add ("High gain", "Mark Lead", "Mark IIC+", c, { { "gain", 6.5f }, { "bass", 2.5f }, { "mid", 4.0f }, { "treble", 7.0f }, { "presence", 5.0f }, { "depth", 4.0f }, { "master", 5.0f } });
        }
        { // EVH 5150: a chain of cold stages, the stack at the end (driven from a plate)
            TubeCircuit c;
            c.pre = { tri (220e3, 1.8e3, 1e-6, 0.64, 0, 34e3), pot (180), tri (100e3, 1.5e3, 0.47e-6, 0.68, 9000), tri (100e3, 39e3, 0, 0.72, 7000, 45e3, 22e-9, 470e3),
                      tri (100e3, 1.5e3, 1e-6, 0.75, 6000), tri (100e3, 1.5e3, 0, 0.78, 6000), toneStack() };
            c.stack = stackParts (250e3, 1e6, 25e3, 47e3, 470, 22, 22);
            c.powerTube = L6; c.rect = SS; c.piGain = 27; c.piSwing = 60; c.tubes = 4; c.raa = 1900; c.biasPct = 55;
            c.nfb = 0.05; c.presHz = 3000; c.depthHz = 90; c.bNoLoad = 490; c.c1 = 100e-6; c.trimDb = 0.1; c.watts = 120;
            c.spkRes = 85; c.spkResOhm = 40; c.otLow = 28; c.otHigh = 14000;
            add ("High gain", "Lead 5", "5150III", c, { { "gain", 6.0f }, { "bass", 5.0f }, { "mid", 5.0f }, { "treble", 6.0f }, { "presence", 6.0f }, { "depth", 5.0f }, { "master", 5.0f } });
        }
        { // Mesa Dual Rectifier (modern): five stages, follower, stack; 5U4 tube rectifier ("spongy")
            TubeCircuit c;
            c.pre = { tri (100e3, 1.5e3, 1e-6, 0.64, 0, 34e3), pot (180), tri (100e3, 1.5e3, 0.68e-6, 0.68, 9000), tri (100e3, 39e3, 0, 0.71, 7000, 45e3, 22e-9, 470e3),
                      tri (100e3, 1.5e3, 0.68e-6, 0.74, 6000), tri (100e3, 1.5e3, 0, 0.77, 6000), follower (100e3, 0.8), toneStack() };
            c.stack = stackParts (250e3, 1e6, 25e3, 47e3, 500, 22, 22);
            c.powerTube = L6; c.rect = U4; c.piGain = 27; c.piSwing = 60; c.tubes = 4; c.raa = 2000; c.biasPct = 60;
            c.nfb = 0.04; c.presHz = 3500; c.depthHz = 80; c.bNoLoad = 500; c.c1 = 60e-6; c.trimDb = 1.5; c.watts = 100;
            c.spkRes = 85; c.spkResOhm = 45; c.otLow = 25; c.otHigh = 13000;
            add ("High gain", "Rect", "Dual Rectifier", c, { { "gain", 6.0f }, { "bass", 6.0f }, { "mid", 3.5f }, { "treble", 6.0f }, { "presence", 6.0f }, { "depth", 5.5f }, { "master", 5.0f } });
        }
        { // Fender silverface Bassman 50: first stage into the stack (mid fixed), the volume, a second stage, 12AT7 PI, 2x6L6
            TubeCircuit c;
            c.pre = { tri (100e3, 1.5e3, 25e-6, 0.72, 0, 34e3), toneStack(), pot (120), tri (100e3, 1.5e3, 22e-6, 0.78), divider (0.5) };
            c.stack = stackParts (250e3, 1e6, 10e3, 100e3, 250, 100, 47); c.fixedMid = 0.6;
            c.powerTube = L6; c.rect = SS; c.piGain = 16; c.piSwing = 70; c.tubes = 2; c.raa = 4000; c.biasPct = 65;
            c.nfb = 0.06; c.presHz = 3000; c.bNoLoad = 460; c.c1 = 70e-6; c.trimDb = 6.0; c.watts = 50;
            c.spkRes = 80; c.spkResOhm = 30; c.otLow = 30; c.otHigh = 15000;
            add ("Clean", "Bassman 50", "Bassman 50 silverface", c, { { "gain", 5.0f }, { "bass", 3.8f }, { "treble", 8.1f }, { "presence", 4.0f }, { "depth", 4.0f }, { "master", 7.0f } });
        }
        { // Orange (Dual / Tiny) Terror: three stages, the one-knob tone (a stack with its mid fixed), 4xEL84
            TubeCircuit c;
            c.pre = { tri (100e3, 1.5e3, 22e-6, 0.7, 0, 34e3), pot (0), tri (100e3, 1.5e3, 0.68e-6, 0.74, 9000), tri (100e3, 820, 22e-6, 0.78, 8000), toneStack() };
            c.stack = stackParts (250e3, 250e3, 25e3, 56e3, 470, 22, 22); c.fixedMid = 0.5;
            c.powerTube = EL84; c.rect = SS; c.piGain = 27; c.piSwing = 45; c.tubes = 4; c.raa = 4000; c.biasPct = 70;
            c.nfb = 0.02; c.presHz = 3000; c.bNoLoad = 340; c.c1 = 50e-6; c.trimDb = 0.0; c.watts = 30;
            c.spkRes = 80; c.spkResOhm = 40; c.otLow = 40; c.otHigh = 13000;
            add ("Crunch", "Terror", "Dual Terror", c, { { "gain", 6.0f }, { "bass", 5.0f }, { "treble", 7.0f }, { "presence", 5.0f }, { "depth", 4.0f }, { "master", 8.0f } });
        }
        { // the JCM800 with 6550s
            auto c = m[5].c;
            c.powerTube = KT88; c.biasPct = 60; c.watts = 100; c.nfb = 0.045;
            add ("Lead", "Brit 800 6550", "JCM800 6550 (Zakk Wylde)", c, { { "gain", 7.0f }, { "bass", 9.0f }, { "mid", 4.0f }, { "treble", 5.0f }, { "presence", 7.0f }, { "depth", 5.0f }, { "master", 5.9f } });
        }
        { // ENGL Blackmore: four stages, the stack late, 4x6L6
            TubeCircuit c;
            c.pre = { tri (100e3, 1.5e3, 1e-6, 0.64, 0, 34e3), pot (220), tri (100e3, 1.8e3, 0.47e-6, 0.68, 9000), tri (100e3, 22e3, 0, 0.71, 7000, 45e3, 22e-9, 470e3),
                      tri (100e3, 1.5e3, 1e-6, 0.75, 6000), follower (100e3, 0.8), toneStack() };
            c.stack = stackParts (250e3, 1e6, 25e3, 47e3, 470, 22, 22);
            c.powerTube = L6; c.rect = SS; c.piGain = 27; c.piSwing = 60; c.tubes = 4; c.raa = 2000; c.biasPct = 60;
            c.nfb = 0.05; c.presHz = 3500; c.bNoLoad = 480; c.c1 = 70e-6; c.trimDb = 0.0; c.watts = 100;
            c.spkRes = 85; c.spkResOhm = 40; c.otLow = 28; c.otHigh = 14000;
            add ("High gain", "Blackmore", "ENGL E650 Blackmore", c, { { "gain", 6.0f }, { "bass", 6.5f }, { "mid", 5.0f }, { "treble", 3.6f }, { "presence", 4.0f }, { "depth", 5.0f }, { "master", 6.0f } });
        }
        { // Peavey 5150 II, lead channel
            auto c = m[8].c;
            add ("High gain", "5150 II", "5150II / 6505", c, { { "gain", 6.0f }, { "bass", 5.1f }, { "mid", 4.6f }, { "treble", 6.9f }, { "presence", 9.0f }, { "depth", 7.1f }, { "master", 4.7f } });
        }
        // preamps on their own (captured from the FX send): heard through the power section of a full amp
        auto addPre = [&m, &add] (const char* section, const char* name, const char* aka, TubeCircuit c, std::vector<std::pair<juce::String, float>> stock)
        {
            add (section, name, aka, std::move (c), std::move (stock));
            m.back().preampOnly = true;
            m.back().powerOf = 9;   // the Rect's power section
        };
        { // Mesa Dual Rectifier (2025), modern channel
            auto c = m[9].c;
            addPre ("Preamps", "Recto Modern Pre", "Dual Rectifier 2025 preamp", c, { { "gain", 6.0f }, { "bass", 6.0f }, { "mid", 4.0f }, { "treble", 6.0f }, { "master", 5.0f } });
        }
        { // Diezel VH4, channel 4: five stages, the stack late
            auto c = m[9].c;
            addPre ("Preamps", "German Ch4 Pre", "VH4 channel 4 preamp", c, { { "gain", 6.0f }, { "bass", 5.0f }, { "mid", 5.0f }, { "treble", 5.5f }, { "master", 5.0f } });
        }
        // the circuits fitted to captures of the real amps
        auto fit = [&m] (const char* name, const std::function<void (TubeCircuit&)>& f) { for (auto& x : m) if (x.name == name) f (x.c); };
        juce::ignoreUnused (fit);
       #if ! defined (TUBEAMP_AS_DRAWN)
        #include "TubeAmpFits.inc"
       #endif
        return m;
    }();
    return v;
}

//==============================================================================
TubeAmpBlock::TubeAmpBlock()
    : Block (NodeType::TubeAmp, [] {
        juce::StringArray modelNames, powerNames, pre, pwr, rect;
        for (auto& m : models()) { modelNames.add (m.name); powerNames.add (m.preampOnly ? m.name + " (" + models()[(size_t) defaultPowerFor ((int) modelNames.size() - 1)].name + ")" : m.name); }
        for (auto& t : preampTubes()) pre.add (t.name);
        for (auto& t : powerTubes()) pwr.add (t.name);
        for (auto& r : rectifiers) rect.add (r.name);
        return std::vector<ParamSpec> {
            Choice ("model", "Model", modelNames, 0).fixed(),
            Choice ("page", "Page", pageNames(), 0).fixed(),
            P ("gain", "Gain", 0.0f, 10.0f, 5.0f).rand (3.0f, 9.0f),
            P ("bass", "Bass", 0.0f, 10.0f, 5.0f).rand (3.0f, 7.0f),
            P ("mid", "Mid", 0.0f, 10.0f, 5.0f).rand (3.0f, 7.0f),
            P ("treble", "Treble", 0.0f, 10.0f, 6.0f).rand (4.0f, 8.0f),
            P ("presence", "Presence", 0.0f, 10.0f, 5.0f).rand (3.0f, 7.0f),
            P ("depth", "Depth", 0.0f, 10.0f, 4.0f).rand (2.0f, 7.0f),
            P ("master", "Master", 0.0f, 10.0f, 5.0f).rand (3.0f, 7.0f),
            P ("level", "Level", -24.0f, 12.0f, 0.0f, "dB").fixed(),
            Toggle ("bright", "Bright", false),
            Choice ("pretube", "Preamp Tube", pre, 0),
            P ("intrim", "Input Trim", -12.0f, 12.0f, 0.0f, "dB").fixed(),
            P ("boost", "Boost", 0.0f, 20.0f, 0.0f, "dB").fixed(),
            P ("cathode", "Cath Bypass", 0.0f, 10.0f, 5.0f).fixed(),
            P ("brightcap", "Bright Cap", 0.0f, 2000.0f, 0.0f, "pF").mid (330.0f).dec (0).fixed(),
            P ("prebias", "Preamp Bias", -5.0f, 5.0f, 0.0f).fixed(),
            P ("blocking", "Blocking", 0.0f, 10.0f, 5.0f).fixed(),
            P ("lowcut", "Low Cut", 10.0f, 400.0f, 20.0f, "Hz").mid (60.0f).fixed(),
            P ("hicut", "High Cut", 2000.0f, 20000.0f, 20000.0f, "Hz").mid (7000.0f).fixed(),
            Choice ("powertube", "Power Tube", pwr, 0),
            P ("match", "Xfmr Match", 50.0f, 200.0f, 100.0f, "%").mid (100.0f).fixed(),
            P ("bias", "Bias", 30.0f, 100.0f, 65.0f, "%").fixed(),
            P ("nfb", "Neg Feedback", 0.0f, 10.0f, 5.0f).fixed(),
            P ("presfreq", "Pres Freq", 1000.0f, 10000.0f, 4000.0f, "Hz").mid (3500.0f).fixed(),
            P ("depthfreq", "Depth Freq", 40.0f, 250.0f, 100.0f, "Hz").mid (100.0f).fixed(),
            Choice ("rect", "Rectifier", rect, 0),
            P ("sag", "Sag", 0.0f, 10.0f, 5.0f).fixed(),
            P ("bplus", "B+", 80.0f, 115.0f, 100.0f, "%").fixed(),
            P ("recovery", "Filter Caps", 0.0f, 10.0f, 5.0f).fixed(),
            P ("hum", "Hum", 0.0f, 10.0f, 0.0f).fixed(),
            P ("spkres", "Speaker Res", 50.0f, 200.0f, 85.0f, "Hz").mid (90.0f).fixed(),
            P ("spkresamt", "Res Amount", 0.0f, 10.0f, 5.0f).fixed(),
            P ("spkhf", "Voice Coil", 0.0f, 10.0f, 5.0f).fixed(),
            P ("xdrive", "Xfmr Drive", 0.0f, 10.0f, 5.0f).fixed(),
            P ("xlow", "Xfmr Low", 10.0f, 120.0f, 30.0f, "Hz").mid (35.0f).fixed(),
            P ("xhigh", "Xfmr High", 4000.0f, 30000.0f, 14000.0f, "Hz").mid (12000.0f).fixed(),
            P ("eqlow", "Low", -12.0f, 12.0f, 0.0f, "dB").fixed(),
            P ("eqlomid", "Low Mid", -12.0f, 12.0f, 0.0f, "dB").fixed(),
            P ("eqhimid", "High Mid", -12.0f, 12.0f, 0.0f, "dB").fixed(),
            P ("eqhigh", "High", -12.0f, 12.0f, 0.0f, "dB").fixed(),
            P ("comp", "Compressor", 0.0f, 10.0f, 0.0f).fixed(),
            P ("gate", "Gate", 0.0f, 10.0f, 0.0f).fixed(),
            Choice ("preamp", "Preamp", modelNames, 0),
            Choice ("poweramp", "Power Amp", powerNames, 0),
            Choice ("section", "Sections", { "Full amp", "Preamp", "Power amp" }, 0).fixed(),
            Toggle ("matchin", "Match Input", true).fixed(),
            P ("learned", "Learned Level", 0.0f, 30.0f, 0.0f, "dB").fixed() };
    }())
{
    jassert (numParams() == TubeAmpBlock::numTubeParams);
    for (int i = 0; i < numParams(); ++i) jassert (getSpecs()[(size_t) i].id == idOf (i));
    tables();   // build the valve curves here, not on the audio thread
    onChoiceChanged (pModel);
}

juce::StringArray TubeAmpBlock::pageNames()
{
    return { "Basic", "Preamp", "Power Amp", "Supply", "Speaker", "EQ", "Dynamics" };
}

std::vector<int> TubeAmpBlock::pageParams (int page) const
{
    switch (page)
    {
        case Preamp:   return { pPreamp, pPreTube, pInTrim, pBoost, pCathode, pBrightCap, pPreBias, pBlocking, pLowCut, pHiCut };
        case Power:    return { pPowerAmp, pPowerTube, pBias, pNfb, pMatch, pPresFreq, pDepthFreq };
        case Supply:   return { pRect, pSag, pBplus, pRecovery, pHum };
        case Speaker:  return { pSpkRes, pSpkResAmt, pSpkHf, pXDrive, pXLow, pXHigh };
        case Eq:       return { pEqLow, pEqLoMid, pEqHiMid, pEqHigh };
        case Dynamics: return { pComp, pGate };
        default:       return { pGain, pBass, pMid, pTreble, pPresence, pDepth, pMaster, pLevel, pBright, pMatchIn, pSection };
    }
}

std::vector<int> TubeAmpBlock::panelOrder() const
{
    std::vector<int> v { pModel, pPage };
    for (int p : pageParams (getChoice (pPage)))
        if (! (p == pMid && model().c.fixedMid >= 0.0)) v.push_back (p);
    return v;
}

int TubeAmpBlock::defaultPowerFor (int m)
{
    const auto& ms = models();
    if (! juce::isPositiveAndBelow (m, (int) ms.size()) || ! ms[(size_t) m].preampOnly) return m;
    if (juce::isPositiveAndBelow (ms[(size_t) m].powerOf, (int) ms.size())) return ms[(size_t) m].powerOf;
    // a preamp alone plays into the nearest full amp of its kind
    for (int k = 0; k < (int) ms.size(); ++k) if (! ms[(size_t) k].preampOnly && ms[(size_t) k].section == ms[(size_t) m].section && ms[(size_t) k].c.watts >= 100) return k;
    for (int k = 0; k < (int) ms.size(); ++k) if (! ms[(size_t) k].preampOnly) return k;
    return 0;
}

const TubeAmpModel& TubeAmpBlock::preampModel() const
{
    const auto& ms = models();
    return ms[(size_t) juce::jlimit (0, (int) ms.size() - 1, getChoice (pPreamp))];
}

const TubeAmpModel& TubeAmpBlock::powerModel() const
{
    const auto& ms = models();
    const int p = juce::jlimit (0, (int) ms.size() - 1, getChoice (pPowerAmp));
    return ms[(size_t) defaultPowerFor (p)];
}

const TubeAmpModel& TubeAmpBlock::model() const
{
    const auto& ms = models();
    return ms[(size_t) juce::jlimit (0, (int) ms.size() - 1, getChoice (pModel))];
}

juce::String TubeAmpBlock::getDetail() const
{
    const auto& m = model();
    return m.name + " - " + preampTubes()[(size_t) juce::jlimit (0, (int) preampTubes().size() - 1, getChoice (pPreTube))].name
         + " / " + powerTubes()[(size_t) juce::jlimit (0, (int) powerTubes().size() - 1, getChoice (pPowerTube))].name;
}

juce::StringArray TubeAmpBlock::getChoiceAliases (int i) const
{
    juce::StringArray a;
    if (i == pModel || i == pPreamp || i == pPowerAmp) for (auto& m : models()) a.add (m.aka);
    return a;
}

std::vector<std::pair<int, juce::String>> TubeAmpBlock::getChoiceSections (int i) const
{
    std::vector<std::pair<int, juce::String>> s;
    if (i != pModel && i != pPreamp && i != pPowerAmp) return s;
    juce::String last;
    const auto& ms = models();
    for (int k = 0; k < (int) ms.size(); ++k)
        if (ms[(size_t) k].section != last) { last = ms[(size_t) k].section; s.push_back ({ k, last }); }
    return s;
}

juce::String TubeAmpBlock::formatValue (int i, float v) const
{
    if (i == pXHigh || i == pPresFreq || i == pHiCut)
        return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    if (i == pBrightCap) return v < 1.0f ? juce::String ("Off") : juce::String (juce::roundToInt (v)) + " pF";
    if (i == pHiCut && v >= 19900.0f) return "Off";
    return Block::formatValue (i, v);
}

void TubeAmpBlock::onChoiceChanged (int param)
{
    // a new preamp or power section on its own: its valves and the parts that go with it
    if (param == pPreamp) { preampPartsFrom (preampModel().c); return; }
    if (param == pPowerAmp) { powerPartsFrom (powerModel().c); return; }
    if (param != pModel) return;
    set (pPreamp, (float) getChoice (pModel));
    set (pPowerAmp, (float) getChoice (pModel));
    set (pLearned, 0.0f);
    const auto& m = model();
    const auto& c = m.c;
    // the knobs back to the amp's own, and its parts on the other pages
    for (int p : { pGain, pBass, pMid, pTreble, pPresence, pDepth, pMaster }) set (p, getSpecs()[(size_t) p].def);
    partsFrom (c);
    if (m.preampOnly) powerPartsFrom (powerModel().c);
    for (auto& [id, value] : m.stock) set (indexOf (id.toRawUTF8()), value);
}

void TubeAmpBlock::partsFrom (const TubeCircuit& c)
{
    preampPartsFrom (c);
    powerPartsFrom (c);
    for (int p : { pCathode, pBlocking, pSag, pRecovery, pSpkResAmt, pSpkHf, pXDrive }) set (p, 5.0f);
    for (int p : { pInTrim, pBoost, pPreBias, pHum, pEqLow, pEqLoMid, pEqHiMid, pEqHigh, pComp, pGate }) set (p, 0.0f);
    set (pMatch, 100.0f); set (pBplus, 100.0f); set (pLowCut, 20.0f); set (pHiCut, 20000.0f);
}

void TubeAmpBlock::preampPartsFrom (const TubeCircuit& c)
{
    set (pPreTube, (float) c.preTube);
    double bc = 0;
    for (auto& e : c.pre) if (e.kind == AmpElement::GainPot && ! e.fixedNet) bc = e.brightC;
    set (pBrightCap, (float) (bc * 1e12));
    set (pBright, bc > 0.0 ? 1.0f : 0.0f);
}

void TubeAmpBlock::powerPartsFrom (const TubeCircuit& c)
{
    set (pPowerTube, (float) c.powerTube);
    set (pRect, (float) c.rect);
    set (pBias, (float) c.biasPct);
    set (pNfb, (float) juce::jlimit (0.0, 10.0, c.nfb / 0.012));
    set (pPresFreq, (float) c.presHz);
    set (pDepthFreq, (float) c.depthHz);
    set (pSpkRes, (float) c.spkRes);
    set (pXLow, (float) c.otLow);
    set (pXHigh, (float) c.otHigh);
}

int TubeAmpBlock::getLatency() const noexcept
{
    return os != nullptr ? juce::roundToInt (os->getLatencyInSamples()) : 0;
}

float TubeAmpBlock::responseDb (double hz) const
{
    const auto c = circuit();
    const double mid = c.fixedMid >= 0.0 ? c.fixedMid : get (pMid) / 10.0;
    const double ref = ToneStack::magnitude (c.stack, 700.0, 0.5, c.fixedMid >= 0.0 ? c.fixedMid : 0.5, 0.5);
    const double m = ToneStack::magnitude (c.stack, hz, get (pTreble) / 10.0, mid, get (pBass) / 10.0);
    double db = 20.0 * std::log10 (juce::jmax (1.0e-6, m / juce::jmax (1.0e-6, ref)));
    // presence and depth, roughly: what the feedback gives back above and below its corners
    const double fbDb = 20.0 * std::log10 (1.0 + juce::jmax (0.0, (double) get (pNfb)) * 0.6);
    const double hi = 1.0 / (1.0 + std::pow (get (pPresFreq) / hz, 2.0)), lo = 1.0 / (1.0 + std::pow (hz / get (pDepthFreq), 2.0));
    db += fbDb * (get (pPresence) / 10.0) * hi + fbDb * (get (pDepth) / 10.0) * lo;
    // the output EQ's shelves and bells, by their centres
    auto bell = [hz] (double f0, double g, double width) { return g * std::exp (-std::pow (std::log2 (hz / f0) / width, 2.0)); };
    db += get (pEqLow) / (1.0 + std::pow (hz / 100.0, 2.0)) + bell (400.0, get (pEqLoMid), 1.0) + bell (1800.0, get (pEqHiMid), 1.0)
        + get (pEqHigh) / (1.0 + std::pow (5000.0 / hz, 2.0));
    return (float) db;
}

//==============================================================================
void TubeAmpBlock::Biquad::peak (double sr, double hz, double q, double db) noexcept
{
    const double A = std::pow (10.0, db / 40.0), w = twoPi * hz / sr, al = std::sin (w) / (2.0 * q), cw = std::cos (w);
    const double a0 = 1.0 + al / A;
    b0 = (1.0 + al * A) / a0; b1 = -2.0 * cw / a0; b2 = (1.0 - al * A) / a0; a1 = -2.0 * cw / a0; a2 = (1.0 - al / A) / a0;
}

void TubeAmpBlock::Biquad::shelf (double sr, double hz, double db, bool high) noexcept
{
    const double A = std::pow (10.0, db / 40.0), w = twoPi * hz / sr, cw = std::cos (w), al = std::sin (w) / 2.0 * std::sqrt (2.0);
    const double sA = 2.0 * std::sqrt (A) * al;
    double B0, B1, B2, A0, A1, A2;
    if (high)
    {
        B0 = A * ((A + 1) + (A - 1) * cw + sA); B1 = -2 * A * ((A - 1) + (A + 1) * cw); B2 = A * ((A + 1) + (A - 1) * cw - sA);
        A0 = (A + 1) - (A - 1) * cw + sA; A1 = 2 * ((A - 1) - (A + 1) * cw); A2 = (A + 1) - (A - 1) * cw - sA;
    }
    else
    {
        B0 = A * ((A + 1) - (A - 1) * cw + sA); B1 = 2 * A * ((A - 1) - (A + 1) * cw); B2 = A * ((A + 1) - (A - 1) * cw - sA);
        A0 = (A + 1) + (A - 1) * cw + sA; A1 = -2 * ((A - 1) + (A + 1) * cw); A2 = (A + 1) + (A - 1) * cw - sA;
    }
    b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
}

//==============================================================================
void TubeAmpBlock::prepareImpl (double sr, int block)
{
    os = std::make_unique<juce::dsp::Oversampling<float>> (1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    os->initProcessing ((size_t) block);
    os->reset();
    monoBuf.setSize (1, block, false, true, true);
    baseRate = sr;
    fs = sr * 4.0;
    T = 1.0 / fs;
    last.fill (-1.0e9f);
    dcWatch.invalidate();
    st.clear();
    for (int p = 0; p < numTubeParams; ++p) last[(size_t) p] = get (p);
    design();
    // let the circuit settle (the caps charge, the supply finds its level) before the first note,
    // then take the idle it found as each stage's operating point
    for (int i = 0, k = (int) (fs * 0.6); i < k; ++i) tick (0.0);
    for (auto& s : st)
        if (s.kind == AmpElement::Triode || s.kind == AmpElement::Follower)
        {
            s.ipQ = s.ip; s.vkQ = s.vk;
            s.vpQ = s.kind == AmpElement::Triode ? s.vbF - s.ip * s.rp : s.vbF;
        }
    piDcZ = 0.0;
    fade = 0;
}

TubeCircuit TubeAmpBlock::circuit() const noexcept
{
    TubeCircuit c;
    if (custom.has_value()) c = *custom;
    else
    {
        // the preamp's parts from one amp, the power amp's (and the supply, transformer, speaker) from another
        c = powerModel().c;
        const auto& p = preampModel().c;
        c.pre = p.pre; c.stack = p.stack; c.fixedMid = p.fixedMid; c.taperK = p.taperK; c.inputDb = p.inputDb; c.gridK = p.gridK;
        c.voiceLowDb = p.voiceLowDb; c.voiceMidHz = p.voiceMidHz; c.voiceMidDb = p.voiceMidDb; c.voiceMidQ = p.voiceMidQ; c.voiceHighDb = p.voiceHighDb;
        c.trimDb = 0.5 * (c.trimDb + p.trimDb);
        c.preOutDb = p.preOutDb;
    }
    c.preTube = juce::jlimit (0, (int) preampTubes().size() - 1, getChoice (pPreTube));
    c.powerTube = juce::jlimit (0, (int) powerTubes().size() - 1, getChoice (pPowerTube));
    c.rect = juce::jlimit (0, 3, getChoice (pRect));
    return c;
}

void TubeAmpBlock::design() noexcept
{
    const auto& tabs = tables();
    circ = circuit();
    const auto& c = circ;
    pre = &preampTubes()[(size_t) c.preTube];
    pwr = &powerTubes()[(size_t) c.powerTube];
    triTab = &tabs.tri[(size_t) c.preTube];
    coreTab = &tabs.core[(size_t) c.powerTube];
    scrTab = &tabs.scr[(size_t) c.powerTube];

    const double blockMul = std::pow (get (pBlocking) / 5.0, 2.0);
    const double ckMul = std::pow (get (pCathode) / 5.0, 2.0);
    const double preBias = std::pow (2.0, get (pPreBias) / 2.5);
    const bool bright = get (pBright) > 0.5f;
    const double brightC = get (pBrightCap) * 1e-12;

    // the preamp's stages (keeping their state if the circuit is the same shape)
    const bool sameShape = st.size() == c.pre.size();
    if (! sameShape) st.assign (c.pre.size(), Stage{});
    int lastTriode = -1;
    for (int k = 0; k < (int) c.pre.size(); ++k) if (c.pre[(size_t) k].kind == AmpElement::Triode) lastTriode = k;
    for (int k = 0; k < (int) c.pre.size(); ++k)
    {
        const auto& e = c.pre[(size_t) k];
        auto& s = st[(size_t) k];
        s.kind = e.kind;
        s.rp = e.rp; s.rs = e.rs; s.rg = e.rg; s.bFrac = e.bFrac; s.ratio = e.ratio;
        s.rk = e.rk * (k == lastTriode ? preBias : 1.0);
        s.gk = e.ck > 0.0 ? 2.0 * e.ck * ckMul / T : 0.0;
        s.gcc = 2.0 * e.cc / T;
        s.kgc = pre->kgc * blockMul * c.gridK;
        {
            // each stage's own RC off the supply (as wired: the first stage behind the most of them),
            // so the supply can't carry the last stage's swing back to the first (motorboating)
            const double n = (double) c.pre.size(), tau = 1.0 + 1.0 * (n - k) / n;
            s.decA = std::exp (-1.0 / (tau * fs));
        }
        s.lpA = e.lpHz > 0.0 ? std::exp (-twoPi * e.lpHz / fs) : 0.0;
        s.fixedNet = e.fixedNet; s.rUp = e.rSeries; s.rLow = e.rLoad;
        if (e.kind == AmpElement::GainPot && e.fixedNet) s.brA = e.brightC;
        if (e.kind == AmpElement::GainPot && ! e.fixedNet)
        {
            // the bright cap across the pot's top part (worked out each sample, as the pot turns)
            s.brA = bright ? (brightC > 1e-13 ? brightC : 120e-12) : 0.0;
        }
    }
    gainT = audioTaper (get (pGain) / 10.0, c.taperK);
    masterT = audioTaper (get (pMaster) / 10.0, c.taperK);
    smoothA = std::exp (-1.0 / (0.01 * fs));

    const double mid = c.fixedMid >= 0.0 ? c.fixedMid : get (pMid) / 10.0;
    stack.design (c.stack, fs, get (pTreble) / 10.0, mid, get (pBass) / 10.0);

    inScale = 1.5 * dbToGain ((float) (get (pInTrim) + get (pBoost) + c.inputDb));
    lowCutA = std::exp (-twoPi * get (pLowCut) / fs);
    hiCutOn = get (pHiCut) < 19900.0f;
    hiCutA = std::exp (-twoPi * get (pHiCut) / fs);

    // the power amp
    tps = juce::jmax (1, c.tubes / 2);
    const double raa = c.raa * get (pMatch) / 100.0;
    nHalf = 0.5 * std::sqrt (raa / 8.0);
    beta = get (pNfb) * 0.012;
    presAmt = get (pPresence) / 10.0;
    depthAmt = get (pDepth) / 10.0;
    presA = std::exp (-twoPi * get (pPresFreq) / fs);
    depthA = std::exp (-twoPi * get (pDepthFreq) / fs);
    pgGcc = 2.0 * c.pgCc / T;
    pgKgc = pwr->kgc * blockMul * c.gridK;
    imbalance = get (pHum) * 0.006;
    rippleMix = juce::jlimit (0.0, 1.0, get (pHum) / 3.0);
    humAmt = get (pHum) * 0.004;

    // transformer and speaker
    vRated = std::sqrt (2.0 * c.watts * 8.0);
    lm = 8.0 / (twoPi * juce::jmax (5.0, (double) get (pXLow)));
    fluxSat = vRated / (twoPi * 38.0) / std::pow (2.0, (get (pXDrive) - 5.0) / 2.0);
    otHiA = std::exp (-twoPi * juce::jmin (fs * 0.45, (double) get (pXHigh)) / fs);
    re = 6.0;
    {
        // the voice coil's inductance, with the eddy-current losses that keep it from rising forever
        const double le = c.spkLe * std::pow (2.0, (get (pSpkHf) - 5.0) / 2.5);
        gle = T / (2.0 * le);
        gleSum = 1.0 / (14.0 * std::pow (2.0, (get (pSpkHf) - 5.0) / 3.0)) + gle;
    }
    piLpA = std::exp (-twoPi * 22000.0 / fs);
    {
        const double rr = c.spkResOhm * get (pSpkResAmt) / 5.0 + 0.5, q = 3.0, w0 = twoPi * get (pSpkRes);
        const double lr = rr / (q * w0), cr = q / (rr * w0);
        gcr = 2.0 * cr / T; glr = T / (2.0 * lr);
        gp = 1.0 / rr + gcr + glr;
    }

    // supply
    const auto& rc = rectifiers[c.rect];
    bNoLoad = c.bNoLoad * get (pBplus) / 100.0;
    rRect = rc.r * std::pow (2.0, (get (pSag) - 5.0) / 1.6);
    rectDrop = rc.drop;
    c1 = c.c1 * std::pow (2.0, (get (pRecovery) - 5.0) / 2.5);
    rScr = c.rScreen; c2 = c.c2; rPre = c.rPre; c3 = c.c3;
    const double mainsHz = 60.0;
    mainsRc = std::cos (twoPi * mainsHz / fs); mainsRs = std::sin (twoPi * mainsHz / fs);

    // output
    outScale = 1.0 / vRated * dbToGain ((float) (c.trimDb - 24.0));
    section = getChoice (pSection);
    preOutScale = dbToGain ((float) (c.preOutDb - 12.0)) / 40.0;
    levelG = dbToGain (get (pLevel));
    dcA = std::exp (-twoPi * 8.0 / baseRate);
    piDcA = std::exp (-twoPi * 6.0 / fs);
    eqOn = std::abs (get (pEqLow)) + std::abs (get (pEqLoMid)) + std::abs (get (pEqHiMid)) + std::abs (get (pEqHigh)) > 0.01f;
    eqLow.shelf (baseRate, 100.0, get (pEqLow), false);
    eqLoMid.peak (baseRate, 400.0, 0.8, get (pEqLoMid));
    eqHiMid.peak (baseRate, 1800.0, 0.8, get (pEqHiMid));
    eqHigh.shelf (baseRate, 5000.0, get (pEqHigh), true);
    voiceOn = std::abs (c.voiceLowDb) + std::abs (c.voiceMidDb) + std::abs (c.voiceHighDb) > 0.01;
    voLow.shelf (baseRate, 120.0, c.voiceLowDb, false);
    voMid.peak (baseRate, juce::jlimit (100.0, 8000.0, c.voiceMidHz), juce::jlimit (0.3, 4.0, c.voiceMidQ), c.voiceMidDb);
    voHigh.shelf (baseRate, 4000.0, c.voiceHighDb, true);

    // dynamics
    compRatio = 1.0 + get (pComp) * 0.6;
    compAtt = std::exp (-1.0 / (0.004 * baseRate));
    compRel = std::exp (-1.0 / (0.15 * baseRate));
    gateThr = get (pGate) > 0.01f ? dbToGain (-90.0f + get (pGate) * 5.5f) : 0.0;
    gateA = std::exp (-1.0 / (0.02 * baseRate));

    // what sets DC: a new amp or tube starts from its idle; bias and supply changes just move it
    if (dcWatch.changed ({ (float) getChoice (pPreamp), (float) getChoice (pPowerAmp), (float) getChoice (pSection), (float) c.preTube, (float) c.powerTube, (float) c.rect }) || ! sameShape)
        operatingPoint();
    else
        biasPoint();
}

/** Every stage's idle: its plate current, plate and cathode volts, and the caps charged to match;
    the power tubes biased for the idle current asked for. */
void TubeAmpBlock::biasPoint() noexcept
{
    const auto& c = circ;
    const double b1n = bNoLoad - rectDrop - 15.0, b2n = b1n - 8.0;
    // the idle current per tube, from the dissipation asked for
    const double target = get (pBias) / 100.0 * pwr->pmax / juce::jmax (100.0, b1n);
    auto idle = [this] (double vg1k, double vpk, double vg2k)
    {
        return (double) coreTab->at ((float) vg1k, (float) vg2k) * std::atan (juce::jmax (0.0, vpk) / pwr->kvb);
    };
    if (c.cathodeBias)
    {
        // cathode bias: the cathode voltage where the tubes' own current holds them there
        double lo = 0.0, hi = 120.0;
        for (int i = 0; i < 50; ++i)
        {
            const double vk = 0.5 * (lo + hi);
            (idle (-vk, b1n - vk, b2n - vk) > target ? lo : hi) = vk;
        }
        const double vk = 0.5 * (lo + hi);
        const double itot = 2.0 * tps * (idle (-vk, b1n - vk, b2n - vk) + (double) scrTab->at ((float) -vk, (float) (b2n - vk)));
        rkP = vk / juce::jmax (1.0e-4, itot);
        gkP = 2.0 * 300e-6 / T;   // a big bypass cap
        vbias = 0.0;
        biasVk = vk;
    }
    else
    {
        double lo = -150.0, hi = 0.0;
        for (int i = 0; i < 50; ++i)
        {
            const double vg = 0.5 * (lo + hi);
            (idle (vg, b1n, b2n) > target ? hi : lo) = vg;
        }
        vbias = 0.5 * (lo + hi);
        rkP = 0.0; gkP = 0.0; biasVk = 0.0;
    }
}

void TubeAmpBlock::operatingPoint() noexcept
{
    // the supply at a guess of its loaded level, the power tubes biased
    b1 = bNoLoad - rectDrop - 15.0; b2 = b1 - 8.0; b3 = b2 - 40.0; b1Slow = b1;
    mainsC = 1.0; mainsS = 0.0;
    biasPoint();
    vkP = biasVk; ickP = 0.0;
    pgA = {}; pgB = {};
    vs = vsPrev = 0; flux = 0; iL = 0; iLe = 0; vLe = 0; hC = 0; vRes = 0; piLpZ = 0; otHiZ = 0; presZ = depthZ = cutZ = bassZ = 0;

    // the preamp stages: the grid at 0 V (its leak), find the current where plate, cathode and tube agree
    double prevVp = 0.0;
    for (auto& s : st)
    {
        if (s.kind == AmpElement::Triode || s.kind == AmpElement::Follower)
        {
            const double vb = b3 * s.bFrac;
            const bool fol = s.kind == AmpElement::Follower;
            const double vg = fol ? prevVp : 0.0;
            const double rp = fol ? 0.0 : s.rp;
            double lo = 0.0, hi = vb / (rp + s.rk);
            for (int i = 0; i < 60; ++i)
            {
                const double ip = 0.5 * (lo + hi);
                const double vk = ip * s.rk;
                (pre->triode (vb - ip * rp - vk, vg - vk) > ip ? lo : hi) = ip;
            }
            s.ip = s.ipQ = 0.5 * (lo + hi);
            s.vk = s.vkQ = s.ip * s.rk;
            s.vbF = s.vbF2 = vb;
            s.ick = 0.0;
            s.vpQ = vb - s.ip * rp;
            s.srcDc = prevVp;
            s.vc = 0.0; s.ic = 0.0;
            if (! fol) prevVp = s.vpQ;
        }
        s.lpZ = 0.0; s.brZ = 0.0;
    }
    stack.reset();
    lowCutZ = hiCutZ = 0;
    dcZ = 0;
    fade = 0;
    voLow.reset(); voMid.reset(); voHigh.reset();
}

//==============================================================================
/** A grid network: the source drives a coupling cap into the grid leak (to `ref`), through the
    source impedance and stopper into the grid. When the grid goes above the cathode it conducts:
    the current drops volts across the source and charges the cap - the bias shifts (blocking).
    Returns the grid's voltage. */
double TubeAmpBlock::gridSolve (double& vc, double& ic, double gcc, double rg, double rs, double kgc, double vsrc, double ref, double vk) const noexcept
{
    const double ih = gcc * vc + ic;
    const double gsum = gcc + 1.0 / rg;
    const double x0 = (gcc * vsrc - ih) / gsum;   // the grid leak's top, relative to ref, with no grid current
    const double rpar = 1.0 / gsum, rt = rpar + rs;
    const double u0 = x0 + ref - vk;
    double ig = 0.0;
    if (u0 > 0.0 && kgc > 0.0)
    {
        const double imax = u0 / rt;
        for (int it = 0; it < 6; ++it)
        {
            const double u = juce::jmax (0.0, u0 - rt * ig);
            const double su = std::sqrt (u);
            const double h = ig - kgc * u * su;
            const double dh = 1.0 + 1.5 * kgc * rt * su;
            ig = juce::jlimit (0.0, imax, ig - h / dh);
        }
    }
    const double x = x0 - rpar * ig;
    const double vcNew = vsrc - x;
    ic = gcc * vcNew - ih;
    vc = vcNew;
    return ref + x - rs * ig;
}

/** A triode stage: plate load to its B+, cathode resistor with its bypass cap, the grid at `vg`.
    Newton's method on the plate current, from the last sample's. Returns the plate's voltage. */
double TubeAmpBlock::triodeSolve (Stage& s, double vg, double vb) const noexcept
{
    const double ihk = s.gk * s.vk + s.ick;        // the bypass cap's history
    const double cA = 1.0 / (1.0 / s.rk + s.gk), cB = ihk * cA;   // vk = cA * ip + cB
    const double rp = s.kind == AmpElement::Follower ? 0.0 : s.rp;
    double ip = s.ip;
    for (int it = 0; it < 4; ++it)
    {
        const double vk = cA * ip + cB;
        double gpk, ggk;
        const double i = triTab->at (vb - ip * rp - vk, vg - vk, gpk, ggk);
        const double f = ip - i;
        const double df = 1.0 + gpk * (rp + cA) + ggk * cA;
        const double next = juce::jmax (0.0, ip - f / df);
        const bool done = std::abs (next - ip) < 1.0e-13;
        ip = next;
        if (done) break;
    }
    s.ip = ip;
    const double vk = cA * ip + cB;
    s.ick = s.gk * vk - ihk;
    s.vk = vk;
    return vb - ip * rp;
}

//==============================================================================
double TubeAmpBlock::tick (double vin) noexcept
{
    gainS = gainT + smoothA * (gainS - gainT);
    masterS = masterT + smoothA * (masterS - masterT);

    // the mains, full-wave rectified, into the first filter cap
    {
        const double c0 = mainsC * mainsRc - mainsS * mainsRs, s0 = mainsS * mainsRc + mainsC * mainsRs;
        const double norm = 1.5 - 0.5 * (c0 * c0 + s0 * s0);
        mainsC = c0 * norm; mainsS = s0 * norm;
    }
    // Hum at 0: a clean DC supply (with the same sag); turned up, the rectified mains and its ripple
    const double vsrc = bNoLoad * (rippleMix * std::abs (mainsS) + (1.0 - rippleMix)) - rectDrop;
    const double iRect = juce::jmax (0.0, (vsrc - b1) / (rRect * (3.0 - 2.0 * rippleMix)));

    // the preamp
    lowCutZ = vin + lowCutA * (lowCutZ - vin);
    double x = vin - lowCutZ;
    double ipSum = 0.0;
    double prevVpAbs = 0.0;
    if (section == PowerAmpOnly) x *= 250.0;   // straight into the phase inverter (a preamp's level)
    else for (auto& s : st)
    {
        switch (s.kind)
        {
            case AmpElement::Triode:
            {
                // each stage's supply, behind its decoupling filters: steady (real amps filter the
                // preamp's B+ so hard that the power amp's sag can't reach it, or they motorboat)
                const double vb = s.vbF;
                const double vg = gridSolve (s.vc, s.ic, s.gcc, s.rg, s.rs, s.kgc, x, 0.0, s.vk);
                const double vp = triodeSolve (s, vg, vb);
                ipSum += s.ip;
                prevVpAbs = vp;
                x = vp - s.vpQ;
                if (s.lpA > 0.0) x = s.lpZ = x + s.lpA * (s.lpZ - x);
                break;
            }
            case AmpElement::Follower:
            {
                // each stage's supply, behind its decoupling filters: steady (real amps filter the
                // preamp's B+ so hard that the power amp's sag can't reach it, or they motorboat)
                const double vb = s.vbF;
                // DC coupled: the grid is the last plate, less what grid current drops across its load
                double vg = prevVpAbs;
                const double u0 = vg - s.vk;
                if (u0 > 0.0 && s.kgc > 0.0)
                {
                    double ig = 0.0;
                    for (int it = 0; it < 5; ++it)
                    {
                        const double u = juce::jmax (0.0, u0 - s.rs * ig), su = std::sqrt (u);
                        ig = juce::jlimit (0.0, u0 / s.rs, ig - (ig - s.kgc * u * su) / (1.0 + 1.5 * s.kgc * s.rs * su));
                    }
                    vg -= s.rs * ig;
                }
                triodeSolve (s, vg, vb);
                ipSum += s.ip;
                x = s.vk - s.vkQ;
                break;
            }
            case AmpElement::GainPot:
            {
                if (s.fixedNet && s.brA <= 0.0) x *= s.rLow / (s.rUp + s.rLow);
                else if (s.brA > 0.0)
                {
                    // the wiper between the top part (bridged by the cap) and the bottom part: a shelf
                    // from the pot's setting up to full level, starting where the cap meets the top part
                    const double rUp = s.fixedNet ? s.rUp : juce::jmax (10.0, (1.0 - gainS) * 1e6);
                    const double rLow = s.fixedNet ? s.rLow : juce::jmax (10.0, gainS * 1e6);
                    const double a = rLow / (rUp + rLow);
                    const double K = 2.0 * fs, tz = s.brA * rUp, tp = s.brA * rUp * rLow / (rUp + rLow);
                    const double d0 = 1.0 / (1.0 + tp * K);
                    const double y = a * (1.0 + tz * K) * d0 * x + s.brZ;
                    s.brZ = a * (1.0 - tz * K) * d0 * x - (1.0 - tp * K) * d0 * y;
                    x = y;
                }
                else x *= gainS;
                break;
            }
            case AmpElement::Divider: x *= s.ratio; break;
            case AmpElement::Stack: x = stack.process ((float) x); break;
        }
    }
    ipPre = ipSum;
    if (hiCutOn) x = hiCutZ = x + hiCutA * (hiCutZ - x);
    x *= masterS;
    if (section == PreampOnly)
    {
        // the preamp alone (an FX send): what it gives, without the power amp's load
        piDcZ = x + piDcA * (piDcZ - x);
        return (x - piDcZ) * preOutScale;
    }
    piDcZ = x + piDcA * (piDcZ - x);   // the coupling cap into the phase inverter
    x -= piDcZ;

    // no feedback (Vox-style): Presence is the "cut" control, Depth a gentle bass lift
    if (beta < 1.0e-4)
    {
        cutZ = x + presA * (cutZ - x);
        x = cutZ + (0.25 + 0.75 * presAmt) * (x - cutZ);
        bassZ = x + depthA * (bassZ - x);
        x += depthAmt * bassZ;
    }

    // the phase inverter: the input against the feedback from the speaker
    double fb = 0.0;
    if (beta > 0.0)
    {
        const double vo = otHiZ;                            // the speaker's volts (last sample)
        presZ = vo + presA * (presZ - vo);                  // their low part
        depthZ = vo + depthA * (depthZ - vo);
        fb = beta * (vo - presAmt * (vo - presZ) - depthAmt * depthZ);
    }
    const double u = x - fb;
    const double sw = circ.piSwing;
    piLpZ = u + piLpA * (piLpZ - u);                       // Miller and the PI's plates: its top end
    const double half = sw * fastTanhD (circ.piGain * piLpZ / sw + 0.04);
    const double half0 = sw * std::tanh (0.04);
    const double drvA = half - half0, drvB = -(half - half0) * 0.97;

    // the power tubes' grids
    const double vgA = gridSolve (pgA.vc, pgA.ic, pgGcc, circ.pgRg, circ.pgRs, pgKgc, drvA, vbias, vkP);
    const double vgB = gridSolve (pgB.vc, pgB.ic, pgGcc, circ.pgRg, circ.pgRs, pgKgc, drvB, vbias, vkP);
    const double vg2 = b2 - vkP;
    const double coreA = coreTab->at (vgA - vkP, vg2) * (1.0 + imbalance);
    const double coreB = coreTab->at (vgB - vkP, vg2);
    const double kvb = pwr->kvb;

    // the speaker as seen from the secondary: vs = zd * isec + vh
    const double hLrNow = iL + glr * vRes;        // the resonance's inductor
    const double hCNow = gcr * vRes + hC;         // and its cap (hC holds the cap's current)
    const double hLeNow = iLe + gle * vLe;        // the voice coil's inductor
    const double zd = re + 1.0 / gleSum + 1.0 / gp;
    const double vh = -hLeNow / gleSum + (hCNow - hLrNow) / gp;

    // the secondary voltage: both plates, the transformer's magnetising current, the load. F(v) only
    // rises, but steeply until a plate bottoms out and then flatly: Newton's method, kept inside a
    // bracket that bisection narrows whenever a step would leave it
    double iaN = 0, ibN = 0, isec = 0;
    auto eval = [&] (double v, double& dF) noexcept
    {
        const double va = b1 - nHalf * v - vkP, vb = b1 + nHalf * v - vkP;
        const double ka = va > 0.0 ? atanPos (va / kvb) : 0.0, kb = vb > 0.0 ? atanPos (vb / kvb) : 0.0;
        const double ga = va > 0.0 ? coreA * kvb / (kvb * kvb + va * va) : 0.0, gb = vb > 0.0 ? coreB * kvb / (kvb * kvb + vb * vb) : 0.0;
        iaN = coreA * ka; ibN = coreB * kb;
        const double fl = flux + 0.5 * T * (vsPrev + v);
        const double r = fl / fluxSat, r2 = r * r;
        const double im = fl / lm * (1.0 + r2 * r2);
        isec = nHalf * tps * (iaN - ibN) - im;
        dF = 1.0 + zd * (nHalf * nHalf * tps * (ga + gb) + (1.0 + 5.0 * r2 * r2) / lm * 0.5 * T);
        return v - zd * isec - vh;
    };
    const double span = (b1 + 50.0) / nHalf + 10.0;
    double lo = -span, hi = span, v = juce::jlimit (lo, hi, vs);
    for (int it = 0; it < 24; ++it)
    {
        double dF;
        const double F = eval (v, dF);
        if (F < 0.0) lo = v; else hi = v;
        double next = v - F / dF;
        if (! (next > lo && next < hi)) next = 0.5 * (lo + hi);
        const bool done = std::abs (next - v) < 1.0e-3;
        v = next;
        if (done || hi - lo < 1.0e-3) break;
    }
    { double dF; eval (v, dF); }   // the currents at the answer
    vs = juce::jlimit (-4.0 * vRated, 4.0 * vRated, v);
    flux = (flux + 0.5 * T * (vsPrev + vs)) * (1.0 - 2.0e-6);
    vsPrev = vs;
    // the speaker's state
    {
        const double i = isec;
        vLe = (i - hLeNow) / gleSum;
        iLe = gle * vLe + hLeNow;
        vRes = (i + hCNow - hLrNow) / gp;
        const double iC = gcr * vRes - hCNow;
        hC = iC;
        iL = glr * vRes + hLrNow;
    }

    // what the supply gives: plates and screens from the first caps, the preamp through its droppers
    const double ka = atanPos (juce::jmax (0.0, b1 - nHalf * vs - vkP) / kvb), kb = atanPos (juce::jmax (0.0, b1 + nHalf * vs - vkP) / kvb);
    const double scrA = scrTab->at (vgA - vkP, vg2) + 0.5 * coreA * (halfPi - ka);
    const double scrB = scrTab->at (vgB - vkP, vg2) + 0.5 * coreB * (halfPi - kb);
    const double iPlates = tps * (iaN + ibN), iScreens = tps * (scrA + scrB);
    const double iScr = (b1 - b2) / rScr, iPre = (b2 - b3) / rPre;
    b1 += T / c1 * (iRect - iPlates - iScr);
    b2 += T / c2 * (iScr - iScreens - iPre);
    b3 += T / c3 * (iPre - ipPre);
    b1 = juce::jmax (1.0, b1); b2 = juce::jmax (1.0, b2); b3 = juce::jmax (1.0, b3);
    b1Slow += 0.0005 * (b1 - b1Slow);

    // a cathode-biased power amp: the shared cathode follows the tubes' total current
    if (rkP > 0.0)
    {
        const double itot = iPlates + iScreens;
        const double ihk = gkP * vkP + ickP;
        const double vk = (itot + ihk) / (1.0 / rkP + gkP);
        ickP = gkP * vk - ihk;
        vkP = vk;
    }

    // the transformer's top end, the output
    otHiZ = vs + otHiA * (otHiZ - vs);
    return otHiZ * outScale;
}

juce::String TubeAmpBlock::debugState() const
{
    juce::String r;
    r << "b1 " << b1 << " b2 " << b2 << " b3 " << b3 << " vbias " << vbias << " vkP " << vkP << " vs " << vs << " flux " << flux << " |";
    for (auto& s : st)
        if (s.kind == AmpElement::Triode || s.kind == AmpElement::Follower)
            r << " [ip " << s.ip * 1000.0 << " vk " << s.vk << " vc " << s.vc << " vpQ " << s.vpQ << "]";
    r << " pgA " << pgA.vc << " pgB " << pgB.vc;
    return r;
}

//==============================================================================
void TubeAmpBlock::processImpl (juce::AudioBuffer<float>& b, int n) noexcept
{
    bool changed = false;
    for (int p = 0; p < numTubeParams; ++p)
        if (p != pPage && p != pLearned && last[(size_t) p] != get (p)) { last[(size_t) p] = get (p); changed = true; }
    if (watchReset) { watchReset = false; changed = true; dcWatch.invalidate(); }
    if (changed) design();

    auto* l = b.getWritePointer (0);
    auto* r = b.getNumChannels() > 1 ? b.getWritePointer (1) : nullptr;
    auto* m = monoBuf.getWritePointer (0);

    // Match input: a new amp (or sections) learns how much to lift it to the input's loudness while
    // you play (a couple of seconds), then holds it. Only ever lifts: a louder amp stays louder.
    const bool matchOn = get (pMatchIn) > 0.5f;
    const std::array<int, 4> key { getChoice (pPreamp), getChoice (pPowerAmp), getChoice (pSection), matchOn ? 1 : 0 };
    if (matchOn && (key != learnKey))
    {
        if (learnKey[0] >= 0 || get (pLearned) <= 0.0f) { learning = true; accIn = accOut = 0; accSamples = 0; }
        learnKey = key;
    }
    double ein = 0;
    if (learning)
        for (int i = 0; i < n; ++i) { const double x = r != nullptr ? 0.5 * (l[i] + r[i]) : l[i]; ein += x * x; }
    for (int i = 0; i < n; ++i)
    {
        double x = r != nullptr ? 0.5 * (l[i] + r[i]) : l[i];
        // the input's dynamics: a gate, then a compressor
        const double ax = std::abs (x);
        if (gateThr > 0.0)
        {
            gateEnv = ax > gateEnv ? ax : gateEnv * gateA;
            const double target = gateEnv > gateThr ? 1.0 : 0.0;
            gateGain += (target - gateGain) * (target > gateGain ? 0.05 : 0.002);
            x *= gateGain;
        }
        if (compRatio > 1.01)
        {
            compEnv = ax > compEnv ? ax + compAtt * (compEnv - ax) : ax + compRel * (compEnv - ax);
            const double envDb = 20.0 * std::log10 (compEnv + 1.0e-9), thr = -32.0;
            const double gr = envDb > thr ? (envDb - thr) * (1.0 - 1.0 / compRatio) : 0.0;
            x *= std::pow (10.0, (10.0 * (1.0 - 1.0 / compRatio) - gr) / 20.0);
        }
        m[i] = (float) (x * inScale);
    }

    float* ptrs[1] = { m };
    juce::dsp::AudioBlock<float> blk (ptrs, 1, (size_t) n);
    auto up = os->processSamplesUp (blk);
    auto* d = up.getChannelPointer (0);
    const int N = (int) up.getNumSamples();
    for (int i = 0; i < N; ++i)
    {
        double y = tick (d[i]);
        if (! std::isfinite (y)) { operatingPoint(); y = 0.0; }
        d[i] = (float) y;
    }
    os->processSamplesDown (blk);

    for (int i = 0; i < n; ++i)
    {
        double y = m[i];
        dcZ = y + dcA * (dcZ - y);
        y -= dcZ;
        if (voiceOn) y = voHigh.run (voMid.run (voLow.run (y)));
        if (eqOn) y = eqHigh.run (eqHiMid.run (eqLoMid.run (eqLow.run (y))));
        if (fade < 8192) y *= (double) fade++ / 8192.0;
        m[i] = (float) y;
    }
    if (learning)
    {
        double eout = 0;
        for (int i = 0; i < n; ++i) eout += (double) m[i] * m[i];
        if (ein / n > 4.0e-6)   // only while something's being played
        {
            accIn += ein; accOut += eout; accSamples += n;
            if (accSamples > (int) (baseRate * 0.15) && accOut > 1.0e-12)
                set (pLearned, (float) juce::jlimit (0.0, 30.0, 10.0 * std::log10 (accIn / accOut)));
            if (accSamples >= (int) (baseRate * 2.0)) learning = false;
        }
    }
    const double target = matchOn ? std::pow (10.0, get (pLearned) / 20.0) : 1.0;
    const double step = (target - makeup) / n;
    for (int i = 0; i < n; ++i)
    {
        makeup += step;
        const float out = (float) (juce::jlimit (-4.0, 4.0, (double) m[i] * makeup) * levelG);
        l[i] = out;
        if (r != nullptr) r[i] = out;
    }
}

} // namespace rig
