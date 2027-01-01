#pragma once

#include "FxDisplay.h"
#include "Icons.h"

namespace rig
{
class Engine;
class TrimMeter;
class RangeStrip;
class HoldSwitch;

/** One effect, laid out the same way everywhere (Rigsmith's inspector, a Tracksmith insert, Synsmith's rack),
    like a module in a pedal rack: a header (its light - click for on / off - name and kind, PRESET and MODEL,
    dice, lock, fold), an IN / OUT strip down the left (meters you drag to trim, AUTO gain), the live display, and
    one deck of controls under it: the pedal's own knobs, the big Mix, then the rest (knobs, switches, toggles). */
class EffectPanel : public juce::Component,
                    private juce::Timer
{
public:
    struct Host
    {
        Engine* engine = nullptr;                    // your presets, the modulation menu (optional)
        std::function<bool()> isOn;                  // default: not bypassed
        std::function<void (bool)> setOn;
        std::function<void()> roll;                  // the dice (default: the block's own randomise, pitch kept)
        std::function<bool()> isLocked;              // default: the block's lock
        std::function<void (bool)> setLocked;
        std::function<void()> beginEdit;             // an undo step starts
        std::function<void()> edited;                // something changed (dirty, repaint elsewhere)
        std::function<void (int param, juce::Component*)> paramMenu;   // right-click a control (MIDI learn, modulate)
        std::function<void()> onRemove;              // shows a close button when set
        juce::String dragDescription;                // set: drag the title bar to reorder (a DragAndDropContainer above)
        std::function<void()> relayout;              // its height changed (folded / unfolded): lay the panels out again
        const void* notThis = nullptr;               // its own instrument or track, which a Ghost is not offered (default: the engine's)
        std::function<void()> panelMenu;             // right-click the panel (outside its controls): replace, move, bypass...
    };

    EffectPanel (Block&, Host, std::unique_ptr<FxDisplay> display = nullptr);
    ~EffectPanel() override;

    Block& getBlock() noexcept { return block; }
    static int preferredHeight() noexcept { return 384; }
    /** Its height now, at this width: folded, just the header, a strip of meters and the controls. */
    int heightFor (int width) const;
    /** The deck of controls' height at this width (its lines wrap as they need). */
    int deckHeightFor (int width) const;
    bool isFolded() const noexcept { return compact; }
    void setFolded (bool);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

    /** Values changed from elsewhere (an undo, a scene): redraw them. */
    void refresh();

    class Fader;
    class XYPad;

private:
    void timerCallback() override;
    void build();
    void buildPresets();
    void layoutBody (juce::Rectangle<int>);
    juce::String signature() const;
    void begin();
    void done();
    bool on() const;
    juce::String displayTitle() const;
    juce::String controlsTitle() const;

    Block& block;
    Host host;
    juce::Colour colour;
    std::unique_ptr<FxDisplay> display;
    std::unique_ptr<TrimMeter> inMeter, outMeter;
    std::unique_ptr<RangeStrip> range;         // what part of the sound it works on, under the display
    bool hasRange() const;
    std::unique_ptr<HoldSwitch> holdSwitch;    // Hold: the thing to press
    juce::ComboBox* tracks = nullptr;          // Ghost: who it hears (one of the switches)
    std::vector<juce::String> trackRefs; juce::String tracksFor; void fillTracks();

    juce::Rectangle<int> titleBar, toolBar, leftArea, rightArea, powerR, tagR, gripR,
                         stripR, autoR, deckR, mixZone, toggleBox, presetLabelR, modelLabelR;
    bool compact = false;   // collapsed: the display folded away, just the controls
    IconButton diceBtn { Icon::Dice, "Roll this effect's settings (tuning stays)" },
               lockBtn { Icon::Unlock, "Lock: the dice leave it alone" },
               closeBtn { Icon::Close, "Remove this effect" },
               collapseBtn { Icon::Caret, "Fold the display away (just the controls) / back" };
    juce::ComboBox presets, model;
    int modelParam = -1;
    std::vector<int> factoryIds;
    juce::Array<juce::File> userFiles;

    juce::OwnedArray<Fader> faders;
    std::unique_ptr<XYPad> pad;
    juce::OwnedArray<juce::Component> switches;   // choice buttons, combos and toggles
    std::unique_ptr<juce::Component> pageTabs;    // a block with pages: its tabs
    juce::OwnedArray<juce::Label> switchLabels;
    juce::String built;
    bool syncing = false;
};

/** The default dice: the block's randomise with anything pitch-like (semitones, intervals, keys) put back. */
void rollKeepingPitch (Block&, juce::Random&, float amount = 1.0f);

} // namespace rig
