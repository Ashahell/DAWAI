#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "AudioFormatManagerService.h"

class AudioFileImporter {
public:
    AudioFileImporter();
    ~AudioFileImporter() = default;

    struct ImportResult {
        bool success = false;
        juce::String filePath;
        double duration = 0.0;
        int sampleRate = 0;
        int numChannels = 0;
        int bitsPerSample = 0;
        juce::String errorMessage;
    };

    struct AudioBufferData {
        std::vector<float> data;
        int numChannels = 0;
        int numSamples = 0;
        int sampleRate = 0;
    };

    bool canReadFile(const juce::File& file) const;
    bool canReadFile(const juce::String& filePath) const;

    ImportResult getFileInfo(const juce::File& file) const;
    ImportResult getFileInfo(const juce::String& filePath) const;

    AudioBufferData loadFile(const juce::File& file);
    AudioBufferData loadFile(const juce::String& filePath);

    static juce::StringArray getSupportedExtensions();
    static bool isExtensionSupported(const juce::String& extension);

    juce::String getLastError() const { return lastError; }

private:
    mutable juce::String lastError;

    ImportResult createResult(const juce::AudioFormatReader* reader, const juce::File& file) const;
};

inline AudioFileImporter::AudioFileImporter() {
}

inline bool AudioFileImporter::canReadFile(const juce::File& file) const {
    if (!file.existsAsFile()) {
        lastError = "File does not exist";
        return false;
    }
    
    return AudioFormatManagerService::getInstance().isFileSupported(file);
}

inline bool AudioFileImporter::canReadFile(const juce::String& filePath) const {
    return canReadFile(juce::File(filePath));
}

inline AudioFileImporter::ImportResult AudioFileImporter::getFileInfo(const juce::File& file) const {
    ImportResult result;
    result.filePath = file.getFullPathName();
    
    if (!file.existsAsFile()) {
        result.errorMessage = "File does not exist";
        return result;
    }
    
    auto reader = AudioFormatManagerService::getInstance().createReaderFor(file);
    
    if (reader == nullptr) {
        result.errorMessage = "Unable to read file format";
        return result;
    }
    
    return createResult(reader.get(), file);
}

inline AudioFileImporter::ImportResult AudioFileImporter::getFileInfo(const juce::String& filePath) const {
    return getFileInfo(juce::File(filePath));
}

inline AudioFileImporter::AudioBufferData AudioFileImporter::loadFile(const juce::File& file) {
    AudioBufferData result;
    
    if (!file.existsAsFile()) {
        lastError = "File does not exist";
        return result;
    }
    
    auto reader = AudioFormatManagerService::getInstance().createReaderFor(file);
    
    if (reader == nullptr) {
        lastError = "Unable to read file format";
        return result;
    }
    
    result.numChannels = reader->numChannels;
    result.numSamples = static_cast<int>(reader->lengthInSamples);
    result.sampleRate = static_cast<int>(reader->sampleRate);
    
    result.data.resize(result.numChannels * result.numSamples);
    
    juce::AudioBuffer<float> buffer(result.data.data(), result.numChannels, result.numSamples);
    reader->read(&buffer, 0, result.numSamples, 0);
    
    return result;
}

inline AudioFileImporter::AudioBufferData AudioFileImporter::loadFile(const juce::String& filePath) {
    return loadFile(juce::File(filePath));
}

inline juce::StringArray AudioFileImporter::getSupportedExtensions() {
    return {"wav", "aiff", "aif", "flac", "mp3", "ogg", "m4a", "wma", "caf"};
}

inline bool AudioFileImporter::isExtensionSupported(const juce::String& extension) {
    auto extensions = getSupportedExtensions();
    return extensions.contains(extension.toLowerCase());
}

inline AudioFileImporter::ImportResult AudioFileImporter::createResult(const juce::AudioFormatReader* reader, const juce::File& file) const {
    ImportResult result;
    result.success = true;
    result.filePath = file.getFullPathName();
    result.sampleRate = static_cast<int>(reader->sampleRate);
    result.numChannels = reader->numChannels;
    result.bitsPerSample = reader->bitsPerSample;
    result.duration = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
    return result;
}
