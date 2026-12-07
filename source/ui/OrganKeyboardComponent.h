#pragma once

#include "../PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace vesper::ui
{

// Playable 61-key waterfall manual (C2..C7) or 25-note pedalboard (C2..C4)
class OrganKeyboardComponent : public juce::Component
{
public:
    OrganKeyboardComponent (VesperB2AudioProcessor& proc, dsp::ManualId manualId);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    struct NoteBox
    {
        int midiNote = 36;
        bool isBlack = false;
        juce::Rectangle<float> rect;
    };

    void buildLayout (std::vector<NoteBox>& boxes) const;
    int findNoteAt (juce::Point<float> p) const;

    VesperB2AudioProcessor& processor;
    dsp::ManualId manual;
    int mouseHeldMidi = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OrganKeyboardComponent)
};

} // namespace vesper::ui
