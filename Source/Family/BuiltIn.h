#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ts
{
/** Base for the family's own processors (Tracksmith's inserts, Kitsmith): a name for the UI and an editor
    supplied by the GUI layer (so the engine builds headless). */
class BuiltInProcessor : public juce::AudioProcessor
{
public:
    using AudioProcessor::AudioProcessor;
    using EditorFactory = std::function<juce::AudioProcessorEditor* (juce::AudioProcessor&)>;
    static EditorFactory& editorFactory() { static EditorFactory f; return f; }
    bool hasEditor() const override { return editorFactory() != nullptr; }
    juce::AudioProcessorEditor* createEditor() override { return editorFactory() ? editorFactory() (*this) : nullptr; }

    const juce::String getName() const override { return name; }
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void releaseResources() override {}

    juce::String name;

protected:
    static BusesProperties stereoBuses()
    {
        return BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    }
};
} // namespace ts
