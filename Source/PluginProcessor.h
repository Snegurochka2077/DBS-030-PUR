#pragma once
#include <JuceHeader.h>
#include "SynthEngine.h"
#include "Sequencer.h"

class DBS030PURAudioProcessor : public juce::AudioProcessor
{
public:
    DBS030PURAudioProcessor();
    ~DBS030PURAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DBS-030-PUR"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 100; }
    int getCurrentProgram() override { return sequencer.currentPresetIndex; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    StepSequencer sequencer;

    // Live oscilloscope buffer read by the editor
    static constexpr int scopeSize = 256;
    std::array<float, scopeSize> scopeData{};
    std::atomic<int> scopeWritePos{ 0 };

    // Live state read by UI LEDs
    std::atomic<int> activeStep{ 0 };
    std::atomic<bool> gateLedOn{ false };
    std::atomic<double> currentBpm{ 120.0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    SynthEngine synth;

    double sampleRate = 44100.0;
    double stepSampleCounter = 0.0;
    bool internalGateOpen = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DBS030PURAudioProcessor)
};
