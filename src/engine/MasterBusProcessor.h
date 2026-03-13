#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "AudioSettings.h"

class MasterBusProcessor : public juce::AudioProcessor
{
public:
    MasterBusProcessor();
    ~MasterBusProcessor() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return false; }

    const juce::String getName() const override { return "MasterBus"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumParameters() override { return 4; }
    float getParameter(int index) override;
    void setParameter(int index, float newValue) override;

    const juce::String getParameterName(int index) override;
    const juce::String getParameterText(int index) override;

    enum ParameterIndex {
        ParamMasterVolume = 0,
        ParamLimiterThreshold,
        ParamLimiterRelease,
        ParamLimiterEnabled
    };

    float getInputLevel() const { return inputLevel.load(); }
    float getOutputLevel() const { return outputLevel.load(); }
    float getGainReduction() const { return gainReduction.load(); }

    void resetLevels();

private:
    float masterVolume = 1.0f;
    float limiterThreshold = 0.0f;
    float limiterRelease = 50.0f;
    bool limiterEnabled = true;

    std::atomic<float> inputLevel{0.0f};
    std::atomic<float> outputLevel{0.0f};
    std::atomic<float> gainReduction{0.0f};

    double sampleRate = AudioSettings::getInstance().getDefaultSampleRate();
    double inverseSampleRate = 0.0;

    float envelope = 0.0f;
    float peakLevel = 0.0f;

    static constexpr float maxGainReduction = 20.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasterBusProcessor)
};

inline MasterBusProcessor::MasterBusProcessor()
{
}

inline MasterBusProcessor::~MasterBusProcessor() = default;

inline void MasterBusProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    this->sampleRate = sampleRate;
    inverseSampleRate = 1.0 / sampleRate;
}

inline void MasterBusProcessor::releaseResources()
{
}

inline void MasterBusProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer)
{
    float inputSum = 0.0f;
    float outputSum = 0.0f;
    float currentGainReduction = 0.0f;

    int numSamples = buffer.getNumSamples();

    float linRelease = std::exp(-1.0 / (limiterRelease * 0.001 * sampleRate));

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        auto* data = buffer.getWritePointer(ch);

        for (int i = 0; i < numSamples; ++i) {
            float input = data[i];
            inputSum += input * input;

            if (limiterEnabled) {
                float absInput = std::abs(input);
                if (absInput > envelope) {
                    envelope = envelope + (absInput - envelope) * 0.5f;
                } else {
                    envelope = envelope * linRelease;
                }

                float overThreshold = envelope - limiterThreshold;
                if (overThreshold > 0.0f) {
                    float dbOver = 20.0f * std::log10(overThreshold + 1.0f);
                    float compression = std::exp(-dbOver * 0.1f);

                    data[i] = input * compression;
                    currentGainReduction = std::max(currentGainReduction, dbOver);
                }

                if (data[i] > peakLevel) {
                    peakLevel = data[i];
                } else {
                    peakLevel *= 0.9995f;
                }
            }

            float output = data[i] * masterVolume;
            outputSum += output * output;
            data[i] = output;
        }
    }

    float inputRms = std::sqrt(inputSum / (numSamples * buffer.getNumChannels()));
    float outputRms = std::sqrt(outputSum / (numSamples * buffer.getNumChannels()));

    inputLevel.store(inputRms);
    outputLevel.store(outputRms);
    gainReduction.store(std::min(currentGainReduction, maxGainReduction));
}

inline float MasterBusProcessor::getParameter(int index)
{
    switch (index) {
        case ParamMasterVolume: return masterVolume;
        case ParamLimiterThreshold: return limiterThreshold;
        case ParamLimiterRelease: return limiterRelease;
        case ParamLimiterEnabled: return limiterEnabled ? 1.0f : 0.0f;
        default: return 0.0f;
    }
}

inline void MasterBusProcessor::setParameter(int index, float newValue)
{
    switch (index) {
        case ParamMasterVolume:
            masterVolume = juce::jlimit(0.0f, 2.0f, newValue);
            break;
        case ParamLimiterThreshold:
            limiterThreshold = juce::jlimit(-20.0f, 0.0f, newValue);
            break;
        case ParamLimiterRelease:
            limiterRelease = juce::jlimit(5.0f, 500.0f, newValue);
            break;
        case ParamLimiterEnabled:
            limiterEnabled = (newValue >= 0.5f);
            break;
    }
}

inline const juce::String MasterBusProcessor::getParameterName(int index)
{
    switch (index) {
        case ParamMasterVolume: return "Master";
        case ParamLimiterThreshold: return "Limit";
        case ParamLimiterRelease: return "Release";
        case ParamLimiterEnabled: return "Limiter";
        default: return {};
    }
}

inline const juce::String MasterBusProcessor::getParameterText(int index)
{
    switch (index) {
        case ParamMasterVolume:
            return juce::String(20.0f * std::log10(masterVolume + 0.0001f), 1) + " dB";
        case ParamLimiterThreshold:
            return juce::String(limiterThreshold, 1) + " dB";
        case ParamLimiterRelease:
            return juce::String(limiterRelease, 0) + " ms";
        case ParamLimiterEnabled:
            return limiterEnabled ? "On" : "Off";
        default: return {};
    }
}

inline void MasterBusProcessor::resetLevels()
{
    inputLevel.store(0.0f);
    outputLevel.store(0.0f);
    gainReduction.store(0.0f);
    envelope = 0.0f;
    peakLevel = 0.0f;
}
