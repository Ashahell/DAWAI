#pragma once

#include <juce_core/juce_core.h>
#include <atomic>
#include <map>

class AudioStorage {
public:
    AudioStorage();
    explicit AudioStorage(const juce::String& basePath);
    ~AudioStorage();

    juce::String storeAudio(const juce::File& audioFile);
    juce::String storeAudio(const juce::String& audioData, const juce::String& extension);
    
    bool hasAudio(const juce::String& hash) const;
    juce::File getAudio(const juce::String& hash) const;
    
    bool removeAudio(const juce::String& hash);
    void clear();

    int64_t getStorageSize() const;
    int64_t getQuota() const { return quotaBytes; }
    void setQuota(int64_t bytes) { quotaBytes = bytes; }

    bool enforceQuota();
    int getNumFiles() const;

    static juce::String computeHash(const juce::File& file);
    static juce::String computeHash(const void* data, size_t size);

    struct StorageInfo {
        int64_t totalSizeBytes = 0;
        int numFiles = 0;
        int64_t quotaBytes = 0;
        float usagePercent = 0.0f;
    };

    StorageInfo getStorageInfo() const;

private:
    juce::File baseDirectory;
    int64_t quotaBytes;
    std::map<juce::String, int64_t> fileSizes;
    mutable juce::CriticalSection lock;

    void scanStorage();
    void removeOldestFiles(int numToRemove);
};

inline AudioStorage::AudioStorage() {
    juce::File appData(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory));
    baseDirectory = appData.getChildFile("DAW-AI/AudioStorage");
    quotaBytes = 10ULL * 1024 * 1024 * 1024;
    
    if (!baseDirectory.exists()) {
        baseDirectory.createDirectory();
    }
    
    scanStorage();
}

inline AudioStorage::AudioStorage(const juce::String& path) 
    : baseDirectory(path), quotaBytes(10ULL * 1024 * 1024 * 1024) {
    if (!baseDirectory.exists()) {
        baseDirectory.createDirectory();
    }
    scanStorage();
}

inline AudioStorage::~AudioStorage() {
}

inline void AudioStorage::scanStorage() {
    juce::ScopedLock lock(lock);
    fileSizes.clear();
    
    if (!baseDirectory.exists()) return;
    
    for (auto it = baseDirectory.findChildFiles(juce::File::findFiles, false); it.next(); ) {
        auto file = it.getFile();
        auto hash = file.getFileNameWithoutExtension();
        fileSizes[hash] = file.getSize();
    }
}

inline juce::String AudioStorage::storeAudio(const juce::File& audioFile) {
    if (!audioFile.existsAsFile()) {
        return juce::String();
    }
    
    auto hash = computeHash(audioFile);
    auto destFile = baseDirectory.getChildFile(hash + audioFile.getFileExtension());
    
    if (destFile.existsAsFile()) {
        return hash;
    }
    
    bool success = audioFile.copyFileTo(destFile);
    
    if (success) {
        juce::ScopedLock lock(lock);
        fileSizes[hash] = destFile.getSize();
        
        if (getStorageSize() > quotaBytes) {
            enforceQuota();
        }
        
        return hash;
    }
    
    return juce::String();
}

inline juce::String AudioStorage::storeAudio(const juce::String& audioData, const juce::String& extension) {
    if (audioData.isEmpty()) {
        return juce::String();
    }
    
    auto hash = computeHash(audioData.getCharPointer(), audioData.getSize());
    auto destFile = baseDirectory.getChildFile(hash + "." + extension);
    
    if (destFile.existsAsFile()) {
        return hash;
    }
    
    bool success = destFile.replaceWithText(audioData);
    
    if (success) {
        juce::ScopedLock lock(lock);
        fileSizes[hash] = destFile.getSize();
        
        if (getStorageSize() > quotaBytes) {
            enforceQuota();
        }
        
        return hash;
    }
    
    return juce::String();
}

inline bool AudioStorage::hasAudio(const juce::String& hash) const {
    juce::ScopedLock lock(lock);
    return fileSizes.find(hash) != fileSizes.end();
}

inline juce::File AudioStorage::getAudio(const juce::String& hash) const {
    juce::ScopedLock lock(lock);
    
    auto it = fileSizes.find(hash);
    if (it != fileSizes.end()) {
        for (auto fileIt = baseDirectory.findChildFiles(juce::File::findFiles, false); fileIt.next(); ) {
            auto file = fileIt.getFile();
            if (file.getFileNameWithoutExtension() == hash) {
                return file;
            }
        }
    }
    
    return juce::File();
}

inline bool AudioStorage::removeAudio(const juce::String& hash) {
    juce::ScopedLock lock(lock);
    
    for (auto fileIt = baseDirectory.findChildFiles(juce::File::findFiles, false); fileIt.next(); ) {
        auto file = fileIt.getFile();
        if (file.getFileNameWithoutExtension() == hash) {
            bool deleted = file.deleteFile();
            if (deleted) {
                fileSizes.erase(hash);
            }
            return deleted;
        }
    }
    
    return false;
}

inline void AudioStorage::clear() {
    juce::ScopedLock lock(lock);
    
    for (auto fileIt = baseDirectory.findChildFiles(juce::File::findFiles, false); fileIt.next(); ) {
        fileIt.getFile().deleteFile();
    }
    
    fileSizes.clear();
}

inline int64_t AudioStorage::getStorageSize() const {
    juce::ScopedLock lock(lock);
    
    int64_t total = 0;
    for (const auto& pair : fileSizes) {
        total += pair.second;
    }
    return total;
}

inline bool AudioStorage::enforceQuota() {
    int64_t currentSize = getStorageSize();
    
    if (currentSize <= quotaBytes) {
        return true;
    }
    
    int64_t targetSize = quotaBytes * 9 / 10;
    int numToRemove = 0;
    
    {
        juce::ScopedLock lock(lock);
        numToRemove = static_cast<int>(fileSizes.size() / 10);
        if (numToRemove < 1) numToRemove = 1;
    }
    
    removeOldestFiles(numToRemove);
    
    return getStorageSize() <= targetSize;
}

inline void AudioStorage::removeOldestFiles(int numToRemove) {
    std::vector<std::pair<juce::Time, juce::String>> filesWithTime;
    
    {
        juce::ScopedLock lock(lock);
        for (const auto& pair : fileSizes) {
            auto file = getAudio(pair.first);
            if (file.existsAsFile()) {
                filesWithTime.push_back({file.getCreationTime(), pair.first});
            }
        }
    }
    
    std::sort(filesWithTime.begin(), filesWithTime.end(),
        [](const auto& a, const auto& b) { return a.first < b.first; });
    
    int removed = 0;
    for (const auto& pair : filesWithTime) {
        if (removed >= numToRemove) break;
        
        if (removeAudio(pair.second)) {
            removed++;
        }
    }
}

inline int AudioStorage::getNumFiles() const {
    juce::ScopedLock lock(lock);
    return static_cast<int>(fileSizes.size());
}

inline juce::String AudioStorage::computeHash(const juce::File& file) {
    if (!file.existsAsFile()) {
        return juce::String();
    }
    
    auto input = file.createInputStream();
    if (input == nullptr) {
        return juce::String();
    }
    
    const size_t bufferSize = 65536;
    std::vector<char> buffer(bufferSize);
    size_t totalRead = 0;
    
    uint64_t hash = 1469598103934665603ULL;
    
    while (true) {
        auto bytesRead = input->read(buffer.data(), bufferSize);
        if (bytesRead <= 0) break;
        
        for (size_t i = 0; i < static_cast<size_t>(bytesRead); ++i) {
            hash ^= static_cast<uint8_t>(buffer[i]);
            hash *= 1099511628211ULL;
        }
        totalRead += bytesRead;
    }
    
    return juce::String::toHexString(&hash, sizeof(hash));
}

inline juce::String AudioStorage::computeHash(const void* data, size_t size) {
    if (data == nullptr || size == 0) {
        return juce::String();
    }
    
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    uint64_t hash = 1469598103934665603ULL;
    
    for (size_t i = 0; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 1099511628211ULL;
    }
    
    return juce::String::toHexString(&hash, sizeof(hash));
}

inline AudioStorage::StorageInfo AudioStorage::getStorageInfo() const {
    StorageInfo info;
    info.totalSizeBytes = getStorageSize();
    info.numFiles = getNumFiles();
    info.quotaBytes = quotaBytes;
    info.usagePercent = quotaBytes > 0 ? 
        (static_cast<float>(info.totalSizeBytes) / static_cast<float>(quotaBytes)) * 100.0f : 0.0f;
    return info;
}
