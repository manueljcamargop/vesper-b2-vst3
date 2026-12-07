#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace vesper::ui
{

enum class DrawbarCapColor
{
    Brown,
    White,
    Black
};

class DrawbarControl : public juce::Component
{
public:
    DrawbarControl (juce::RangedAudioParameter& param,
                    const juce::String& footageLabel,
                    DrawbarCapColor capColor);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    int getStep() const noexcept { return currentStep; }

private:
    void setStepFromY (float y);

    juce::ParameterAttachment attachment;
    juce::String footage;
    DrawbarCapColor cap;
    int currentStep = 0; // 0 (pushed in / top) .. 8 (pulled out / bottom)
    int dragStartStep = 0;
    float dragStartY = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrawbarControl)
};

} // namespace vesper::ui
