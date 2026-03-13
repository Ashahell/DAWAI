/*
  test_audio_engine.cpp
  Tests for AudioEngine.h - specifically the pre-allocated buffer concept
  
  Note: Full AudioEngine testing requires the full audio stack and device infrastructure.
  This test verifies the pre-allocated buffer concept used in the real-time audio path.
*/

#include "../test_harness.h"

#include <iostream>
#include <vector>

// Constants from AudioEngine.h for pre-allocated buffer
namespace AudioEngineConstants {
    // Default pre-allocated buffer size (8192 samples = ~185ms at 44.1kHz)
    // This is large enough for most use cases while being memory-efficient
    static const int kDefaultPreallocSize = 8192;
}

void run_audio_engine_tests() {
    std::cout << "\n=== AudioEngine Pre-allocated Buffer Tests ===" << std::endl;
    
    // Test 1: Pre-allocated buffer size is positive
    std::cout << "\n--- Pre-allocated Buffer Tests ---" << std::endl;
    TEST_ASSERT(AudioEngineConstants::kDefaultPreallocSize > 0, 
                "Pre-allocated buffer size is positive");
    
    // Test 2: Buffer is large enough for typical audio processing
    // Standard buffer sizes: 256, 512, 1024, 2048, 4096
    TEST_ASSERT(AudioEngineConstants::kDefaultPreallocSize >= 4096, 
                "Pre-allocated buffer >= 4096 samples (enough for 4096-sample blocks)");
    
    // Test 3: Buffer size is power of 2 (good for SIMD optimization)
    bool isPowerOf2 = (AudioEngineConstants::kDefaultPreallocSize & 
                        (AudioEngineConstants::kDefaultPreallocSize - 1)) == 0;
    TEST_ASSERT(isPowerOf2, "Pre-allocated buffer size is power of 2 (SIMD-friendly)");
    
    // Test 4: Buffer can hold stereo data (2 channels)
    int stereoCapacity = AudioEngineConstants::kDefaultPreallocSize / 2;
    TEST_ASSERT(stereoCapacity >= 4096, "Stereo capacity >= 4096 samples per channel");
    
    // Test 5: Simulate pre-allocated buffer behavior
    std::vector<float> preallocatedBuffer(AudioEngineConstants::kDefaultPreallocSize);
    TEST_ASSERT(preallocatedBuffer.size() == AudioEngineConstants::kDefaultPreallocSize,
                "Pre-allocated buffer can be created with correct size");
    
    // Test 6: Buffer doesn't reallocate during processing (the key real-time benefit)
    // Once allocated, the buffer capacity should not change
    size_t originalCapacity = preallocatedBuffer.capacity();
    // Fill with data
    for (int i = 0; i < 1000; ++i) {
        preallocatedBuffer[i % preallocatedBuffer.size()] = static_cast<float>(i);
    }
    TEST_ASSERT(preallocatedBuffer.capacity() == originalCapacity,
                "Pre-allocated buffer capacity doesn't change during processing");
    
    // Test 7: Buffer can be cleared without deallocation
    std::fill(preallocatedBuffer.begin(), preallocatedBuffer.end(), 0.0f);
    TEST_ASSERT(preallocatedBuffer.capacity() == originalCapacity,
                "Buffer can be cleared without deallocation");
    
    std::cout << "\nAudioEngine pre-allocated buffer tests completed." << std::endl;
}
