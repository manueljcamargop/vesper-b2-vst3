#pragma once

#include "SampleBank.h"
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

namespace vesper::dsp
{

enum class LeslieSpeed : int
{
    Slow = 0,
    Stop = 1,
    Fast = 2
};

class LeslieSpeaker
{
public:
    explicit LeslieSpeaker (const SampleBank& bank);

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    void setEnabled (bool isEnabled) noexcept { enabled = isEnabled; }
    void setSpeed (LeslieSpeed newSpeed) noexcept { speed = newSpeed; }

    void processBlock (juce::AudioBuffer<float>& stereoBuffer);

    // Thread-safe rotor speed feedback for UI animation (Hz)
    float getHornSpeedHz() const noexcept { return hornFreqDisplay.load (std::memory_order_relaxed); }
    float getDrumSpeedHz() const noexcept { return drumFreqDisplay.load (std::memory_order_relaxed); }
    float getHornAngleRad() const noexcept { return hornAngleDisplay.load (std::memory_order_relaxed); }

private:
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void setLowpass (double sr, double fc, double q);
        void setHighpass (double sr, double fc, double q);
        void reset() noexcept { z1 = z2 = 0.0f; }
        float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    float readDelayCubic (const std::array<float, 256>& buf, int writeIdx, float delaySamples) const noexcept;

    const SampleBank& sampleBank;
    double sr = 48000.0;
    bool enabled = true;
    LeslieSpeed speed = LeslieSpeed::Slow;

    // 4th-order Linkwitz-Riley 800 Hz crossover (two cascaded 2nd-order Butterworths)
    Biquad lp1, lp2, hp1, hp2;

    // Rotor angular state
    double hornAngle = 0.0;
    double drumAngle = 1.1;
    double hornFreqHz = 0.82;
    double drumFreqHz = 0.68;

    std::atomic<float> hornFreqDisplay { 0.82f };
    std::atomic<float> drumFreqDisplay { 0.68f };
    std::atomic<float> hornAngleDisplay { 0.0f };

    // Doppler delay lines
    std::array<float, 256> hornDelayBuf {};
    std::array<float, 256> drumDelayBuf {};
    int hornWritePos = 0;
    int drumWritePos = 0;

    // Stereo wooden cabinet impulse response convolvers
    juce::dsp::Convolution hornConvolver;
    juce::dsp::Convolution drumConvolver;
    juce::AudioBuffer<float> hornBuffer;
    juce::AudioBuffer<float> drumBuffer;
    bool irsLoaded = false;
};

} // namespace vesper::dsp
