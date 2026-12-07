#include "SpringReverb.h"

namespace vesper::dsp
{

void SpringReverb::prepare (double sampleRate)
{
    reverb.setSampleRate (sampleRate > 8000.0 ? sampleRate : 48000.0);
    setAmount (amount);
    reset();
}

void SpringReverb::reset()
{
    reverb.reset();
}

void SpringReverb::setAmount (float amount01) noexcept
{
    amount = juce::jlimit (0.0f, 1.0f, amount01);
    params.roomSize   = 0.42f + 0.36f * amount;
    params.damping    = 0.62f; // Warm spring tank treble rolloff
    params.wetLevel   = amount * 0.42f;
    params.dryLevel   = 1.0f;
    params.width      = 0.85f;
    params.freezeMode = 0.0f;
    reverb.setParameters (params);
}

void SpringReverb::processBlock (juce::AudioBuffer<float>& stereoBuffer)
{
    if (amount <= 0.001f || stereoBuffer.getNumChannels() < 2)
        return;

    reverb.processStereo (stereoBuffer.getWritePointer (0),
                          stereoBuffer.getWritePointer (1),
                          stereoBuffer.getNumSamples());
}

} // namespace vesper::dsp
