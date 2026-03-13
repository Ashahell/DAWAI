#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <functional>
#include "AudioFormatManagerService.h"
#include "AudioSettings.h"
#include "../app/DawLogger.h"

class AudioClipPlayer : public juce::AudioProcessor {
public:
    AudioClipPlayer();
    ~AudioClipPlayer() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiBuffer) override;

    bool hasEditor() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }

    const juce::String getName() const override { return "AudioClipPlayer"; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }

    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    bool loadAudioFile(const juce::File& file);

    void setClipTiming(int64_t clipStartSample, int64_t clipDurationSamples, double sampleRate);
    void resetToStart();  // Reset clip to start from position 0
    void setTransportPositionProvider(std::function<int64_t()> positionProvider);

    void setGain(float newGain) { gain.store(newGain); }
    float getGain() const { return gain.load(); }
    
    int64_t getPlayerId() const { return playerId; }

    bool isLoaded() const { return audioBuffer.getNumSamples() > 0; }
    int64_t getClipStartSample() const { return clipStartSample; }
    int64_t getClipEndSample() const { return clipStartSample + clipDurationSamples; }

    static juce::AudioProcessor::BusesLayout createDefaultLayout() {
        return BusesLayout({
            { juce::AudioChannelSet::stereo() },
            { juce::AudioChannelSet::stereo() }
        });
    }

private:
    static std::atomic<int64_t> nextPlayerId;
    int64_t playerId;
    juce::AudioBuffer<float> audioBuffer;
    double sampleRate = AudioSettings::getInstance().getDefaultSampleRate();
    int64_t clipStartSample = 0;
    int64_t clipDurationSamples = 0;
    std::atomic<float> gain{ 1.0f };
    std::function<int64_t()> transportPositionProvider;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioClipPlayer)
};

// Declare static member - definition is in a .cpp file to avoid ODR violation
// For header-only, we use inline (C++17+) or keep as is with careful include management
static std::atomic<int64_t> g_nextPlayerId{1};

inline AudioClipPlayer::AudioClipPlayer() : playerId(g_nextPlayerId.fetch_add(1)) {
    LOG_INFO("AudioClipPlayer: Created player ID " + juce::String(playerId));
    setBusesLayout(createDefaultLayout());
}

inline AudioClipPlayer::~AudioClipPlayer() = default;

inline void AudioClipPlayer::prepareToPlay(double newSampleRate, int) {
    sampleRate = newSampleRate;
}

inline void AudioClipPlayer::releaseResources() {
    // NOTE: We no longer clear the audioBuffer here!
    // In JUCE AudioProcessorGraph, releaseResources is called when the graph
    // is reconfigured, but we want to keep the loaded audio data in memory.
    // The audio will only be cleared when the AudioClipPlayer is destroyed.
    // 
    // This was causing the bug: audio would load correctly, but then releaseResources
    // would be called by the graph infrastructure, clearing the buffer.
    LOG_INFO("AudioClipPlayer[" + juce::String(playerId) + "]: releaseResources called (NOT clearing audioBuffer)");
    // Don't clear: audioBuffer.setSize(0, 0);
}

inline void AudioClipPlayer::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
#ifdef DEBUG
    LOG_INFO("AudioClipPlayer[" + juce::String(playerId) + "]: processBlock - isLoaded=" + juce::String(isLoaded() ? 1 : 0) + 
             " clipDurationSamples=" + juce::String(clipDurationSamples) +
             " audioBuffer.samples=" + juce::String(audioBuffer.getNumSamples()));
#endif
    
    if (!isLoaded() || clipDurationSamples <= 0) {
        // No clip loaded - output silence
        LOG_ERROR("AudioClipPlayer: No clip loaded or zero duration!");
        buffer.clear();
        return;
    }

    int64_t currentPosition = 0;
    if (transportPositionProvider) {
        currentPosition = transportPositionProvider();
    }
    
#ifdef DEBUG
    LOG_INFO("AudioClipPlayer: transport position=" + juce::String(currentPosition) +
             " clipStart=" + juce::String(clipStartSample) +
             " clipEnd=" + juce::String(clipStartSample + clipDurationSamples));
#endif

    int64_t clipEndSample = clipStartSample + clipDurationSamples;

    if (currentPosition >= clipEndSample || currentPosition < clipStartSample - sampleRate) {
        // Outside clip range - output silence
        // Log for debugging
#ifdef DEBUG
        static int silenceCount = 0;
        if (silenceCount < 3) {
            LOG_INFO("AudioClipPlayer: SILENCE - pos=" + juce::String(currentPosition) + 
                     " clipStart=" + juce::String(clipStartSample) +
                     " clipEnd=" + juce::String(clipEndSample));
            silenceCount++;
        }
#endif
        buffer.clear();
        return;
    }
    
#ifdef DEBUG
    LOG_INFO("AudioClipPlayer: Playing! pos=" + juce::String(currentPosition) + 
             " clipStart=" + juce::String(clipStartSample) +
             " duration=" + juce::String(clipDurationSamples));
#endif

    int numSamples = buffer.getNumSamples();
    int numChannels = buffer.getNumChannels();
    int audioBufferChannels = audioBuffer.getNumChannels();
    float currentGain = gain.load(std::memory_order_acquire);
    
#ifdef DEBUG
    LOG_INFO("AudioClipPlayer: buffer channels=" + juce::String(numChannels) + 
             " audioBuffer channels=" + juce::String(audioBufferChannels) +
             " gain=" + juce::String(currentGain));
#endif

    int64_t playStartInBuffer = 0;
    int64_t sourceOffset = 0;

    if (currentPosition < clipStartSample) {
        int64_t preRoll = clipStartSample - currentPosition;
        if (preRoll > numSamples) {
            buffer.clear();
            return;
        }
        sourceOffset = 0;
        playStartInBuffer = static_cast<int>(preRoll);
        numSamples -= playStartInBuffer;
    } else {
        sourceOffset = currentPosition - clipStartSample;
    }

    int64_t samplesAvailableInBuffer = audioBuffer.getNumSamples() - sourceOffset;
    int samplesToCopy = static_cast<int>(juce::jmin<int64_t>(numSamples, samplesAvailableInBuffer));

    for (int ch = 0; ch < numChannels; ++ch) {
        float* outChannel = buffer.getWritePointer(ch);
        const float* inChannel = audioBuffer.getReadPointer(ch);

#ifdef DEBUG
        LOG_INFO("AudioClipPlayer: ch=" + juce::String(ch) + 
                 " outChannel=" + juce::String((int64_t)outChannel) +
                 " inChannel=" + juce::String((int64_t)inChannel));
#endif
        
        if (outChannel != nullptr) {
            std::fill(outChannel, outChannel + buffer.getNumSamples(), 0.0f);

            if (inChannel != nullptr && samplesToCopy > 0) {
                for (int i = 0; i < samplesToCopy; ++i) {
                    outChannel[playStartInBuffer + i] = inChannel[sourceOffset + i] * currentGain;
                }
#ifdef DEBUG
                LOG_INFO("AudioClipPlayer: Wrote " + juce::String(samplesToCopy) + " samples to channel " + juce::String(ch));
#endif
            } else {
                LOG_WARN("AudioClipPlayer: No input channel or samples to copy! inChannel=" + 
                         juce::String((int64_t)inChannel) + " samplesToCopy=" + juce::String(samplesToCopy));
            }
        }
    }
}

inline bool AudioClipPlayer::loadAudioFile(const juce::File& file) {
    LOG_INFO("AudioClipPlayer: Loading audio file: " + file.getFullPathName());
    auto reader = AudioFormatManagerService::getInstance().createReaderFor(file);
    if (reader == nullptr) {
        LOG_ERROR("AudioClipPlayer: Failed to create reader for: " + file.getFullPathName());
        return false;
    }

    LOG_INFO("AudioClipPlayer: Reader created - channels=" + juce::String(reader->numChannels) + 
             " length=" + juce::String(reader->lengthInSamples));
    
    audioBuffer.setSize(reader->numChannels, static_cast<int>(reader->lengthInSamples));
    
    LOG_INFO("AudioClipPlayer: Buffer sized to " + juce::String(audioBuffer.getNumSamples()) + " samples");
    
    bool readResult = reader->read(&audioBuffer, 0, static_cast<int>(reader->lengthInSamples), 0, true, true);
    
    LOG_INFO("AudioClipPlayer: Read result=" + juce::String(readResult ? "success" : "failed") +
             " buffer samples=" + juce::String(audioBuffer.getNumSamples()));

    // Check read result - if failed, log error and return false
    if (!readResult) {
        LOG_ERROR("AudioClipPlayer: Failed to read audio data from " + file.getFullPathName());
        audioBuffer.setSize(0, 0);  // Clear invalid buffer
        clipDurationSamples = 0;
        return false;
    }
    
    clipDurationSamples = reader->lengthInSamples;
    sampleRate = reader->sampleRate;
    
    LOG_INFO("AudioClipPlayer: Loaded " + file.getFullPathName() + 
             ", samples=" + juce::String(clipDurationSamples) +
             ", sampleRate=" + juce::String(sampleRate) +
             ", channels=" + juce::String(audioBuffer.getNumChannels()));

    return true;
}

inline void AudioClipPlayer::setClipTiming(int64_t startSample, int64_t durationSamples, double newSampleRate) {
    clipStartSample = startSample;
    // Don't overwrite clipDurationSamples if audio is already loaded - use the actual audio length
    if (audioBuffer.getNumSamples() > 0) {
        clipDurationSamples = audioBuffer.getNumSamples();
        LOG_INFO("AudioClipPlayer: setClipTiming using actual audio buffer size: " + juce::String(clipDurationSamples));
    } else {
        clipDurationSamples = durationSamples;
    }
    sampleRate = newSampleRate;
}

// Reset clip to start from position 0 - called before playback
inline void AudioClipPlayer::resetToStart() {
    clipStartSample = 0;
}

inline void AudioClipPlayer::setTransportPositionProvider(std::function<int64_t()> provider) {
    transportPositionProvider = std::move(provider);
}
