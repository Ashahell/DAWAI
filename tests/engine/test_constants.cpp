/*
  test_constants.cpp
  Tests for Constants.h
*/

#include "../test_harness.h"

#include <iostream>
#include <cmath>
#include "../src/app/Constants.h"

void run_constants_tests() {
    std::cout << "\n=== Constants Tests ===" << std::endl;
    
    // UI Tests
    std::cout << "\n--- UI Namespace Tests ---" << std::endl;
    
    // Track heights
    TEST_ASSERT(Constants::UI::kDefaultTrackHeight > 0, "Default track height > 0");
    TEST_ASSERT(Constants::UI::kMinTrackHeight > 0, "Min track height > 0");
    TEST_ASSERT(Constants::UI::kMaxTrackHeight > 0, "Max track height > 0");
    TEST_ASSERT(Constants::UI::kMinTrackHeight <= Constants::UI::kDefaultTrackHeight, "Min <= Default track height");
    TEST_ASSERT(Constants::UI::kDefaultTrackHeight <= Constants::UI::kMaxTrackHeight, "Default <= Max track height");
    
    // Mixer
    TEST_ASSERT(Constants::UI::kMixerStripWidth > 0, "Mixer strip width > 0");
    TEST_ASSERT(Constants::UI::kMixerFaderHeight > 0, "Mixer fader height > 0");
    TEST_ASSERT(Constants::UI::kMixerKnobSize > 0, "Mixer knob size > 0");
    
    // Waveform
    TEST_ASSERT(Constants::UI::kDefaultWaveformZoom > 0, "Default waveform zoom > 0");
    TEST_ASSERT(Constants::UI::kMinWaveformZoom > 0, "Min waveform zoom > 0");
    TEST_ASSERT(Constants::UI::kMaxWaveformZoom > 0, "Max waveform zoom > 0");
    TEST_ASSERT(Constants::UI::kMinWaveformZoom <= Constants::UI::kDefaultWaveformZoom, "Min <= Default waveform zoom");
    TEST_ASSERT(Constants::UI::kDefaultWaveformZoom <= Constants::UI::kMaxWaveformZoom, "Default <= Max waveform zoom");
    
    // Timeline Tests
    std::cout << "\n--- Timeline Namespace Tests ---" << std::endl;
    TEST_ASSERT(Constants::Timeline::kDefaultViewDuration > 0, "Default view duration > 0");
    TEST_ASSERT(Constants::Timeline::kDefaultPixelsPerSecond > 0, "Default pixels per second > 0");
    TEST_ASSERT(Constants::Timeline::kMinPixelsPerSecond > 0, "Min pixels per second > 0");
    TEST_ASSERT(Constants::Timeline::kMaxPixelsPerSecond > 0, "Max pixels per second > 0");
    TEST_ASSERT(Constants::Timeline::kZoomInFactor > 1.0, "Zoom in factor > 1.0");
    TEST_ASSERT(Constants::Timeline::kZoomOutFactor > 0.0 && Constants::Timeline::kZoomOutFactor < 1.0, "Zoom out factor between 0 and 1");
    
    // Audio Tests
    std::cout << "\n--- Audio Namespace Tests ---" << std::endl;
    TEST_ASSERT(Constants::Audio::kDefaultSampleRate > 0, "Default sample rate > 0");
    TEST_ASSERT(Constants::Audio::kCommonSampleRate44k > 0, "44k sample rate > 0");
    TEST_ASSERT(Constants::Audio::kCommonSampleRate48k > 0, "48k sample rate > 0");
    TEST_ASSERT(Constants::Audio::kDefaultBufferSize > 0, "Default buffer size > 0");
    TEST_ASSERT(Constants::Audio::kMinBufferSize > 0, "Min buffer size > 0");
    TEST_ASSERT(Constants::Audio::kMaxBufferSize > 0, "Max buffer size > 0");
    TEST_ASSERT(Constants::Audio::kMinVolume >= 0.0f, "Min volume >= 0");
    TEST_ASSERT(Constants::Audio::kMaxVolume >= Constants::Audio::kDefaultVolume, "Max volume >= Default");
    TEST_ASSERT(Constants::Audio::kMeterDecayRate > 0.0f && Constants::Audio::kMeterDecayRate <= 1.0f, "Meter decay rate valid");
    TEST_ASSERT(Constants::Audio::kMeterPeakDecayRate > 0.0f && Constants::Audio::kMeterPeakDecayRate <= 1.0f, "Meter peak decay valid");
    
    // Transport Tests
    std::cout << "\n--- Transport Namespace Tests ---" << std::endl;
    TEST_ASSERT(Constants::Transport::kDefaultBPM > 0, "Default BPM > 0");
    TEST_ASSERT(Constants::Transport::kMinBPM > 0, "Min BPM > 0");
    TEST_ASSERT(Constants::Transport::kMaxBPM > Constants::Transport::kMinBPM, "Max BPM > Min BPM");
    TEST_ASSERT(Constants::Transport::kDefaultBPM >= Constants::Transport::kMinBPM, "Default BPM >= Min BPM");
    TEST_ASSERT(Constants::Transport::kDefaultBPM <= Constants::Transport::kMaxBPM, "Default BPM <= Max BPM");
    TEST_ASSERT(Constants::Transport::kMinBpmSlider > 0, "Min BPM slider > 0");
    TEST_ASSERT(Constants::Transport::kMaxBpmSlider > Constants::Transport::kMinBpmSlider, "Max BPM slider > Min BPM slider");
    TEST_ASSERT(Constants::Transport::kDefaultTempoSliderRange > 0, "Tempo slider range > 0");
    
    // MIDI Tests
    std::cout << "\n--- MIDI Namespace Tests ---" << std::endl;
    TEST_ASSERT(Constants::MIDI::kNumMidiNotes == 128, "MIDI note count = 128");
    TEST_ASSERT(Constants::MIDI::kDefaultNoteDuration > 0, "Default note duration > 0");
    
    // Files Tests
    std::cout << "\n--- Files Namespace Tests ---" << std::endl;
    TEST_ASSERT(Constants::Files::kMaxRecentFiles > 0, "Max recent files > 0");
    TEST_ASSERT(Constants::Files::kMaxAutoSaveBackups > 0, "Max auto-save backups > 0");
    TEST_ASSERT(Constants::Files::kAutoSaveIntervalSeconds > 0, "Auto-save interval > 0");
    
    std::cout << "\nConstants tests completed." << std::endl;
}
