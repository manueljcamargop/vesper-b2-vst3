#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace vesper::dsp
{

// Vintage Accutronics-style spring tank reverb tuned for organ warmth
class SpringReverb
{
public:
    void prepare (double sampleRate);
    void reset();

    void setAmount (float amount01) noexcept;
    void processBlock (juce::AudioBuffer<float>& stereoBuffer);

private:
    juce::Reverb reverb;
    juce::Reverb::Parameters params;
    float amount = 0.20f;
};

} // namespace vesper::dsp
