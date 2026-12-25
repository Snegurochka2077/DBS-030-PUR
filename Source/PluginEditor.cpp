#include "PluginProcessor.h"
#include "PluginEditor.h"

DBS030PURAudioProcessorEditor::DBS030PURAudioProcessorEditor(DBS030PURAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lnf);
    setWantsKeyboardFocus(true);
    setSize(1240, 620); // 1100 synth chassis + 140 outboard FX sidecar

    // Row 1 Knobs
    addKnob("tune",           "TUNE",            { 30, 128, 70, 70 });
    addKnob("cutoff",         "CUTOFF",          { 120, 128, 70, 70 });
    addKnob("resonance",      "RESONANCE",       { 210, 128, 70, 70 });
    addKnob("envMod",         "ENVELOPE",        { 300, 128, 70, 70 });
    addKnob("decay",          "DECAY",           { 390, 128, 70, 70 });
    addKnob("accent",         "ACCENT",          { 480, 128, 70, 70 });
    // Horned smiley sits around x=575..645
    addKnob("softAttack",     "SOFT ATTACK",     { 665, 128, 70, 70 });
    addKnob("filterTracking", "FILTER TRACKING", { 765, 128, 70, 70 });
    addKnob("drive",          "DRIVE",           { 870, 134, 56, 56 });
    addKnob("tone",           "TONE",            { 932, 134, 56, 56 });
    addKnob("driveLevel",     "LEVEL",           { 994, 134, 56, 56 });

    overdriveBtn.setBounds(1052, 148, 44, 24);
    addAndMakeVisible(overdriveBtn);
    overdriveAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "overdriveOn", overdriveBtn);

    // Row 2 Knobs
    addKnob("tempo",          "TEMPO",           { 100, 238, 86, 86 });
    addKnob("patternGroup",   "PATTERN GROUP",   { 315, 240, 82, 82 });
    addKnob("mode",           "MODE",            { 480, 240, 82, 82 });
    addKnob("slideTime",      "SLIDE TIME",      { 645, 242, 76, 76 });
    addKnob("sweepSpeed",     "SWEEP SPEED",     { 735, 250, 56, 56 });
    addKnob("accentSweep",    "ACCENT SWEEP",    { 798, 250, 56, 56 });
    addKnob("filterFM",       "FILTER FM",       { 865, 242, 76, 76 });
    addKnob("volume",         "VOLUME",          { 965, 238, 86, 86 });

    // Outboard Blacked-Out FX Pedal (right sidecar: x=1100..1240)
    addKnob("delayMix",       "DELAY",           { 1126, 210, 88, 88 });
    addKnob("reverbMix",      "REVERB",          { 1126, 360, 88, 88 });

    // Preset arrows in OLED bar
    prevPresetBtn.setBounds(748, 30, 24, 24);
    nextPresetBtn.setBounds(776, 30, 24, 24);
    prevPresetBtn.onClick = [this] {
        audioProcessor.setCurrentProgram((audioProcessor.sequencer.currentPresetIndex + 99) % 100);
        repaint();
    };
    nextPresetBtn.onClick = [this] {
        audioProcessor.setCurrentProgram((audioProcessor.sequencer.currentPresetIndex + 1) % 100);
        repaint();
    };
    addAndMakeVisible(prevPresetBtn);
    addAndMakeVisible(nextPresetBtn);

    // Transport & Mode Buttons
    auto setupBtn = [this](juce::TextButton& b, juce::Rectangle<int> r) {
        b.setBounds(r);
        addAndMakeVisible(b);
    };

    setupBtn(clearBtn,     { 30, 390, 92, 34 });
    setupBtn(startStopBtn, { 30, 480, 92, 58 });
    setupBtn(pitchModeBtn, { 145, 390, 110, 34 });
    setupBtn(timeModeBtn,  { 765, 390, 110, 34 });
    setupBtn(stepBankBtn,  { 885, 390, 96, 34 });
    setupBtn(accentBtn,    { 765, 434, 100, 34 });
    setupBtn(slideBtn,     { 875, 434, 100, 34 });
    setupBtn(backBtn,      { 995, 390, 82, 34 });
    setupBtn(writeNextBtn, { 995, 480, 82, 58 });

    startStopBtn.onClick = [this] {
        audioProcessor.sequencer.isRunning = !audioProcessor.sequencer.isRunning;
        repaint();
    };
    clearBtn.onClick = [this] {
        auto& pat = audioProcessor.sequencer.current();
        for (auto& s : pat.steps) { s.gate = false; s.accent = false; s.slide = false; }
        repaint();
    };
    stepBankBtn.onClick = [this] {
        audioProcessor.sequencer.selectedBank = 1 - audioProcessor.sequencer.selectedBank;
        repaint();
    };
    accentBtn.onClick = [this] {
        accentLatch = !accentLatch;
        repaint();
    };
    slideBtn.onClick = [this] {
        slideLatch = !slideLatch;
        repaint();
    };
    pitchModeBtn.onClick = [this] {
        audioProcessor.sequencer.pitchMode = !audioProcessor.sequencer.pitchMode;
        audioProcessor.sequencer.timeMode = false;
        repaint();
    };
    timeModeBtn.onClick = [this] {
        audioProcessor.sequencer.timeMode = !audioProcessor.sequencer.timeMode;
        audioProcessor.sequencer.pitchMode = false;
        repaint();
    };
    writeNextBtn.onClick = [this] {
        auto& pat = audioProcessor.sequencer.current();
        audioProcessor.sequencer.currentStep = (audioProcessor.sequencer.currentStep + 1) % pat.length;
        repaint();
    };
    backBtn.onClick = [this] {
        auto& pat = audioProcessor.sequencer.current();
        audioProcessor.sequencer.currentStep = (audioProcessor.sequencer.currentStep + pat.length - 1) % pat.length;
        repaint();
    };

    // 16 Step Buttons
    for (int i = 0; i < 16; ++i) {
        auto& b = stepButtons[static_cast<size_t>(i)];
        b.setButtonText(juce::String(i + 1));
        b.setBounds(145 + i * 48, 492, 42, 46);
        b.onClick = [this, i] {
            int idx = i + audioProcessor.sequencer.selectedBank * 16;
            auto& step = audioProcessor.sequencer.current().steps[static_cast<size_t>(idx)];
            if (accentLatch)      step.accent = !step.accent;
            else if (slideLatch)  step.slide = !step.slide;
            else                  step.gate = !step.gate;
            repaint();
        };
        addAndMakeVisible(b);
    }

    startTimerHz(30);
}

DBS030PURAudioProcessorEditor::~DBS030PURAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void DBS030PURAudioProcessorEditor::addKnob(const juce::String& paramID, const juce::String& label, juce::Rectangle<int> area)
{
    auto slider = std::make_unique<juce::Slider>();
    slider->setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider->setScrollWheelEnabled(true); // Smooth 2-finger MacBook trackpad scrolling
    slider->setBounds(area);
    addAndMakeVisible(*slider);

    auto attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, paramID, *slider);

    knobs.push_back({ std::move(slider), std::move(attach), label });
}

void DBS030PURAudioProcessorEditor::timerCallback()
{
    repaint();
}

bool DBS030PURAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey) {
        audioProcessor.sequencer.isRunning = !audioProcessor.sequencer.isRunning;
        repaint();
        return true;
    }
    if (key.getKeyCode() == 'a' || key.getKeyCode() == 'A') {
        accentLatch = !accentLatch;
        repaint();
        return true;
    }
    if (key.getKeyCode() == 's' || key.getKeyCode() == 'S') {
        slideLatch = !slideLatch;
        repaint();
        return true;
    }
    return false;
}

void DBS030PURAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Main Metallic Purple Chassis
    juce::ColourGradient bg(juce::Colour(0xff9a5db5), 0, 0,
                            juce::Colour(0xff5e2c7a), 0, static_cast<float>(getHeight()), false);
    g.setGradientFill(bg);
    g.fillRect(0, 0, 1100, getHeight());

    // Subtle brushed borders & section divider
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.drawLine(20, 360, 1080, 360, 2.0f);
    g.drawLine(20, 215, 1080, 215, 1.5f);

    // Title & Subtitle
    g.setColour(juce::Colours::black);
    g.setFont(juce::FontOptions(34.0f, juce::Font::bold));
    g.drawText("DBS-030-PUR", 30, 20, 420, 36, juce::Justification::left);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText("CUSTOM DIGITAL BASS LINE SYNTH", 30, 56, 420, 20, juce::Justification::left);

    // Horned Vampire Smiley Logo
    DBSLookAndFeel::drawHornedSmiley(g, juce::Rectangle<float>(572.0f, 126.0f, 76.0f, 76.0f));

    // Top-Right OLED Screen
    juce::Rectangle<int> oled(530, 20, 548, 70);
    g.setColour(juce::Colour(0xff100e12));
    g.fillRoundedRectangle(oled.toFloat(), 6.0f);
    g.setColour(juce::Colours::black);
    g.drawRoundedRectangle(oled.toFloat(), 6.0f, 2.0f);

    auto& pat = audioProcessor.sequencer.current();
    g.setColour(juce::Colour(0xffff8a2b));
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("PRESET " + juce::String(audioProcessor.sequencer.currentPresetIndex + 1).paddedLeft('0', 3) + ": " + pat.name,
               546, 28, 220, 24, juce::Justification::left);
    g.setFont(juce::FontOptions(12.0f));
    g.drawText("BPM: " + juce::String(audioProcessor.currentBpm.load(), 1) +
               "   STEPS: " + juce::String(pat.length) + "   32-BIT FLOAT",
               546, 54, 280, 20, juce::Justification::left);

    // Mini Oscilloscope inside OLED
    juce::Path scope;
    const float sx = 835.0f, sy = 55.0f, sw = 225.0f, sh = 24.0f;
    for (int i = 0; i < DBS030PURAudioProcessor::scopeSize; ++i) {
        int idx = (audioProcessor.scopeWritePos.load() + i) % DBS030PURAudioProcessor::scopeSize;
        float val = juce::jlimit(-1.0f, 1.0f, audioProcessor.scopeData[static_cast<size_t>(idx)]);
        float px = sx + (static_cast<float>(i) / DBS030PURAudioProcessor::scopeSize) * sw;
        float py = sy - val * sh;
        if (i == 0) scope.startNewSubPath(px, py);
        else scope.lineTo(px, py);
    }
    g.setColour(juce::Colour(0xffff6b1a));
    g.strokePath(scope, juce::PathStrokeType(1.6f));

    // Knob labels
    g.setColour(juce::Colours::black);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    for (const auto& k : knobs) {
        auto b = k.slider->getBounds();
        if (b.getX() < 1100)
            g.drawText(k.label, b.getX() - 10, b.getY() - 18, b.getWidth() + 20, 16, juce::Justification::centred);
    }

    // Step LEDs (red when active/gate)
    int liveStep = audioProcessor.activeStep.load();
    int bankOff = audioProcessor.sequencer.selectedBank * 16;
    for (int i = 0; i < 16; ++i) {
        int idx = i + bankOff;
        const auto& s = pat.steps[static_cast<size_t>(idx)];
        float lx = 166.0f + i * 48.0f;
        float ly = 478.0f;
        bool isPlayingHere = audioProcessor.sequencer.isRunning && (liveStep == idx);
        g.setColour(isPlayingHere ? juce::Colours::yellow : (s.gate ? juce::Colour(0xffe02424) : juce::Colour(0xff2c1215)));
        g.fillEllipse(lx - 5.0f, ly - 5.0f, 10.0f, 10.0f);
    }

    // Latch LEDs for ACCENT / SLIDE / GATE
    auto drawLed = [&](float x, float y, bool on) {
        g.setColour(on ? juce::Colour(0xffe02424) : juce::Colour(0xff2c1215));
        g.fillEllipse(x - 5.0f, y - 5.0f, 10.0f, 10.0f);
    };
    drawLed(660, 232, audioProcessor.gateLedOn.load());
    drawLed(815, 474, accentLatch);
    drawLed(925, 474, slideLatch);

    // Outboard Blacked-Out FX Pedal (Right sidecar: 1100..1240)
    g.setColour(juce::Colour(0xff141217));
    g.fillRect(1100, 0, 140, getHeight());
    g.setColour(juce::Colour(0xff2e2934));
    g.drawVerticalLine(1100, 0.0f, static_cast<float>(getHeight()));

    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText("OUTBOARD FX", 1100, 40, 140, 24, juce::Justification::centred);
    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.drawText("DELAY",  1100, 184, 140, 18, juce::Justification::centred);
    g.drawText("REVERB", 1100, 334, 140, 18, juce::Justification::centred);
}

void DBS030PURAudioProcessorEditor::resized() {}
