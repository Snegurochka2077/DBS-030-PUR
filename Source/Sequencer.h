#pragma once
#include <JuceHeader.h>
#include <array>

struct StepData {
    int midiNote = 36; // C2
    bool gate = false;
    bool accent = false;
    bool slide = false;
};

struct PatternPreset {
    juce::String name = "ACID DROP 01";
    int length = 16; // up to 32 steps
    float bpm = 120.0f;
    std::array<StepData, 32> steps;
};

class StepSequencer
{
public:
    static constexpr int kNumPresets = 100;

    StepSequencer()
    {
        for (int i = 0; i < kNumPresets; ++i) {
            presets[i].name = "PRESET " + juce::String(i + 1).paddedLeft('0', 3);
            presets[i].length = 16;
            presets[i].bpm = 120.0f;
        }
        // Factory Preset 0: classic acid line
        presets[0].name = "ACID DROP 01";
        int notes[16] = { 36, 36, 48, 36, 39, 36, 43, 36, 36, 48, 36, 41, 36, 43, 46, 43 };
        bool acc[16]  = { true, false, true, false, false, false, true, false, false, true, false, false, false, true, false, true };
        bool sld[16]  = { false, false, true, false, true, false, false, false, false, true, false, true, false, false, true, false };
        for (int s = 0; s < 16; ++s) {
            presets[0].steps[s].midiNote = notes[s];
            presets[0].steps[s].gate = true;
            presets[0].steps[s].accent = acc[s];
            presets[0].steps[s].slide = sld[s];
        }
    }

    PatternPreset& current() { return presets[currentPresetIndex]; }
    const PatternPreset& current() const { return presets[currentPresetIndex]; }

    int currentPresetIndex = 0;
    int currentStep = 0;
    int selectedBank = 0; // 0 = 1-16, 1 = 17-32
    bool isRunning = false;
    bool pitchMode = false;
    bool timeMode = false;

    std::array<PatternPreset, kNumPresets> presets;
};
