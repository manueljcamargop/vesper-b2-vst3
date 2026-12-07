#pragma once

#include <array>
#include <juce_core/juce_core.h>

namespace vesper::dsp
{

enum class VibratoMode : int
{
    V1 = 0,
    C1 = 1,
    V2 = 2,
    C2 = 3,
    V3 = 4,
    C3 = 5
};

class ScannerVibrato
{
public:
    void prepare (double sampleRate);
    void reset();

    void setMode (VibratoMode newMode) noexcept { mode = newMode; }
    float processSample (float input) noexcept;

private:
    double sr = 48000.0;
    VibratoMode mode = VibratoMode::C3;

    static constexpr int kBufferSize = 512;
    std::array<float, kBufferSize> delayBuffer {};
    int writePos = 0;

    double lfoPhase = 0.0;
    double lfoInc = 6.95 / 48000.0;

    // 1-pole LC delay-line warmth lowpass state
    float lpState = 0.0f;
    float lpCoeff = 0.45f;
};

} // namespace vesper::dsp
