#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <memory>

class SendReturnBus : public juce::AudioProcessor
{
public:
    SendReturnBus();
    ~SendReturnBus() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return false; }

    const juce::String getName() const override { return "SendReturnBus"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumParameters() override { return 0; }
    float getParameter(int index) override { return 0.0f; }
    void setParameter(int index, float newValue) override {}

    int addSend(int targetBusIndex, float sendLevel);
    void removeSend(int sendId);
    void setSendLevel(int sendId, float level);

    int addReturn(float returnLevel);
    void removeReturn(int returnId);
    void setReturnLevel(int returnId, float level);

    struct Send {
        int id;
        int targetBus;
        float level;
        bool muted;
    };

    struct Return {
        int id;
        float level;
        bool muted;
    };

    std::vector<Send> getSends() const;
    std::vector<Return> getReturns() const;

    void clearAllSends();
    void clearAllReturns();

private:
    struct SendEntry {
        int id;
        int targetBus;
        float level;
        bool muted;
    };

    struct ReturnEntry {
        int id;
        float level;
        bool muted;
    };

    std::vector<SendEntry> sends;
    std::vector<ReturnEntry> returns;
    int nextSendId = 1;
    int nextReturnId = 1;

    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
};

inline SendReturnBus::SendReturnBus()
{
}

inline SendReturnBus::~SendReturnBus() = default;

inline void SendReturnBus::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize = maximumExpectedSamplesPerBlock;
}

inline void SendReturnBus::releaseResources()
{
}

inline void SendReturnBus::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer)
{
    int numSamples = buffer.getNumSamples();

    for (auto& send : sends) {
        if (!send.muted && send.targetBus >= 0) {
            float sendGain = juce::jlimit(0.0f, 1.0f, send.level);
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
                buffer.applyGain(ch, 0, numSamples, sendGain);
            }
        }
    }

    for (auto& ret : returns) {
        if (!ret.muted) {
            float returnGain = juce::jlimit(0.0f, 1.0f, ret.level);
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
                buffer.applyGain(ch, 0, numSamples, returnGain);
            }
        }
    }
}

inline int SendReturnBus::addSend(int targetBusIndex, float sendLevel)
{
    SendEntry send;
    send.id = nextSendId++;
    send.targetBus = targetBusIndex;
    send.level = juce::jlimit(0.0f, 1.0f, sendLevel);
    send.muted = false;

    sends.push_back(send);
    return send.id;
}

inline void SendReturnBus::removeSend(int sendId)
{
    for (auto it = sends.begin(); it != sends.end(); ++it) {
        if (it->id == sendId) {
            sends.erase(it);
            return;
        }
    }
}

inline void SendReturnBus::setSendLevel(int sendId, float level)
{
    for (auto& send : sends) {
        if (send.id == sendId) {
            send.level = juce::jlimit(0.0f, 1.0f, level);
            return;
        }
    }
}

inline int SendReturnBus::addReturn(float returnLevel)
{
    ReturnEntry ret;
    ret.id = nextReturnId++;
    ret.level = juce::jlimit(0.0f, 1.0f, returnLevel);
    ret.muted = false;

    returns.push_back(ret);
    return ret.id;
}

inline void SendReturnBus::removeReturn(int returnId)
{
    for (auto it = returns.begin(); it != returns.end(); ++it) {
        if (it->id == returnId) {
            returns.erase(it);
            return;
        }
    }
}

inline void SendReturnBus::setReturnLevel(int returnId, float level)
{
    for (auto& ret : returns) {
        if (ret.id == returnId) {
            ret.level = juce::jlimit(0.0f, 1.0f, level);
            return;
        }
    }
}

inline std::vector<SendReturnBus::Send> SendReturnBus::getSends() const
{
    std::vector<Send> result;
    for (const auto& send : sends) {
        Send s;
        s.id = send.id;
        s.targetBus = send.targetBus;
        s.level = send.level;
        s.muted = send.muted;
        result.push_back(s);
    }
    return result;
}

inline std::vector<SendReturnBus::Return> SendReturnBus::getReturns() const
{
    std::vector<Return> result;
    for (const auto& ret : returns) {
        Return r;
        r.id = ret.id;
        r.level = ret.level;
        r.muted = ret.muted;
        result.push_back(r);
    }
    return result;
}

inline void SendReturnBus::clearAllSends()
{
    sends.clear();
}

inline void SendReturnBus::clearAllReturns()
{
    returns.clear();
}
