#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "../engine/AudioSettings.h"
#include "../app/DawLogger.h"

class AudioRecorder : private juce::AudioIODeviceCallback
{
public:
    AudioRecorder();
    ~AudioRecorder() override;

    bool startRecording(const juce::File& file, double sampleRate, int numChannels);
    bool stopRecording();

    bool isRecording() const { return recording.load(); }

    juce::File getRecordingFile() const { return recordingFile; }
    double getRecordedDuration() const;

    std::function<void(const juce::File& recordedFile)> onRecordingFinished;
    std::function<void(const juce::String& error)> onRecordingError;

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
    std::unique_ptr<juce::AudioFormatWriter> writer;
    std::unique_ptr<juce::FileOutputStream> outputStream;

    juce::File recordingFile;
    std::atomic<bool> recording{false};
    double recordedDuration = 0.0;
    int recordedSamples = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioRecorder)
};

inline AudioRecorder::AudioRecorder()
{
    deviceManager = std::make_unique<juce::AudioDeviceManager>();
}

inline AudioRecorder::~AudioRecorder()
{
    stopRecording();
}

inline bool AudioRecorder::startRecording(const juce::File& file, double sampleRate, int numChannels)
{
    if (recording.load()) {
        return false;
    }

    recordingFile = file;

    outputStream.reset(file.createOutputStream(65536));
    if (outputStream == nullptr) {
        if (onRecordingError) {
            onRecordingError("Failed to create output file");
        }
        return false;
    }

    juce::WavAudioFormat wavFormat;
    writer.reset(wavFormat.createWriterFor(outputStream.get(), sampleRate, numChannels, 
        AudioSettings::getInstance().getDefaultBitDepth(), {}, 0));

    if (writer == nullptr) {
        outputStream.reset();
        if (onRecordingError) {
            onRecordingError("Failed to create audio writer");
        }
        return false;
    }

    outputStream.release();

    auto* device = deviceManager->getCurrentAudioDevice();
    if (device != nullptr) {
        device->start(this);
        recording.store(true);
        recordedSamples = 0;
        recordedDuration = 0.0;
        LOG_INFO("AudioRecorder: Started recording to " + file.getFullPathName());
        return true;
    }

    writer.reset();
    if (onRecordingError) {
        onRecordingError("No audio device available");
    }
    return false;
}

inline bool AudioRecorder::stopRecording()
{
    if (!recording.load()) {
        return false;
    }

    recording.store(false);

    auto* device = deviceManager->getCurrentAudioDevice();
    if (device != nullptr) {
        device->stop();
    }

    writer.reset();
    outputStream.reset();

    if (onRecordingFinished) {
        onRecordingFinished(recordingFile);
    }

    LOG_INFO("AudioRecorder: Stopped recording. Duration: " + 
        juce::String(recordedDuration, 2) + " seconds");
    return true;
}

inline double AudioRecorder::getRecordedDuration() const
{
    return recordedDuration;
}

inline void AudioRecorder::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    int numInputChannels,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext& context)
{
    if (!recording.load() || writer == nullptr) {
        for (int ch = 0; ch < numOutputChannels; ++ch) {
            if (outputChannelData[ch] != nullptr) {
                std::fill(outputChannelData[ch], outputChannelData[ch] + numSamples, 0.0f);
            }
        }
        return;
    }

    writer->writeFromAudioSampleBuffer(inputChannelData, numInputChannels, numSamples);
    recordedSamples += numSamples;
    recordedDuration = (double)recordedSamples / writer->getSampleRate();
}

inline void AudioRecorder::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    if (device != nullptr) {
        LOG_DEBUG("AudioRecorder: Device about to start - " + device->getName());
    }
}

inline void AudioRecorder::audioDeviceStopped()
{
    LOG_DEBUG("AudioRecorder: Device stopped");
}

inline void AudioRecorder::audioDeviceError(const juce::String& errorMessage)
{
    if (onRecordingError) {
        onRecordingError(errorMessage);
    }
    stopRecording();
}
