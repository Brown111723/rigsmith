#pragma once

#include "Layer.h"

/** What Synsmith's and Kitsmith's browsers have on their shelves for a layer: modelled objects, and envelopes for loudness
    and for the filter. And a layer as a line of text, the way both write their sounds. */
namespace rig::shelf
{
/** An envelope off the shelf. Loudness ones set the curve and punch too; filter ones how far they open it. */
struct Envelope
{
    juce::String category, name;
    float a = 1, d = 500, s = 80, r = 300;     // ms, ms, %, ms
    float curve = 0, punch = 0;
    float amount = 60;                          // filter only
    bool mine = false;
};
/** forFilter: the filter's shelf, else loudness; the user's own at the end, under "Mine". */
std::vector<Envelope> envelopes (bool forFilter);
juce::StringArray envelopeCategories (bool forFilter);
void apply (LayerBlock&, const Envelope&, bool toFilter);
Envelope read (const LayerBlock&, bool fromFilter);
/** Keeps one under a name (every project sees it). */
void keep (Envelope, bool forFilter);
void forget (const juce::String& name, bool forFilter);

/** A modelled object off the shelf: its settings as text. */
struct Object { const char* name; int kind; const char* settings; };
const std::vector<Object>& objects();
bool applyObject (LayerBlock&, const juce::String& name, juce::StringArray* problems = nullptr);
/** The shelf object nearest to what a layer is now. */
juce::String objectName (const LayerBlock&);

/** "object=War drum;tune=-12;env=Thud;punch=80" or "wave=Metal/Tam Tam Swell;pos=20": onto a layer that is at its defaults.
    Problems: anything that doesn't read. */
bool read (LayerBlock&, const juce::String& text, juce::StringArray* problems = nullptr);
inline bool read (LayerBlock& b, const char* text, juce::StringArray* problems = nullptr) { return read (b, juce::String (text), problems); }   // (or a plain text would be taken for the bool above)
/** A layer as such a line: only what isn't at its default. */
juce::String write (const LayerBlock&);
} // namespace rig::shelf
