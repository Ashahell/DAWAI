#include <catch.hpp>
#include "src/ai/AudioStorage.h"

TEST_CASE("AudioStorage Basic Operations", "[ai][audio_storage]") {
    juce::String tempPath = juce::File::getSpecialLocation(juce::File::tempDirectory).getFullPathName() + "/test_audio_storage";
    juce::File tempDir(tempPath);
    if (tempDir.exists()) {
        tempDir.deleteRecursively();
    }
    tempDir.createDirectory();

    AudioStorage storage(tempPath);

    SECTION("Initial state") {
        REQUIRE(storage.getNumFiles() == 0);
        REQUIRE(storage.getStorageSize() == 0);
    }

    SECTION("Default quota is 10GB") {
        REQUIRE(storage.getQuota() == 10ULL * 1024 * 1024 * 1024);
    }

    SECTION("Can set custom quota") {
        storage.setQuota(1024 * 1024); // 1MB
        REQUIRE(storage.getQuota() == 1024 * 1024);
    }

    SECTION("Temp directory created") {
        REQUIRE(tempDir.exists());
    }

    tempDir.deleteRecursively();
}

TEST_CASE("AudioStorage Hash Computation", "[ai][audio_storage]") {
    SECTION("Hash of empty data is invalid") {
        juce::String hash = AudioStorage::computeHash(nullptr, 0);
        REQUIRE(hash.isEmpty());
    }

    SECTION("Hash of data is consistent") {
        const char* data = "test audio data";
        juce::String hash1 = AudioStorage::computeHash(data, strlen(data));
        juce::String hash2 = AudioStorage::computeHash(data, strlen(data));
        
        REQUIRE(hash1.isNotEmpty());
        REQUIRE(hash1 == hash2);
    }

    SECTION("Hash of different data is different") {
        const char* data1 = "test data 1";
        const char* data2 = "test data 2";
        
        juce::String hash1 = AudioStorage::computeHash(data1, strlen(data1));
        juce::String hash2 = AudioStorage::computeHash(data2, strlen(data2));
        
        REQUIRE(hash1 != hash2);
    }

    SECTION("Hash of file that doesn't exist is empty") {
        juce::File nonExistent("/nonexistent/file.wav");
        juce::String hash = AudioStorage::computeHash(nonExistent);
        REQUIRE(hash.isEmpty());
    }
}

TEST_CASE("AudioStorage Store and Retrieve", "[ai][audio_storage]") {
    juce::String tempPath = juce::File::getSpecialLocation(juce::File::tempDirectory).getFullPathName() + "/test_audio_store";
    juce::File tempDir(tempPath);
    if (tempDir.exists()) {
        tempDir.deleteRecursively();
    }
    tempDir.createDirectory();

    AudioStorage storage(tempPath);

    SECTION("Store audio from string") {
        juce::String audioData = "fake audio data for testing";
        juce::String hash = storage.storeAudio(audioData, "wav");
        
        REQUIRE(hash.isNotEmpty());
        REQUIRE(storage.hasAudio(hash) == true);
    }

    SECTION("Store duplicate returns same hash") {
        juce::String audioData = "duplicate test data";
        juce::String hash1 = storage.storeAudio(audioData, "wav");
        juce::String hash2 = storage.storeAudio(audioData, "wav");
        
        REQUIRE(hash1 == hash2);
    }

    SECTION("Store empty data returns empty hash") {
        juce::String hash = storage.storeAudio("", "wav");
        REQUIRE(hash.isEmpty());
    }

    SECTION("Get audio file") {
        juce::String audioData = "test audio content";
        juce::String hash = storage.storeAudio(audioData, "wav");
        
        juce::File audioFile = storage.getAudio(hash);
        REQUIRE(audioFile.existsAsFile());
    }

    SECTION("Get non-existent audio returns invalid file") {
        juce::File audioFile = storage.getAudio("nonexistent_hash");
        REQUIRE(audioFile.existsAsFile() == false);
    }

    SECTION("File count increases") {
        REQUIRE(storage.getNumFiles() == 0);
        
        storage.storeAudio("audio1", "wav");
        REQUIRE(storage.getNumFiles() == 1);
        
        storage.storeAudio("audio2", "wav");
        REQUIRE(storage.getNumFiles() == 2);
    }

    SECTION("Storage size increases") {
        juce::String audioData = "test audio data here";
        int64_t sizeBefore = storage.getStorageSize();
        
        storage.storeAudio(audioData, "wav");
        int64_t sizeAfter = storage.getStorageSize();
        
        REQUIRE(sizeAfter > sizeBefore);
    }

    tempDir.deleteRecursively();
}

TEST_CASE("AudioStorage Remove and Clear", "[ai][audio_storage]") {
    juce::String tempPath = juce::File::getSpecialLocation(juce::File::tempDirectory).getFullPathName() + "/test_audio_remove";
    juce::File tempDir(tempPath);
    if (tempDir.exists()) {
        tempDir.deleteRecursively();
    }
    tempDir.createDirectory();

    AudioStorage storage(tempPath);

    SECTION("Remove existing audio") {
        juce::String hash = storage.storeAudio("removable data", "wav");
        REQUIRE(storage.hasAudio(hash) == true);
        
        bool removed = storage.removeAudio(hash);
        REQUIRE(removed == true);
        REQUIRE(storage.hasAudio(hash) == false);
    }

    SECTION("Remove non-existent audio returns false") {
        bool removed = storage.removeAudio("nonexistent");
        REQUIRE(removed == false);
    }

    SECTION("Clear all audio") {
        storage.storeAudio("audio1", "wav");
        storage.storeAudio("audio2", "wav");
        storage.storeAudio("audio3", "wav");
        
        REQUIRE(storage.getNumFiles() == 3);
        
        storage.clear();
        
        REQUIRE(storage.getNumFiles() == 0);
        REQUIRE(storage.getStorageSize() == 0);
    }

    tempDir.deleteRecursively();
}

TEST_CASE("AudioStorage Quota Enforcement", "[ai][audio_storage]") {
    juce::String tempPath = juce::File::getSpecialLocation(juce::File::tempDirectory).getFullPathName() + "/test_quota";
    juce::File tempDir(tempPath);
    if (tempDir.exists()) {
        tempDir.deleteRecursively();
    }
    tempDir.createDirectory();

    SECTION("Enforce quota when under limit") {
        AudioStorage storage(tempPath);
        storage.setQuota(100 * 1024 * 1024); // 100MB
        
        storage.storeAudio("small data", "wav");
        bool success = storage.enforceQuota();
        
        REQUIRE(success == true);
    }

    SECTION("StorageInfo reports correct values") {
        AudioStorage storage(tempPath);
        storage.setQuota(50 * 1024 * 1024); // 50MB
        
        storage.storeAudio("test audio content", "wav");
        
        auto info = storage.getStorageInfo();
        
        REQUIRE(info.numFiles >= 1);
        REQUIRE(info.quotaBytes == 50 * 1024 * 1024);
        REQUIRE(info.totalSizeBytes > 0);
        REQUIRE(info.usagePercent >= 0.0f);
    }

    tempDir.deleteRecursively();
}
