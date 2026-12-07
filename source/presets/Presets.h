#pragma once

#include "../dsp/TonewheelTable.h"
#include "../dsp/ScannerVibrato.h"
#include "../dsp/LeslieSpeaker.h"
#include <array>
#include <juce_core/juce_core.h>

namespace vesper::presets
{

struct ManualPresetKeyDef
{
    const char* keyName;     // "C", "C#", ..., "B"
    const char* label;       // Classic Hammond B-2 engraving name
    std::array<int, dsp::kNumDrawbars> drawbars;
};

struct GlobalPreset
{
    const char* name;
    const char* category;
    std::array<int, dsp::kNumDrawbars> upperA;
    std::array<int, dsp::kNumDrawbars> upperB;
    std::array<int, dsp::kNumDrawbars> lowerA;
    std::array<int, dsp::kNumDrawbars> lowerB;
    int pedal16;
    int pedal8;
    int upperPresetKey; // 0..11 (10 = Drawbars A#, 11 = Drawbars B)
    int lowerPresetKey; // 0..11
    dsp::VibratoMode vibratoMode;
    bool vibratoUpper;
    bool vibratoLower;
    bool leslieOn;
    dsp::LeslieSpeed leslieSpeed;
    float tubeDrive;
    float keyClick;
    float crosstalk;
    float reverb;
    float swell;
};

const std::array<ManualPresetKeyDef, 12>& getUpperManualPresetKeys() noexcept;
const std::array<ManualPresetKeyDef, 12>& getLowerManualPresetKeys() noexcept;
const std::vector<GlobalPreset>& getFactoryPresets() noexcept;

} // namespace vesper::presets
