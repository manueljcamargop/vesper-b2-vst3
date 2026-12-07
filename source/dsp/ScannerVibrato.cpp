#include "ScannerVibrato.h"
#include <cmath>

namespace vesper::dsp
{

void ScannerVibrato::prepare (double sampleRate)
{
    sr = (sampleRate > 8000.0) ? sampleRate : 48000.0;
    lfoInc = 6.95 / sr; // Classic 417 rpm mechanical scanner rate (~6.95 Hz)
    // LC delay line gentle rolloff ~5.4 kHz
    const float fc = 5400.0f;
    lpCoeff = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * fc / static_cast<float> (sr));
    reset();
}

void ScannerVibrato::reset()
{
    delayBuffer.fill (0.0f);
    writePos = 0;
    lpState = 0.0f;
}

float ScannerVibrato::processSample (float input) noexcept
{
    // Authentic Hammond scanner triangle-like smooth LFO wave
    lfoPhase += lfoInc;
    if (lfoPhase >= 1.0)
        lfoPhase -= 1.0;

    const float sinVal = std::sin (2.0f * juce::MathConstants<float>::pi * static_cast<float> (lfoPhase));
    // Soft triangular shaping like mechanical rotating capacitor plates
    const float lfo = 0.5f + 0.5f * (0.85f * sinVal + 0.15f * std::sin (6.0f * juce::MathConstants<float>::pi * static_cast<float> (lfoPhase)));

    float depthMs = 1.25f;
    float dryMix = 0.0f;
    float wetMix = 1.0f;

    switch (mode)
    {
        case VibratoMode::V1: depthMs = 0.50f; dryMix = 0.00f; wetMix = 1.00f; break;
        case VibratoMode::C1: depthMs = 0.50f; dryMix = 0.54f; wetMix = 0.54f; break;
        case VibratoMode::V2: depthMs = 0.90f; dryMix = 0.00f; wetMix = 1.00f; break;
        case VibratoMode::C2: depthMs = 0.90f; dryMix = 0.54f; wetMix = 0.54f; break;
        case VibratoMode::V3: depthMs = 1.38f; dryMix = 0.00f; wetMix = 1.00f; break;
        case VibratoMode::C3: depthMs = 1.38f; dryMix = 0.54f; wetMix = 0.54f; break;
    }

    // Filter input slightly as it enters the LC line
    lpState += (input - lpState) * lpCoeff;
    delayBuffer[static_cast<size_t> (writePos)] = lpState;

    const float baseDelaySamples = 0.00018f * static_cast<float> (sr);
    const float modDelaySamples  = (depthMs * 0.001f) * static_cast<float> (sr) * lfo;
    const float totalDelay = juce::jlimit (1.0f, static_cast<float> (kBufferSize - 4), baseDelaySamples + modDelaySamples);

    float readPos = static_cast<float> (writePos) - totalDelay;
    if (readPos < 0.0f)
        readPos += static_cast<float> (kBufferSize);

    const int i1 = static_cast<int> (readPos) % kBufferSize;
    const int i0 = (i1 - 1 + kBufferSize) % kBufferSize;
    const int i2 = (i1 + 1) % kBufferSize;
    const int i3 = (i1 + 2) % kBufferSize;
    const float f = readPos - std::floor (readPos);

    const float y0 = delayBuffer[static_cast<size_t> (i0)];
    const float y1 = delayBuffer[static_cast<size_t> (i1)];
    const float y2 = delayBuffer[static_cast<size_t> (i2)];
    const float y3 = delayBuffer[static_cast<size_t> (i3)];

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    const float wet = ((c3 * f + c2) * f + c1) * f + c0;

    writePos = (writePos + 1) % kBufferSize;

    return input * dryMix + wet * wetMix;
}

} // namespace vesper::dsp
