#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <cstring>
#include "AudioFormatManagerService.h"
#include "AudioSettings.h"
#include "../app/DawLogger.h"

class AudioManager
{
public:
    AudioManager()
        : sampleRate(AudioSettings::defaultSampleRate)
        , isPlaying(false)
        , isRecording(false)
    {
    }
    
    ~AudioManager()
    {
        stop();
    }
    
    bool initialize(bool initAudioDevice = false)
    {
        LOG_INFO("AudioManager: initialize() called with initAudioDevice=" + juce::String(initAudioDevice ? "true" : "false"));
        
        if (initAudioDevice) {
            juce::String error = deviceManager.initialise(2, 2, nullptr, true);
            if (!error.isEmpty()) {
                LOG_ERROR("Audio device error: " + error);
            } else {
                sampleRate = AudioSettings::defaultSampleRate;
                LOG_INFO("Audio device initialized @ " + juce::String(sampleRate) + "Hz");
                
                // Check if device was actually opened
                auto* device = deviceManager.getCurrentAudioDevice();
                if (device) {
                    LOG_INFO("AudioManager: Using device: " + device->getName());
                } else {
                    LOG_WARN("AudioManager: Device initialization returned no error but no device available");
                }
            }
        } else {
            LOG_INFO("AudioManager: Skipping device initialization (initAudioDevice=false)");
        }
        
        sampleRate = AudioSettings::defaultSampleRate;
        
        // Check final state
        auto* device = deviceManager.getCurrentAudioDevice();
        if (device) {
            LOG_INFO("AudioManager ready with device: " + device->getName());
        } else {
            LOG_INFO("AudioManager ready (no device)");
        }
        
        return true;
    }
    
    bool loadFile(const juce::File& file)
    {
        auto reader = AudioFormatManagerService::getInstance().createReaderFor(file);
        if (reader == nullptr) {
            LOG_ERROR("Failed to load: " + file.getFullPathName());
            return false;
        }
        
        audioBuffer.setSize(reader->numChannels, (int)reader->lengthInSamples);
        reader->read(&audioBuffer, 0, (int)reader->lengthInSamples, 0, true, true);
        
        sampleRate = reader->sampleRate;
        fileName = file.getFileName();
        currentPosition = 0;
        
        LOG_INFO("Loaded: " + fileName + 
            " (" + juce::String(audioBuffer.getNumChannels()) + "ch, " +
            juce::String(audioBuffer.getNumSamples()) + " samples)");
        
        return true;
    }
    
    void play()
    {
        if (audioBuffer.getNumSamples() > 0) {
            isPlaying = true;
            LOG_DEBUG("Play");
        }
    }
    
    void pause()
    {
        isPlaying = false;
        LOG_DEBUG("Pause");
    }
    
    void stop()
    {
        isPlaying = false;
        currentPosition = 0;
        LOG_DEBUG("Stop");
    }
    
    void seekTo(double positionInSeconds)
    {
        auto samplePos = (juce::int64)(positionInSeconds * sampleRate);
        currentPosition = juce::jlimit((juce::int64)0, (juce::int64)audioBuffer.getNumSamples() - 1, samplePos);
    }
    
    double getPositionSeconds() const
    {
        return (double)currentPosition / sampleRate;
    }
    
    double getDurationSeconds() const
    {
        return (double)audioBuffer.getNumSamples() / sampleRate;
    }
    
    bool isPlayingAudio() const { return isPlaying.load(); }
    
    juce::AudioBuffer<float>* getAudioBuffer() { return &audioBuffer; }

private:
    juce::AudioDeviceManager deviceManager;
    juce::AudioBuffer<float> audioBuffer;
    double sampleRate;
    std::atomic<bool> isPlaying;
    std::atomic<bool> isRecording;
    juce::int64 currentPosition;
    juce::String fileName;
};
