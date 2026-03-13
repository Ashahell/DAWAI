#pragma once

#include <juce_core/juce_core.h>
#include <atomic>

class AudioSettings {
public:
    static AudioSettings& getInstance();

    // Audio settings
    double getSampleRate() const { return sampleRate.load(std::memory_order_acquire); }
    void setSampleRate(double rate) { sampleRate.store(rate, std::memory_order_release); }

    int getBufferSize() const { return bufferSize.load(std::memory_order_acquire); }
    void setBufferSize(int size) { bufferSize.store(size, std::memory_order_release); }

    int getBitDepth() const { return bitDepth.load(std::memory_order_acquire); }
    void setBitDepth(int depth) { bitDepth.store(depth, std::memory_order_release); }

    int getNumInputChannels() const { return numInputChannels.load(std::memory_order_acquire); }
    void setNumInputChannels(int channels) { numInputChannels.store(channels, std::memory_order_release); }

    int getNumOutputChannels() const { return numOutputChannels.load(std::memory_order_acquire); }
    void setNumOutputChannels(int channels) { numOutputChannels.store(channels, std::memory_order_release); }

    double getDefaultSampleRate() const { return defaultSampleRate; }
    int getDefaultBufferSize() const { return defaultBufferSize; }
    int getDefaultBitDepth() const { return defaultBitDepth; }
    int getDefaultInputChannels() const { return defaultInputChannels; }
    int getDefaultOutputChannels() const { return defaultOutputChannels; }

    // Transport settings
    double getDefaultTempo() const { return defaultTempo; }
    double getMinTempo() const { return minTempo; }
    double getMaxTempo() const { return maxTempo; }

    // Time settings
    double getDefaultTimelineDuration() const { return defaultTimelineDurationSeconds; }
    double getDefaultEndPosition() const { return defaultEndPositionSeconds; }

    juce::String getSettingsSummary() const;

    // Constants
    static constexpr double defaultSampleRate = 44100.0;
    static constexpr int defaultBufferSize = 512;
    static constexpr int defaultBitDepth = 24;
    static constexpr int defaultInputChannels = 0;
    static constexpr int defaultOutputChannels = 2;

    static constexpr double defaultTempo = 120.0;
    static constexpr double minTempo = 20.0;
    static constexpr double maxTempo = 300.0;

    static constexpr double defaultTimelineDurationSeconds = 180.0; // 3 minutes
    static constexpr double defaultEndPositionSeconds = 300.0;

    static constexpr double minSampleRate = 8000.0;
    static constexpr double maxSampleRate = 384000.0;
    static constexpr int minBufferSize = 16;
    static constexpr int maxBufferSize = 8192;

private:
    AudioSettings();
    ~AudioSettings() = default;

    std::atomic<double> sampleRate{defaultSampleRate};
    std::atomic<int> bufferSize{defaultBufferSize};
    std::atomic<int> bitDepth{defaultBitDepth};
    std::atomic<int> numInputChannels{defaultInputChannels};
    std::atomic<int> numOutputChannels{defaultOutputChannels};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSettings)
};

inline AudioSettings::AudioSettings() {
    sampleRate.store(getDefaultSampleRate(), std::memory_order_release);
    bufferSize.store(getDefaultBufferSize(), std::memory_order_release);
    bitDepth.store(getDefaultBitDepth(), std::memory_order_release);
    numInputChannels.store(getDefaultInputChannels(), std::memory_order_release);
    numOutputChannels.store(getDefaultOutputChannels(), std::memory_order_release);
}

inline AudioSettings& AudioSettings::getInstance() {
    static AudioSettings instance;
    return instance;
}

inline juce::String AudioSettings::getSettingsSummary() const {
    return "Sample Rate: " + juce::String(getSampleRate() / 1000.0, 1) + " kHz, "
           "Buffer Size: " + juce::String(getBufferSize()) + " samples, "
           "Bit Depth: " + juce::String(getBitDepth()) + "-bit, "
           "Channels: " + juce::String(getNumInputChannels()) + " in / " 
           + juce::String(getNumOutputChannels()) + " out";
}
