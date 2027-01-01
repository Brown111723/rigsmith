#pragma once

#include "Panel.h"
#include "Engine/Kin.h"

namespace ts::ui
{
/** Match, for a whole song: one sound, and a pad, a bass, a machine and a kit that grow from it, each with its dice and its
    lock. Tracks that are missing are added when the program they are in can (Tracksmith). Synsmith and Kitsmith share it. */
class FamilyPanel : public juce::Component, public juce::TooltipClient, private juce::Timer
{
public:
    /** me: the instrument it was opened from (what the others grow from, to begin with). */
    explicit FamilyPanel (rig::kin::Member& me);
    std::function<void()> onClose, onThisSound;   // onThisSound: back to matching one
    static constexpr int W = 620, H = 470;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    juce::String getTooltip() override;

private:
    void timerCallback() override;
    void start (juce::StringArray);
    rig::kin::Member* parent() const;
    juce::Rectangle<float> tab (int) const, shut() const, source() const, box (int) const, lock (int) const, dice (int) const, slider() const, makeIt() const;
    int parentId; float distance = 0.32f; bool sliding = false; juce::StringArray todo; juce::String growing, said; int wait = 0; std::unique_ptr<rig::kin::Growing> work;
};
} // namespace ts::ui
