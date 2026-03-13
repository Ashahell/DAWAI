/*
  test_track.cpp
  Tests for Track.h helper methods
*/

#include "../test_harness.h"

#include <iostream>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../src/project/Track.h"

void run_track_tests() {
    std::cout << "\n=== Track Tests ===" << std::endl;
    
    // Create a test track with ValueTree
    juce::ValueTree trackTree("Track");
    trackTree.setProperty("name", "Test Track", nullptr);
    trackTree.setProperty("type", "audio", nullptr);
    
    // Add clips child
    juce::ValueTree clips("Clips");
    trackTree.addChild(clips, -1, nullptr);
    
    // Create Track wrapper
    Track track(trackTree);
    
    // Test 1: Empty track - no clips with sources
    std::cout << "\n--- Empty Track Tests ---" << std::endl;
    TEST_ASSERT(track.getNumClipsWithSources() == 0, "Empty track has 0 clips with sources");
    
    // Accessing out of bounds should return invalid ValueTree
    auto clip = track.getClipWithSourceAtIndex(0);
    TEST_ASSERT(clip.isValid() == false, "Out of bounds returns invalid ValueTree");
    
    // Index should be -1 for invalid clip
    TEST_ASSERT(track.getClipIndexWithSource(juce::ValueTree()) == -1, "Invalid clip returns -1");
    
    // Test 2: Track with clips but no sources
    std::cout << "\n--- Mixed Clips Tests ---" << std::endl;
    
    // Add a clip without source
    juce::ValueTree clip1("Clip");
    clip1.setProperty("name", "Empty Clip", nullptr);
    clips.addChild(clip1, -1, nullptr);
    
    TEST_ASSERT(track.getNumClipsWithSources() == 0, "Track with empty clip has 0 clips with sources");
    
    // Test 3: Track with mixed clips (some with sources)
    clips.removeAllChildren(nullptr);
    
    // Add clip without source
    juce::ValueTree c1("Clip");
    c1.setProperty("name", "Empty Clip 1", nullptr);
    clips.addChild(c1, -1, nullptr);
    
    // Add clip with source
    juce::ValueTree c2("Clip");
    c2.setProperty("name", "Audio Clip 1", nullptr);
    c2.setProperty("source", "/path/to/audio1.wav", nullptr);
    clips.addChild(c2, -1, nullptr);
    
    // Add another clip without source
    juce::ValueTree c3("Clip");
    c3.setProperty("name", "Empty Clip 2", nullptr);
    clips.addChild(c3, -1, nullptr);
    
    // Add another clip with source
    juce::ValueTree c4("Clip");
    c4.setProperty("name", "Audio Clip 2", nullptr);
    c4.setProperty("source", "/path/to/audio2.wav", nullptr);
    clips.addChild(c4, -1, nullptr);
    
    // Only 2 clips have sources
    TEST_ASSERT(track.getNumClipsWithSources() == 2, "Track with 2 audio clips has 2 clips with sources");
    
    // Get first clip with source
    auto firstClip = track.getClipWithSourceAtIndex(0);
    TEST_ASSERT(firstClip.isValid() == true, "First clip with source is valid");
    TEST_ASSERT(firstClip.getProperty("name").toString() == "Audio Clip 1", "First clip name is correct");
    
    // Get second clip with source
    auto secondClip = track.getClipWithSourceAtIndex(1);
    TEST_ASSERT(secondClip.isValid() == true, "Second clip with source is valid");
    TEST_ASSERT(secondClip.getProperty("name").toString() == "Audio Clip 2", "Second clip name is correct");
    
    // Out of bounds
    auto invalidClip = track.getClipWithSourceAtIndex(2);
    TEST_ASSERT(invalidClip.isValid() == false, "Index 2 is out of bounds");
    
    // IndexOf tests
    TEST_ASSERT(track.getClipIndexWithSource(c2) == 0, "First audio clip has index 0");
    TEST_ASSERT(track.getClipIndexWithSource(c4) == 1, "Second audio clip has index 1");
    TEST_ASSERT(track.getClipIndexWithSource(c1) == -1, "Empty clip returns -1");
    TEST_ASSERT(track.getClipIndexWithSource(c3) == -1, "Empty clip returns -1");
    TEST_ASSERT(track.getClipIndexWithSource(juce::ValueTree()) == -1, "Invalid ValueTree returns -1");
    
    // Test 4: Track type conversion
    std::cout << "\n--- Type Conversion Tests ---" << std::endl;
    TEST_ASSERT(Track::typeToString(Track::Type::Audio) == "Audio", "Audio type to string");
    TEST_ASSERT(Track::typeToString(Track::Type::Midi) == "Midi", "Midi type to string");
    TEST_ASSERT(Track::typeToString(Track::Type::Bus) == "Bus", "Bus type to string");
    TEST_ASSERT(Track::typeToString(Track::Type::Master) == "Master", "Master type to string");
    
    TEST_ASSERT(Track::stringToType("Audio") == Track::Type::Audio, "String to Audio type");
    TEST_ASSERT(Track::stringToType("Midi") == Track::Type::Midi, "String to Midi type");
    TEST_ASSERT(Track::stringToType("Bus") == Track::Type::Bus, "String to Bus type");
    TEST_ASSERT(Track::stringToType("Master") == Track::Type::Master, "String to Master type");
    TEST_ASSERT(Track::stringToType("Unknown") == Track::Type::Audio, "Unknown defaults to Audio");
    
    std::cout << "\nTrack tests completed." << std::endl;
}
