#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "CustomLookAndFeel.h"

class DBS030PURAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit DBS030PURAudioProcessorEditor(DBS030PURAudioProcessor&);
    ~DBS030PURAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    DBS030PURAudioProcessor& audioProcessor;
    DBSLookAndFeel lnf;

    // Rotary knob helper
    struct KnobItem {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
        juce::String label;
    };

    void addKnob(const juce::String& paramID, const juce::String& label, juce::Rectangle<int> area);
    std::vector<KnobItem> knobs;

    // Buttons & toggles
    juce::ToggleButton overdriveBtn{ "ON/OFF" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> overdriveAttach;

    juce::TextButton startStopBtn{ "START/STOP" };
    juce::TextButton clearBtn{ "CLEAR" };
    juce::TextButton pitchModeBtn{ "PITCH MODE" };
    juce::TextButton timeModeBtn{ "TIME MODE" };
    juce::TextButton stepBankBtn{ "1-16 / 17-32" };
    juce::TextButton accentBtn{ "ACCENT" };
    juce::TextButton slideBtn{ "SLIDE" };
    juce::TextButton backBtn{ "BACK" };
    juce::TextButton writeNextBtn{ "WRITE/NEXT" };
    juce::TextButton prevPresetBtn{ "<" };
    juce::TextButton nextPresetBtn{ ">" };

    std::array<juce::TextButton, 16> stepButtons;

    bool accentLatch = false;
    bool slideLatch = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DBS030PURAudioProcessorEditor)
};
