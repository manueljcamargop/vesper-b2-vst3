#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace vesper::ui
{

// Classic Hammond B-2 left-hand console: Start/Run motor switches, Pilot Lamp,
// V1-C3 Vibrato/Chorus rotary selector, and Upper/Lower Vibrato rocker tablets.
class VibratoControls : public juce::Component
{
public:
    explicit VibratoControls (juce::AudioProcessorValueTreeState& apvts);

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    class RockerTablet : public juce::Component
    {
    public:
        RockerTablet (juce::RangedAudioParameter& param, const juce::String& title);
        void paint (juce::Graphics& g) override;
        void mouseDown (const juce::MouseEvent&) override;
    private:
        juce::ParameterAttachment attachment;
        juce::String label;
        bool state = false;
    };

    juce::ParameterAttachment vibModeAttachment;
    juce::ParameterAttachment motorRunAttachment;

    int currentVibMode = 5;
    bool motorRunning = true;
    bool startMomentary = false;

    RockerTablet upperTablet;
    RockerTablet lowerTablet;

    juce::Rectangle<float> dialBounds;
    juce::Rectangle<float> startSwitchBounds;
    juce::Rectangle<float> runSwitchBounds;
    std::array<juce::Rectangle<float>, 6> vibLabelBounds {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VibratoControls)
};

} // namespace vesper::ui
