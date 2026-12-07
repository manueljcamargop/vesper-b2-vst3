#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace vesper
{

namespace
{
constexpr const char* kDrawbarFootages[9] = {
    "16'", "5 1/3'", "8'", "4'", "2 2/3'", "2'", "1 3/5'", "1 1/3'", "1'"
};
} // namespace

VesperB2AudioProcessor::VesperB2AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VesperB2State", createParameterLayout()),
      engine (sampleBank),
      leslie (sampleBank)
{
    for (int i = 0; i < dsp::kNumDrawbars; ++i)
    {
        upperAParams[static_cast<size_t> (i)] = apvts.getRawParameterValue ("upperA_" + juce::String (i));
        upperBParams[static_cast<size_t> (i)] = apvts.getRawParameterValue ("upperB_" + juce::String (i));
        lowerAParams[static_cast<size_t> (i)] = apvts.getRawParameterValue ("lowerA_" + juce::String (i));
        lowerBParams[static_cast<size_t> (i)] = apvts.getRawParameterValue ("lowerB_" + juce::String (i));
    }

    pedal16Param      = apvts.getRawParameterValue ("pedal_0");
    pedal8Param       = apvts.getRawParameterValue ("pedal_1");
    upperPresetParam  = apvts.getRawParameterValue ("upperPreset");
    lowerPresetParam  = apvts.getRawParameterValue ("lowerPreset");
    vibratoModeParam  = apvts.getRawParameterValue ("vibratoMode");
    vibratoUpperParam = apvts.getRawParameterValue ("vibratoUpper");
    vibratoLowerParam = apvts.getRawParameterValue ("vibratoLower");
    motorRunParam     = apvts.getRawParameterValue ("motorRun");
    swellParam        = apvts.getRawParameterValue ("swell");
    masterVolParam    = apvts.getRawParameterValue ("masterVolume");
    leslieOnParam     = apvts.getRawParameterValue ("leslieOn");
    leslieSpeedParam  = apvts.getRawParameterValue ("leslieSpeed");
    tubeDriveParam    = apvts.getRawParameterValue ("tubeDrive");
    keyClickParam     = apvts.getRawParameterValue ("keyClick");
    crosstalkParam    = apvts.getRawParameterValue ("crosstalk");
    reverbParam       = apvts.getRawParameterValue ("reverb");
    midiModeParam     = apvts.getRawParameterValue ("midiMode");
    splitNoteParam    = apvts.getRawParameterValue ("splitNote");

    applyFactoryPreset (0);
}

VesperB2AudioProcessor::~VesperB2AudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout VesperB2AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    const std::array<int, 9> defUpperA { 8, 8, 8, 6, 0, 0, 0, 0, 0 };
    const std::array<int, 9> defUpperB { 8, 8, 8, 0, 0, 0, 0, 0, 0 };
    const std::array<int, 9> defLowerA { 8, 3, 8, 0, 0, 0, 0, 0, 0 };
    const std::array<int, 9> defLowerB { 0, 0, 8, 4, 2, 0, 0, 0, 0 };

    for (int i = 0; i < dsp::kNumDrawbars; ++i)
    {
        const auto foot = juce::String (kDrawbarFootages[i]);
        params.push_back (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { "upperA_" + juce::String (i), 1 },
            "Upper A# " + foot, 0, 8, defUpperA[static_cast<size_t> (i)]));
        params.push_back (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { "upperB_" + juce::String (i), 1 },
            "Upper B " + foot, 0, 8, defUpperB[static_cast<size_t> (i)]));
        params.push_back (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { "lowerA_" + juce::String (i), 1 },
            "Lower A# " + foot, 0, 8, defLowerA[static_cast<size_t> (i)]));
        params.push_back (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { "lowerB_" + juce::String (i), 1 },
            "Lower B " + foot, 0, 8, defLowerB[static_cast<size_t> (i)]));
    }

    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "pedal_0", 1 }, "Pedal 16'", 0, 8, 6));
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "pedal_1", 1 }, "Pedal 8'", 0, 8, 4));

    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "upperPreset", 1 }, "Upper Preset Key", 0, 11, 11));
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "lowerPreset", 1 }, "Lower Preset Key", 0, 11, 11));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "vibratoMode", 1 }, "Vibrato/Chorus Mode",
        juce::StringArray { "V1", "C1", "V2", "C2", "V3", "C3" }, 5));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "vibratoUpper", 1 }, "Vibrato Upper (Swell)", true));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "vibratoLower", 1 }, "Vibrato Lower (Great)", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "motorRun", 1 }, "Run Motor", true));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "swell", 1 }, "Expression Swell",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.88f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "masterVolume", 1 }, "Master Volume",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.78f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "leslieOn", 1 }, "Leslie 122 Cabinet", true));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "leslieSpeed", 1 }, "Leslie Rotor Speed",
        juce::StringArray { "Slow", "Stop", "Fast" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tubeDrive", 1 }, "Tube Preamp Drive",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.22f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "keyClick", 1 }, "Key Click",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.48f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "crosstalk", 1 }, "Tonewheel Crosstalk",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.30f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverb", 1 }, "Spring Reverb",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.18f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "midiMode", 1 }, "MIDI Routing",
        juce::StringArray { "Split Keyboard", "Multi-Ch (1/2/3)", "Upper Only" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "splitNote", 1 }, "Split Note", 36, 84, 60));

    return { params.begin(), params.end() };
}

bool VesperB2AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void VesperB2AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate);
    upperVibrato.prepare (sampleRate);
    lowerVibrato.prepare (sampleRate);
    tubePreamp.prepare (sampleRate);
    leslie.prepare (sampleRate, samplesPerBlock);
    springReverb.prepare (sampleRate);

    midiCollector.reset (sampleRate);
    syncParametersToDsp();
}

void VesperB2AudioProcessor::releaseResources()
{
    engine.reset();
    upperVibrato.reset();
    lowerVibrato.reset();
    tubePreamp.reset();
    leslie.reset();
    springReverb.reset();
}

void VesperB2AudioProcessor::sendVirtualNote (dsp::ManualId manual, int midiNote, bool isNoteOn)
{
    const int channel = (manual == dsp::ManualId::Upper) ? 1
                      : (manual == dsp::ManualId::Lower) ? 2 : 3;

    // Tag virtual keyboard messages on channels 14..16 so split mode never overrides manual choice
    const int virtualChannel = 14 + static_cast<int> (manual);
    juce::ignoreUnused (channel);

    auto msg = isNoteOn
        ? juce::MidiMessage::noteOn (virtualChannel, midiNote, 0.85f)
        : juce::MidiMessage::noteOff (virtualChannel, midiNote, 0.0f);
    msg.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    midiCollector.addMessageToQueue (msg);
}

void VesperB2AudioProcessor::handleMidiMessage (const juce::MidiMessage& msg)
{
    const int ch = msg.getChannel();
    const int mode = static_cast<int> (midiModeParam->load (std::memory_order_relaxed));
    const int split = static_cast<int> (splitNoteParam->load (std::memory_order_relaxed));

    if (msg.isNoteOn() || msg.isNoteOff())
    {
        const int note = msg.getNoteNumber();
        const bool isOn = msg.isNoteOn() && msg.getVelocity() > 0;
        const float vel = msg.getFloatVelocity();

        dsp::ManualId target = dsp::ManualId::Upper;
        int mappedNote = note;

        // Virtual GUI keyboard channels (14=Upper, 15=Lower, 16=Pedal)
        if (ch == 14)
            target = dsp::ManualId::Upper;
        else if (ch == 15)
            target = dsp::ManualId::Lower;
        else if (ch == 16)
            target = dsp::ManualId::Pedal;
        else if (mode == 1) // Multi-Channel: Ch1=Upper, Ch2=Lower, Ch3=Pedal
        {
            if (ch == 2)      target = dsp::ManualId::Lower;
            else if (ch == 3) target = dsp::ManualId::Pedal;
            else              target = dsp::ManualId::Upper;
        }
        else if (mode == 2) // Upper Only
        {
            target = dsp::ManualId::Upper;
        }
        else // Split mode
        {
            if (ch == 3)
            {
                target = dsp::ManualId::Pedal;
            }
            else if (note < 36)
            {
                target = dsp::ManualId::Pedal;
                mappedNote = note + 12; // C1..B1 -> C2..B2 pedalboard
            }
            else if (note < split)
            {
                target = dsp::ManualId::Lower;
            }
            else
            {
                target = dsp::ManualId::Upper;
            }
        }

        if (isOn)
            engine.noteOn (target, mappedNote, vel);
        else
            engine.noteOff (target, mappedNote);

        return;
    }

    if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        engine.allNotesOff();
        return;
    }

    if (msg.isController())
    {
        const int cc = msg.getControllerNumber();
        const int val = msg.getControllerValue();
        if (cc == 1) // Mod wheel -> Leslie Slow/Fast
        {
            const int spd = (val >= 64) ? 2 : 0;
            if (auto* p = apvts.getParameter ("leslieSpeed"))
                p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (spd)));
        }
        else if (cc == 11 || cc == 7) // Expression / Volume -> Swell Pedal
        {
            if (auto* p = apvts.getParameter ("swell"))
                p->setValueNotifyingHost (static_cast<float> (val) / 127.0f);
        }
        return;
    }

    if (msg.isProgramChange())
    {
        const int prog = msg.getProgramChangeNumber();
        if (prog >= 0 && prog < getNumPrograms())
            setCurrentProgram (prog);
    }
}

void VesperB2AudioProcessor::syncParametersToDsp()
{
    const int uPre = juce::jlimit (0, 11, static_cast<int> (std::lround (upperPresetParam->load (std::memory_order_relaxed))));
    const int lPre = juce::jlimit (0, 11, static_cast<int> (std::lround (lowerPresetParam->load (std::memory_order_relaxed))));

    std::array<int, dsp::kNumDrawbars> uSteps {};
    if (uPre == 10)
    {
        for (int i = 0; i < dsp::kNumDrawbars; ++i)
            uSteps[static_cast<size_t> (i)] = static_cast<int> (std::lround (upperAParams[static_cast<size_t> (i)]->load (std::memory_order_relaxed)));
    }
    else if (uPre == 11)
    {
        for (int i = 0; i < dsp::kNumDrawbars; ++i)
            uSteps[static_cast<size_t> (i)] = static_cast<int> (std::lround (upperBParams[static_cast<size_t> (i)]->load (std::memory_order_relaxed)));
    }
    else
    {
        uSteps = presets::getUpperManualPresetKeys()[static_cast<size_t> (uPre)].drawbars;
    }

    std::array<int, dsp::kNumDrawbars> lSteps {};
    if (lPre == 10)
    {
        for (int i = 0; i < dsp::kNumDrawbars; ++i)
            lSteps[static_cast<size_t> (i)] = static_cast<int> (std::lround (lowerAParams[static_cast<size_t> (i)]->load (std::memory_order_relaxed)));
    }
    else if (lPre == 11)
    {
        for (int i = 0; i < dsp::kNumDrawbars; ++i)
            lSteps[static_cast<size_t> (i)] = static_cast<int> (std::lround (lowerBParams[static_cast<size_t> (i)]->load (std::memory_order_relaxed)));
    }
    else
    {
        lSteps = presets::getLowerManualPresetKeys()[static_cast<size_t> (lPre)].drawbars;
    }

    engine.setUpperDrawbars (uSteps);
    engine.setLowerDrawbars (lSteps);
    engine.setPedalDrawbars (static_cast<int> (std::lround (pedal16Param->load (std::memory_order_relaxed))),
                             static_cast<int> (std::lround (pedal8Param->load (std::memory_order_relaxed))));

    engine.setKeyClickAmount (keyClickParam->load (std::memory_order_relaxed));
    engine.setCrosstalkAmount (crosstalkParam->load (std::memory_order_relaxed));
    engine.setMotorRunning (motorRunParam->load (std::memory_order_relaxed) >= 0.5f);

    const auto vibMode = static_cast<dsp::VibratoMode> (juce::jlimit (0, 5, static_cast<int> (std::lround (vibratoModeParam->load (std::memory_order_relaxed)))));
    upperVibrato.setMode (vibMode);
    lowerVibrato.setMode (vibMode);

    tubePreamp.setDrive (tubeDriveParam->load (std::memory_order_relaxed));
    leslie.setEnabled (leslieOnParam->load (std::memory_order_relaxed) >= 0.5f);
    leslie.setSpeed (static_cast<dsp::LeslieSpeed> (juce::jlimit (0, 2, static_cast<int> (std::lround (leslieSpeedParam->load (std::memory_order_relaxed))))));
    springReverb.setAmount (reverbParam->load (std::memory_order_relaxed));
}

void VesperB2AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numOutChannels = getTotalNumOutputChannels();
    buffer.clear();

    // Merge virtual GUI notes with incoming host MIDI
    midiCollector.removeNextBlockOfMessages (midiMessages, numSamples);
    syncParametersToDsp();

    const bool vibUpperOn = vibratoUpperParam->load (std::memory_order_relaxed) >= 0.5f;
    const bool vibLowerOn = vibratoLowerParam->load (std::memory_order_relaxed) >= 0.5f;
    const float targetSwell = swellParam->load (std::memory_order_relaxed);
    const float targetMaster = masterVolParam->load (std::memory_order_relaxed);

    auto midiIt = midiMessages.cbegin();

    auto* outL = buffer.getWritePointer (0);
    auto* outR = (numOutChannels > 1) ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        while (midiIt != midiMessages.cend() && (*midiIt).samplePosition <= i)
        {
            handleMidiMessage ((*midiIt).getMessage());
            ++midiIt;
        }

        float upper = 0.0f, lower = 0.0f, pedal = 0.0f;
        engine.processSample (upper, lower, pedal);

        if (vibUpperOn)
            upper = upperVibrato.processSample (upper);
        if (vibLowerOn)
            lower = lowerVibrato.processSample (lower);

        smoothSwell  += (targetSwell  - smoothSwell)  * 0.002f;
        smoothMaster += (targetMaster - smoothMaster) * 0.002f;

        // Authentic Hammond compensated Swell pedal curve (minimum floor ~ -22 dB, smooth taper)
        const float swellCurve = 0.08f + 0.92f * (smoothSwell * smoothSwell);
        const float organMono = (upper + lower + pedal * (0.45f + 0.55f * swellCurve)) * swellCurve;

        const float preamped = tubePreamp.processSample (organMono);
        outL[i] = preamped;
        if (outR != nullptr)
            outR[i] = preamped;
    }

    while (midiIt != midiMessages.cend())
    {
        handleMidiMessage ((*midiIt).getMessage());
        ++midiIt;
    }

    if (numOutChannels >= 2)
    {
        leslie.processBlock (buffer);
        springReverb.processBlock (buffer);
    }

    const float masterGain = smoothMaster * 1.15f;
    for (int ch = 0; ch < numOutChannels; ++ch)
    {
        auto* ptr = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            // Gentle transparent protection limiter
            ptr[i] = std::tanh (ptr[i] * masterGain * 0.85f) * 1.12f;
        }
    }
}

int VesperB2AudioProcessor::getNumPrograms()
{
    return static_cast<int> (presets::getFactoryPresets().size());
}

int VesperB2AudioProcessor::getCurrentProgram()
{
    return currentProgramIndex.load (std::memory_order_relaxed);
}

void VesperB2AudioProcessor::setCurrentProgram (int index)
{
    applyFactoryPreset (index);
}

const juce::String VesperB2AudioProcessor::getProgramName (int index)
{
    const auto& list = presets::getFactoryPresets();
    if (index >= 0 && index < static_cast<int> (list.size()))
        return list[static_cast<size_t> (index)].name;
    return {};
}

void VesperB2AudioProcessor::changeProgramName (int, const juce::String&)
{
}

void VesperB2AudioProcessor::setIntParam (const juce::String& paramId, int value)
{
    if (auto* p = apvts.getParameter (paramId))
        p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (value)));
}

void VesperB2AudioProcessor::setFloatParam (const juce::String& paramId, float value)
{
    if (auto* p = apvts.getParameter (paramId))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void VesperB2AudioProcessor::setBoolParam (const juce::String& paramId, bool value)
{
    if (auto* p = apvts.getParameter (paramId))
        p->setValueNotifyingHost (value ? 1.0f : 0.0f);
}

void VesperB2AudioProcessor::applyFactoryPreset (int presetIndex)
{
    const auto& list = presets::getFactoryPresets();
    if (list.empty())
        return;

    const int idx = juce::jlimit (0, static_cast<int> (list.size()) - 1, presetIndex);
    const auto& preset = list[static_cast<size_t> (idx)];
    currentProgramIndex.store (idx, std::memory_order_relaxed);

    for (int i = 0; i < dsp::kNumDrawbars; ++i)
    {
        setIntParam ("upperA_" + juce::String (i), preset.upperA[static_cast<size_t> (i)]);
        setIntParam ("upperB_" + juce::String (i), preset.upperB[static_cast<size_t> (i)]);
        setIntParam ("lowerA_" + juce::String (i), preset.lowerA[static_cast<size_t> (i)]);
        setIntParam ("lowerB_" + juce::String (i), preset.lowerB[static_cast<size_t> (i)]);
    }

    setIntParam ("pedal_0", preset.pedal16);
    setIntParam ("pedal_1", preset.pedal8);
    setIntParam ("upperPreset", preset.upperPresetKey);
    setIntParam ("lowerPreset", preset.lowerPresetKey);
    setIntParam ("vibratoMode", static_cast<int> (preset.vibratoMode));
    setBoolParam ("vibratoUpper", preset.vibratoUpper);
    setBoolParam ("vibratoLower", preset.vibratoLower);
    setBoolParam ("leslieOn", preset.leslieOn);
    setIntParam ("leslieSpeed", static_cast<int> (preset.leslieSpeed));
    setFloatParam ("tubeDrive", preset.tubeDrive);
    setFloatParam ("keyClick", preset.keyClick);
    setFloatParam ("crosstalk", preset.crosstalk);
    setFloatParam ("reverb", preset.reverb);
    setFloatParam ("swell", preset.swell);
}

void VesperB2AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgramIndex.load (std::memory_order_relaxed), nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VesperB2AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xmlState);
        currentProgramIndex.store (tree.getProperty ("currentProgram", 0), std::memory_order_relaxed);
        apvts.replaceState (tree);
    }
}

juce::AudioProcessorEditor* VesperB2AudioProcessor::createEditor()
{
    return new VesperB2AudioProcessorEditor (*this);
}

} // namespace vesper

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new vesper::VesperB2AudioProcessor();
}
