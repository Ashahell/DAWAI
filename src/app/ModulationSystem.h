#pragma once

#include <juce_core/juce_core.h>
#include <vector>
#include <cmath>

class ModulationSource {
public:
    virtual ~ModulationSource() = default;
    virtual float getValue() = 0;
    virtual void reset() = 0;
    virtual void setSampleRate(double rate) = 0;
    virtual juce::String getName() const = 0;
    virtual int getNumParameters() const = 0;
    virtual juce::String getParameterName(int index) const = 0;
    virtual float getParameter(int index) const = 0;
    virtual void setParameter(int index, float value) = 0;
};

class LFOSource : public ModulationSource {
public:
    LFOSource() : phase(0.0), rate(1.0), depth(1.0), startPhase(0.0), waveform(0), sampleRate(44100.0) {}
    ~LFOSource() override = default;

    float getValue() override;
    void reset() override;
    void setSampleRate(double rate) override;
    juce::String getName() const override { return "LFO"; }
    int getNumParameters() const override { return 4; }
    juce::String getParameterName(int index) const override;
    float getParameter(int index) const override;
    void setParameter(int index, float value) override;

private:
    double sampleRate;
    double phase;
    double rate;
    double depth;
    double startPhase;
    int waveform;
    static constexpr double twoPi = 6.283185307179586;
};

inline float LFOSource::getValue() {
    double increment = rate / sampleRate;
    phase += increment;
    if (phase >= 1.0) phase -= 1.0;
    if (phase < 0.0) phase += 1.0;

    double value = 0.0;
    double p = phase * twoPi + startPhase * twoPi;

    switch (waveform) {
        case 1: value = (2.0 * phase < 1.0) ? 1.0 : -1.0; break;
        case 2: value = 2.0 * std::abs(2.0 * phase - 1.0) - 1.0; break;
        case 3: value = std::sin(p); break;
        default: value = 2.0 * phase - 1.0; break;
    }

    return (float)(value * depth);
}

inline void LFOSource::reset() { phase = startPhase; }
inline void LFOSource::setSampleRate(double r) { sampleRate = r; }

inline juce::String LFOSource::getParameterName(int index) const {
    if (index == 0) return "Rate";
    if (index == 1) return "Depth";
    if (index == 2) return "Phase";
    if (index == 3) return "Waveform";
    return "";
}

inline float LFOSource::getParameter(int index) const {
    if (index == 0) return (float)rate;
    if (index == 1) return (float)depth;
    if (index == 2) return (float)startPhase;
    if (index == 3) return (float)waveform;
    return 0.0f;
}

inline void LFOSource::setParameter(int index, float value) {
    if (index == 0) rate = juce::jlimit(0.01, 100.0, value);
    else if (index == 1) depth = juce::jlimit(0.0, 1.0, value);
    else if (index == 2) startPhase = juce::jlimit(0.0, 1.0, value);
    else if (index == 3) waveform = (int)juce::jlimit(0, 3, value);
}

class EnvelopeSource : public ModulationSource {
public:
    EnvelopeSource() : sampleRate(44100.0), attackTime(0.01), decayTime(0.1), sustainLevel(0.7), 
        releaseTime(0.3), attackCurve(0), stagePos(0.0), currentValue(0.0), stage(0) {}
    ~EnvelopeSource() override = default;

    float getValue() override;
    void reset() override;
    void setSampleRate(double rate) override;
    juce::String getName() const override { return "Envelope"; }
    int getNumParameters() const override { return 5; }
    juce::String getParameterName(int index) const override;
    float getParameter(int index) const override;
    void setParameter(int index, float value) override;

    void trigger() { stage = 1; stagePos = 0.0; }
    bool isActive() const { return stage != 0; }

private:
    double sampleRate;
    double attackTime;
    double decayTime;
    double sustainLevel;
    double releaseTime;
    int attackCurve;
    double stagePos;
    double currentValue;
    int stage;
};

inline float EnvelopeSource::getValue() {
    if (stage == 0) return 0.0f;

    double attackInc = attackTime > 0.001 ? 1.0 / (attackTime * sampleRate) : 1000.0;
    double decayInc = decayTime > 0.001 ? 1.0 / (decayTime * sampleRate) : 1000.0;
    double releaseInc = releaseTime > 0.001 ? 1.0 / (releaseTime * sampleRate) : 1000.0;

    switch (stage) {
        case 1:
            currentValue += attackInc;
            if (currentValue >= 1.0) { currentValue = 1.0; stage = 2; stagePos = 0.0; }
            break;
        case 2:
            currentValue -= decayInc;
            if (currentValue <= sustainLevel) { currentValue = sustainLevel; stage = 3; }
            break;
        case 3: currentValue = sustainLevel; break;
        case 4:
            currentValue -= releaseInc;
            if (currentValue <= 0.0) { currentValue = 0.0; stage = 0; }
            break;
    }
    stagePos += 1.0 / sampleRate;
    return (float)currentValue;
}

inline void EnvelopeSource::reset() { stage = 0; currentValue = 0.0; stagePos = 0.0; }
inline void EnvelopeSource::setSampleRate(double rate) { sampleRate = rate; }

inline juce::String EnvelopeSource::getParameterName(int index) const {
    if (index == 0) return "Attack";
    if (index == 1) return "Decay";
    if (index == 2) return "Sustain";
    if (index == 3) return "Release";
    if (index == 4) return "Curve";
    return "";
}

inline float EnvelopeSource::getParameter(int index) const {
    if (index == 0) return (float)attackTime;
    if (index == 1) return (float)decayTime;
    if (index == 2) return (float)sustainLevel;
    if (index == 3) return (float)releaseTime;
    if (index == 4) return (float)attackCurve;
    return 0.0f;
}

inline void EnvelopeSource::setParameter(int index, float value) {
    if (index == 0) attackTime = juce::jlimit(0.001, 10.0, value);
    else if (index == 1) decayTime = juce::jlimit(0.001, 10.0, value);
    else if (index == 2) sustainLevel = juce::jlimit(0.0, 1.0, value);
    else if (index == 3) releaseTime = juce::jlimit(0.001, 10.0, value);
    else if (index == 4) attackCurve = (int)juce::jlimit(0, 2, value);
}
