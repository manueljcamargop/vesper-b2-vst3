#include "TubePreamp.h"
#include <cmath>

namespace vesper::dsp
{

void TubePreamp::prepare (double sampleRate)
{
    sr = (sampleRate > 8000.0) ? sampleRate : 48000.0;
    // Gentle transformer high-end rounding around ~8.5 kHz
    warmCoeff = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 8500.0f / static_cast<float> (sr));
    reset();
}

void TubePreamp::reset()
{
    dcPrevX = 0.0f;
    dcPrevY = 0.0f;
    prevIn  = 0.0f;
    warmLp  = 0.0f;
}

float TubePreamp::shapeTriode (float x, float pregain) const noexcept
{
    const float driven = x * pregain;
    // Subtle even-harmonic tube asymmetry
    const float asym = driven + 0.14f * drive;
    const float y = std::tanh (asym) - std::tanh (0.14f * drive);
    // Soft transformer knee
    return y / (1.0f + 0.28f * pregain);
}

float TubePreamp::processSample (float input) noexcept
{
    // 2x oversampled waveshaping to suppress high-order aliasing on heavy overdrive
    const float pregain = 1.0f + drive * drive * 7.5f;
    const float mid = 0.5f * (prevIn + input);
    prevIn = input;

    const float y0 = shapeTriode (mid, pregain);
    const float y1 = shapeTriode (input, pregain);
    float out = 0.5f * (y0 + y1);

    // DC blocker (removes any asymmetry DC offset)
    const float dc = out - dcPrevX + 0.996f * dcPrevY;
    dcPrevX = out;
    dcPrevY = dc;

    // Gentle output transformer sheen
    warmLp += (dc - warmLp) * warmCoeff;
    const float compensate = 1.38f + 0.25f * drive;
    return warmLp * compensate;
}

} // namespace vesper::dsp
