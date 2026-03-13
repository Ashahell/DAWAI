#pragma once

#include <juce_dsp/juce_dsp.h>

struct EQBand {
    enum class Type { LowShelf, Peak, HighShelf, HighPass, LowPass };
    Type type = Type::Peak;
    float frequencyHz = 1000.0f;
    float gainDb = 0.0f;
    float q = 1.0f;
    bool enabled = true;
};

class BuiltinEQ {
public:
    std::array<EQBand, 4> bands;
    bool enabled = true;
    
    std::array<juce::dsp::IIR::Filter<float>, 4> filters;
    juce::dsp::ProcessSpec processSpec;
    
    BuiltinEQ() {
        bands[0] = {EQBand::Type::LowShelf, 100.0f, 0.0f, 0.7f, true};
        bands[1] = {EQBand::Type::Peak, 500.0f, 0.0f, 1.0f, true};
        bands[2] = {EQBand::Type::Peak, 2000.0f, 0.0f, 1.0f, true};
        bands[3] = {EQBand::Type::HighShelf, 8000.0f, 0.0f, 0.7f, true};
    }
    
    void prepare(const juce::dsp::ProcessSpec& spec) {
        processSpec = spec;
        for (auto& filter : filters) {
            filter.prepare(spec);
        }
        updateCoefficients();
    }
    
    void updateCoefficients() {
        for (size_t i = 0; i < bands.size(); ++i) {
            if (!bands[i].enabled) continue;
            auto coeff = computeBiquadCoeff(bands[i], processSpec.sampleRate);
            filters[i].coefficients = coeff;
        }
    }
    
    void process(juce::dsp::ProcessContextReplacing<float>& ctx) {
        if (!enabled) return;
        for (auto& filter : filters) {
            if (filter.coefficients != nullptr) {
                filter.process(ctx);
            }
        }
    }
    
    void setBandGainDb(size_t band, float gainDb) {
        if (band < bands.size()) {
            bands[band].gainDb = gainDb;
            updateCoefficients();
        }
    }
    
    void setBandFrequency(size_t band, float freqHz) {
        if (band < bands.size()) {
            bands[band].frequencyHz = freqHz;
            updateCoefficients();
        }
    }
    
    void setBandQ(size_t band, float q) {
        if (band < bands.size()) {
            bands[band].q = q;
            updateCoefficients();
        }
    }
    
    void setBandEnabled(size_t band, bool enabled) {
        if (band < bands.size()) {
            bands[band].enabled = enabled;
            updateCoefficients();
        }
    }

private:
    juce::dsp::IIR::Coefficients<float>::Ptr computeBiquadCoeff(const EQBand& band, double sampleRate) {
        float w0 = 2.0f * juce::MathConstants<float>::pi * band.frequencyHz / (float)sampleRate;
        float A = std::pow(10.0f, band.gainDb / 40.0f);
        float alpha = std::sin(w0) / (2.0f * band.q);
        
        float b0, b1, b2, a0, a1, a2;
        
        switch (band.type) {
            case EQBand::Type::LowShelf:
                b0 = A * ((A + 1) - (A - 1) * std::cos(w0) + 2 * std::sqrt(A) * alpha);
                b1 = 2 * A * ((A - 1) - (A + 1) * std::cos(w0));
                b2 = A * ((A + 1) - (A - 1) * std::cos(w0) - 2 * std::sqrt(A) * alpha);
                a0 = (A + 1) + (A - 1) * std::cos(w0) + 2 * std::sqrt(A) * alpha;
                a1 = -2 * ((A - 1) + (A + 1) * std::cos(w0));
                a2 = (A + 1) + (A - 1) * std::cos(w0) - 2 * std::sqrt(A) * alpha;
                break;
            case EQBand::Type::HighShelf:
                b0 = A * ((A + 1) + (A - 1) * std::cos(w0) + 2 * std::sqrt(A) * alpha);
                b1 = -2 * A * ((A - 1) + (A + 1) * std::cos(w0));
                b2 = A * ((A + 1) + (A - 1) * std::cos(w0) - 2 * std::sqrt(A) * alpha);
                a0 = (A + 1) - (A - 1) * std::cos(w0) + 2 * std::sqrt(A) * alpha;
                a1 = 2 * ((A - 1) - (A + 1) * std::cos(w0));
                a2 = (A + 1) - (A - 1) * std::cos(w0) - 2 * std::sqrt(A) * alpha;
                break;
            case EQBand::Type::Peak:
                b0 = 1 + alpha * A;
                b1 = -2 * std::cos(w0);
                b2 = 1 - alpha * A;
                a0 = 1 + alpha / A;
                a1 = -2 * std::cos(w0);
                a2 = 1 - alpha / A;
                break;
            case EQBand::Type::HighPass:
                b0 = (1 + std::cos(w0)) / 2;
                b1 = -(1 + std::cos(w0));
                b2 = (1 + std::cos(w0)) / 2;
                a0 = 1 + std::sin(w0);
                a1 = -2 * std::cos(w0);
                a2 = 1 - std::sin(w0);
                break;
            case EQBand::Type::LowPass:
            default:
                b0 = (1 - std::cos(w0)) / 2;
                b1 = 1 - std::cos(w0);
                b2 = (1 - std::cos(w0)) / 2;
                a0 = 1 + std::sin(w0);
                a1 = -2 * std::cos(w0);
                a2 = 1 - std::sin(w0);
                break;
        }
        
        return juce::dsp::IIR::Coefficients<float>::make(b0/a0, b1/a0, b2/a0, 1.0f, a1/a0, a2/a0);
    }
};

class BuiltinCompressor {
public:
    float thresholdDb = -20.0f;
    float ratio = 4.0f;
    float attackMs = 10.0f;
    float releaseMs = 100.0f;
    float kneeDb = 3.0f;
    float makeupGainDb = 0.0f;
    bool enabled = true;
    
    juce::dsp::Compressor<float> impl;
    juce::dsp::Gain<float> makeupGain;
    juce::dsp::ProcessSpec processSpec;
    
    void prepare(const juce::dsp::ProcessSpec& spec) {
        processSpec = spec;
        impl.prepare(spec);
        makeupGain.prepare(spec);
        updateParameters();
    }
    
    void updateParameters() {
        impl.setThreshold(thresholdDb);
        impl.setRatio(ratio);
        impl.setAttack(attackMs / 1000.0f);
        impl.setRelease(releaseMs / 1000.0f);
        makeupGain.setGainLinear(juce::Decibels::decibelsToGain(makeupGainDb));
    }
    
    void process(juce::dsp::ProcessContextReplacing<float>& ctx) {
        if (!enabled) return;
        impl.process(ctx);
        makeupGain.process(ctx);
    }
    
    void setThreshold(float db) { thresholdDb = db; updateParameters(); }
    void setRatio(float r) { ratio = r; updateParameters(); }
    void setAttack(float ms) { attackMs = ms; updateParameters(); }
    void setRelease(float ms) { releaseMs = ms; updateParameters(); }
    void setKnee(float db) { kneeDb = db; }
    void setMakeupGain(float db) { makeupGainDb = db; updateParameters(); }
};

class BuiltinReverb {
public:
    float roomSize = 0.5f;
    float damping = 0.5f;
    float wetLevel = 0.3f;
    float dryLevel = 0.7f;
    float width = 1.0f;
    bool enabled = true;
    
    juce::dsp::Reverb impl;
    juce::dsp::ProcessSpec processSpec;
    
    void prepare(const juce::dsp::ProcessSpec& spec) {
        processSpec = spec;
        impl.prepare(spec);
        updateParameters();
    }
    
    void updateParameters() {
        juce::dsp::Reverb::Parameters p;
        p.roomSize = roomSize;
        p.damping = damping;
        p.wetLevel = wetLevel;
        p.dryLevel = dryLevel;
        p.width = width;
        p.freezeMode = 0.0f;
        impl.setParameters(p);
    }
    
    void process(juce::dsp::ProcessContextReplacing<float>& ctx) {
        if (!enabled) return;
        impl.process(ctx);
    }
    
    void setRoomSize(float size) { roomSize = size; updateParameters(); }
    void setDamping(float damp) { damping = damp; updateParameters(); }
    void setWetLevel(float wet) { wetLevel = wet; updateParameters(); }
    void setDryLevel(float dry) { dryLevel = dry; updateParameters(); }
    void setWidth(float w) { width = w; updateParameters(); }
};

class BuiltinFXChain {
public:
    BuiltinEQ eq;
    BuiltinCompressor compressor;
    BuiltinReverb reverb;
    bool enabled = true;
    
    void prepare(const juce::dsp::ProcessSpec& spec) {
        eq.prepare(spec);
        compressor.prepare(spec);
        reverb.prepare(spec);
    }
    
    void process(juce::dsp::ProcessContextReplacing<float>& ctx) {
        if (!enabled) return;
        
        eq.process(ctx);
        compressor.process(ctx);
        reverb.process(ctx);
    }
    
    void setEnabled(bool e) { enabled = e; }
};
