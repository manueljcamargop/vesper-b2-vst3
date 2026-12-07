#include "TonewheelEngine.h"
#include <algorithm>
#include <cmath>

namespace vesper::dsp
{

TonewheelEngine::TonewheelEngine (const SampleBank& bank)
    : sampleBank (bank)
{
    for (auto& a : upperKeyLed) a.store (0, std::memory_order_relaxed);
    for (auto& a : lowerKeyLed) a.store (0, std::memory_order_relaxed);
    for (auto& a : pedalKeyLed) a.store (0, std::memory_order_relaxed);

    // Deterministic staggered initial tonewheel phases (real Hammond wheels are geared at arbitrary angles)
    uint32_t seed = 0x51B21949u;
    for (int w = 0; w < kNumTonewheels; ++w)
    {
        seed = seed * 1664525u + 1013904223u;
        wheelPhases[static_cast<size_t> (w)] = static_cast<double> (seed & 0xFFFFu) / 65536.0;
    }

    prepare (48000.0);
}

void TonewheelEngine::prepare (double sampleRate)
{
    sr = (sampleRate > 8000.0) ? sampleRate : 48000.0;

    for (int w = 0; w < kNumTonewheels; ++w)
    {
        const double hz = getTonewheelFrequencyHz (w);
        wheelPhaseInc[static_cast<size_t> (w)] = hz / sr;
    }

    // Contact attack (~0.9 ms) and release (~2.4 ms) smoothing coefficients
    riseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (0.0009 * sr));
    fallCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (0.0024 * sr));
}

void TonewheelEngine::reset()
{
    allNotesOff();
    upperSmoothGains.fill (0.0f);
    lowerSmoothGains.fill (0.0f);
    pedalSmoothGains.fill (0.0f);
    for (auto& cv : clickPool)
        cv.active = false;
}

void TonewheelEngine::allNotesOff()
{
    upperKeys.fill (false);
    lowerKeys.fill (false);
    pedalKeys.fill (false);
    for (auto& a : upperKeyLed) a.store (0, std::memory_order_relaxed);
    for (auto& a : lowerKeyLed) a.store (0, std::memory_order_relaxed);
    for (auto& a : pedalKeyLed) a.store (0, std::memory_order_relaxed);
    targetsDirty = true;
}

void TonewheelEngine::setUpperDrawbars (const std::array<int, kNumDrawbars>& steps) noexcept
{
    for (int d = 0; d < kNumDrawbars; ++d)
    {
        const int s = juce::jlimit (0, 8, steps[static_cast<size_t> (d)]);
        upperDrawbarGains[static_cast<size_t> (d)] = kDrawbarGainTable[static_cast<size_t> (s)];
    }
    targetsDirty = true;
}

void TonewheelEngine::setLowerDrawbars (const std::array<int, kNumDrawbars>& steps) noexcept
{
    for (int d = 0; d < kNumDrawbars; ++d)
    {
        const int s = juce::jlimit (0, 8, steps[static_cast<size_t> (d)]);
        lowerDrawbarGains[static_cast<size_t> (d)] = kDrawbarGainTable[static_cast<size_t> (s)];
    }
    targetsDirty = true;
}

void TonewheelEngine::setPedalDrawbars (int drawbar16, int drawbar8) noexcept
{
    pedalGain16 = kDrawbarGainTable[static_cast<size_t> (juce::jlimit (0, 8, drawbar16))];
    pedalGain8  = kDrawbarGainTable[static_cast<size_t> (juce::jlimit (0, 8, drawbar8))];
    targetsDirty = true;
}

void TonewheelEngine::noteOn (ManualId manual, int midiNote, float velocity)
{
    const float velScale = 0.78f + 0.22f * juce::jlimit (0.0f, 1.0f, velocity);

    if (manual == ManualId::Upper)
    {
        const int idx = midiNote - 36;
        if (idx >= 0 && idx < kNumManualKeys)
        {
            if (! upperKeys[static_cast<size_t> (idx)])
            {
                upperKeys[static_cast<size_t> (idx)] = true;
                upperKeyLed[static_cast<size_t> (idx)].store (1, std::memory_order_relaxed);
                float regEnergy = 0.0f;
                for (float g : upperDrawbarGains) regEnergy += g;
                if (regEnergy > 0.01f)
                    triggerKeyClick (ManualId::Upper, idx, juce::jmin (1.4f, regEnergy * 0.28f) * velScale);
                targetsDirty = true;
            }
        }
    }
    else if (manual == ManualId::Lower)
    {
        const int idx = midiNote - 36;
        if (idx >= 0 && idx < kNumManualKeys)
        {
            if (! lowerKeys[static_cast<size_t> (idx)])
            {
                lowerKeys[static_cast<size_t> (idx)] = true;
                lowerKeyLed[static_cast<size_t> (idx)].store (1, std::memory_order_relaxed);
                float regEnergy = 0.0f;
                for (float g : lowerDrawbarGains) regEnergy += g;
                if (regEnergy > 0.01f)
                    triggerKeyClick (ManualId::Lower, idx, juce::jmin (1.4f, regEnergy * 0.28f) * velScale);
                targetsDirty = true;
            }
        }
    }
    else
    {
        const int idx = midiNote - 36;
        if (idx >= 0 && idx < kNumPedalKeys)
        {
            if (! pedalKeys[static_cast<size_t> (idx)])
            {
                pedalKeys[static_cast<size_t> (idx)] = true;
                pedalKeyLed[static_cast<size_t> (idx)].store (1, std::memory_order_relaxed);
                const float regEnergy = pedalGain16 + pedalGain8;
                if (regEnergy > 0.01f)
                    triggerKeyClick (ManualId::Pedal, idx, juce::jmin (1.0f, regEnergy * 0.30f) * velScale);
                targetsDirty = true;
            }
        }
    }
}

void TonewheelEngine::noteOff (ManualId manual, int midiNote)
{
    const int idx = midiNote - 36;
    if (manual == ManualId::Upper && idx >= 0 && idx < kNumManualKeys)
    {
        if (upperKeys[static_cast<size_t> (idx)])
        {
            upperKeys[static_cast<size_t> (idx)] = false;
            upperKeyLed[static_cast<size_t> (idx)].store (0, std::memory_order_relaxed);
            targetsDirty = true;
        }
    }
    else if (manual == ManualId::Lower && idx >= 0 && idx < kNumManualKeys)
    {
        if (lowerKeys[static_cast<size_t> (idx)])
        {
            lowerKeys[static_cast<size_t> (idx)] = false;
            lowerKeyLed[static_cast<size_t> (idx)].store (0, std::memory_order_relaxed);
            targetsDirty = true;
        }
    }
    else if (manual == ManualId::Pedal && idx >= 0 && idx < kNumPedalKeys)
    {
        if (pedalKeys[static_cast<size_t> (idx)])
        {
            pedalKeys[static_cast<size_t> (idx)] = false;
            pedalKeyLed[static_cast<size_t> (idx)].store (0, std::memory_order_relaxed);
            targetsDirty = true;
        }
    }
}

bool TonewheelEngine::isKeyDown (ManualId manual, int keyIndex0) const noexcept
{
    if (manual == ManualId::Upper && keyIndex0 >= 0 && keyIndex0 < kNumManualKeys)
        return upperKeyLed[static_cast<size_t> (keyIndex0)].load (std::memory_order_relaxed) != 0;
    if (manual == ManualId::Lower && keyIndex0 >= 0 && keyIndex0 < kNumManualKeys)
        return lowerKeyLed[static_cast<size_t> (keyIndex0)].load (std::memory_order_relaxed) != 0;
    if (manual == ManualId::Pedal && keyIndex0 >= 0 && keyIndex0 < kNumPedalKeys)
        return pedalKeyLed[static_cast<size_t> (keyIndex0)].load (std::memory_order_relaxed) != 0;
    return false;
}

void TonewheelEngine::triggerKeyClick (ManualId manual, int keyIndex, float energy) noexcept
{
    if (keyClickAmount <= 0.001f || ! motorRunning)
        return;

    clickRng = clickRng * 1664525u + 1013904223u;
    const int sampleIdx = static_cast<int> ((clickRng >> 16) % static_cast<uint32_t> (kNumClickSamples));

    auto& voice = clickPool[static_cast<size_t> (nextClickPoolSlot)];
    nextClickPoolSlot = (nextClickPoolSlot + 1) % kMaxClickVoices;

    voice.active = true;
    voice.sampleIndex = sampleIdx;
    voice.position = 0.0;
    // Slight pitch variation by keyboard region for natural wood/contact character
    const double pitchShift = 0.88 + 0.24 * (static_cast<double> (keyIndex) / 60.0);
    voice.step = (sampleBank.getClickSampleRate() / sr) * pitchShift;
    voice.gain = 0.14f * keyClickAmount * energy;
    voice.manual = manual;
}

void TonewheelEngine::recomputeWheelTargetGains() noexcept
{
    upperTargetGains.fill (0.0f);
    lowerTargetGains.fill (0.0f);
    pedalTargetGains.fill (0.0f);

    int upperHeldCount = 0;
    for (int k = 0; k < kNumManualKeys; ++k)
    {
        if (! upperKeys[static_cast<size_t> (k)])
            continue;

        ++upperHeldCount;
        for (int d = 0; d < kNumDrawbars; ++d)
        {
            const float g = upperDrawbarGains[static_cast<size_t> (d)];
            if (g <= 0.0f) continue;
            const int w = getManualTonewheelIndex (k, d);
            upperTargetGains[static_cast<size_t> (w)] += g * getWheelTaperGain (w);
        }
    }

    int lowerHeldCount = 0;
    for (int k = 0; k < kNumManualKeys; ++k)
    {
        if (! lowerKeys[static_cast<size_t> (k)])
            continue;

        ++lowerHeldCount;
        for (int d = 0; d < kNumDrawbars; ++d)
        {
            const float g = lowerDrawbarGains[static_cast<size_t> (d)];
            if (g <= 0.0f) continue;
            const int w = getManualTonewheelIndex (k, d);
            lowerTargetGains[static_cast<size_t> (w)] += g * getWheelTaperGain (w);
        }
    }

    for (int p = 0; p < kNumPedalKeys; ++p)
    {
        if (! pedalKeys[static_cast<size_t> (p)])
            continue;

        if (pedalGain16 > 0.0f)
        {
            const int w16 = getPedalTonewheelIndex (p, 0);
            pedalTargetGains[static_cast<size_t> (w16)] += pedalGain16 * getWheelTaperGain (w16);
        }
        if (pedalGain8 > 0.0f)
        {
            const int w8 = getPedalTonewheelIndex (p, 1);
            pedalTargetGains[static_cast<size_t> (w8)] += pedalGain8 * getWheelTaperGain (w8);
        }
    }

    // Authentic Hammond resistive busbar loading (slight per-wheel & multi-key sag)
    const float upperComp = (upperHeldCount > 1) ? (1.0f / (1.0f + 0.045f * static_cast<float> (upperHeldCount - 1))) : 1.0f;
    const float lowerComp = (lowerHeldCount > 1) ? (1.0f / (1.0f + 0.045f * static_cast<float> (lowerHeldCount - 1))) : 1.0f;

    for (int w = 0; w < kNumTonewheels; ++w)
    {
        const auto idx = static_cast<size_t> (w);
        upperTargetGains[idx] = std::tanh (upperTargetGains[idx] * 0.75f) * 1.15f * upperComp;
        lowerTargetGains[idx] = std::tanh (lowerTargetGains[idx] * 0.75f) * 1.15f * lowerComp;
        pedalTargetGains[idx] = std::tanh (pedalTargetGains[idx] * 0.80f) * 1.25f;
    }

    targetsDirty = false;
}

float TonewheelEngine::readTonewheelSample (int wheelIndex0) noexcept
{
    const auto idx = static_cast<size_t> (wheelIndex0);
    const auto& wav = sampleBank.getTonewheelSample (wheelIndex0);
    const int len = static_cast<int> (wav.size());
    if (len < 4)
        return 0.0f;

    double ph = wheelPhases[idx];
    const double inc = wheelPhaseInc[idx] * static_cast<double> (motorSpeed);
    ph += inc;
    if (ph >= 1.0)
        ph -= std::floor (ph);
    wheelPhases[idx] = ph;

    // 4-point cubic Hermite interpolation over periodic tonewheel WAV buffer
    const double pos = ph * static_cast<double> (len);
    const int i1 = static_cast<int> (pos) % len;
    const int i0 = (i1 - 1 + len) % len;
    const int i2 = (i1 + 1) % len;
    const int i3 = (i1 + 2) % len;
    const float f = static_cast<float> (pos - std::floor (pos));

    const float y0 = wav[static_cast<size_t> (i0)];
    const float y1 = wav[static_cast<size_t> (i1)];
    const float y2 = wav[static_cast<size_t> (i2)];
    const float y3 = wav[static_cast<size_t> (i3)];

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * f + c2) * f + c1) * f + c0;
}

void TonewheelEngine::processSample (float& outUpper, float& outLower, float& outPedal) noexcept
{
    if (targetsDirty)
        recomputeWheelTargetGains();

    // Synchronous motor run / coast-down dynamics
    const float targetSpeed = motorRunning ? 1.0f : 0.0f;
    const float speedRate = motorRunning ? 0.00025f : 0.000045f;
    motorSpeed += (targetSpeed - motorSpeed) * speedRate;
    motorGain = juce::jlimit (0.0f, 1.0f, motorSpeed * 1.25f);

    if (motorGain <= 0.0001f)
    {
        outUpper = outLower = outPedal = 0.0f;
        return;
    }

    // Advance all 91 continuous phase-locked tonewheels
    for (int w = 0; w < kNumTonewheels; ++w)
        wheelRawValues[static_cast<size_t> (w)] = readTonewheelSample (w);

    float upperSum = 0.0f;
    float lowerSum = 0.0f;
    float pedalSum = 0.0f;

    const float bleedGain = crosstalkAmount * 0.011f;

    for (int w = 0; w < kNumTonewheels; ++w)
    {
        const auto idx = static_cast<size_t> (w);

        const float uT = upperTargetGains[idx];
        const float lT = lowerTargetGains[idx];
        const float pT = pedalTargetGains[idx];

        upperSmoothGains[idx] += (uT - upperSmoothGains[idx]) * ((uT > upperSmoothGains[idx]) ? riseCoeff : fallCoeff);
        lowerSmoothGains[idx] += (lT - lowerSmoothGains[idx]) * ((lT > lowerSmoothGains[idx]) ? riseCoeff : fallCoeff);
        pedalSmoothGains[idx] += (pT - pedalSmoothGains[idx]) * ((pT > pedalSmoothGains[idx]) ? riseCoeff : fallCoeff);

        const float sample = wheelRawValues[idx];

        // Neighboring tonewheel crosstalk in the same generator compartment (+12 / +1 wheels)
        float bleed = 0.0f;
        if (bleedGain > 0.00001f)
        {
            const int n1 = (w + 12 < kNumTonewheels) ? (w + 12) : (w - 12);
            const int n2 = (w + 1 < kNumTonewheels) ? (w + 1) : (w - 1);
            bleed = (wheelRawValues[static_cast<size_t> (n1)] * 0.65f + wheelRawValues[static_cast<size_t> (n2)] * 0.35f) * bleedGain;
        }

        upperSum += upperSmoothGains[idx] * sample;
        lowerSum += lowerSmoothGains[idx] * sample;
        pedalSum += pedalSmoothGains[idx] * sample;

        // Subtle continuous generator leakage floor whenever any key/drawbar is drawing power
        if (uT > 0.001f) upperSum += bleed;
        if (lT > 0.001f) lowerSum += bleed;
    }

    // Add subtle background motor/generator crosstalk hum when running
    if (bleedGain > 0.00001f)
    {
        upperSum += (wheelRawValues[24] + wheelRawValues[31] * 0.6f + wheelRawValues[48] * 0.4f) * bleedGain * 0.14f;
    }

    // Mix polyphonic multi-sampled 9-bus key clicks
    for (auto& cv : clickPool)
    {
        if (! cv.active) continue;

        const auto& clk = sampleBank.getClickSample (cv.sampleIndex);
        const int len = static_cast<int> (clk.size());
        const int i0 = static_cast<int> (cv.position);
        if (i0 >= len - 1)
        {
            cv.active = false;
            continue;
        }

        const float frac = static_cast<float> (cv.position - i0);
        const float s = (clk[static_cast<size_t> (i0)] + frac * (clk[static_cast<size_t> (i0 + 1)] - clk[static_cast<size_t> (i0)])) * cv.gain;
        cv.position += cv.step;

        if (cv.manual == ManualId::Upper)
            upperSum += s;
        else if (cv.manual == ManualId::Lower)
            lowerSum += s;
        else
            pedalSum += s * 0.6f;
    }

    const float norm = 0.115f * motorGain;
    outUpper = upperSum * norm;
    outLower = lowerSum * norm;
    outPedal = pedalSum * norm;
}

} // namespace vesper::dsp
