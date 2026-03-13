#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

class AudioFormatManagerService {
public:
    static AudioFormatManagerService& getInstance();

    juce::AudioFormatManager* getFormatManager() { return &formatManager; }
    const juce::AudioFormatManager* getFormatManager() const { return &formatManager; }

    std::unique_ptr<juce::AudioFormatReader> createReaderFor(const juce::File& file);
    bool isFileSupported(const juce::File& file) const;

    juce::StringArray getSupportedExtensions() const;
    juce::StringArray getSupportedFormats() const;

private:
    AudioFormatManagerService();
    ~AudioFormatManagerService() = default;

    juce::AudioFormatManager formatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioFormatManagerService)
};

inline AudioFormatManagerService::AudioFormatManagerService() {
    formatManager.registerBasicFormats();
}

inline AudioFormatManagerService& AudioFormatManagerService::getInstance() {
    static AudioFormatManagerService instance;
    return instance;
}

inline std::unique_ptr<juce::AudioFormatReader> AudioFormatManagerService::createReaderFor(const juce::File& file) {
    return std::unique_ptr<juce::AudioFormatReader>(formatManager.createReaderFor(file));
}

inline bool AudioFormatManagerService::isFileSupported(const juce::File& file) const {
    return formatManager.findFormatForFileExtension(file.getFileExtension()) != nullptr;
}

inline juce::StringArray AudioFormatManagerService::getSupportedExtensions() const {
    return {"wav", "aiff", "aif", "flac", "mp3", "ogg", "m4a", "wma", "caf"};
}

inline juce::StringArray AudioFormatManagerService::getSupportedFormats() const {
    return {"WAV", "AIFF", "FLAC", "MP3", "OGG", "M4A"};
}
