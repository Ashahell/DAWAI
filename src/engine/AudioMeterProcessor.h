#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <atomic>

class AudioMeterProcessor : public juce::AudioProcessor
{
public:
    AudioMeterProcessor();
    ~AudioMeterProcessor() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer) override;

    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }

    const juce::String getName() const override { return "AudioMeter"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumParameters() override { return 0; }
    float getParameter(int index) override { return 0.0f; }
    void setParameter(int index, float newValue) override {}

    int getNumPrograms() override { return 0; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int index) override {}
    const juce::String getProgramName(int index) override { return {}; }
    void changeProgramName(int index, const juce::String& name) override {}
    void getStateInformation(juce::MemoryBlock& data) override {}
    void setStateInformation(const void* data, int sizeInBytes) override {}

    float getLevel(int channel) const;
    float getPeakLevel(int channel) const;
    void resetLevels();

    std::function<void(const float* levels, int numChannels)> onMeterLevels;

private:
    std::vector<float> channelLevels;
    std::vector<float> peakLevels;
    std::vector<float> peakHold;
    int numChannels = 2;
    double sampleRate = 44100.0;

    static constexpr float decayRate = 0.95f;
    static constexpr float attackRate = 1.5f;
    static constexpr float peakDecayRate = 0.999f;
};

inline AudioMeterProcessor::AudioMeterProcessor()
{
}

inline AudioMeterProcessor::~AudioMeterProcessor() = default;

inline void AudioMeterProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    this->sampleRate = sampleRate;
    numChannels = 2;
    channelLevels.assign(numChannels, 0.0f);
    peakLevels.assign(numChannels, 0.0f);
    peakHold.assign(numChannels, 0.0f);
}

inline void AudioMeterProcessor::releaseResources()
{
    channelLevels.clear();
    peakLevels.clear();
    peakHold.clear();
}

inline void AudioMeterProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer)
{
    int numCh = buffer.getNumChannels();
    int numSamples = buffer.getNumSamples();

    if (numCh != (int)channelLevels.size()) {
        channelLevels.assign(numCh, 0.0f);
        peakLevels.assign(numCh, 0.0f);
        peakHold.assign(numCh, 0.0f);
    }

    for (int ch = 0; ch < numCh; ++ch) {
        auto* data = buffer.getReadPointer(ch);
        float sum = 0.0f;

        for (int i = 0; i < numSamples; ++i) {
            float absVal = std::abs(data[i]);
            sum += absVal * absVal;

            if (absVal > peakLevels[ch]) {
                peakLevels[ch] = absVal;
            }
        }

        float rms = std::sqrt(sum / numSamples);

        if (rms > channelLevels[ch]) {
            channelLevels[ch] = channelLevels[ch] + attackRate * (rms - channelLevels[ch]);
        } else {
            channelLevels[ch] = channelLevels[ch] * decayRate;
        }

        if (peakLevels[ch] > peakHold[ch]) {
            peakHold[ch] = peakLevels[ch];
        } else {
            peakHold[ch] = peakHold[ch] * peakDecayRate;
        }

        peakLevels[ch] = peakLevels[ch] * 0.95f;
    }

    if (onMeterLevels) {
        onMeterLevels(channelLevels.data(), numCh);
    }
}

inline float AudioMeterProcessor::getLevel(int channel) const
{
    if (channel >= 0 && channel < (int)channelLevels.size()) {
        return channelLevels[channel];
    }
    return 0.0f;
}

inline float AudioMeterProcessor::getPeakLevel(int channel) const
{
    if (channel >= 0 && channel < (int)peakHold.size()) {
        return peakHold[channel];
    }
    return 0.0f;
}

inline void AudioMeterProcessor::resetLevels()
{
    std::fill(channelLevels.begin(), channelLevels.end(), 0.0f);
    std::fill(peakLevels.begin(), peakLevels.end(), 0.0f);
    std::fill(peakHold.begin(), peakHold.end(), 0.0f);
}
