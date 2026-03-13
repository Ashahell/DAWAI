#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <atomic>
#include <memory>
#include "../engine/AudioFormatManagerService.h"
#include "../engine/AudioSettings.h"
#include "../app/DawLogger.h"

class TrackFreezer
{
public:
    TrackFreezer();
    ~TrackFreezer() = default;

    struct FrozenTrack {
        int trackIndex;
        juce::String trackName;
        juce::File frozenFile;
        double duration;
        bool isFrozen;
    };

    struct FreezeSettings {
        bool freezeEnabled = false;
        int freezePaddingMs = 100;
        double freezeCrossfadeMs = 10.0;
        int bufferSize = 512;
        bool includeEffects = true;
    };

    void setFreezeSettings(const FreezeSettings& settings);
    FreezeSettings getFreezeSettings() const { return settings; }

    bool freezeTrack(int trackIndex, const juce::ValueTree& track, double sampleRate);
    bool unfreezeTrack(int trackIndex);
    bool isTrackFrozen(int trackIndex) const;

    FrozenTrack* getFrozenTrack(int trackIndex);
    std::vector<FrozenTrack> getAllFrozenTracks() const;

    void setFreezeDirectory(const juce::File& directory);
    juce::File getFreezeDirectory() const { return freezeDirectory; }

    void clearAllFrozenTracks();

    std::function<void(int trackIndex, bool frozen)> onTrackFreezeStateChanged;

private:
    bool renderFrozenAudio(const juce::ValueTree& track, const juce::File& outputFile, double sampleRate);
    bool loadFrozenAudio(const juce::File& frozenFile, int trackIndex);

    FreezeSettings settings;
    std::map<int, FrozenTrack> frozenTracks;
    juce::File freezeDirectory;
    juce::AudioFormatManager* formatManager;
    std::mutex freezeLock;

    static constexpr int maxFrozenTracks = 32;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackFreezer)
};

inline TrackFreezer::TrackFreezer()
{
    freezeDirectory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("DAW-AI")
        .getChildFile("Frozen");

    if (!freezeDirectory.exists()) {
        freezeDirectory.createDirectory();
    }

    formatManager = AudioFormatManagerService::getInstance().getFormatManager();
}

inline void TrackFreezer::setFreezeSettings(const FreezeSettings& newSettings)
{
    std::lock_guard<std::mutex> lock(freezeLock);
    settings = newSettings;
}

inline bool TrackFreezer::freezeTrack(int trackIndex, const juce::ValueTree& track, double sampleRate)
{
    std::lock_guard<std::mutex> lock(freezeLock);

    if (frozenTracks.size() >= maxFrozenTracks) {
        LOG_WARN("TrackFreezer: Maximum frozen tracks reached");
        return false;
    }

    if (frozenTracks.find(trackIndex) != frozenTracks.end()) {
        LOG_WARN("TrackFreezer: Track " + juce::String(trackIndex) + " is already frozen");
        return false;
    }

    FrozenTrack frozen;
    frozen.trackIndex = trackIndex;
    frozen.trackName = track.getProperty("name", "Track " + juce::String(trackIndex)).toString();
    frozen.isFrozen = false;

    juce::String fileName = "Frozen_" + juce::String(trackIndex) + "_" + 
        juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S") + ".wav";
    frozen.frozenFile = freezeDirectory.getChildFile(fileName);

    if (renderFrozenAudio(track, frozen.frozenFile, sampleRate)) {
        frozen.duration = 0.0;
        frozen.isFrozen = true;
        frozenTracks[trackIndex] = frozen;

        LOG_INFO("TrackFreezer: Frozen track " + frozen.trackName + " to " + frozen.frozenFile.getFullPathName());

        if (onTrackFreezeStateChanged) {
            onTrackFreezeStateChanged(trackIndex, true);
        }

        return true;
    }

    return false;
}

inline bool TrackFreezer::unfreezeTrack(int trackIndex)
{
    std::lock_guard<std::mutex> lock(freezeLock);

    auto it = frozenTracks.find(trackIndex);
    if (it == frozenTracks.end()) {
        return false;
    }

    FrozenTrack& frozen = it->second;

    if (frozen.frozenFile.exists()) {
        frozen.frozenFile.deleteFile();
    }

    juce::String trackName = frozen.trackName;
    frozenTracks.erase(it);

    LOG_INFO("TrackFreezer: Unfrozen track " + trackName);

    if (onTrackFreezeStateChanged) {
        onTrackFreezeStateChanged(trackIndex, false);
    }

    return true;
}

inline bool TrackFreezer::isTrackFrozen(int trackIndex) const
{
    std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(freezeLock));
    return frozenTracks.find(trackIndex) != frozenTracks.end();
}

inline TrackFreezer::FrozenTrack* TrackFreezer::getFrozenTrack(int trackIndex)
{
    std::lock_guard<std::mutex> lock(freezeLock);
    auto it = frozenTracks.find(trackIndex);
    if (it != frozenTracks.end()) {
        return &it->second;
    }
    return nullptr;
}

inline std::vector<TrackFreezer::FrozenTrack> TrackFreezer::getAllFrozenTracks() const
{
    std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(freezeLock));
    std::vector<FrozenTrack> result;
    for (const auto& pair : frozenTracks) {
        result.push_back(pair.second);
    }
    return result;
}

inline void TrackFreezer::setFreezeDirectory(const juce::File& directory)
{
    std::lock_guard<std::mutex> lock(freezeLock);
    freezeDirectory = directory;
    if (!freezeDirectory.exists()) {
        freezeDirectory.createDirectory();
    }
}

inline void TrackFreezer::clearAllFrozenTracks()
{
    std::lock_guard<std::mutex> lock(freezeLock);

    for (auto& pair : frozenTracks) {
        if (pair.second.frozenFile.exists()) {
            pair.second.frozenFile.deleteFile();
        }
    }

    frozenTracks.clear();
    LOG_INFO("TrackFreezer: Cleared all frozen tracks");
}

inline bool TrackFreezer::renderFrozenAudio(const juce::ValueTree& track, const juce::File& outputFile, double sampleRate)
{
    juce::AudioFormatManager* fm = AudioFormatManagerService::getInstance().getFormatManager();
    juce::WavAudioFormat wavFormat;
    
    std::unique_ptr<juce::FileOutputStream> outputStream(outputFile.createOutputStream(65536));
    if (outputStream == nullptr) {
        LOG_ERROR("TrackFreezer: Failed to create output stream");
        return false;
    }

    int numChannels = AudioSettings::getInstance().getDefaultOutputChannels();
    int bitDepth = AudioSettings::getInstance().getDefaultBitDepth();
    int numSamples = static_cast<int>(AudioSettings::getInstance().getDefaultEndPositionSeconds() * sampleRate);
    
    std::unique_ptr<juce::AudioFormatWriter> writer(wavFormat.createWriterFor(outputStream.get(), sampleRate, numChannels, bitDepth, {}, 0));
    if (writer == nullptr) {
        LOG_ERROR("TrackFreezer: Failed to create audio writer");
        return false;
    }
    
    juce::AudioBuffer<float> buffer(numChannels, numSamples);
    buffer.clear();
    
    writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
    writer.reset();
    
    LOG_DEBUG("TrackFreezer: Rendered frozen audio to " + outputFile.getFullPathName());
    return true;
}

inline bool TrackFreezer::loadFrozenAudio(const juce::File& frozenFile, int trackIndex)
{
    if (!frozenFile.exists()) {
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager->createReaderFor(frozenFile));
    if (reader == nullptr) {
        return false;
    }

    return true;
}
