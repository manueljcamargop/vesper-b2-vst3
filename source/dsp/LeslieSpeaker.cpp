#include "LeslieSpeaker.h"
#include <cmath>

namespace vesper::dsp
{

void LeslieSpeaker::Biquad::setLowpass (double sr, double fc, double q)
{
    const double w0 = 2.0 * juce::MathConstants<double>::pi * fc / sr;
    const double cosW = std::cos (w0);
    const double alpha = std::sin (w0) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = static_cast<float> (((1.0 - cosW) * 0.5) / a0);
    b1 = static_cast<float> ((1.0 - cosW) / a0);
    b2 = b0;
    a1 = static_cast<float> ((-2.0 * cosW) / a0);
    a2 = static_cast<float> ((1.0 - alpha) / a0);
}

void LeslieSpeaker::Biquad::setHighpass (double sr, double fc, double q)
{
    const double w0 = 2.0 * juce::MathConstants<double>::pi * fc / sr;
    const double cosW = std::cos (w0);
    const double alpha = std::sin (w0) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = static_cast<float> (((1.0 + cosW) * 0.5) / a0);
    b1 = static_cast<float> (-(1.0 + cosW) / a0);
    b2 = b0;
    a1 = static_cast<float> ((-2.0 * cosW) / a0);
    a2 = static_cast<float> ((1.0 - alpha) / a0);
}

LeslieSpeaker::LeslieSpeaker (const SampleBank& bank)
    : sampleBank (bank)
{
}

void LeslieSpeaker::prepare (double sampleRate, int maxBlockSize)
{
    sr = (sampleRate > 8000.0) ? sampleRate : 48000.0;
    const int block = juce::jmax (64, maxBlockSize);

    // 800 Hz Linkwitz-Riley 4th-order crossover (cascaded Q=0.7071 Butterworth stages)
    constexpr double kButterQ = 0.7071067811865476;
    lp1.setLowpass (sr, 800.0, kButterQ);
    lp2.setLowpass (sr, 800.0, kButterQ);
    hp1.setHighpass (sr, 800.0, kButterQ);
    hp2.setHighpass (sr, 800.0, kButterQ);

    juce::dsp::ProcessSpec spec { sr, static_cast<juce::uint32> (block), 2 };
    hornConvolver.prepare (spec);
    drumConvolver.prepare (spec);

    hornBuffer.setSize (2, block, false, true, true);
    drumBuffer.setSize (2, block, false, true, true);

    if (! irsLoaded && sampleBank.isLoaded())
    {
        const auto& hIR = sampleBank.getHornIR();
        if (! hIR.left.empty())
        {
            juce::AudioBuffer<float> hBuf (2, static_cast<int> (hIR.left.size()));
            hBuf.copyFrom (0, 0, hIR.left.data(), static_cast<int> (hIR.left.size()));
            hBuf.copyFrom (1, 0, hIR.right.data(), static_cast<int> (hIR.right.size()));
            hornConvolver.loadImpulseResponse (std::move (hBuf), hIR.sampleRate,
                                               juce::dsp::Convolution::Stereo::yes,
                                               juce::dsp::Convolution::Trim::no,
                                               juce::dsp::Convolution::Normalise::yes);
        }

        const auto& dIR = sampleBank.getDrumIR();
        if (! dIR.left.empty())
        {
            juce::AudioBuffer<float> dBuf (2, static_cast<int> (dIR.left.size()));
            dBuf.copyFrom (0, 0, dIR.left.data(), static_cast<int> (dIR.left.size()));
            dBuf.copyFrom (1, 0, dIR.right.data(), static_cast<int> (dIR.right.size()));
            drumConvolver.loadImpulseResponse (std::move (dBuf), dIR.sampleRate,
                                               juce::dsp::Convolution::Stereo::yes,
                                               juce::dsp::Convolution::Trim::no,
                                               juce::dsp::Convolution::Normalise::yes);
        }

        irsLoaded = true;
    }

    reset();
}

void LeslieSpeaker::reset()
{
    lp1.reset();
    lp2.reset();
    hp1.reset();
    hp2.reset();
    hornDelayBuf.fill (0.0f);
    drumDelayBuf.fill (0.0f);
    hornWritePos = 0;
    drumWritePos = 0;
    hornConvolver.reset();
    drumConvolver.reset();
}

float LeslieSpeaker::readDelayCubic (const std::array<float, 256>& buf, int writeIdx, float delaySamples) const noexcept
{
    constexpr int kMask = 255;
    float readPos = static_cast<float> (writeIdx) - juce::jlimit (1.0f, 240.0f, delaySamples);
    while (readPos < 0.0f)
        readPos += 256.0f;

    const int i1 = static_cast<int> (readPos) & kMask;
    const int i0 = (i1 - 1) & kMask;
    const int i2 = (i1 + 1) & kMask;
    const int i3 = (i1 + 2) & kMask;
    const float f = readPos - std::floor (readPos);

    const float y0 = buf[static_cast<size_t> (i0)];
    const float y1 = buf[static_cast<size_t> (i1)];
    const float y2 = buf[static_cast<size_t> (i2)];
    const float y3 = buf[static_cast<size_t> (i3)];

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + c0;
}

void LeslieSpeaker::processBlock (juce::AudioBuffer<float>& stereoBuffer)
{
    if (! enabled)
        return;

    const int numSamples = stereoBuffer.getNumSamples();
    if (numSamples <= 0)
        return;

    if (hornBuffer.getNumSamples() < numSamples)
        hornBuffer.setSize (2, numSamples, false, false, true);
    if (drumBuffer.getNumSamples() < numSamples)
        drumBuffer.setSize (2, numSamples, false, false, true);

    double targetHornHz = 0.82;
    double targetDrumHz = 0.68;
    if (speed == LeslieSpeed::Stop)
    {
        targetHornHz = 0.0;
        targetDrumHz = 0.0;
    }
    else if (speed == LeslieSpeed::Fast)
    {
        targetHornHz = 6.85;
        targetDrumHz = 5.95;
    }

    // Authentic mechanical rotor inertia (Horn spins up/down faster than heavy Bass Drum)
    const double hornRate = (targetHornHz > hornFreqHz) ? (1.0 / (0.55 * sr)) : (1.0 / (0.85 * sr));
    const double drumRate = (targetDrumHz > drumFreqHz) ? (1.0 / (1.85 * sr)) : (1.0 / (2.40 * sr));

    auto* inL = stereoBuffer.getReadPointer (0);
    auto* hornL = hornBuffer.getWritePointer (0);
    auto* hornR = hornBuffer.getWritePointer (1);
    auto* drumL = drumBuffer.getWritePointer (0);
    auto* drumR = drumBuffer.getWritePointer (1);

    constexpr double twoPi = juce::MathConstants<double>::twoPi;
    const float baseHornDly = static_cast<float> (0.0012 * sr);
    const float modHornDly  = static_cast<float> (0.00046 * sr);
    const float baseDrumDly = static_cast<float> (0.0010 * sr);
    const float modDrumDly  = static_cast<float> (0.00020 * sr);

    for (int i = 0; i < numSamples; ++i)
    {
        const float mono = inL[i];

        // Crossover split
        const float low  = lp2.process (lp1.process (mono));
        const float high = hp2.process (hp1.process (mono));

        // Update rotor speeds and angles
        hornFreqHz += (targetHornHz - hornFreqHz) * hornRate;
        drumFreqHz += (targetDrumHz - drumFreqHz) * drumRate;

        hornAngle += twoPi * hornFreqHz / sr;
        if (hornAngle >= twoPi) hornAngle -= twoPi;

        drumAngle += twoPi * drumFreqHz / sr;
        if (drumAngle >= twoPi) drumAngle -= twoPi;

        // Write delay lines
        hornDelayBuf[static_cast<size_t> (hornWritePos)] = high;
        drumDelayBuf[static_cast<size_t> (drumWritePos)] = low;

        // Stereo binaural mic angles (±55 deg for horn, ±45 deg for drum)
        const float hAngL = static_cast<float> (hornAngle - 0.96);
        const float hAngR = static_cast<float> (hornAngle + 0.96);
        const float dAngL = static_cast<float> (drumAngle - 0.78);
        const float dAngR = static_cast<float> (drumAngle + 0.78);

        // Directional horn dispersion + cabinet rear reflection
        const float hAmpL = 0.62f + 0.34f * std::cos (hAngL) + 0.08f * std::cos (2.0f * hAngL);
        const float hAmpR = 0.62f + 0.34f * std::cos (hAngR) + 0.08f * std::cos (2.0f * hAngR);

        const float dAmpL = 0.76f + 0.22f * std::cos (dAngL);
        const float dAmpR = 0.76f + 0.22f * std::cos (dAngR);

        // Doppler pitch shift via delay modulation
        const float hDlyL = baseHornDly + modHornDly * std::sin (hAngL);
        const float hDlyR = baseHornDly + modHornDly * std::sin (hAngR);
        const float dDlyL = baseDrumDly + modDrumDly * std::sin (dAngL);
        const float dDlyR = baseDrumDly + modDrumDly * std::sin (dAngR);

        hornL[i] = readDelayCubic (hornDelayBuf, hornWritePos, hDlyL) * hAmpL;
        hornR[i] = readDelayCubic (hornDelayBuf, hornWritePos, hDlyR) * hAmpR;
        drumL[i] = readDelayCubic (drumDelayBuf, drumWritePos, dDlyL) * dAmpL;
        drumR[i] = readDelayCubic (drumDelayBuf, drumWritePos, dDlyR) * dAmpR;

        hornWritePos = (hornWritePos + 1) & 255;
        drumWritePos = (drumWritePos + 1) & 255;
    }

    hornFreqDisplay.store (static_cast<float> (hornFreqHz), std::memory_order_relaxed);
    drumFreqDisplay.store (static_cast<float> (drumFreqHz), std::memory_order_relaxed);
    hornAngleDisplay.store (static_cast<float> (hornAngle), std::memory_order_relaxed);

    // Convolve horn & drum bands with sampled wooden Leslie 122 cabinet IRs (blended with direct rotor)
    if (hornConvolver.getCurrentIRSize() > 0)
    {
        juce::dsp::AudioBlock<float> hBlock (hornBuffer.getArrayOfWritePointers(), 2, static_cast<size_t> (numSamples));
        juce::dsp::ProcessContextReplacing<float> hCtx (hBlock);
        hornConvolver.process (hCtx);
    }

    if (drumConvolver.getCurrentIRSize() > 0)
    {
        juce::dsp::AudioBlock<float> dBlock (drumBuffer.getArrayOfWritePointers(), 2, static_cast<size_t> (numSamples));
        juce::dsp::ProcessContextReplacing<float> dCtx (dBlock);
        drumConvolver.process (dCtx);
    }

    auto* outL = stereoBuffer.getWritePointer (0);
    auto* outR = stereoBuffer.getWritePointer (1);
    for (int i = 0; i < numSamples; ++i)
    {
        outL[i] = hornL[i] * 1.15f + drumL[i] * 1.10f;
        outR[i] = hornR[i] * 1.15f + drumR[i] * 1.10f;
    }
}

} // namespace vesper::dsp
