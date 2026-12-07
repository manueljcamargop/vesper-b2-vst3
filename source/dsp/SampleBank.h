#pragma once

#include "TonewheelTable.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <vector>

namespace vesper::dsp
{

struct CabinetIRData
{
    std::vector<float> left;
    std::vector<float> right;
    double sampleRate = 48000.0;
};

class SampleBank
{
public:
    SampleBank();

    bool loadFromBinaryData();

    bool isLoaded() const noexcept { return loaded; }

    // Single-cycle periodic tonewheel wavetable (4096 samples, normalized)
    const std::vector<float>& getTonewheelSample (int wheelIndex0) const noexcept;

    // Multi-sampled mechanical 9-contact key click transients
    const std::vector<float>& getClickSample (int clickIndex0) const noexcept;
    double getClickSampleRate() const noexcept { return clickSampleRate; }

    // Stereo Leslie 122 wooden cabinet impulse responses
    const CabinetIRData& getHornIR() const noexcept { return hornIR; }
    const CabinetIRData& getDrumIR() const noexcept { return drumIR; }

private:
    bool loadWavResource (const char* resourceName,
                          std::vector<float>& outLeft,
                          std::vector<float>* outRight,
                          double& outSampleRate);

    std::array<std::vector<float>, kNumTonewheels> tonewheels;
    std::array<std::vector<float>, kNumClickSamples> clicks;
    double clickSampleRate = 48000.0;

    CabinetIRData hornIR;
    CabinetIRData drumIR;
    bool loaded = false;
};

} // namespace vesper::dsp
