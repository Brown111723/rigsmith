#pragma once

#include "Panel.h"
#include "Engine/Judge.h"

namespace ts::ui
{
/** What the big dice show: how many they have made, then the best three to choose from. Click one to have it and hear it. */
class BestOf : public juce::Component, public juce::TooltipClient, private juce::Timer
{
public:
    BestOf();
    /** Makes a contest for this amount; puts one of its entries in place; plays a little of what is there. */
    std::function<std::unique_ptr<rig::judge::Contest> (float amount)> start;
    std::function<void (const rig::judge::Entry&)> use;
    std::function<void()> hear;
    rig::judge::Job job = rig::judge::Job::Any;

    void go (float amount);
    void close();
    bool busy() const { return contest != nullptr; }
    static constexpr int W = 432, H = 118;

    /** On: the dice make many and offer three. Off: the first one that comes, as it was. Kept for every project. */
    static bool wanted();
    static void setWanted (bool);
    /** The same choice, as a menu under the dice. */
    static void menu (juce::Component& under);

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    juce::String getTooltip() override;
    /** A word or two for each: how it differs from the other two. */
    static juce::StringArray describe (const std::vector<rig::judge::Entry>&);

private:
    void timerCallback() override;
    void pick (int);
    juce::Rectangle<float> box (int i) const, tool (int k) const, shut() const;
    std::unique_ptr<rig::judge::Contest> contest;
    std::vector<rig::judge::Entry> best; juce::StringArray words;
    int now = -1, tried = 0; float amount = 0.6f; std::array<int, 3> said {};
};
} // namespace ts::ui
