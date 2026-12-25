#include "PluginProcessor.h"
#include "PluginEditor.h"

DBS030PURAudioProcessor::DBS030PURAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

DBS030PURAudioProcessor::~DBS030PURAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout DBS030PURAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back(std::make_unique<juce::AudioParameterFloat>("tune", "Tune", -12.0f, 12.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("cutoff", "Cutoff", 0.0f, 1.0f, 0.45f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("resonance", "Resonance", 0.0f, 1.0f, 0.55f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("envMod", "Envelope", 0.0f, 1.0f, 0.65f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("decay", "Decay", 0.0f, 1.0f, 0.42f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("accent", "Accent", 0.0f, 1.0f, 0.6f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("softAttack", "Soft Attack", 0.0f, 1.0f, 0.05f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("filterTracking", "Filter Tracking", 0.0f, 1.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("drive", "Drive", 0.0f, 1.0f, 0.35f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("tone", "Tone", 0.0f, 1.0f, 0.5f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("driveLevel", "Level", 0.0f, 1.0f, 0.85f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("overdriveOn", "Overdrive On", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("mufflerMode", "Muffler", juce::StringArray{"OFF", "1", "2"}, 0));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("subOscMode", "Sub Osc", juce::StringArray{"OFF", "LOW", "MID", "HIGH"}, 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("waveMode", "Wave", juce::StringArray{"SAW", "OFF", "SQUARE"}, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("tempo", "Tempo", 40.0f, 240.0f, 120.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("slideTime", "Slide Time", 0.0f, 1.0f, 0.5f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("sweepSpeed", "Sweep Speed", juce::StringArray{"SLOW", "NORM", "FAST"}, 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("accentSweep", "Accent Sweep", juce::StringArray{"0", "1", "2"}, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("filterFM", "Filter FM", 0.0f, 1.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("volume", "Volume", 0.0f, 1.0f, 0.8f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("mode", "Mode", juce::StringArray{"TRK WRITE", "TRK PLAY", "PATT PLAY", "PATT WRITE"}, 2));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("patternGroup", "Pattern Group", juce::StringArray{"1", "2", "3", "4", "5", "6", "7"}, 0));

    // Outboard FX Pedal
    p.push_back(std::make_unique<juce::AudioParameterFloat>("delayMix", "Delay", 0.0f, 1.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("reverbMix", "Reverb", 0.0f, 1.0f, 0.0f));

    return { p.begin(), p.end() };
}

void DBS030PURAudioProcessor::prepareToPlay(double sr, int samplesPerBlock)
{
    sampleRate = sr;
    synth.prepare(sr, samplesPerBlock);
}

void DBS030PURAudioProcessor::releaseResources()
{
    synth.reset();
}

bool DBS030PURAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() ||
           layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void DBS030PURAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Handle incoming MIDI notes if played from a controller or DAW
    for (const auto metadata : midiMessages) {
        auto msg = metadata.getMessage();
        if (msg.isNoteOn()) {
            synth.noteOn(static_cast<float>(msg.getNoteNumber()), msg.getVelocity() > 100, false,
                         apvts.getRawParameterValue("slideTime")->load());
            gateLedOn.store(true);
        } else if (msg.isNoteOff()) {
            synth.noteOff();
            gateLedOn.store(false);
        }
    }

    SynthEngine::Params sp;
    sp.tune           = apvts.getRawParameterValue("tune")->load();
    sp.cutoff         = apvts.getRawParameterValue("cutoff")->load();
    sp.resonance      = apvts.getRawParameterValue("resonance")->load();
    sp.envMod         = apvts.getRawParameterValue("envMod")->load();
    sp.decay          = apvts.getRawParameterValue("decay")->load();
    sp.accent         = apvts.getRawParameterValue("accent")->load();
    sp.softAttack     = apvts.getRawParameterValue("softAttack")->load();
    sp.filterTracking = apvts.getRawParameterValue("filterTracking")->load();
    sp.drive          = apvts.getRawParameterValue("drive")->load();
    sp.tone           = apvts.getRawParameterValue("tone")->load();
    sp.driveLevel     = apvts.getRawParameterValue("driveLevel")->load();
    sp.overdriveOn    = apvts.getRawParameterValue("overdriveOn")->load() > 0.5f;
    sp.mufflerMode    = static_cast<int>(apvts.getRawParameterValue("mufflerMode")->load());
    sp.subOscMode     = static_cast<int>(apvts.getRawParameterValue("subOscMode")->load());
    sp.waveMode       = static_cast<int>(apvts.getRawParameterValue("waveMode")->load());
    sp.slideTime      = apvts.getRawParameterValue("slideTime")->load();
    sp.sweepSpeed     = static_cast<int>(apvts.getRawParameterValue("sweepSpeed")->load());
    sp.accentSweep    = static_cast<int>(apvts.getRawParameterValue("accentSweep")->load());
    sp.filterFM       = apvts.getRawParameterValue("filterFM")->load();
    sp.volume         = apvts.getRawParameterValue("volume")->load();
    sp.delayMix       = apvts.getRawParameterValue("delayMix")->load();
    sp.reverbMix      = apvts.getRawParameterValue("reverbMix")->load();

    float bpm = apvts.getRawParameterValue("tempo")->load();
    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            if (pos->getBpm().hasValue())
                bpm = static_cast<float>(*pos->getBpm());
        }
    }
    currentBpm.store(bpm);

    double samplesPer16th = (60.0 / juce::jmax(30.0f, bpm)) * 0.25 * sampleRate;
    int numSamples = buffer.getNumSamples();
    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i) {
        if (sequencer.isRunning) {
            if (stepSampleCounter <= 0.0) {
                auto& pat = sequencer.current();
                int s = sequencer.currentStep % pat.length;
                activeStep.store(s);
                const auto& step = pat.steps[static_cast<size_t>(s)];
                if (step.gate) {
                    synth.noteOn(static_cast<float>(step.midiNote), step.accent, step.slide, sp.slideTime);
                    internalGateOpen = true;
                    gateLedOn.store(true);
                } else {
                    synth.noteOff();
                    internalGateOpen = false;
                    gateLedOn.store(false);
                }
                sequencer.currentStep = (s + 1) % pat.length;
                stepSampleCounter += samplesPer16th;
            }
            if (internalGateOpen && stepSampleCounter < samplesPer16th * 0.35) {
                auto& pat = sequencer.current();
                int prevStep = (sequencer.currentStep - 1 + pat.length) % pat.length;
                if (!pat.steps[static_cast<size_t>(prevStep)].slide) {
                    synth.noteOff();
                    internalGateOpen = false;
                    gateLedOn.store(false);
                }
            }
            stepSampleCounter -= 1.0;
        }

        float sample = synth.processSample(sp);
        left[i] = sample;
        if (right != nullptr) right[i] = sample;

        int wp = scopeWritePos.load();
        scopeData[static_cast<size_t>(wp)] = sample;
        scopeWritePos.store((wp + 1) % scopeSize);
    }

    synth.processOutboardFX(buffer, sp.delayMix, sp.reverbMix);
}

void DBS030PURAudioProcessor::setCurrentProgram(int index)
{
    sequencer.currentPresetIndex = juce::jlimit(0, StepSequencer::kNumPresets - 1, index);
    sequencer.currentStep = 0;
}

const juce::String DBS030PURAudioProcessor::getProgramName(int index)
{
    if (index >= 0 && index < StepSequencer::kNumPresets)
        return sequencer.presets[static_cast<size_t>(index)].name;
    return {};
}

void DBS030PURAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    if (index >= 0 && index < StepSequencer::kNumPresets)
        sequencer.presets[static_cast<size_t>(index)].name = newName;
}

void DBS030PURAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void DBS030PURAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* DBS030PURAudioProcessor::createEditor()
{
    return new DBS030PURAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DBS030PURAudioProcessor();
}
