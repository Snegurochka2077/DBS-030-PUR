#pragma once
#include <JuceHeader.h>
#include <cmath>

class SynthEngine
{
public:
    void prepare(double sr, int samplesPerBlock)
    {
        sampleRate = sr;
        juce::dsp::ProcessSpec spec{ sr, static_cast<juce::uint32>(samplesPerBlock), 2 };
        delayLine.prepare(spec);
        delayLine.setMaximumDelayInSamples(static_cast<int>(sr * 2.0));
        reverb.prepare(spec);
        reset();
    }

    void reset()
    {
        phase = 0.0;
        subPhase = 0.0;
        s1 = s2 = s3 = s4 = 0.0;
        envLevel = 0.0;
        ampEnv = 0.0;
        currentFreq = 55.0;
        targetFreq = 55.0;
        delayLine.reset();
        reverb.reset();
    }

    void noteOn(float midiNote, bool isAccent, bool isSlide, float slideTimeParam)
    {
        targetFreq = 440.0 * std::pow(2.0, (midiNote - 69.0) / 12.0);
        slideCoeff = isSlide ? std::exp(-1.0 / (sampleRate * (0.01 + slideTimeParam * 0.18))) : 0.0;
        if (!isSlide) currentFreq = targetFreq;
        accentActive = isAccent;
        gateOpen = true;
        if (!isSlide) {
            ampEnv = 0.001; // will ramp with softAttack
            envLevel = 1.0;
        }
    }

    void noteOff()
    {
        gateOpen = false;
    }

    struct Params {
        float tune = 0.0f;          // -12 to +12 st
        float cutoff = 0.5f;        // 0..1
        float resonance = 0.4f;     // 0..1
        float envMod = 0.6f;        // 0..1
        float decay = 0.4f;         // 0..1
        float accent = 0.5f;        // 0..1
        float softAttack = 0.05f;   // 0..1
        float filterTracking = 0.0f;// 0..1
        float drive = 0.0f;         // 0..1
        float tone = 0.5f;          // 0..1
        float driveLevel = 1.0f;    // 0..1
        bool overdriveOn = false;
        int mufflerMode = 0;        // 0=off, 1=mode1, 2=mode2
        int subOscMode = 1;         // 0=off, 1=low, 2=mid, 3=high
        int waveMode = 0;           // 0=saw, 1=off, 2=square
        float slideTime = 0.5f;     // 0..1
        int sweepSpeed = 1;         // 0=slow, 1=normal, 2=fast
        int accentSweep = 0;        // 0=normal, 1=hi, 2=hires
        float filterFM = 0.0f;      // 0..1
        float volume = 0.8f;        // 0..1
        float delayMix = 0.0f;      // outboard pedal
        float reverbMix = 0.0f;     // outboard pedal
    };

    float processSample(const Params& p)
    {
        // Glide / Slide RC lag
        if (slideCoeff > 0.0)
            currentFreq = targetFreq + slideCoeff * (currentFreq - targetFreq);
        else
            currentFreq = targetFreq;

        double tunedFreq = currentFreq * std::pow(2.0, p.tune / 12.0);
        double dt = tunedFreq / sampleRate;
        phase += dt;
        if (phase >= 1.0) phase -= 1.0;

        subPhase += dt * 0.5;
        if (subPhase >= 1.0) subPhase -= 1.0;

        // Main Oscillator (Saw / Off / Square)
        double osc = 0.0;
        if (p.waveMode == 0)      osc = 2.0 * phase - 1.0;          // Saw
        else if (p.waveMode == 2) osc = (phase < 0.5) ? 1.0 : -1.0; // Square

        // Sub Oscillator
        double subGain = (p.subOscMode == 0) ? 0.0 : (p.subOscMode == 1 ? 0.25 : (p.subOscMode == 2 ? 0.5 : 0.85));
        double sub = ((subPhase < 0.5) ? 1.0 : -1.0) * subGain;
        double sig = (osc + sub) * 0.6;

        // Envelopes (Accent + Sweep Speed + Soft Attack)
        double sweepMult = (p.sweepSpeed == 0) ? 0.5 : (p.sweepSpeed == 2 ? 2.0 : 1.0);
        double decaySec = (0.04 + p.decay * 1.1) / sweepMult;
        if (accentActive) decaySec *= 0.65;
        double envDecayCoeff = std::exp(-1.0 / (sampleRate * decaySec));

        if (gateOpen) {
            double atkRate = 1.0 / (sampleRate * (0.002 + p.softAttack * 0.08));
            ampEnv = std::min(1.0, ampEnv + atkRate);
        } else {
            ampEnv *= std::exp(-1.0 / (sampleRate * 0.025));
        }
        envLevel *= envDecayCoeff;

        // Cutoff with EnvMod, Accent, Filter Tracking & Filter FM
        double accentBoost = accentActive ? (p.accent * (0.6 + p.accentSweep * 0.25)) : 0.0;
        double fc = 30.0 * std::pow(400.0, juce::jlimit(0.0, 1.0,
            static_cast<double>(p.cutoff) +
            envLevel * (p.envMod + accentBoost) * 0.85 +
            p.filterTracking * ((tunedFreq - 110.0) / 880.0) +
            sig * p.filterFM * 0.45));
        fc = juce::jlimit(25.0, sampleRate * 0.44, fc);

        // 4-Pole TPT (Zero-Delay Feedback) Diode Ladder approximation
        double g = std::tan(juce::MathConstants<double>::pi * fc / sampleRate);
        double G = g / (1.0 + g);
        double k = juce::jlimit(0.0, 3.85, p.resonance * 3.85 + (accentActive ? p.accent * 0.35 : 0.0));
        double G2 = G * G;
        double G3 = G2 * G;
        double G4 = G3 * G;

        double S = G3 * s1 + G2 * s2 + G * s3 + s4;
        double u = (sig - k * S) / (1.0 + k * G4);

        double v1 = (u - s1) * G; double y1 = v1 + s1; s1 = y1 + v1;
        double v2 = (y1 - s2) * G; double y2 = v2 + s2; s2 = y2 + v2;
        double v3 = (y2 - s3) * G; double y3 = v3 + s3; s3 = y3 + v3;
        double v4 = (y3 - s4) * G; double y4 = v4 + s4; s4 = y4 + v4;

        double out = y4 * ampEnv * (accentActive ? (1.0 + p.accent * 0.4) : 1.0);

        // Muffler (Soft low-end saturation/clip)
        if (p.mufflerMode > 0) {
            double mDrive = (p.mufflerMode == 1) ? 1.8 : 3.2;
            out = std::tanh(out * mDrive) * 0.85;
        }

        // Overdrive Stage (DRIVE / TONE / LEVEL / ON-OFF)
        if (p.overdriveOn) {
            double d = 1.0 + p.drive * 18.0;
            double sat = std::tanh(out * d);
            // Simple 1-pole tone tilt
            toneState += (sat - toneState) * (0.05 + p.tone * 0.9);
            out = toneState * p.driveLevel;
        }

        return static_cast<float>(out * p.volume * 0.65);
    }

    void processOutboardFX(juce::AudioBuffer<float>& buffer, float delayMix, float reverbMix)
    {
        if (delayMix <= 0.001f && reverbMix <= 0.001f)
            return;

        // Simple Stereo Delay (synced/fixed ~3/16 feel at 120bpm = 375ms)
        if (delayMix > 0.001f) {
            float dSamples = static_cast<float>(sampleRate * 0.375);
            delayLine.setDelay(dSamples);
            for (int i = 0; i < buffer.getNumSamples(); ++i) {
                for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
                    float dry = buffer.getSample(ch, i);
                    float wet = delayLine.popSample(ch);
                    delayLine.pushSample(ch, dry + wet * 0.42f);
                    buffer.setSample(ch, i, dry + wet * delayMix * 0.7f);
                }
            }
        }

        // Outboard Reverb
        if (reverbMix > 0.001f) {
            juce::dsp::Reverb::Parameters rp;
            rp.roomSize = 0.72f;
            rp.damping = 0.35f;
            rp.wetLevel = reverbMix * 0.55f;
            rp.dryLevel = 1.0f;
            rp.width = 0.9f;
            reverb.setParameters(rp);
            juce::dsp::AudioBlock<float> block(buffer);
            juce::dsp::ProcessContextReplacing<float> ctx(block);
            reverb.process(ctx);
        }
    }

private:
    double sampleRate = 44100.0;
    double phase = 0.0, subPhase = 0.0;
    double s1 = 0.0, s2 = 0.0, s3 = 0.0, s4 = 0.0;
    double envLevel = 0.0, ampEnv = 0.0, toneState = 0.0;
    double currentFreq = 55.0, targetFreq = 55.0, slideCoeff = 0.0;
    bool gateOpen = false, accentActive = false;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;
    juce::dsp::Reverb reverb;
};
