#pragma once

#include "SampleBank.h"
#include "TonewheelTable.h"
#include <array>
#include <atomic>

namespace vesper::dsp
{

enum class ManualId : int
{
    Upper = 0,
    Lower = 1,
    Pedal = 2
};

class TonewheelEngine
{
public:
    explicit TonewheelEngine (const SampleBank& bank);

    void prepare (double sampleRate);
    void reset();

    void noteOn (ManualId manual, int midiNote, float velocity = 1.0f);
    void noteOff (ManualId manual, int midiNote);
    void allNotesOff();

    // Update effective 9-drawbar registrations (0..8 steps) for Upper and Lower manuals, and 2-drawbar Pedal
    void setUpperDrawbars (const std::array<int, kNumDrawbars>& steps) noexcept;
    void setLowerDrawbars (const std::array<int, kNumDrawbars>& steps) noexcept;
    void setPedalDrawbars (int drawbar16, int drawbar8) noexcept;

    void setKeyClickAmount (float amount01) noexcept { keyClickAmount = juce::jlimit (0.0f, 1.0f, amount01); }
    void setCrosstalkAmount (float amount01) noexcept { crosstalkAmount = juce::jlimit (0.0f, 1.0f, amount01); }
    void setMotorRunning (bool running) noexcept { motorRunning = running; }

    // Outputs separate dry signals for Upper (vibrato-eligible), Lower (vibrato-eligible), and Pedal (non-vibrato)
    void processSample (float& outUpper, float& outLower, float& outPedal) noexcept;

    // Thread-safe UI state inspection
    bool isKeyDown (ManualId manual, int keyIndex0) const noexcept;

private:
    struct ClickVoice
    {
        bool active = false;
        int sampleIndex = 0;
        double position = 0.0;
        double step = 1.0;
        float gain = 0.0f;
        ManualId manual = ManualId::Upper;
    };

    void recomputeWheelTargetGains() noexcept;
    void triggerKeyClick (ManualId manual, int keyIndex, float energy) noexcept;
    float readTonewheelSample (int wheelIndex0) noexcept;

    const SampleBank& sampleBank;
    double sr = 48000.0;

    // 91 tonewheel continuous phase accumulators [0, 1)
    std::array<double, kNumTonewheels> wheelPhases {};
    std::array<double, kNumTonewheels> wheelPhaseInc {};
    std::array<float, kNumTonewheels>  wheelRawValues {};

    // Held keys
    std::array<bool, kNumManualKeys> upperKeys {};
    std::array<bool, kNumManualKeys> lowerKeys {};
    std::array<bool, kNumPedalKeys>  pedalKeys {};

    // Atomic flags for UI keyboard feedback
    std::array<std::atomic<uint8_t>, kNumManualKeys> upperKeyLed {};
    std::array<std::atomic<uint8_t>, kNumManualKeys> lowerKeyLed {};
    std::array<std::atomic<uint8_t>, kNumPedalKeys>  pedalKeyLed {};

    // Active drawbar gains
    std::array<float, kNumDrawbars> upperDrawbarGains {};
    std::array<float, kNumDrawbars> lowerDrawbarGains {};
    float pedalGain16 = 0.0f;
    float pedalGain8  = 0.0f;

    // Per-wheel target & smoothed busbar gains
    std::array<float, kNumTonewheels> upperTargetGains {};
    std::array<float, kNumTonewheels> lowerTargetGains {};
    std::array<float, kNumTonewheels> pedalTargetGains {};

    std::array<float, kNumTonewheels> upperSmoothGains {};
    std::array<float, kNumTonewheels> lowerSmoothGains {};
    std::array<float, kNumTonewheels> pedalSmoothGains {};

    float riseCoeff = 0.05f;
    float fallCoeff = 0.02f;

    // Motor spin-up / spin-down
    bool motorRunning = true;
    float motorSpeed = 1.0f;
    float motorGain  = 1.0f;

    float keyClickAmount  = 0.45f;
    float crosstalkAmount = 0.30f;

    // Polyphonic click transient pool
    static constexpr int kMaxClickVoices = 24;
    std::array<ClickVoice, kMaxClickVoices> clickPool {};
    int nextClickPoolSlot = 0;
    uint32_t clickRng = 0x1951B202u;

    bool targetsDirty = true;
};

} // namespace vesper::dsp
