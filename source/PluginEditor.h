#pragma once

#include "PluginProcessor.h"
#include "ui/HammondLookAndFeel.h"
#include "ui/DrawbarComponent.h"
#include "ui/OrganKeyboardComponent.h"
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
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    void refreshPresetCombo();
    void updateDrawbarBankVisibility();
    void showCreditsDialog();

    VesperB2AudioProcessor& audioProcessor;
    ui::HammondLookAndFeel lookAndFeel;
    juce::Image logoImage;

    // Header
    juce::ComboBox presetBox;
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton creditsBtn { "CREDITS" };
    juce::Slider masterVolSlider;
    juce::Label masterVolLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterVolAttach;

    // Drawbars (9 active Upper drawbars switching between A# and B + 2 Pedal drawbars)
    std::array<std::unique_ptr<ui::DrawbarControl>, dsp::kNumDrawbars> upperADrawbars;
    std::array<std::unique_ptr<ui::DrawbarControl>, dsp::kNumDrawbars> upperBDrawbars;
    std::array<std::unique_ptr<ui::DrawbarControl>, 2>                 pedalDrawbars;

    // 4 Minimalist Fluted Knobs in the Control Strip
    juce::Slider vibModeKnob, driveKnob, clickKnob, reverbKnob;
    juce::Label  vibModeLabel, driveLabel, clickLabel, reverbLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> vibModeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clickAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbAttach;

    // Direct parameter attachments for minimal vintage switches
    juce::ParameterAttachment upperPresetAttach;
    juce::ParameterAttachment vibUpperAttach;
    juce::ParameterAttachment leslieOnAttach;
    juce::ParameterAttachment leslieSpeedAttach;
    juce::ParameterAttachment swellAttach;

    int  upperPresetVal = 11; // 10 = A#, 11 = B, 0 = Cancel
    bool vibUpperOn     = true;
    bool leslieOn       = true;
    int  leslieSpeed    = 0;  // 0 Slow, 1 Stop, 2 Fast
    float swellValue    = 0.88f;
    bool draggingSwell  = false;

    // Single piano-style 61-key keyboard
    ui::OrganKeyboardComponent pianoKeyboard;

    // Hit rectangles for custom vintage controls
    juce::Rectangle<float> drawbarDeckBounds;
    juce::Rectangle<float> controlStripBounds;
    juce::Rectangle<float> bankAButtonRect, bankBButtonRect, cancelButtonRect;
    juce::Rectangle<float> vibTabletRect, leslieTabletRect;
    juce::Rectangle<float> slowRect, stopRect, fastRect, halfMoonRect;
    juce::Rectangle<float> swellPedalRect;
    juce::Rectangle<float> walnutRailBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VesperB2AudioProcessorEditor)
};

} // namespace vesper
