#pragma once

#include "../PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace vesper::ui
{

class ConsoleRackComponent : public juce::Component
{
public:
    explicit ConsoleRackComponent (VesperB2AudioProcessor& proc);

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    VesperB2AudioProcessor& processor;

    juce::Slider driveKnob, clickKnob, crosstalkKnob, reverbKnob;
    juce::Label  driveLabel, clickLabel, crosstalkLabel, reverbLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clickAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> crosstalkAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbAttach;

    juce::ParameterAttachment leslieOnAttach;
    juce::ParameterAttachment leslieSpeedAttach;
    juce::ParameterAttachment swellAttach;

    bool leslieOn = true;
    int leslieSpeed = 0; // 0 Slow, 1 Stop, 2 Fast
    float swellValue = 0.88f;

    juce::Rectangle<float> lesliePowerRect;
    juce::Rectangle<float> slowRect, stopRect, fastRect;
    juce::Rectangle<float> rotorGaugeRect;
    juce::Rectangle<float> swellPedalRect;
    bool draggingSwell = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConsoleRackComponent)
};

} // namespace vesper::ui
