#pragma once
#include <JuceHeader.h>

class DBSLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DBSLookAndFeel()
    {
        setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffc91c22));
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e1b22));
        setColour(juce::TextButton::textColourOffId, juce::Colours::lightgrey);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float startAngle, float endAngle,
                          juce::Slider&) override
    {
        float radius = juce::jmin(width, height) * 0.42f;
        float cx = x + width * 0.5f;
        float cy = y + height * 0.5f;
        float angle = startAngle + sliderPos * (endAngle - startAngle);

        // Outer metallic ring
        g.setColour(juce::Colour(0xff141217));
        g.fillEllipse(cx - radius - 2.0f, cy - radius - 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);

        // Blacked-out knob body
        juce::ColourGradient grad(juce::Colour(0xff34303a), cx - radius * 0.4f, cy - radius * 0.4f,
                                  juce::Colour(0xff0f0d12), cx + radius * 0.6f, cy + radius * 0.6f, true);
        g.setGradientFill(grad);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Red indicator line
        juce::Path p;
        p.addRoundedRectangle(-1.4f, -radius + 2.0f, 2.8f, radius * 0.55f, 1.0f);
        p.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
        g.setColour(juce::Colour(0xffe02424));
        g.fillPath(p);
    }

    static void drawHornedSmiley(juce::Graphics& g, juce::Rectangle<float> r)
    {
        float cx = r.getCentreX(), cy = r.getCentreY(), rad = juce::jmin(r.getWidth(), r.getHeight()) * 0.38f;
        g.setColour(juce::Colours::black);
        // Circle head
        g.drawEllipse(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f, 2.2f);
        // Horns
        juce::Path hl, hr;
        hl.startNewSubPath(cx - rad * 0.6f, cy - rad * 0.78f);
        hl.quadraticTo(cx - rad * 1.15f, cy - rad * 1.15f, cx - rad * 0.9f, cy - rad * 1.45f);
        hl.quadraticTo(cx - rad * 0.5f, cy - rad * 1.1f, cx - rad * 0.25f, cy - rad * 0.95f);
        g.fillPath(hl);
        hr.startNewSubPath(cx + rad * 0.6f, cy - rad * 0.78f);
        hr.quadraticTo(cx + rad * 1.15f, cy - rad * 1.15f, cx + rad * 0.9f, cy - rad * 1.45f);
        hr.quadraticTo(cx + rad * 0.5f, cy - rad * 1.1f, cx + rad * 0.25f, cy - rad * 0.95f);
        g.fillPath(hr);
        // Eyes
        g.fillEllipse(cx - rad * 0.42f, cy - rad * 0.25f, rad * 0.22f, rad * 0.36f);
        g.fillEllipse(cx + rad * 0.2f,  cy - rad * 0.25f, rad * 0.22f, rad * 0.36f);
        // Smile + Vampire fangs
        juce::Path smile;
        smile.startNewSubPath(cx - rad * 0.55f, cy + rad * 0.18f);
        smile.quadraticTo(cx, cy + rad * 0.75f, cx + rad * 0.55f, cy + rad * 0.18f);
        g.strokePath(smile, juce::PathStrokeType(2.2f));
        juce::Path f1, f2;
        f1.addTriangle(cx - rad * 0.32f, cy + rad * 0.36f, cx - rad * 0.18f, cy + rad * 0.39f, cx - rad * 0.25f, cy + rad * 0.62f);
        f2.addTriangle(cx + rad * 0.32f, cy + rad * 0.36f, cx + rad * 0.18f, cy + rad * 0.39f, cx + rad * 0.25f, cy + rad * 0.62f);
        g.fillPath(f1);
        g.fillPath(f2);
    }
};
