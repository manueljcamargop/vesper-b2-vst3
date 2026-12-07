#pragma once

#include "PluginProcessor.h"
#include "ui/HammondLookAndFeel.h"
#include "ui/DrawbarComponent.h"
#include "ui/PresetKeysComponent.h"
#include "ui/VibratoControls.h"
#include "ui/OrganKeyboardComponent.h"
#include "ui/ConsoleRackComponent.h"
#include <array>
#include <memory>

namespace vesper
{

class VesperB2AudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit VesperB2AudioProcessorEditor (VesperB2AudioProcessor& p);
    ~VesperB2AudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshPresetCombo();
    void showCreditsDialog();

    VesperB2AudioProcessor& audioProcessor;
    ui::HammondLookAndFeel lookAndFeel;
    juce::Image logoImage;

    // Top Header Controls
    juce::ComboBox presetBox;
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton creditsBtn { "CREDITS" };
    juce::ComboBox midiModeBox;
    juce::Slider masterVolSlider;
    juce::Label masterVolLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> midiModeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterVolAttach;

    // Left Tone Generator & Vibrato Console
    ui::VibratoControls vibratoControls;

    // 38 Authentic Hammond B-2 Drawbars (Upper A#, Upper B, Pedal, Lower A#, Lower B)
    std::array<std::unique_ptr<ui::DrawbarControl>, dsp::kNumDrawbars> upperADrawbars;
    std::array<std::unique_ptr<ui::DrawbarControl>, dsp::kNumDrawbars> upperBDrawbars;
    std::array<std::unique_ptr<ui::DrawbarControl>, 2>                 pedalDrawbars;
    std::array<std::unique_ptr<ui::DrawbarControl>, dsp::kNumDrawbars> lowerADrawbars;
    std::array<std::unique_ptr<ui::DrawbarControl>, dsp::kNumDrawbars> lowerBDrawbars;

    // Leslie 122, Preamp, Voicing & Swell Pedal Rack
    ui::ConsoleRackComponent consoleRack;

    // Reverse-color Preset Keys & Playable Manuals
    ui::PresetKeysComponent upperPresetKeys;
    ui::PresetKeysComponent lowerPresetKeys;
    ui::OrganKeyboardComponent upperKeyboard;
    ui::OrganKeyboardComponent lowerKeyboard;
    ui::OrganKeyboardComponent pedalKeyboard;

    juce::Rectangle<float> drawbarDeckBounds;
    juce::Rectangle<float> upperABounds, upperBBounds, pedalBounds, lowerABounds, lowerBBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VesperB2AudioProcessorEditor)
};

} // namespace vesper
