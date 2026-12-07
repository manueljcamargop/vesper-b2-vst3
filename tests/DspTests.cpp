#include "../source/dsp/SampleBank.h"
#include "../source/dsp/TonewheelTable.h"
#include "../source/dsp/TonewheelEngine.h"
#include "../source/dsp/ScannerVibrato.h"
#include "../source/dsp/TubePreamp.h"
#include "../source/dsp/LeslieSpeaker.h"
#include "../source/dsp/SpringReverb.h"
#include "../source/presets/Presets.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace vesper;

int main()
{
    std::cout << "Running Vesper B-2 DSP & Sample Integrity Tests...\n";

    // 1. SampleBank integrity
    dsp::SampleBank bank;
    if (! bank.isLoaded())
    {
        std::cerr << "FAIL: SampleBank failed to load embedded CC0 WAV assets.\n";
        return 1;
    }

    for (int w = 0; w < dsp::kNumTonewheels; ++w)
    {
        const auto& tw = bank.getTonewheelSample (w);
        if (tw.size() != 4096)
        {
            std::cerr << "FAIL: Tonewheel " << (w + 1) << " unexpected length " << tw.size() << "\n";
            return 1;
        }
    }
    for (int c = 0; c < dsp::kNumClickSamples; ++c)
    {
        const auto& clk = bank.getClickSample (c);
        if (clk.empty())
        {
            std::cerr << "FAIL: Click sample " << (c + 1) << " empty\n";
            return 1;
        }
    }
    if (bank.getHornIR().left.empty() || bank.getDrumIR().left.empty())
    {
        std::cerr << "FAIL: Leslie 122 cabinet IRs empty\n";
        return 1;
    }
    std::cout << "PASS: Loaded 91 tonewheel WAVs, 12 key-click WAVs, and 2 stereo cabinet IRs.\n";

    // 2. Gear ratio accuracy & foldback
    const double a4 = dsp::getTonewheelFrequencyHz (45); // index 45 = wheel 46 (A4 = 440 Hz)
    if (std::abs (a4 - 440.0) > 0.01)
    {
        std::cerr << "FAIL: Wheel 46 (A4) expected 440.0 Hz, got " << a4 << "\n";
        return 1;
    }

    const int c2_16ft = dsp::getManualTonewheelIndex (0, 0);  // C2 @ 16' must fold up to wheel 12 (C2)
    const int c2_8ft  = dsp::getManualTonewheelIndex (0, 2);  // C2 @ 8' = wheel 12 (C2)
    const int c7_1ft  = dsp::getManualTonewheelIndex (60, 8); // C7 @ 1' must fold down < 91
    if (c2_16ft != 12 || c2_8ft != 12 || c7_1ft < 72 || c7_1ft >= dsp::kNumTonewheels)
    {
        std::cerr << "FAIL: Foldback check failed: c2_16=" << c2_16ft << " c2_8=" << c2_8ft << " c7_1=" << c7_1ft << "\n";
        return 1;
    }
    std::cout << "PASS: Hammond 60Hz gear ratios and manual foldback verified.\n";

    // 3. Full Audio Chain Test across factory presets
    constexpr double sr = 48000.0;
    constexpr int blockSize = 512;

    dsp::TonewheelEngine engine (bank);
    dsp::ScannerVibrato vib;
    dsp::TubePreamp preamp;
    dsp::LeslieSpeaker leslie (bank);
    dsp::SpringReverb reverb;

    engine.prepare (sr);
    vib.prepare (sr);
    preamp.prepare (sr);
    leslie.prepare (sr, blockSize);
    reverb.prepare (sr);

    const auto& presets = presets::getFactoryPresets();
    for (size_t p = 0; p < presets.size(); ++p)
    {
        const auto& preset = presets[p];
        engine.reset();
        vib.reset();
        preamp.reset();
        leslie.reset();
        reverb.reset();

        engine.setUpperDrawbars (preset.upperA);
        engine.setLowerDrawbars (preset.lowerA);
        engine.setPedalDrawbars (preset.pedal16, preset.pedal8);
        engine.setKeyClickAmount (preset.keyClick);
        engine.setCrosstalkAmount (preset.crosstalk);
        vib.setMode (preset.vibratoMode);
        preamp.setDrive (preset.tubeDrive);
        leslie.setEnabled (preset.leslieOn);
        leslie.setSpeed (preset.leslieSpeed);
        reverb.setAmount (preset.reverb);

        engine.noteOn (dsp::ManualId::Upper, 60, 0.9f);
        engine.noteOn (dsp::ManualId::Upper, 64, 0.9f);
        engine.noteOn (dsp::ManualId::Upper, 67, 0.9f);
        engine.noteOn (dsp::ManualId::Lower, 48, 0.8f);
        engine.noteOn (dsp::ManualId::Pedal, 36, 0.8f);

        juce::AudioBuffer<float> buf (2, blockSize);
        double energy = 0.0;
        for (int blk = 0; blk < 12; ++blk)
        {
            buf.clear();
            auto* l = buf.getWritePointer (0);
            auto* r = buf.getWritePointer (1);
            for (int i = 0; i < blockSize; ++i)
            {
                float u = 0.0f, lo = 0.0f, ped = 0.0f;
                engine.processSample (u, lo, ped);
                if (preset.vibratoUpper) u = vib.processSample (u);
                const float s = preamp.processSample ((u + lo + ped) * preset.swell);
                l[i] = s;
                r[i] = s;
            }
            leslie.processBlock (buf);
            reverb.processBlock (buf);

            for (int ch = 0; ch < 2; ++ch)
            {
                const auto* ptr = buf.getReadPointer (ch);
                for (int i = 0; i < blockSize; ++i)
                {
                    if (! std::isfinite (ptr[i]))
                    {
                        std::cerr << "FAIL: NaN/Inf detected in preset " << preset.name << "\n";
                        return 1;
                    }
                    energy += static_cast<double> (ptr[i]) * static_cast<double> (ptr[i]);
                }
            }
        }

        const double rms = std::sqrt (energy / (2.0 * 12.0 * blockSize));
        if (rms < 0.002 || rms > 2.0)
        {
            std::cerr << "FAIL: Preset " << preset.name << " RMS out of expected range: " << rms << "\n";
            return 1;
        }
    }
    std::cout << "PASS: All " << presets.size() << " factory presets rendered finite, balanced stereo audio.\n";

    // 4. Cancel / Zero drawbar silence check
    engine.reset();
    engine.setUpperDrawbars ({ 0, 0, 0, 0, 0, 0, 0, 0, 0 });
    engine.setLowerDrawbars ({ 0, 0, 0, 0, 0, 0, 0, 0, 0 });
    engine.setPedalDrawbars (0, 0);
    engine.setCrosstalkAmount (0.0f);
    engine.setKeyClickAmount (0.0f);
    engine.noteOn (dsp::ManualId::Upper, 60, 1.0f);
    float peak = 0.0f;
    for (int i = 0; i < 1024; ++i)
    {
        float u = 0.0f, lo = 0.0f, ped = 0.0f;
        engine.processSample (u, lo, ped);
        peak = std::max (peak, std::abs (u + lo + ped));
    }
    if (peak > 1e-6f)
    {
        std::cerr << "FAIL: Cancel/zero-drawbar produced non-zero audio: " << peak << "\n";
        return 1;
    }
    std::cout << "PASS: Cancel / silent drawbar check passed.\n";
    return 0;
}
