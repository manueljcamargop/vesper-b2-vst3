#pragma once

#include <array>
#include <cmath>

namespace vesper::dsp
{

constexpr int kNumTonewheels = 91;
constexpr int kNumManualKeys = 61;   // C2 (MIDI 36) .. C7 (MIDI 96)
constexpr int kNumPedalKeys  = 25;   // C2 (MIDI 36) .. C4 (MIDI 60)
constexpr int kNumDrawbars   = 9;
constexpr int kNumClickSamples = 12;

// Exact 60Hz synchronous Hammond gear ratios for C..B (service manual §5-12)
constexpr std::array<double, 12> kGearRatios60Hz = {
    85.0 / 104.0, // C
    71.0 / 82.0,  // C#
    67.0 / 73.0,  // D
    35.0 / 36.0,  // D#
    69.0 / 67.0,  // E
    12.0 / 11.0,  // F
    37.0 / 32.0,  // F#
    49.0 / 40.0,  // G
    48.0 / 37.0,  // G#
    11.0 / 8.0,   // A
    67.0 / 46.0,  // A#
    54.0 / 35.0   // B
};

// US Patent 1,956,350 drawbar tap turns (0..8 -> ~3 dB per step)
constexpr std::array<float, 9> kDrawbarGainTable = {
    0.0f,
    6.0f / 64.0f,
    8.0f / 64.0f,
    11.0f / 64.0f,
    16.0f / 64.0f,
    22.0f / 64.0f,
    32.0f / 64.0f,
    45.0f / 64.0f,
    1.0f
};

// Semitone offsets relative to 8' fundamental for the 9 drawbars:
// 16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1'
constexpr std::array<int, kNumDrawbars> kDrawbarSemitoneOffsets = {
    -12, +7, 0, +12, +19, +24, +28, +31, +36
};

inline double getTonewheelFrequencyHz (int wheelIndex0) noexcept
{
    if (wheelIndex0 < 0 || wheelIndex0 >= kNumTonewheels)
        return 0.0;

    const int octave = wheelIndex0 / 12;
    const int note   = wheelIndex0 % 12;

    if (wheelIndex0 < 84)
    {
        const double teeth = static_cast<double> (2 << octave);
        return 20.0 * teeth * kGearRatios60Hz[static_cast<size_t> (note)];
    }

    // Wheels 85..91 (indices 84..90): 192 teeth on F..B shafts
    const int shaftNote = note + 5;
    return 20.0 * 192.0 * kGearRatios60Hz[static_cast<size_t> (shaftNote)];
}

// Returns 0-based tonewheel index (0..90) for a manual key (0..60 = C2..C7) and drawbar (0..8)
// Includes authentic Hammond bottom-octave 16' foldback and top-end foldback above wheel 91.
inline int getManualTonewheelIndex (int keyIndex0, int drawbarIndex0) noexcept
{
    int wheel = (keyIndex0 + 12) + kDrawbarSemitoneOffsets[static_cast<size_t> (drawbarIndex0)];

    // Bottom octave of manuals (wheels 0..11 are pedal-only on B-2/B-3) folds up an octave
    while (wheel < 12)
        wheel += 12;

    // Top end folds back an octave per step above wheel 91 (index 90)
    while (wheel >= kNumTonewheels)
        wheel -= 12;

    return wheel;
}

// Returns 0-based tonewheel index (0..90) for a pedal note (0..24 = C2..C4) and pedal drawbar (0=16', 1=8')
inline int getPedalTonewheelIndex (int pedalIndex0, int pedalDrawbar0) noexcept
{
    const int offset = (pedalDrawbar0 == 0) ? 0 : 12;
    int wheel = pedalIndex0 + offset;
    if (wheel < 0) wheel = 0;
    if (wheel >= kNumTonewheels) wheel = kNumTonewheels - 1;
    return wheel;
}

// Authentic Hammond resistive key taper curve across the 91 tonewheels
// Gently balances upper register loudness so high drawbars sing without piercing
inline float getWheelTaperGain (int wheelIndex0) noexcept
{
    if (wheelIndex0 < 12)
        return 1.08f; // Warm pedal bass authority
    if (wheelIndex0 < 48)
        return 1.0f;
    if (wheelIndex0 < 72)
        return 0.90f - 0.005f * static_cast<float> (wheelIndex0 - 48);
    return 0.78f - 0.007f * static_cast<float> (wheelIndex0 - 72);
}

} // namespace vesper::dsp
