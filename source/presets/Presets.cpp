#include "Presets.h"

namespace vesper::presets
{

const std::array<ManualPresetKeyDef, 12>& getUpperManualPresetKeys() noexcept
{
    static const std::array<ManualPresetKeyDef, 12> kUpperKeys = {{
        { "C",  "Cancel",         { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "C#", "Stopped Flute",  { 0, 0, 5, 3, 2, 0, 0, 0, 0 } },
        { "D",  "Dulciana",       { 0, 0, 4, 4, 3, 2, 0, 0, 0 } },
        { "D#", "French Horn",    { 0, 0, 8, 7, 4, 0, 0, 0, 0 } },
        { "E",  "Salicional",     { 0, 0, 4, 5, 4, 4, 2, 2, 2 } },
        { "F",  "Flute 8'",       { 0, 0, 8, 8, 6, 4, 2, 0, 0 } },
        { "F#", "Oboe Horn",      { 0, 0, 6, 8, 7, 6, 5, 4, 0 } },
        { "G",  "Swell Diapason", { 0, 0, 8, 8, 8, 4, 2, 0, 0 } },
        { "G#", "Trumpet",        { 0, 0, 6, 8, 8, 8, 6, 5, 4 } },
        { "A",  "Full Organ",     { 8, 8, 8, 8, 8, 8, 8, 8, 8 } },
        { "A#", "Drawbars A#",    { 8, 8, 8, 6, 0, 0, 0, 0, 0 } },
        { "B",  "Drawbars B",     { 8, 8, 8, 0, 0, 0, 0, 0, 0 } }
    }};
    return kUpperKeys;
}

const std::array<ManualPresetKeyDef, 12>& getLowerManualPresetKeys() noexcept
{
    static const std::array<ManualPresetKeyDef, 12> kLowerKeys = {{
        { "C",  "Cancel",         { 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
        { "C#", "Cello 8'",       { 0, 0, 4, 5, 4, 3, 2, 1, 0 } },
        { "D",  "Flute & String", { 0, 0, 6, 4, 4, 2, 0, 0, 0 } },
        { "D#", "Clarinet",       { 0, 0, 5, 0, 6, 0, 5, 0, 3 } },
        { "E",  "Mellow Accomp",  { 0, 0, 6, 6, 4, 2, 0, 0, 0 } },
        { "F",  "Diapason 8'",    { 0, 0, 7, 6, 5, 4, 2, 1, 0 } },
        { "F#", "Gospel Comp",    { 8, 4, 8, 6, 4, 2, 0, 0, 0 } },
        { "G",  "Jazz Walk 838",  { 8, 3, 8, 0, 0, 0, 0, 0, 0 } },
        { "G#", "Brass Chorus",   { 6, 6, 8, 8, 6, 4, 2, 2, 0 } },
        { "A",  "Full Great",     { 8, 8, 8, 8, 8, 8, 6, 4, 2 } },
        { "A#", "Drawbars A#",    { 8, 3, 8, 0, 0, 0, 0, 0, 0 } },
        { "B",  "Drawbars B",     { 0, 0, 8, 4, 2, 0, 0, 0, 0 } }
    }};
    return kLowerKeys;
}

const std::vector<GlobalPreset>& getFactoryPresets() noexcept
{
    static const std::vector<GlobalPreset> kPresets = {
        {
            "Classic Jazz 888 (B-2)", "Jazz",
            { 8, 8, 8, 6, 0, 0, 0, 0, 0 },
            { 8, 8, 8, 0, 0, 0, 0, 0, 0 },
            { 8, 3, 8, 0, 0, 0, 0, 0, 0 },
            { 0, 0, 8, 4, 2, 0, 0, 0, 0 },
            6, 4, 11, 11,
            dsp::VibratoMode::C3, true, false,
            true, dsp::LeslieSpeed::Slow,
            0.22f, 0.48f, 0.30f, 0.18f, 0.88f
        },
        {
            "Smoky 50s Trio", "Jazz",
            { 8, 8, 8, 0, 0, 0, 0, 0, 4 },
            { 8, 8, 8, 2, 0, 0, 0, 0, 0 },
            { 8, 4, 8, 0, 0, 0, 0, 0, 0 },
            { 0, 0, 7, 5, 2, 0, 0, 0, 0 },
            7, 5, 10, 11,
            dsp::VibratoMode::V2, true, false,
            true, dsp::LeslieSpeed::Fast,
            0.28f, 0.56f, 0.36f, 0.16f, 0.86f
        },
        {
            "Gospel Cathedral Choir", "Gospel",
            { 8, 8, 8, 8, 6, 4, 2, 2, 0 },
            { 8, 6, 8, 8, 4, 4, 0, 0, 2 },
            { 8, 4, 8, 6, 4, 2, 0, 0, 0 },
            { 6, 4, 8, 6, 4, 2, 0, 0, 0 },
            8, 6, 10, 10,
            dsp::VibratoMode::C3, true, true,
            true, dsp::LeslieSpeed::Slow,
            0.30f, 0.42f, 0.28f, 0.38f, 0.90f
        },
        {
            "Booker T. Green Soul", "Soul",
            { 8, 8, 8, 8, 0, 0, 0, 0, 0 },
            { 8, 8, 8, 6, 2, 0, 0, 0, 0 },
            { 0, 0, 8, 6, 4, 0, 0, 0, 0 },
            { 0, 0, 8, 4, 2, 0, 0, 0, 0 },
            6, 5, 10, 11,
            dsp::VibratoMode::C1, true, false,
            true, dsp::LeslieSpeed::Stop,
            0.34f, 0.65f, 0.32f, 0.15f, 0.88f
        },
        {
            "Deep Rock Overdrive", "Rock",
            { 8, 8, 8, 8, 8, 8, 8, 8, 8 },
            { 8, 8, 8, 8, 6, 6, 4, 4, 4 },
            { 8, 8, 8, 6, 4, 2, 0, 0, 0 },
            { 8, 6, 8, 6, 4, 0, 0, 0, 0 },
            8, 8, 10, 10,
            dsp::VibratoMode::C2, true, false,
            true, dsp::LeslieSpeed::Fast,
            0.78f, 0.62f, 0.42f, 0.22f, 0.95f
        },
        {
            "Prog Rock Glass Lead", "Rock",
            { 8, 0, 8, 8, 0, 8, 0, 0, 8 },
            { 6, 0, 8, 6, 4, 8, 0, 0, 6 },
            { 0, 0, 8, 6, 4, 4, 0, 0, 0 },
            { 0, 0, 6, 4, 4, 2, 0, 0, 0 },
            6, 4, 10, 11,
            dsp::VibratoMode::V3, true, false,
            true, dsp::LeslieSpeed::Fast,
            0.48f, 0.50f, 0.24f, 0.30f, 0.90f
        },
        {
            "Late Night Blues Ballad", "Blues",
            { 8, 6, 8, 4, 2, 0, 0, 0, 0 },
            { 8, 4, 8, 4, 0, 0, 0, 0, 0 },
            { 0, 0, 6, 4, 2, 0, 0, 0, 0 },
            { 0, 0, 5, 4, 2, 0, 0, 0, 0 },
            5, 3, 10, 11,
            dsp::VibratoMode::C2, true, true,
            true, dsp::LeslieSpeed::Slow,
            0.26f, 0.38f, 0.34f, 0.34f, 0.80f
        },
        {
            "Motown Stax Pocket", "Soul",
            { 8, 8, 6, 4, 2, 0, 0, 0, 0 },
            { 0, 0, 8, 6, 4, 4, 2, 0, 0 },
            { 0, 0, 8, 4, 2, 0, 0, 0, 0 },
            { 0, 0, 6, 4, 0, 0, 0, 0, 0 },
            6, 4, 10, 11,
            dsp::VibratoMode::C1, true, false,
            true, dsp::LeslieSpeed::Slow,
            0.32f, 0.58f, 0.25f, 0.14f, 0.88f
        },
        {
            "Reggae Dub Bubble", "Reggae",
            { 0, 0, 8, 8, 4, 0, 0, 0, 0 },
            { 0, 0, 8, 6, 2, 0, 0, 0, 0 },
            { 0, 0, 8, 8, 0, 0, 0, 0, 0 },
            { 0, 0, 6, 6, 0, 0, 0, 0, 0 },
            7, 3, 10, 10,
            dsp::VibratoMode::V1, false, false,
            true, dsp::LeslieSpeed::Slow,
            0.16f, 0.68f, 0.22f, 0.42f, 0.85f
        },
        {
            "Theater Tibia Flute", "Classic",
            { 8, 0, 8, 0, 0, 0, 0, 0, 8 },
            { 0, 0, 8, 4, 0, 0, 0, 0, 4 },
            { 0, 0, 6, 4, 2, 2, 0, 0, 0 },
            { 0, 0, 5, 4, 2, 0, 0, 0, 0 },
            7, 4, 10, 11,
            dsp::VibratoMode::V2, true, true,
            false, dsp::LeslieSpeed::Stop,
            0.10f, 0.22f, 0.20f, 0.45f, 0.85f
        },
        {
            "Full Swell Brass", "Brass",
            { 6, 8, 8, 8, 8, 6, 4, 2, 0 },
            { 4, 6, 8, 8, 6, 4, 4, 2, 0 },
            { 6, 6, 8, 8, 6, 4, 2, 0, 0 },
            { 4, 4, 8, 6, 4, 2, 0, 0, 0 },
            8, 6, 10, 10,
            dsp::VibratoMode::C3, true, false,
            true, dsp::LeslieSpeed::Slow,
            0.38f, 0.45f, 0.30f, 0.26f, 0.90f
        },
        {
            "Squabble 808000008", "Jazz",
            { 8, 0, 8, 0, 0, 0, 0, 0, 8 },
            { 8, 8, 8, 0, 0, 0, 0, 0, 8 },
            { 8, 3, 8, 0, 0, 0, 0, 0, 0 },
            { 0, 0, 8, 4, 0, 0, 0, 0, 0 },
            6, 4, 10, 10,
            dsp::VibratoMode::C3, true, false,
            true, dsp::LeslieSpeed::Fast,
            0.25f, 0.55f, 0.35f, 0.18f, 0.88f
        },
        {
            "1951 Showroom Direct", "Vintage",
            { 0, 0, 8, 8, 6, 4, 2, 0, 0 },
            { 8, 8, 8, 4, 2, 0, 0, 0, 0 },
            { 0, 0, 6, 4, 4, 2, 0, 0, 0 },
            { 0, 0, 6, 6, 4, 2, 0, 0, 0 },
            6, 5, 10, 10,
            dsp::VibratoMode::C2, true, false,
            false, dsp::LeslieSpeed::Stop,
            0.12f, 0.40f, 0.32f, 0.12f, 0.86f
        },
        {
            "Lounge Whisper 006442", "Jazz",
            { 0, 0, 6, 4, 4, 2, 1, 0, 0 },
            { 0, 0, 5, 5, 3, 2, 0, 0, 0 },
            { 0, 0, 4, 4, 2, 0, 0, 0, 0 },
            { 0, 0, 4, 3, 2, 0, 0, 0, 0 },
            4, 3, 10, 11,
            dsp::VibratoMode::V1, true, false,
            true, dsp::LeslieSpeed::Slow,
            0.14f, 0.34f, 0.28f, 0.28f, 0.80f
        },
        {
            "Hard Funk Clav-Organ", "Funk",
            { 8, 8, 4, 6, 8, 4, 2, 0, 0 },
            { 8, 6, 4, 8, 6, 4, 2, 2, 0 },
            { 8, 4, 6, 4, 2, 0, 0, 0, 0 },
            { 0, 0, 8, 6, 2, 0, 0, 0, 0 },
            7, 5, 10, 11,
            dsp::VibratoMode::C1, false, false,
            true, dsp::LeslieSpeed::Stop,
            0.52f, 0.85f, 0.36f, 0.10f, 0.92f
        },
        {
            "Sub Pedal Sanctuary", "Gospel",
            { 8, 8, 8, 4, 2, 0, 0, 0, 0 },
            { 8, 8, 8, 6, 4, 2, 0, 0, 0 },
            { 8, 6, 8, 4, 2, 0, 0, 0, 0 },
            { 6, 4, 8, 4, 0, 0, 0, 0, 0 },
            8, 7, 10, 10,
            dsp::VibratoMode::C2, true, true,
            true, dsp::LeslieSpeed::Slow,
            0.24f, 0.40f, 0.30f, 0.36f, 0.88f
        }
    };
    return kPresets;
}

} // namespace vesper::presets
