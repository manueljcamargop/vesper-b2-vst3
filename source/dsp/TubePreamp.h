#pragma once

#include <juce_core/juce_core.h>

namespace vesper::dsp
{

// Models the Hammond AO-10 / AO-28 tube preamp + Leslie 122 6550 push-pull warmth
class TubePreamp
{
public:
    void prepare (double sampleRate);
    void reset();

    void setDrive (float drive01) noexcept { drive = juce::jlimit (0.0f, 1.0f, drive01); }
    float processSample (float input) noexcept;

private:
    float shapeTriode (float x, float pregain) const noexcept;

    double sr = 48000.0;
    float drive = 0.22f;
    float dcPrevX = 0.0f;
    float dcPrevY = 0.0f;
    float prevIn  = 0.0f;
    float warmLp  = 0.0f;
    float warmCoeff = 0.35f;
};

} // namespace vesper::dsp
