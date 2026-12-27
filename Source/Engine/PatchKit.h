#pragma once

#include "Nodes.h"

namespace rig
{
class Engine;
/** Patches as text: knobs set by name ("cutoff" "900", "ftype" "Ladder") and chains of effects
    ("reverb:type=Hall,mix=30|punish:amount=40"), with anything misspelt reported. */
namespace patchkit
{
bool set (Block&, const juce::String& id, const juce::String& value, juce::StringArray* problems, const juce::String& where);
void effects (Chain&, Engine&, const juce::String& list, juce::StringArray* problems, const juce::String& where);
std::vector<std::pair<juce::String, juce::String>> list (const juce::String& text, const char* separator);
}
}
