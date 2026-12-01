#pragma once

#include "Theme.h"
#include "VuMeter.h"

namespace rig
{
class AnalyzerBlock;

/** The Analyzer block's display: 18 views (stereo, spectral, time and loudness), drawn from the block's
    sample ring. All the analysis happens here, at about 30 frames a second, only while it's on screen. */
class AnalyzerView : public juce::Component,
                     private juce::Timer
{
public:
    explicit AnalyzerView (AnalyzerBlock&);
    ~AnalyzerView() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;   // click: reset holds / loudness / clip counts

private:
    void timerCallback() override;
    void pull();
    void analyse (int view);
    void resetAll();

    // helpers
    juce::Rectangle<float> plot() const;
    float mixChannel (float l, float r) const;
    void fftOf (const std::vector<float>& x, int order, std::vector<float>& outDb, bool forCepstrum = false);
    float xForHz (juce::Rectangle<float>, float hz) const;
    float bandDb (const std::vector<float>& db, float lo, float hi, bool average) const;
    static juce::Colour heat (float t, juce::Colour tint);
    void scrollImage (juce::Image&, int px);
    void ensureImage (juce::Image&, juce::Rectangle<float>);

    void drawFreqGrid (juce::Graphics&, juce::Rectangle<float>, float range, bool dbAxis);
    void drawGoniometer (juce::Graphics&);
    void drawVectorscope (juce::Graphics&);
    void drawCorrelation (juce::Graphics&);
    void drawBalance (juce::Graphics&);
    void drawImageView (juce::Graphics&, const juce::Image&, const juce::String& yTop, const juce::String& yBottom, const juce::StringArray& ticks);
    void drawSpectrum (juce::Graphics&);
    void drawRta (juce::Graphics&);
    void drawWaterfall (juce::Graphics&);
    void drawWaveform (juce::Graphics&);
    void drawOscilloscope (juce::Graphics&);
    void drawLoudness (juce::Graphics&);
    void drawBars (juce::Graphics&, bool rms);
    void drawReadout (juce::Graphics&, juce::Rectangle<float>, const juce::String& label, const juce::String& value, juce::Colour);

    AnalyzerBlock& block;
    juce::Colour colour;
    int shownView = -1;
    juce::int64 readPos = -1;
    std::vector<float> newL, newR, winL, winR, monoBuf, fftBuf, window;
    std::unique_ptr<juce::dsp::FFT> fft;
    int fftOrder = 0;

    // spectra
    std::vector<float> specDb, specSmooth, specPeak, specL, specR;
    std::vector<std::vector<float>> waterfall;   // newest first, log-spaced
    std::vector<float> rtaDb, rtaPeak;
    // images (spectrogram family, persistence scopes)
    juce::Image image, scope;
    // stereo
    float corr = 0, corrMin = 1, balL = 0, balR = 0;
    std::vector<float> corrHist, balHist;
    std::vector<float> polarLevel;
    // time
    struct Col { float lo = 0, hi = 0; };
    std::vector<Col> wave;
    Col pendingCol;
    double colSamples = 0, colNeeded = 1;
    // loudness (BS.1770)
    struct Biquad { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {};
                    float run (float x, int ch) { const double y = b0 * x + z1[ch]; z1[ch] = b1 * x - a1 * y + z2[ch]; z2[ch] = b2 * x - a2 * y; return (float) y; } };
    Biquad kShelf, kHigh;
    double kSr = 0;
    double blockEnergy = 0;
    int blockCount = 0, blockLen = 4800;
    std::vector<double> blocks100;                 // mean square per 100 ms
    std::vector<float> histM, histS;               // LUFS per 100 ms
    float lufsM = -100, lufsS = -100, lufsI = -100, truePeak = 0;
    // meters
    float pkL = 0, pkR = 0, holdL = 0, holdR = 0, rmsL = 0, rmsR = 0;
    juce::uint32 holdAtL = 0, holdAtR = 0;
    int clipsL = 0, clipsR = 0;
    double rmsAccL = 0, rmsAccR = 0;
    VuMeter vuL { "VU  L" }, vuR { "VU  R" };
};

} // namespace rig
