#include "SampleBank.h"
#include "BinaryData.h"

namespace vesper::dsp
{

SampleBank::SampleBank()
{
    loadFromBinaryData();
}

bool SampleBank::loadWavResource (const char* resourceName,
                                  std::vector<float>& outLeft,
                                  std::vector<float>* outRight,
                                  double& outSampleRate)
{
    int dataSize = 0;
    const char* rawData = VesperSamples::getNamedResource (resourceName, dataSize);
    if (rawData == nullptr || dataSize <= 0)
        return false;

    auto stream = std::make_unique<juce::MemoryInputStream> (rawData, static_cast<size_t> (dataSize), false);
    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatReader> reader (wavFormat.createReaderFor (stream.release(), true));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int numSamples = static_cast<int> (reader->lengthInSamples);
    const int numChannels = static_cast<int> (reader->numChannels);
    outSampleRate = reader->sampleRate;

    juce::AudioBuffer<float> tmp (numChannels, numSamples);
    if (! reader->read (&tmp, 0, numSamples, 0, true, numChannels > 1))
        return false;

    outLeft.assign (tmp.getReadPointer (0), tmp.getReadPointer (0) + numSamples);
    if (outRight != nullptr)
    {
        const int rCh = (numChannels > 1) ? 1 : 0;
        outRight->assign (tmp.getReadPointer (rCh), tmp.getReadPointer (rCh) + numSamples);
    }

    return true;
}

bool SampleBank::loadFromBinaryData()
{
    bool ok = true;
    double sr = 48000.0;

    for (int i = 0; i < kNumTonewheels; ++i)
    {
        const auto name = juce::String::formatted ("tw_%02d_wav", i + 1);
        if (! loadWavResource (name.toRawUTF8(), tonewheels[static_cast<size_t> (i)], nullptr, sr))
            ok = false;
    }

    for (int i = 0; i < kNumClickSamples; ++i)
    {
        const auto name = juce::String::formatted ("click_%02d_wav", i + 1);
        if (! loadWavResource (name.toRawUTF8(), clicks[static_cast<size_t> (i)], nullptr, clickSampleRate))
            ok = false;
    }

    if (! loadWavResource ("leslie122_horn_ir_wav", hornIR.left, &hornIR.right, hornIR.sampleRate))
        ok = false;

    if (! loadWavResource ("leslie122_drum_ir_wav", drumIR.left, &drumIR.right, drumIR.sampleRate))
        ok = false;

    loaded = ok;
    return loaded;
}

const std::vector<float>& SampleBank::getTonewheelSample (int wheelIndex0) const noexcept
{
    const int idx = juce::jlimit (0, kNumTonewheels - 1, wheelIndex0);
    return tonewheels[static_cast<size_t> (idx)];
}

const std::vector<float>& SampleBank::getClickSample (int clickIndex0) const noexcept
{
    const int idx = juce::jlimit (0, kNumClickSamples - 1, clickIndex0);
    return clicks[static_cast<size_t> (idx)];
}

} // namespace vesper::dsp
