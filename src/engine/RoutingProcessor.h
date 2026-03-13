#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "app/RoutingMatrix.h"

class RoutingProcessor : public juce::AudioProcessor
{
public:
    RoutingProcessor();
    ~RoutingProcessor() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return false; }

    const juce::String getName() const override { return "RoutingProcessor"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumParameters() override { return 0; }
    float getParameter(int index) override { return 0.0f; }
    void setParameter(int index, float newValue) override {}
    const juce::String getParameterName(int index) override { return {}; }
    const juce::String getParameterText(int index) override { return {}; }

    RoutingMatrix& getRoutingMatrix() { return routingMatrix; }
    const RoutingMatrix& getRoutingMatrix() const { return routingMatrix; }

    void setMasterBusEnabled(bool enabled) { masterBusEnabled = enabled; }
    bool isMasterBusEnabled() const { return masterBusEnabled; }

private:
    RoutingMatrix routingMatrix;
    bool masterBusEnabled = true;
    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
};

inline RoutingProcessor::RoutingProcessor() = default;

inline RoutingProcessor::~RoutingProcessor() = default;

inline void RoutingProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize = maximumExpectedSamplesPerBlock;
    routingMatrix.prepareToPlay(sampleRate, maximumExpectedSamplesPerBlock);
}

inline void RoutingProcessor::releaseResources()
{
}

inline void RoutingProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer)
{
    if (masterBusEnabled && routingMatrix.getNumNodes() > 0) {
        routingMatrix.processBlock(buffer);
    }
}
