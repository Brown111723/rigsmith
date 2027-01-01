#pragma once

#include "Engine/Engine.h"
#include "Engine/Kin.h"
#include "Engine/RigMatch.h"

class RigsmithProcessor : public juce::AudioProcessor,
                          public rig::kin::Member,
                          private juce::AudioProcessorParameter::Listener
{
public:
    /** keysmith: the same rig as an instrument (Synsmith) - MIDI in, Synth and Sampler blocks in front. */
    explicit RigsmithProcessor (bool keysmith = false);
    ~RigsmithProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    /** What a processor made of this one keeps beside the rig. */
    virtual void saveMore (juce::ValueTree&) {} virtual void loadMore (const juce::ValueTree&) {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return engine.isKeys() ? "Synsmith" : "Rigsmith"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return engine.presetName; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    double getCpuLoad() const { return loadMeasurer.getLoadAsProportion(); }
    bool isStandalone() const noexcept { return wrapperType == wrapperType_Standalone; }

    rig::Engine engine;

    /** The track's name, when the host says, and the rig that is on it. */
    juce::String kinName() const override { return (getTrack().isNotEmpty() ? getTrack() : "Rigsmith " + juce::String (kinId)) + ": " + engine.presetName; }
    /** The tone as something the others can match (RigMatch.h): cut from the last few seconds played. */
    juce::ValueTree kinSound() override;
    void updateTrackProperties (const TrackProperties& t) override { setTrack (t.name.value_or (juce::String())); }
    /** What the Match button matches: "" nothing yet, "open:<id>" or "kept:<name>". */
    juce::String matchTo;
    /** Match: the rig belongs with it (RigMatch.h). what: what was done. */
    bool matchWith (const juce::String& to, float amount, juce::StringArray* what = nullptr);

    juce::AudioProcessorEditor* createEditor() override;

private:
    static BusesProperties makeBuses (bool keysmith);
    void parameterValueChanged (int, float) override;
    void parameterGestureChanged (int, bool) override {}

    juce::AudioParameterChoice* sceneParam = nullptr;
    int lastHostScene = -1000;   // the audio thread's view of the Scene parameter
    // the last few seconds that were played, as they came in
    static constexpr int latelySize = 1 << 18;
    std::vector<float> lately; std::atomic<int> latelyAt { 0 }, latelyLen { 0 };
    juce::AudioProcessLoadMeasurer loadMeasurer;
    juce::AudioBuffer<float> inputCopy, spareOut;   // every input channel; a place for switched-off outputs to go
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RigsmithProcessor)
};
