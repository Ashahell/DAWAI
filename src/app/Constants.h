#pragma once

#include <juce_core/juce_core.h>

// =============================================================================
// DAW-AI Constants
// =============================================================================
// This file centralizes all magic numbers and hardcoded values throughout the
// codebase. All numeric values should be defined here as constants rather than
// scattered throughout the code.
// =============================================================================

namespace Constants {

// -----------------------------------------------------------------------------
// UI Dimensions
// -----------------------------------------------------------------------------
namespace UI {

// Timeline
static constexpr int kTrackZoneWidth = 30;           // Width of track selection zone (left edge)
static constexpr int kDefaultTrackHeight = 40;       // Default height of a track in timeline
static constexpr int kMinTrackHeight = 20;           // Minimum track height
static constexpr int kMaxTrackHeight = 100;           // Maximum track height
static constexpr int kRulerHeight = 30;               // Height of time ruler

// Mixer
static constexpr int kMixerStripWidth = 100;         // Width of mixer channel strip
static constexpr int kMixerFaderHeight = 100;        // Height of fader in mixer
static constexpr int kMixerKnobSize = 32;             // Size of rotary knobs

// Waveform Display
static constexpr double kDefaultWaveformZoom = 0.1;  // Default zoom level for waveform
static constexpr double kMinWaveformZoom = 0.01;      // Minimum zoom
static constexpr double kMaxWaveformZoom = 10.0;      // Maximum zoom
static constexpr int kWaveformHeaderHeight = 20;     // Height reserved for clip header in waveform view
static constexpr int kWaveformClipPadding = 4;        // Padding below waveform

// Notifications
static constexpr int kMaxNotifications = 5;          // Maximum number of notifications
static constexpr int kNotificationTimeoutMs = 3000;   // Auto-dismiss timeout in ms

} // namespace UI

// -----------------------------------------------------------------------------
// Timeline & View Settings
// -----------------------------------------------------------------------------
namespace Timeline {

static constexpr double kDefaultViewDuration = 60.0;     // Default view duration in seconds
static constexpr double kDefaultPixelsPerSecond = 10.0;  // Default zoom (pixels per second)
static constexpr double kMinPixelsPerSecond = 1.0;        // Minimum zoom
static constexpr double kMaxPixelsPerSecond = 100.0;       // Maximum zoom

// Zoom factors
static constexpr double kZoomInFactor = 1.25;       // Multiply zoom by this when zooming in
static constexpr double kZoomOutFactor = 0.8;        // Multiply zoom by when zooming out

} // namespace Timeline

// -----------------------------------------------------------------------------
// Audio Settings
// -----------------------------------------------------------------------------
namespace Audio {

// Sample rates
static constexpr double kDefaultSampleRate = 44100.0;    // Default sample rate
static constexpr double kCommonSampleRate44k = 44100.0;  // Common 44.1kHz
static constexpr double kCommonSampleRate48k = 48000.0;  // Common 48kHz

// Buffer sizes
static constexpr int kDefaultBufferSize = 512;          // Default buffer size
static constexpr int kMinBufferSize = 32;                 // Minimum buffer size
static constexpr int kMaxBufferSize = 4096;               // Maximum buffer size

// Waveform cache
static constexpr int kMaxWaveformCacheSize = 50;        // Maximum cached waveforms
static constexpr double kWaveformThumbnailDpi = 72.0;     // DPI for thumbnails

// FFT
static constexpr int kDefaultFFTSize = 1024;            // Default FFT window size

// Volume/Level
static constexpr float kDefaultVolume = 1.0f;            // Default volume (0.0 - 1.0)
static constexpr float kMaxVolume = 2.0f;                // Maximum volume (can exceed 1.0)
static constexpr float kMinVolume = 0.0f;                // Minimum volume
static constexpr float kUnityVolume = 1.0f;              // Unity gain

// Metering
static constexpr float kMeterSilenceThreshold = 0.0001f; // Below this is considered silence
static constexpr float kMeterMinDb = -60.0f;             // Minimum dB for meter display
static constexpr float kMeterDecayRate = 0.95f;           // Meter decay rate
static constexpr float kMeterPeakDecayRate = 0.999f;      // Peak hold decay rate

} // namespace Audio

// -----------------------------------------------------------------------------
// Transport & Tempo
// -----------------------------------------------------------------------------
namespace Transport {

static constexpr double kDefaultBPM = 120.0;             // Default tempo
static constexpr double kMinBPM = 20.0;                   // Minimum tempo
static constexpr double kMaxBPM = 999.0;                 // Maximum tempo
static constexpr double kDefaultTempoSliderRange = 0.1;  // Slider step size

// Tempo slider range (used in UI)
static constexpr double kMinBpmSlider = 40.0;            // Minimum tempo slider value
static constexpr double kMaxBpmSlider = 240.0;            // Maximum tempo slider value

// Quantization
static constexpr double kDefaultQuantization = 1.0;      // Default quantization in beats

// Metronome
static constexpr float kClickDurationSeconds = 0.015f;  // Metronome click duration

} // namespace Transport

// -----------------------------------------------------------------------------
// MIDI & Piano Roll
// -----------------------------------------------------------------------------
namespace MIDI {

static constexpr int kNumMidiNotes = 128;                // Standard MIDI note range
static constexpr double kDefaultNoteDuration = 0.5;      // Default note duration in beats

} // namespace MIDI

// -----------------------------------------------------------------------------
// File & Path Settings
// -----------------------------------------------------------------------------
namespace Files {

static constexpr int kMaxRecentFiles = 10;               // Maximum recent files to remember
static constexpr int kMaxAutoSaveBackups = 5;            // Maximum auto-save backups
static constexpr int kAutoSaveIntervalSeconds = 30;      // Auto-save interval

} // namespace Files

// -----------------------------------------------------------------------------
// Colors (as hex values for JUCE)
// -----------------------------------------------------------------------------
namespace Colors {

// Default track colors (can be used for new tracks)
static constexpr int kTrackColor1 = 0xFF5B9BD5;  // Blue
static constexpr int kTrackColor2 = 0xFFED7D31;   // Orange
static constexpr int kTrackColor3 = 0xFFA5A5A5;   // Gray
static constexpr int kTrackColor4 = 0xFF4472C4;   // Dark Blue
static constexpr int kTrackColor5 = 0xFFFFC000;   // Yellow

} // namespace Colors

} // namespace Constants
