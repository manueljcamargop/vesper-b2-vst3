#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp/SampleBank.h"
#include "dsp/TonewheelEngine.h"
#include "dsp/ScannerVibrato.h"
#include "dsp/TubePreamp.h"
#include "dsp/LeslieSpeaker.h"
#include "dsp/SpringReverb.h"
#include "presets/Presets.h"

namespace vesper
{

class VesperB2AudioProcessor : public juce::AudioProcessor
{
public:
    VesperB2AudioProcessor();
    ~VesperB2AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const dsp::TonewheelEngine& getEngine() const noexcept { return engine; }
    const dsp::LeslieSpeaker& getLeslie() const noexcept { return leslie; }
    const dsp::SampleBank& getSampleBank() const noexcept { return sampleBank; }

    // Safe GUI note auditioning
    void sendVirtualNote (dsp::ManualId manual, int midiNote, bool isNoteOn);

    // Load curated factory preset index (0..N-1)
    void applyFactoryPreset (int presetIndex);
    int getCurrentPresetIndex() const noexcept { return currentProgramIndex.load (std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void syncParametersToDsp();
    void handleMidiMessage (const juce::MidiMessage& msg);
    void setIntParam (const juce::String& paramId, int value);
    void setFloatParam (const juce::String& paramId, float value);
    void setBoolParam (const juce::String& paramId, bool value);

    juce::AudioProcessorValueTreeState apvts;

    dsp::SampleBank sampleBank;
    dsp::TonewheelEngine engine;
    dsp::ScannerVibrato upperVibrato;
    dsp::ScannerVibrato lowerVibrato;
    dsp::TubePreamp tubePreamp;
    dsp::LeslieSpeaker leslie;
    dsp::SpringReverb springReverb;

    juce::MidiMessageCollector midiCollector;

    // Swell pedal smoothing
    float smoothSwell = 0.88f;
    float smoothMaster = 0.78f;

    std::atomic<int> currentProgramIndex { 0 };

    // Cached atomic parameter pointers
    std::array<std::atomic<float>*, dsp::kNumDrawbars> upperAParams {};
    std::array<std::atomic<float>*, dsp::kNumDrawbars> upperBParams {};
    std::array<std::atomic<float>*, dsp::kNumDrawbars> lowerAParams {};
    std::array<std::atomic<float>*, dsp::kNumDrawbars> lowerBParams {};
    std::atomic<float>* pedal16Param = nullptr;
    std::atomic<float>* pedal8Param  = nullptr;

    std::atomic<float>* upperPresetParam  = nullptr;
    std::atomic<float>* lowerPresetParam  = nullptr;
    std::atomic<float>* vibratoModeParam  = nullptr;
    std::atomic<float>* vibratoUpperParam = nullptr;
    std::atomic<float>* vibratoLowerParam = nullptr;
    std::atomic<float>* motorRunParam     = nullptr;
    std::atomic<float>* swellParam        = nullptr;
    std::atomic<float>* masterVolParam    = nullptr;
    std::atomic<float>* leslieOnParam     = nullptr;
    std::atomic<float>* leslieSpeedParam  = nullptr;
    std::atomic<float>* tubeDriveParam    = nullptr;
    std::atomic<float>* keyClickParam     = nullptr;
    std::atomic<float>* crosstalkParam    = nullptr;
    std::atomic<float>* reverbParam       = nullptr;
    std::atomic<float>* midiModeParam     = nullptr;
    std::atomic<float>* splitNoteParam    = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VesperB2AudioProcessor)
};

} // namespace vesper
