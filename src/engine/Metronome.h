#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <cmath>
#include <algorithm>
#include "AudioSettings.h"

class Transport;

class Metronome : public juce::AudioProcessor
{
public:
    Metronome();
    ~Metronome() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer) override;

    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }

    const juce::String getName() const override { return "Metronome"; }
    bool acceptsMidi() const override { return true; }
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

    void setEnabled(bool enabled);
    bool isEnabled() const;

    void setTransport(Transport* transport);
    Transport* getTransport() const { return transport; }

    void setTempo(double bpm);
    double getTempo() const;

    void setVolume(float volume);
    float getVolume() const;

    void setTimeSignature(int numerator, int denominator);
    int getTimeSignatureNumerator() const;
    int getTimeSignatureDenominator() const;

    void setAccentEnabled(bool enabled);
    bool isAccentEnabled() const;

    void resetCount();

private:
    void generateClick(juce::AudioBuffer<float>& buffer, int startSample, int numSamples, float frequency, float amplitude);

    std::atomic<bool> enabled{false};
    std::atomic<double> tempo{AudioSettings::getInstance().getDefaultTempo()};
    std::atomic<float> volume{0.7f};
    std::atomic<int> timeSigNumerator{4};
    std::atomic<int> timeSigDenominator{4};
    std::atomic<bool> accentEnabled{true};

    Transport* transport = nullptr;

    double sampleRate = AudioSettings::getInstance().getDefaultSampleRate();
    int64_t sampleCounter = 0;
    int beatCounter = 0;

    static constexpr float clickFrequencyAccent = 1200.0f;
    static constexpr float clickFrequencyNormal = 800.0f;
    static constexpr float clickDuration = 0.015f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Metronome)
};

inline Metronome::Metronome()
{
}

inline Metronome::~Metronome() = default;

inline void Metronome::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    this->sampleRate = sampleRate;
    sampleCounter = 0;
    beatCounter = 0;
}

inline void Metronome::releaseResources()
{
}

inline void Metronome::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer)
{
    if (!enabled.load(std::memory_order_acquire)) {
        return;
    }

    double currentTempo = 120.0;
    int numerator = 4;
    
    if (transport != nullptr) {
        currentTempo = transport->getTempo();
        numerator = transport->getNumerator();
    } else {
        currentTempo = tempo.load(std::memory_order_acquire);
        numerator = timeSigNumerator.load(std::memory_order_acquire);
    }
    
    float currentVolume = volume.load(std::memory_order_acquire);
    bool accentOn = accentEnabled.load(std::memory_order_acquire);

    double samplesPerBeat = (sampleRate * 60.0) / currentTempo;
    int numSamples = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i) {
        int64_t currentSample = sampleCounter + i;
        double beatPosition = currentSample / samplesPerBeat;
        int currentBeat = static_cast<int>(beatPosition);

        if (currentBeat != beatCounter) {
            beatCounter = currentBeat;

            bool isAccent = (beatCounter % numerator == 0);
            float freq = (isAccent && accentOn) ? clickFrequencyAccent : clickFrequencyNormal;
            float amp = (isAccent && accentOn) ? currentVolume : currentVolume * 0.7f;

            generateClick(buffer, i, static_cast<int>(clickDuration * sampleRate), freq, amp);
        }
    }

    sampleCounter += numSamples;
}

inline void Metronome::generateClick(juce::AudioBuffer<float>& buffer, int startSample, int numSamples, float frequency, float amplitude)
{
    int numCh = buffer.getNumChannels();
    int bufferSize = buffer.getNumSamples();

    if (startSample >= bufferSize) return;

    int actualSamples = juce::jmin(numSamples, bufferSize - startSample);

    for (int ch = 0; ch < numCh; ++ch) {
        auto* data = buffer.getWritePointer(ch);

        for (int i = 0; i < actualSamples; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(sampleRate);
            float envelope = std::exp(-t * 50.0f);
            float sample = std::sin(2.0f * 3.14159f * frequency * t) * envelope * amplitude;
            data[startSample + i] += sample;
        }
    }
}

inline void Metronome::setEnabled(bool enabled)
{
    this->enabled.store(enabled, std::memory_order_release);
    if (enabled) {
        sampleCounter = 0;
        beatCounter = 0;
    }
}

inline bool Metronome::isEnabled() const
{
    return enabled.load(std::memory_order_acquire);
}

inline void Metronome::setTransport(Transport* t) {
    transport = t;
}

inline void Metronome::setTempo(double bpm)
{
    tempo.store(bpm, std::memory_order_release);
}

inline double Metronome::getTempo() const
{
    return tempo.load(std::memory_order_acquire);
}

inline void Metronome::setVolume(float volume)
{
    this->volume.store(volume, std::memory_order_release);
}

inline float Metronome::getVolume() const
{
    return volume.load(std::memory_order_acquire);
}

inline void Metronome::setTimeSignature(int numerator, int denominator)
{
    timeSigNumerator.store(numerator, std::memory_order_release);
    timeSigDenominator.store(denominator, std::memory_order_release);
}

inline int Metronome::getTimeSignatureNumerator() const
{
    return timeSigNumerator.load(std::memory_order_acquire);
}

inline int Metronome::getTimeSignatureDenominator() const
{
    return timeSigDenominator.load(std::memory_order_acquire);
}

inline void Metronome::setAccentEnabled(bool enabled)
{
    accentEnabled.store(enabled, std::memory_order_release);
}

inline bool Metronome::isAccentEnabled() const
{
    return accentEnabled.load(std::memory_order_acquire);
}

inline void Metronome::resetCount()
{
    sampleCounter = 0;
    beatCounter = 0;
}
