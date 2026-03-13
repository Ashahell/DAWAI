#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <memory>

class ModulatedAudioProcessor : public juce::AudioProcessor
{
public:
    ModulatedAudioProcessor();
    ~ModulatedAudioProcessor() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return false; }

    const juce::String getName() const override { return "ModulatedProcessor"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumParameters() override;
    float getParameter(int index) override;
    void setParameter(int index, float newValue) override;

    const juce::String getParameterName(int index) override;
    const juce::String getParameterText(int index) override;

    enum ParameterIndex {
        ParamVolume = 0,
        ParamPan,
        ParamCutoff,
        ParamResonance,
        ParamGain,
        ParamNumParams
    };

    void setModulationValue(int paramIndex, float modulation);
    void clearModulation();

private:
    float volume = 1.0f;
    float pan = 0.0f;
    float cutoff = 20000.0f;
    float resonance = 0.0f;
    float gain = 1.0f;

    std::vector<float> modulationValues;
    juce::dsp::ProcessSpec processSpec;
    bool prepared = false;
};

inline ModulatedAudioProcessor::ModulatedAudioProcessor()
{
    modulationValues.resize(ParamNumParams, 0.0f);
}

inline ModulatedAudioProcessor::~ModulatedAudioProcessor() = default;

inline void ModulatedAudioProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    processSpec.sampleRate = sampleRate;
    processSpec.maximumBlockSize = maximumExpectedSamplesPerBlock;
    processSpec.numChannels = 2;
    prepared = true;
}

inline void ModulatedAudioProcessor::releaseResources()
{
    prepared = false;
}

inline void ModulatedAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer)
{
    if (!prepared) return;

    float finalVolume = volume + modulationValues[ParamVolume];
    finalVolume = juce::jlimit(0.0f, 2.0f, finalVolume);

    float finalPan = pan + modulationValues[ParamPan];
    finalPan = juce::jlimit(-1.0f, 1.0f, finalPan);

    float finalGain = gain + modulationValues[ParamGain];
    finalGain = juce::jlimit(0.0f, 2.0f, finalGain);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* data = buffer.getWritePointer(channel);

        float panGain = (channel == 0) ? (1.0f - finalPan * 0.5f) : (1.0f + finalPan * 0.5f);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            data[i] *= finalVolume * panGain * finalGain;
        }
    }
}

inline int ModulatedAudioProcessor::getNumParameters()
{
    return ParamNumParams;
}

inline float ModulatedAudioProcessor::getParameter(int index)
{
    switch (index) {
        case ParamVolume: return volume;
        case ParamPan: return pan;
        case ParamCutoff: return cutoff;
        case ParamResonance: return resonance;
        case ParamGain: return gain;
        default: return 0.0f;
    }
}

inline void ModulatedAudioProcessor::setParameter(int index, float newValue)
{
    switch (index) {
        case ParamVolume: volume = newValue; break;
        case ParamPan: pan = newValue; break;
        case ParamCutoff: cutoff = newValue; break;
        case ParamResonance: resonance = newValue; break;
        case ParamGain: gain = newValue; break;
    }
}

inline const juce::String ModulatedAudioProcessor::getParameterName(int index)
{
    switch (index) {
        case ParamVolume: return "Volume";
        case ParamPan: return "Pan";
        case ParamCutoff: return "Cutoff";
        case ParamResonance: return "Resonance";
        case ParamGain: return "Gain";
        default: return {};
    }
}

inline const juce::String ModulatedAudioProcessor::getParameterText(int index)
{
    switch (index) {
        case ParamVolume: return juce::String(volume, 2);
        case ParamPan: return juce::String(pan, 2);
        case ParamCutoff: return juce::String(cutoff, 0) + " Hz";
        case ParamResonance: return juce::String(resonance, 2);
        case ParamGain: return juce::String(gain, 2);
        default: return {};
    }
}

inline void ModulatedAudioProcessor::setModulationValue(int paramIndex, float modulation)
{
    if (paramIndex >= 0 && paramIndex < ParamNumParams) {
        modulationValues[paramIndex] = modulation;
    }
}

inline void ModulatedAudioProcessor::clearModulation()
{
    std::fill(modulationValues.begin(), modulationValues.end(), 0.0f);
}
