#pragma once

#include "Amp.h"

namespace rig
{
//==============================================================================
/** Valve curves after Norman Koren's equations. Triodes: plate current from plate and grid voltage.
    Pentodes: from both grids, times the plate's knee (atan). Volts in, amps out. */
struct TubeCurve
{
    juce::String name;
    double mu = 100, ex = 1.4, kg1 = 1060, kg2 = 4200, kp = 600, kvb = 300;
    double pmax = 1.0;   // plate dissipation (W): power tubes, for biasing
    double kgc = 2e-4;   // grid current: amps per volt^1.5 of positive grid

    double triode (double vpk, double vgk) const noexcept;
    double pentodeCore (double vg1k, double vg2k) const noexcept;   // before the plate's knee
    double screen (double vg1k, double vg2k) const noexcept;
};

/** A smooth function of two variables, tabulated: bilinear lookup with its slopes. */
struct Table2D
{
    double x0 = 0, y0 = 0, sx = 1, sy = 1;
    int nx = 2, ny = 2;
    std::vector<double> v;   // double: a first stage's tiny currents, amplified 100 dB, mustn't hiss
    void build (int nx, float x0, float x1, int ny, float y0, float y1, const std::function<double (double, double)>& f);
    inline double at (double x, double y, double& dx, double& dy) const noexcept
    {
        const double fx = juce::jlimit (0.0, (double) (nx - 1) - 1.0e-6, (x - x0) * sx);
        const double fy = juce::jlimit (0.0, (double) (ny - 1) - 1.0e-6, (y - y0) * sy);
        const int ix = (int) fx, iy = (int) fy;
        const double tx = fx - (double) ix, ty = fy - (double) iy;
        const double* r0 = v.data() + (size_t) iy * (size_t) nx + (size_t) ix;
        const double* r1 = r0 + nx;
        const double a = r0[0], b = r0[1], c = r1[0], d = r1[1];
        const double top = a + (b - a) * tx, bot = c + (d - c) * tx;
        dx = ((b - a) + ((d - c) - (b - a)) * ty) * sx;
        dy = (bot - top) * sy;
        return top + (bot - top) * ty;
    }
    inline double at (double x, double y) const noexcept { double a, b; return at (x, y, a, b); }
};

//==============================================================================
/** One part of a preamp, in signal order. */
struct AmpElement
{
    enum Kind { Triode, Follower, GainPot, Divider, Stack };
    Kind kind = Triode;
    // a triode: plate load, cathode resistor and bypass cap, the grid's coupling cap, grid leak and
    // source impedance (stopper plus whatever drives it), its share of the preamp B+, Miller roll-off
    double rp = 100e3, rk = 1.5e3, ck = 22e-6, cc = 22e-9, rg = 1e6, rs = 40e3, bFrac = 0.8, lpHz = 0;
    double ratio = 1.0;      // a divider (mixing resistors)
    double brightC = 0.0;    // a gain pot's bright cap (F)
    // a fixed network instead of the gain pot: a series resistor (bridged by brightC) into a load
    bool fixedNet = false;
    double rSeries = 470e3, rLoad = 1e6;
};

/** A whole amp, part by part. */
struct TubeCircuit
{
    std::vector<AmpElement> pre;
    StackParts stack;
    double fixedMid = -1;                     // >= 0: the stack's mid is a fixed resistor
    int preTube = 0, powerTube = 0, rect = 0; // indexes into the lists below
    double piGain = 27, piSwing = 50;         // the long-tailed pair: gain per side, its swing (V)
    double pgCc = 22e-9, pgRg = 220e3, pgRs = 45e3;
    int tubes = 4;
    double raa = 1700;                        // plate-to-plate load
    bool cathodeBias = false;
    double biasPct = 70;                      // idle dissipation, % of the tube's rating
    double nfb = 0.05;                        // the share of speaker volts fed back
    double presHz = 4000, depthHz = 100;
    double bNoLoad = 470, c1 = 50e-6, rScreen = 1000, c2 = 50e-6, rPre = 10e3, c3 = 22e-6;
    double otLow = 30, otHigh = 14000;
    double spkRes = 85, spkResOhm = 40, spkLe = 0.45e-3;
    double watts = 100;
    double trimDb = 0;                        // level match between models
    double preOutDb = 0;                      // the preamp heard alone: its level
    double gridK = 1.0;                       // grid current, against the valve's own (fitted)
    double taperK = 4.6;                      // the gain and master pots' log taper (4.6: 10% at half way)
    double inputDb = 0;                       // the input's sensitivity (fitted to captures of the real amp)
    // what the parts above don't account for, fitted to captures: a gentle linear voicing after the speaker
    double voiceLowDb = 0, voiceMidHz = 800, voiceMidDb = 0, voiceMidQ = 0.7, voiceHighDb = 0;
};

struct TubeAmpModel
{
    juce::String name, aka, section;
    TubeCircuit c;
    std::vector<std::pair<juce::String, float>> stock;   // where its controls start (by id)
    bool preampOnly = false;   // fitted to a preamp alone: its power section is another amp's
    int powerOf = -1;          // (which one)
};

//==============================================================================
/** The Tube Amp: an amp built part by part and solved as a circuit every sample. Each preamp triode
    is a real stage (plate load, cathode resistor and bypass cap, grid current through the source
    impedance charging the coupling cap - real blocking), cathode followers, the actual tone stack,
    a long-tailed-pair phase inverter, push-pull pentodes (fixed or cathode biased) on an output
    transformer that saturates, driving a speaker's impedance (resonance and voice coil) with
    negative feedback shaped by Presence and Depth, and a power supply whose rectifier and caps sag
    under every stage's real current draw. Pages like a modeller's. Mono, 4x oversampled. */
class TubeAmpBlock : public Block
{
public:
    TubeAmpBlock();
    juce::String getName() const override { return "Tube Amp"; }
    juce::String getDetail() const override;
    Visual getVisual() const override { return Visual::Response; }
    float responseDb (double hz) const override;
    std::vector<int> panelOrder() const override;
    std::vector<int> cardParams() const override { return { pGain, pBass, pMid, pTreble }; }
    juce::StringArray getChoiceAliases (int i) const override;
    std::vector<std::pair<int, juce::String>> getChoiceSections (int i) const override;
    juce::String formatValue (int i, float v) const override;
    using Block::formatValue;
    void onChoiceChanged (int param) override;
    int getLatency() const noexcept override;

    enum Params
    {
        pModel = 0, pPage,
        pGain, pBass, pMid, pTreble, pPresence, pDepth, pMaster, pLevel, pBright,
        pPreTube, pInTrim, pBoost, pCathode, pBrightCap, pPreBias, pBlocking, pLowCut, pHiCut,
        pPowerTube, pMatch, pBias, pNfb, pPresFreq, pDepthFreq,
        pRect, pSag, pBplus, pRecovery, pHum,
        pSpkRes, pSpkResAmt, pSpkHf, pXDrive, pXLow, pXHigh,
        pEqLow, pEqLoMid, pEqHiMid, pEqHigh,
        pComp, pGate,
        // v0.24: the preamp and the power amp are separate sections
        pPreamp, pPowerAmp, pSection,
        // v0.25: match the input's loudness (learnt as you play, then held)
        pMatchIn, pLearned,
        numTubeParams
    };
    enum Section { FullAmp = 0, PreampOnly, PowerAmpOnly };
    enum Page { Basic = 0, Preamp, Power, Supply, Speaker, Eq, Dynamics, numPages };
    static juce::StringArray pageNames();
    /** The parameters on a page, in panel order. */
    std::vector<int> pageParams (int page) const;

    static const std::vector<TubeAmpModel>& models();
    static const std::vector<TubeCurve>& preampTubes();
    static const std::vector<TubeCurve>& powerTubes();
    const TubeAmpModel& model() const;
    /** The model whose preamp / power amp is in use. */
    const TubeAmpModel& preampModel() const;
    const TubeAmpModel& powerModel() const;
    /** The power section a preamp-only model plays into when picked as a whole amp. */
    static int defaultPowerFor (int model);
    /** The fitter (and tests): play a circuit of its own instead of the model's (keeping its tube and rectifier picks). */
    void setCircuit (const TubeCircuit& c) { custom = c; watchReset = true; partsFrom (c); }
    TubeCircuit currentCircuit() const noexcept { return circuit(); }

    /** Measurement hooks (tests): the plate supply now, the first stage's idle plate current (mA). */
    float supplyVolts() const noexcept { return (float) b1; }
    float firstStageIdleMa() const noexcept { return st.empty() ? 0.0f : (float) st[0].ipQ * 1000.0f; }

    juce::String debugState() const;

protected:
    void prepareImpl (double, int) override;
    void processImpl (juce::AudioBuffer<float>&, int) noexcept override;

private:
    struct Stage
    {
        AmpElement::Kind kind = AmpElement::Triode;
        double rp = 100e3, rk = 1.5e3, gk = 0, rs = 40e3, rg = 1e6, gcc = 0, bFrac = 0.8, ratio = 1;
        double kgc = 2e-4;
        // its own decoupling filter off the preamp supply (the first stages the most filtered)
        double vbF = 0, vbF2 = 0, decA = 0;
        // the grid network: coupling cap voltage and current
        double vc = 0, ic = 0;
        // the triode: plate current, cathode (voltage, cap current), the operating point
        double ip = 0, vk = 0, ick = 0, ipQ = 0, vpQ = 0, vkQ = 0, srcDc = 0;
        // Miller roll-off, the gain pot's bright cap
        double lpA = 0, lpZ = 0, brA = 0, brZ = 0;
        bool fixedNet = false;
        double rUp = 0, rLow = 0;
    };
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        inline double run (double x) noexcept { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void peak (double fs, double hz, double q, double db) noexcept;
        void shelf (double fs, double hz, double db, bool high) noexcept;
        void reset() noexcept { z1 = z2 = 0; }
    };
    struct Grid { double vc = 0, ic = 0; };

    /** The pages' settings that come from the circuit (valves, bias, feedback, speaker...). */
    void partsFrom (const TubeCircuit&);
    void preampPartsFrom (const TubeCircuit&);
    void powerPartsFrom (const TubeCircuit&);
    int section = FullAmp;
    double preOutScale = 1.0 / 40.0;
    void design() noexcept;
    void operatingPoint() noexcept;
    void biasPoint() noexcept;
    double tick (double vin) noexcept;
    double gridSolve (double& vc, double& ic, double gcc, double rg, double rs, double kgc, double vs, double ref, double vk) const noexcept;
    double triodeSolve (Stage& s, double vg, double vb) const noexcept;
    TubeCircuit circuit() const noexcept;

    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    juce::AudioBuffer<float> monoBuf;
    double baseRate = 48000.0, fs = 192000.0, T = 1.0 / 192000.0;
    TubeCircuit circ;
    const TubeCurve* pre = nullptr;
    const TubeCurve* pwr = nullptr;
    const Table2D* triTab = nullptr;
    const Table2D* coreTab = nullptr;
    const Table2D* scrTab = nullptr;
    std::vector<Stage> st;
    ToneStack stack;
    // controls, resolved (and smoothed where they move the level)
    double gainT = 1, gainS = 1, masterT = 1, masterS = 1, smoothA = 0;
    double inScale = 1, outScale = 1, levelG = 1;
    double lowCutA = 0, lowCutZ = 0, hiCutA = 0, hiCutZ = 0;
    bool hiCutOn = false;
    // phase inverter and power stage
    Grid pgA, pgB;
    double biasVk = 0, piDcA = 0, piDcZ = 0, pgGcc = 0, pgKgc = 6e-4, vbias = -35, rkP = 0, gkP = 0, vkP = 0, ickP = 0, iTotPrev = 0;
    double imbalance = 0;
    int tps = 2;
    double nHalf = 7, beta = 0.05, presAmt = 0, depthAmt = 0, presA = 0, presZ = 0, depthA = 0, depthZ = 0;
    double cutZ = 0, bassZ = 0;
    // transformer and speaker
    double flux = 0, lm = 0.04, fluxSat = 0.2, vs = 0, vsPrev = 0, otHiA = 0, otHiZ = 0;
    double re = 6.0, gle = 0, gleSum = 1, iLe = 0, vLe = 0, gp = 1, gcr = 0, glr = 0, iL = 0, hC = 0, vRes = 0, piLpA = 0, piLpZ = 0;
    double vRated = 40;
    // supply
    double b1 = 470, b2 = 460, b3 = 400, bNoLoad = 470, rRect = 45, c1 = 50e-6, rScr = 1000, c2 = 50e-6, rPre = 10e3, c3 = 22e-6;
    double rippleMix = 0, rectDrop = 0, mainsC = 1, mainsS = 0, mainsRc = 1, mainsRs = 0, b1Slow = 470, humAmt = 0;
    double ipPre = 0;
    // output
    Biquad eqLow, eqLoMid, eqHiMid, eqHigh;
    bool eqOn = false;
    double dcA = 0, dcZ = 0;
    // dynamics (at the base rate, before the preamp)
    double compEnv = 0, compRatio = 1, compAtt = 0, compRel = 0, gateEnv = 0, gateThr = 0, gateGain = 1, gateA = 0;
    int fade = 0;
    // Match input
    double accIn = 0, accOut = 0, makeup = 1.0;
    int accSamples = 0;
    bool learning = false;
    std::array<int, 4> learnKey { -1, -1, -1, -1 };
    std::array<float, numTubeParams> last {};
    std::optional<TubeCircuit> custom;
    bool watchReset = false;
    Biquad voLow, voMid, voHigh;
    bool voiceOn = false;
    ChangeWatch dcWatch;
};

} // namespace rig
