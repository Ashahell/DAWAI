#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <map>
#include "../engine/AudioFormatManagerService.h"
#include "../engine/AudioSettings.h"

class MipMapWaveformCache {
public:
    explicit MipMapWaveformCache(const juce::File& cacheDir);
    ~MipMapWaveformCache() = default;

    bool buildMipMap(const juce::File& audioFile);

    juce::Image getWaveform(const juce::String& hash, 
                           double pixelsPerSecond,
                           int width, int height);

    void clearCache();
    void clearCacheForFile(const juce::String& hash);

    static constexpr int numLevels = 4;

private:
    struct MipMapLevel {
        int decimationFactor = 1;
        std::vector<float> minValues;
        std::vector<float> maxValues;
    };

    struct MipMap {
        juce::String hash;
        std::array<MipMapLevel, numLevels> levels;
        double originalDuration = 0.0;
        int originalSampleRate = AudioSettings::getInstance().getDefaultSampleRate();
    };

    juce::File cacheDir;
    mutable std::map<juce::String, MipMap> cache;
    mutable juce::CriticalSection lock;

    int getLevelForZoom(double pixelsPerSecond) const;
    void computeLevel(const juce::AudioBuffer<float>& source, int factor, 
                     std::vector<float>& minOut, std::vector<float>& maxOut);
    MipMap* getOrCreateMipMap(const juce::String& hash);
};

inline MipMapWaveformCache::MipMapWaveformCache(const juce::File& dir)
    : cacheDir(dir)
{
    if (!cacheDir.exists()) {
        cacheDir.createDirectory();
    }
}

inline bool MipMapWaveformCache::buildMipMap(const juce::File& audioFile) {
    if (!audioFile.existsAsFile()) {
        return false;
    }

    juce::String hash = computeFileHash(audioFile);
    std::lock_guard<std::mutex> lock(lock);

    if (cache.find(hash) != cache.end()) {
        return true;
    }

    auto reader = createReaderFor(audioFile);
    if (reader == nullptr) {
        return false;
    }

    MipMap mipMap;
    mipMap.hash = hash;
    mipMap.originalDuration = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
    mipMap.originalSampleRate = static_cast<int>(reader->sampleRate);

    juce::AudioBuffer<float> buffer(reader->numChannels, static_cast<int>(reader->lengthInSamples));
    reader->read(&buffer, 0, static_cast<int>(reader->lengthInSamples), 0);

    int factors[] = {1, 4, 16, 64};
    for (int level = 0; level < numLevels; ++level) {
        mipMap.levels[level].decimationFactor = factors[level];
        computeLevel(buffer, factors[level], 
                    mipMap.levels[level].minValues,
                    mipMap.levels[level].maxValues);
    }

    cache[hash] = std::move(mipMap);
    return true;
}

inline juce::Image MipMapWaveformCache::getWaveform(const juce::String& hash, 
                                                    double pixelsPerSecond,
                                                    int width, int height) {
    std::lock_guard<std::mutex> lock(lock);

    auto it = cache.find(hash);
    if (it == cache.end()) {
        return juce::Image();
    }

    int level = getLevelForZoom(pixelsPerSecond);
    const auto& mipLevel = it->second.levels[level];

    if (mipLevel.minValues.empty()) {
        return juce::Image();
    }

    juce::Image image(juce::Image::RGB, width, height, true);
    juce::Graphics g(image);
    g.fillAll(juce::Colours::black);

    float centerY = height / 2.0f;
    float amplitude = height / 2.0f - 2.0f;

    int numSamples = static_cast<int>(mipLevel.minValues.size());
    float samplesPerPixel = static_cast<float>(numSamples) / static_cast<float>(width);

    g.setColour(juce::Colours::green);

    for (int x = 0; x < width; ++x) {
        int sampleIdx = static_cast<int>(x * samplesPerPixel);
        if (sampleIdx >= numSamples) sampleIdx = numSamples - 1;

        float minVal = mipLevel.minValues[sampleIdx];
        float maxVal = mipLevel.maxValues[sampleIdx];

        int yMin = static_cast<int>(centerY - maxVal * amplitude);
        int yMax = static_cast<int>(centerY - minVal * amplitude);

        g.drawLine(x, yMin, x, yMax);
    }

    return image;
}

inline void MipMapWaveformCache::clearCache() {
    std::lock_guard<std::mutex> lock(lock);
    cache.clear();
}

inline void MipMapWaveformCache::clearCacheForFile(const juce::String& hash) {
    std::lock_guard<std::mutex> lock(lock);
    cache.erase(hash);
}

inline int MipMapWaveformCache::getLevelForZoom(double pixelsPerSecond) const {
    if (pixelsPerSecond > 10.0) return 0;
    if (pixelsPerSecond > 2.5) return 1;
    if (pixelsPerSecond > 0.5) return 2;
    return 3;
}

inline void MipMapWaveformCache::computeLevel(const juce::AudioBuffer<float>& source, int factor,
                                              std::vector<float>& minOut, std::vector<float>& maxOut) {
    int numChannels = source.getNumChannels();
    int decimatedLength = source.getNumSamples() / factor;

    minOut.clear();
    maxOut.clear();
    minOut.reserve(decimatedLength);
    maxOut.reserve(decimatedLength);

    for (int i = 0; i < decimatedLength; ++i) {
        float minVal = 1.0f;
        float maxVal = -1.0f;

        for (int ch = 0; ch < numChannels; ++ch) {
            const float* data = source.getReadPointer(ch);
            int start = i * factor;
            int end = juce::jmin(start + factor, source.getNumSamples());

            for (int j = start; j < end; ++j) {
                float sample = data[j];
                if (sample < minVal) minVal = sample;
                if (sample > maxVal) maxVal = sample;
            }
        }

        minOut.push_back(minVal);
        maxOut.push_back(maxVal);
    }
}

inline MipMapWaveformCache::MipMap* MipMapWaveformCache::getOrCreateMipMap(const juce::String& hash) {
    auto it = cache.find(hash);
    if (it != cache.end()) {
        return &it->second;
    }
    return nullptr;
}

inline juce::String MipMapWaveformCache::computeFileHash(const juce::File& file) {
    if (!file.existsAsFile()) return {};

    auto input = file.createInputStream();
    if (input == nullptr) return {};

    const size_t bufferSize = 65536;
    std::vector<char> buffer(bufferSize);

    uint64_t hash = 1469598103934665603ULL;

    while (true) {
        auto bytesRead = input->read(buffer.data(), bufferSize);
        if (bytesRead <= 0) break;

        for (size_t i = 0; i < static_cast<size_t>(bytesRead); ++i) {
            hash ^= static_cast<uint8_t>(buffer[i]);
            hash *= 1099511628211ULL;
        }
    }

    return juce::String::toHexString(&hash, sizeof(hash));
}

inline std::unique_ptr<juce::AudioFormatReader> MipMapWaveformCache::createReaderFor(const juce::File& file) {
    return AudioFormatManagerService::getInstance().createReaderFor(file);
}
