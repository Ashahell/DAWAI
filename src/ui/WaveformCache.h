#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_graphics/juce_graphics.h>
#include <map>
#include <mutex>
#include "../engine/AudioFormatManagerService.h"

class WaveformCache
{
public:
    WaveformCache();
    ~WaveformCache() = default;

    struct WaveformData {
        juce::Image image;
        double duration;
        double samplesPerPixel;
    };

    juce::Image getWaveform(const juce::File& audioFile, int width, int height);
    void clearCache();
    void clearCacheForFile(const juce::File& audioFile);

    static WaveformCache& getInstance();

private:
    struct CacheEntry {
        juce::Image image;
        juce::Time lastAccess;
        double duration;
        int originalWidth;
        int originalHeight;
    };

    juce::String getFileHash(const juce::File& file) const;
    bool loadAndRenderWaveform(const juce::File& file, int width, int height, juce::Image& result);

    std::map<juce::String, CacheEntry> cache;
    std::mutex cacheLock;

    static constexpr int maxCacheSize = 50;
    static constexpr double thumbnailDpi = 72.0;
};

inline WaveformCache::WaveformCache()
{
}

inline juce::String WaveformCache::getFileHash(const juce::File& file) const
{
    if (!file.exists()) return {};
    return file.getFileName() + "_" + juce::String(file.getSize());
}

inline bool WaveformCache::loadAndRenderWaveform(const juce::File& file, int width, int height, juce::Image& result)
{
    auto reader = AudioFormatManagerService::getInstance().createReaderFor(file);
    if (reader == nullptr) return false;

    double sampleRate = reader->sampleRate;
    int64_t numSamples = reader->lengthInSamples;
    double duration = (double)numSamples / sampleRate;

    int waveformWidth = width;
    int samplesPerPixel = (int)(numSamples / waveformWidth);
    if (samplesPerPixel < 1) samplesPerPixel = 1;

    result = juce::Image(juce::Image::RGB, waveformWidth, height, true);
    juce::Graphics g(result);

    g.fillAll(juce::Colours::darkgrey);

    // Read audio data in chunks
    const int bufferSize = 8192;
    std::vector<float> channel0(bufferSize);
    std::vector<float> channel1(bufferSize);
    float* channels[2] = { channel0.data(), channel1.data() };
    
    std::vector<float> minValues(waveformWidth, 0.0f);
    std::vector<float> maxValues(waveformWidth, 0.0f);

    for (int i = 0; i < waveformWidth; ++i) {
        int64_t startSample = (int64_t)i * samplesPerPixel;
        int samplesToRead = (int)juce::jmin((int64_t)samplesPerPixel, numSamples - startSample);

        if (samplesToRead > 0) {
            samplesToRead = juce::jmin(samplesToRead, bufferSize);
            reader->read(channels, 2, startSample, samplesToRead);

            float minVal = 1.0f;
            float maxVal = -1.0f;

            for (int ch = 0; ch < 2; ++ch) {
                auto* data = channels[ch];
                for (int s = 0; s < samplesToRead; ++s) {
                    float val = data[s];
                    if (val < minVal) minVal = val;
                    if (val > maxVal) maxVal = val;
                }
            }

            minValues[i] = minVal;
            maxValues[i] = maxVal;
        }
    }

    int centerY = height / 2;
    float amplitude = height / 2.0f * 0.9f;

    for (int i = 0; i < waveformWidth; ++i) {
        int y1 = centerY - (int)(maxValues[i] * amplitude);
        int y2 = centerY - (int)(minValues[i] * amplitude);

        if (y1 > y2) {
            int temp = y1;
            y1 = y2;
            y2 = temp;
        }

        g.setColour(juce::Colours::lightgreen.withAlpha(0.8f));
        g.drawLine((float)i, (float)centerY, (float)i, (float)y1, 1.0f);

        g.setColour(juce::Colours::cyan.withAlpha(0.6f));
        g.drawLine((float)i, (float)y1, (float)i, (float)y2, 1.0f);

        g.setColour(juce::Colours::lightgreen.withAlpha(0.8f));
        g.drawLine((float)i, (float)y2, (float)i, (float)centerY, 1.0f);
    }

    return true;
}

inline juce::Image WaveformCache::getWaveform(const juce::File& audioFile, int width, int height)
{
    std::lock_guard<std::mutex> lock(cacheLock);

    juce::String hash = getFileHash(audioFile);
    if (hash.isEmpty()) return {};

    auto it = cache.find(hash);
    if (it != cache.end()) {
        it->second.lastAccess = juce::Time::getCurrentTime();
        return it->second.image;
    }

    juce::Image waveform;
    if (loadAndRenderWaveform(audioFile, width, height, waveform)) {
        CacheEntry entry;
        entry.image = waveform;
        entry.lastAccess = juce::Time::getCurrentTime();
        entry.duration = 0.0;
        entry.originalWidth = width;
        entry.originalHeight = height;

        if ((int)cache.size() >= maxCacheSize) {
            juce::Time oldest = juce::Time::getCurrentTime();
            juce::String oldestKey;
            for (auto& pair : cache) {
                if (pair.second.lastAccess < oldest) {
                    oldest = pair.second.lastAccess;
                    oldestKey = pair.first;
                }
            }
            if (oldestKey.isNotEmpty()) {
                cache.erase(oldestKey);
            }
        }

        cache[hash] = entry;
        return waveform;
    }

    return {};
}

inline void WaveformCache::clearCache()
{
    std::lock_guard<std::mutex> lock(cacheLock);
    cache.clear();
}

inline void WaveformCache::clearCacheForFile(const juce::File& audioFile)
{
    std::lock_guard<std::mutex> lock(cacheLock);
    juce::String hash = getFileHash(audioFile);
    if (!hash.isEmpty()) {
        cache.erase(hash);
    }
}

inline WaveformCache& WaveformCache::getInstance()
{
    static WaveformCache instance;
    return instance;
}
