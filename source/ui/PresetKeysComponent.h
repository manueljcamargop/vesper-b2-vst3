#pragma once

#include "../presets/Presets.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace vesper::ui
{

// Authentic Hammond B-2 reverse-color 12 preset keys (C Cancel, C#..A Presets, A#/B Drawbar Banks)
class PresetKeysComponent : public juce::Component
{
public:
    PresetKeysComponent (juce::RangedAudioParameter& presetParam,
                         bool isUpperManual);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    struct KeyRect
    {
        int index = 0; // 0..11
        bool isSharp = false;
        juce::Rectangle<float> rect;
    };

    void computeKeyRects (std::array<KeyRect, 12>& out) const;

    juce::ParameterAttachment attachment;
    bool upper;
    int selectedKey = 11;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetKeysComponent)
};

} // namespace vesper::ui
