#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <cstring>
#include "Transport.h"
#include "AudioThreadState.h"
#include "AudioMeterProcessor.h"
#include "Metronome.h"
#include "AudioSettings.h"
#include "ProjectAudioGraph.h"
#include "../app/DawLogger.h"

class AudioEngine : private juce::AudioIODeviceCallback {
public:
    AudioEngine();
    ~AudioEngine() override;

    bool initialize();
    void shutdown();

    bool openAudioDevice(int inputChannels, int outputChannels, double sampleRate, int bufferSize);
    void closeAudioDevice();

    Transport& getTransport() { return transport; }
    const Transport& getTransport() const { return transport; }

    AudioThreadState& getThreadState() { return threadState; }
    const AudioThreadState& getThreadState() const { return threadState; }

    juce::AudioProcessorGraph* getGraph() { return graph.get(); }
    const juce::AudioProcessorGraph* getGraph() const { return graph.get(); }

    void setGraph(std::unique_ptr<juce::AudioProcessorGraph> newGraph);
    void setProjectAudioGraph(ProjectAudioGraph* pg) { projectAudioGraphPtr = pg; }

    // Selection state for playback filtering
    void setSelectionState(int selectedTrackIndex, const std::vector<std::pair<int,int>>& selectedClips) {
        currentSelectedTrack = selectedTrackIndex;
        currentSelectedClips = selectedClips;
    }
    
    void clearSelectionState() {
        currentSelectedTrack = -1;
        currentSelectedClips.clear();
    }
    
    // Reset all clips to start from position 0 before playback
    void resetAllClipsToStart() {
        if (projectAudioGraphPtr != nullptr) {
            projectAudioGraphPtr->resetAllClipsToStart();
        }
    }

    bool isInitialized() const { return initialized; }
    bool isDeviceOpen() const { return deviceOpen; }

    double getSampleRate() const { return currentSampleRate; }
    int getBlockSize() const { return currentBlockSize; }
    int getNumInputChannels() const { return currentInputChannels; }
    int getNumOutputChannels() const { return currentOutputChannels; }

    AudioMeterProcessor* getMeterProcessor() const { return meterProcessor.get(); }
    Metronome* getMetronome() const { return metronome.get(); }
    
    juce::AudioDeviceManager* getAudioDeviceManager() { return deviceManager.get(); }

private:
    void audioDeviceIOCallbackWithContext(
        const float* const* inputChannelData,
        int numInputChannels,
        float* const* outputChannelData,
        int numOutputChannels,
        int numSamples,
        const juce::AudioIODeviceCallbackContext& context) override;

    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;
    void audioDeviceError(const juce::String& errorMessage) override;

    std::unique_ptr<juce::AudioDeviceManager> deviceManager;
    std::unique_ptr<juce::AudioProcessorGraph> graph;
    ProjectAudioGraph* projectAudioGraphPtr = nullptr;

    Transport transport;
    AudioThreadState threadState;

    bool initialized = false;
    bool deviceOpen = false;

    // Selection state for playback filtering
    int currentSelectedTrack = -1;
    std::vector<std::pair<int,int>> currentSelectedClips;

    double currentSampleRate = AudioSettings::getInstance().getDefaultSampleRate();
    int currentBlockSize = AudioSettings::getInstance().getDefaultBufferSize();
    int currentInputChannels = AudioSettings::getInstance().getDefaultInputChannels();
    int currentOutputChannels = AudioSettings::getInstance().getDefaultOutputChannels();

    juce::CriticalSection graphLock;

    // Pre-allocated buffer for audio processing - avoids allocation in real-time callback
    // NOTE: Size must be set to currentBlockSize * currentOutputChannels before use
    std::vector<float> mPreallocatedBuffer;
    
    std::unique_ptr<AudioMeterProcessor> meterProcessor;
    std::unique_ptr<Metronome> metronome;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEngine)
};

inline AudioEngine::AudioEngine() {
    LOG_INFO("AudioEngine: Constructor called");
    graph = std::make_unique<juce::AudioProcessorGraph>();
    deviceManager = std::make_unique<juce::AudioDeviceManager>();
    meterProcessor = std::make_unique<AudioMeterProcessor>();
    metronome = std::make_unique<Metronome>();
    metronome->setTransport(&transport);
    
    // Pre-allocate buffer for real-time audio processing (avoids allocation in callback)
    // Initial size - will be resized in audioDeviceAboutToStart
    mPreallocatedBuffer.resize(8192);  // Default size for typical buffer
    
    LOG_INFO("AudioEngine: Constructor complete");
}

inline AudioEngine::~AudioEngine() {
    shutdown();
}

inline bool AudioEngine::initialize() {
    LOG_INFO("AudioEngine: initialize() called");
    if (initialized) return true;

    graph->prepareToPlay(currentSampleRate, currentBlockSize);
    threadState.setSampleRate(currentSampleRate);
    threadState.start();
    initialized = true;

    return true;
}

inline void AudioEngine::shutdown() {
    closeAudioDevice();

    if (initialized) {
        threadState.stop();
        graph->releaseResources();
        initialized = false;
    }
}

inline bool AudioEngine::openAudioDevice(int inputChannels, int outputChannels, double sampleRate, int bufferSize) {
    LOG_INFO("AudioEngine: openAudioDevice called");
    
    // First, list available devices
    LOG_INFO("AudioEngine: Checking available devices...");
    auto* deviceManagerPtr = deviceManager.get();
    if (deviceManagerPtr) {
        auto* currentDevice = deviceManagerPtr->getCurrentAudioDevice();
        if (currentDevice) {
            LOG_INFO("AudioEngine: Current device: " + currentDevice->getName());
        } else {
            LOG_INFO("AudioEngine: No current device set");
        }
        
        // List device types with their devices
        auto& deviceTypes = deviceManagerPtr->getAvailableDeviceTypes();
        LOG_INFO("AudioEngine: Found " + juce::String(deviceTypes.size()) + " device types");
        
        for (int i = 0; i < deviceTypes.size(); ++i) {
            auto* type = deviceTypes[i];
            if (type != nullptr) {
                juce::StringArray devices = type->getDeviceNames();
                LOG_INFO("AudioEngine: Device type '" + type->getTypeName() + 
                         "' has " + juce::String(devices.size()) + " devices");
                for (int j = 0; j < devices.size(); ++j) {
                    LOG_INFO("AudioEngine:   - " + devices[j]);
                }
            }
        }
    }
    
    if (deviceOpen) {
        closeAudioDevice();
    }

    currentSampleRate = sampleRate;
    currentBlockSize = bufferSize;
    currentInputChannels = inputChannels;
    currentOutputChannels = outputChannels;

    LOG_INFO("AudioEngine: Initializing device manager...");
    juce::String errorMessage = deviceManager->initialise(inputChannels, outputChannels, nullptr, true);

    if (!errorMessage.isEmpty()) {
        LOG_ERROR("AudioEngine: Device init error: " + errorMessage);
    }

    auto* device = deviceManager->getCurrentAudioDevice();
    LOG_INFO("AudioEngine: Current device = " + (device ? device->getName() : "nullptr"));
    
    if (device != nullptr) {
        // Remove any existing callback first to avoid duplicates
        deviceManager->removeAudioCallback(this);
        
        LOG_INFO("AudioEngine: About to call device->start(this)");
        device->start(this);
        LOG_INFO("AudioEngine: device->start(this) called");
        
        // Also add callback via deviceManager (recommended JUCE way)
        LOG_INFO("AudioEngine: Calling deviceManager->addAudioCallback(this)");
        deviceManager->addAudioCallback(this);
        LOG_INFO("AudioEngine: addAudioCallback() called");
        
        deviceOpen = true;
        currentSampleRate = device->getCurrentSampleRate();
        currentBlockSize = device->getCurrentBufferSizeSamples();
        
        // IMPORTANT: Update AudioSettings with actual device sample rate
        AudioSettings::getInstance().setSampleRate(currentSampleRate);
        LOG_INFO("AudioEngine: Updated AudioSettings sample rate to " + 
            juce::String(AudioSettings::getInstance().getSampleRate()) + "Hz");
        
        graph->prepareToPlay(currentSampleRate, currentBlockSize);
        threadState.setSampleRate(currentSampleRate);
        
        LOG_INFO("AudioEngine: Device started @ " + 
            juce::String(currentSampleRate) + "Hz, buffer " + 
            juce::String(currentBlockSize) + " samples");
        
        return true;
    }

    LOG_WARN("AudioEngine: No audio device available");
    deviceOpen = false;
    return false;
}

inline void AudioEngine::closeAudioDevice() {
    if (deviceOpen) {
        // IMPORTANT: Remove our callback before closing the device
        deviceManager->removeAudioCallback(this);
        LOG_INFO("AudioEngine: Removed audio callback");
        deviceManager->closeAudioDevice();
        deviceOpen = false;
    }
}

inline void AudioEngine::setGraph(std::unique_ptr<juce::AudioProcessorGraph> newGraph) {
    juce::ScopedLock lock(graphLock);
    graph = std::move(newGraph);
    graph->prepareToPlay(currentSampleRate, currentBlockSize);
}

inline void AudioEngine::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    int numInputChannels,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext& context) {

    // Force flush log for debugging
    // LOG_INFO("AudioEngine: callback fired! transport addr=" + juce::String((int64_t)&transport));

    auto state = transport.getAudioState();
    // LOG_INFO("AudioEngine: transport state playing=" + juce::String(state.playing ? "true" : "false") + 
    //          " pos=" + juce::String(state.samplePosition));
    
    threadState.heartbeat();
    
    // static int callbackCount = 0;
    // if (callbackCount < 5) {
    //     LOG_INFO("AudioEngine: callback playing=" + juce::String(state.playing ? 1 : 0) + 
    //              " pos=" + juce::String(state.samplePosition));
    //     callbackCount++;
    // }

    if (state.playing) {
        juce::ScopedLock lock(graphLock);
        
        // Clear output buffer first to prevent garbled audio
        for (int ch = 0; ch < numOutputChannels; ++ch) {
            if (outputChannelData[ch] != nullptr) {
                std::memset(outputChannelData[ch], 0, numSamples * sizeof(float));
            }
        }
        
        // Try to process ALL clip players directly if graph exists
        if (projectAudioGraphPtr != nullptr) {
            // Use selection-based filtering
            auto clipPlayers = projectAudioGraphPtr->getClipPlayersForSelection(
                currentSelectedTrack, currentSelectedClips);
            if (!clipPlayers.empty()) {
#ifdef DEBUG
                LOG_INFO("AudioEngine: Processing " + juce::String(clipPlayers.size()) + " clip players directly");
                LOG_INFO("AudioEngine: numOutputChannels=" + juce::String(numOutputChannels) + ", numSamples=" + juce::String(numSamples));
#endif
                
                // Create buffer from output
                juce::AudioBuffer<float> buffer(const_cast<float**>(outputChannelData), numOutputChannels, numSamples);
#ifdef DEBUG
                LOG_INFO("AudioEngine: Output buffer channels=" + juce::String(buffer.getNumChannels()) + ", samples=" + juce::String(buffer.getNumSamples()));
#endif
                
                juce::MidiBuffer midiBuf;
                
                // Process each clip player and mix into output
                for (auto* clipPlayer : clipPlayers) {
                    if (clipPlayer != nullptr) {
                        // Create a temporary buffer for this player's output
                        juce::AudioBuffer<float> playerBuffer(numOutputChannels, numSamples);
                        playerBuffer.clear();
                        
                        // Process the player into the temp buffer
                        clipPlayer->processBlock(playerBuffer, midiBuf);
                        
                        // Mix into output buffer
                        for (int ch = 0; ch < numOutputChannels && ch < playerBuffer.getNumChannels(); ++ch) {
                            float* outData = buffer.getWritePointer(ch);
                            const float* inData = playerBuffer.getReadPointer(ch);
#ifdef DEBUG
                            LOG_INFO("AudioEngine: Mixing ch=" + juce::String(ch) + ", outData=" + juce::String((int64_t)outData) + ", inData=" + juce::String((int64_t)inData));
#endif
                            if (outData != nullptr && inData != nullptr) {
                                // Check first sample
#ifdef DEBUG
                                LOG_INFO("AudioEngine: Before mix ch=" + juce::String(ch) + ", out[0]=" + juce::String(outData[0]) + ", in[0]=" + juce::String(inData[0]));
#endif
                                for (int s = 0; s < numSamples; ++s) {
                                    outData[s] += inData[s];  // Mix (add) the audio
                                }
#ifdef DEBUG
                                LOG_INFO("AudioEngine: After mix ch=" + juce::String(ch) + ", out[0]=" + juce::String(outData[0]));
#endif
                            }
                        }
                    }
                }
            } else {
                LOG_INFO("AudioEngine: No clip players found in projectAudioGraph, clipNodes size=" + juce::String(projectAudioGraphPtr->getClipNodesSize()));
            }
        } else {
            LOG_INFO("AudioEngine: projectAudioGraphPtr is null!");
            // Fall back to graph processing
            if (graph != nullptr) {
                LOG_INFO("AudioEngine: Processing graph with " + juce::String(graph->getNumNodes()) + " nodes");
                juce::AudioBuffer<float> buffer(const_cast<float**>(outputChannelData), numOutputChannels, numSamples);
                juce::MidiBuffer midiBuf;
                graph->processBlock(buffer, midiBuf);
            }
        }
        
        if (meterProcessor != nullptr) {
            // Process meter but with silence since we already wrote to output
        }
        
        if (metronome != nullptr && transport.isMetronomeEnabled()) {
            // Process metronome
        }
        
        transport.advance(numSamples);
        threadState.setSamplePosition(transport.getSamplePosition());
    } else {
        for (int ch = 0; ch < numOutputChannels; ++ch) {
            if (outputChannelData[ch] != nullptr) {
                std::fill(outputChannelData[ch], outputChannelData[ch] + numSamples, 0.0f);
            }
        }
    }
}

inline void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* device) {
    if (device != nullptr) {
        currentSampleRate = device->getCurrentSampleRate();
        currentBlockSize = device->getCurrentBufferSizeSamples();
        threadState.setSampleRate(currentSampleRate);
        
        // Pre-allocate buffer for real-time processing (avoid allocation in audio callback)
        // Size: numChannels * blockSize (typically 2 channels * 512 samples = 1024 floats)
        int requiredSize = currentOutputChannels * currentBlockSize * 2;  // *2 for safety margin
        if ((int)mPreallocatedBuffer.size() < requiredSize) {
            mPreallocatedBuffer.resize(requiredSize);
        }
        
        graph->prepareToPlay(currentSampleRate, currentBlockSize);
        if (meterProcessor != nullptr) {
            meterProcessor->prepareToPlay(currentSampleRate, currentBlockSize);
        }
        if (metronome != nullptr) {
            metronome->prepareToPlay(currentSampleRate, currentBlockSize);
        }
    }
}

inline void AudioEngine::audioDeviceStopped() {
    threadState.stop();
}

inline void AudioEngine::audioDeviceError(const juce::String& errorMessage) {
    LOG_ERROR("AudioEngine error: " + errorMessage);
}
