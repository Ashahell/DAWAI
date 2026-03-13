#pragma once

#include <juce_core/juce_core.h>

// =============================================================================
// UI Strings
// =============================================================================
// This file centralizes all hardcoded UI strings throughout the codebase.
// All user-facing strings should be defined here rather than scattered in code.
// =============================================================================

namespace UIStrings {

// -----------------------------------------------------------------------------
// Menu Names
// -----------------------------------------------------------------------------
namespace Menus {

static const juce::StringArray& getMainMenuItems() {
    static const juce::StringArray items = {
        "File",
        "Edit", 
        "View",
        "Transport",
        "Track",
        "AI",
        "Settings",
        "Help"
    };
    return items;
}

} // namespace Menus

// -----------------------------------------------------------------------------
// File Menu
// -----------------------------------------------------------------------------
namespace FileMenu {

static const juce::String& newProject() {
    static const juce::String s = "New Project";
    return s;
}
static const juce::String& open() {
    static const juce::String s = "Open...";
    return s;
}
static const juce::String& save() {
    static const juce::String s = "Save";
    return s;
}
static const juce::String& saveAs() {
    static const juce::String s = "Save As...";
    return s;
}
static const juce::String& exportAudio() {
    static const juce::String s = "Export Audio...";
    return s;
}
static const juce::String& quit() {
    static const juce::String s = "Quit";
    return s;
}

} // namespace FileMenu

// -----------------------------------------------------------------------------
// Default Values
// -----------------------------------------------------------------------------
namespace Defaults {

static const juce::String& untitledProject() {
    static const juce::String s = "Untitled Project";
    return s;
}
static const juce::String& defaultAuthor() {
    static const juce::String s = "";
    return s;
}
static const juce::String& defaultTheme() {
    static const juce::String s = "Dark";
    return s;
}

} // namespace Defaults

// -----------------------------------------------------------------------------
// Transport Controls
// -----------------------------------------------------------------------------
namespace Transport {

static const juce::String& rewind() {
    static const juce::String s = "Rewind";
    return s;
}
static const juce::String& play() {
    static const juce::String s = "Play";
    return s;
}
static const juce::String& stop() {
    static const juce::String s = "Stop";
    return s;
}
static const juce::String& record() {
    static const juce::String s = "Record";
    return s;
}
static const juce::String& loop() {
    static const juce::String s = "Loop";
    return s;
}
static const juce::String& metronome() {
    static const juce::String s = "Metronome";
    return s;
}

} // namespace Transport

// -----------------------------------------------------------------------------
// Effect Names
// -----------------------------------------------------------------------------
namespace Effects {

static const juce::String& eq() {
    static const juce::String s = "EQ";
    return s;
}
static const juce::String& compressor() {
    static const juce::String s = "Compressor";
    return s;
}
static const juce::String& reverb() {
    static const juce::String s = "Reverb";
    return s;
}
static const juce::String& delay() {
    static const juce::String s = "Delay";
    return s;
}
static const juce::String& chorus() {
    static const juce::String s = "Chorus";
    return s;
}
static const juce::String& distortion() {
    static const juce::String s = "Distortion";
    return s;
}
static const juce::String& filter() {
    static const juce::String s = "Filter";
    return s;
}
static const juce::String& gain() {
    static const juce::String s = "Gain";
    return s;
}

// Get all effect names as array
static const juce::StringArray& getAllEffectNames() {
    static const juce::StringArray names = {
        "EQ",
        "Compressor",
        "Reverb",
        "Delay",
        "Chorus",
        "Distortion",
        "Filter"
    };
    return names;
}

} // namespace Effects

// -----------------------------------------------------------------------------
// Stem Types
// -----------------------------------------------------------------------------
namespace StemTypes {

static const juce::String& vocals() {
    static const juce::String s = "Vocals";
    return s;
}
static const juce::String& drums() {
    static const juce::String s = "Drums";
    return s;
}
static const juce::String& bass() {
    static const juce::String s = "Bass";
    return s;
}
static const juce::String& other() {
    static const juce::String s = "Other";
    return s;
}
static const juce::String& custom() {
    static const juce::String s = "Custom";
    return s;
}
static const juce::String& full() {
    static const juce::String s = "Full";
    return s;
}

// Get all stem types as array
static const juce::StringArray& getAllStemTypes() {
    static const juce::StringArray types = {
        "Vocals",
        "Drums",
        "Bass",
        "Other",
        "Custom",
        "Full"
    };
    return types;
}

} // namespace StemTypes

// -----------------------------------------------------------------------------
// AI Generation
// -----------------------------------------------------------------------------
namespace AI {

static const juce::String& generate() {
    static const juce::String s = "Generate";
    return s;
}
static const juce::String& generating() {
    static const juce::String s = "Generating...";
    return s;
}
static const juce::String& splitStems() {
    static const juce::String s = "Split Stems";
    return s;
}
static const juce::String& stemSplitting() {
    static const juce::String s = "Splitting stems...";
    return s;
}
static const juce::String& progress() {
    static const juce::String s = "Progress";
    return s;
}
static const juce::String& cancel() {
    static const juce::String s = "Cancel";
    return s;
}
static const juce::String& retry() {
    static const juce::String s = "Retry";
    return s;
}
static const juce::String& error() {
    static const juce::String s = "Error";
    return s;
}
static const juce::String& success() {
    static const juce::String s = "Success";
    return s;
}

} // namespace AI

// -----------------------------------------------------------------------------
// Button Labels
// -----------------------------------------------------------------------------
namespace Buttons {

static const juce::String& ok() {
    static const juce::String s = "OK";
    return s;
}
static const juce::String& cancel() {
    static const juce::String s = "Cancel";
    return s;
}
static const juce::String& apply() {
    static const juce::String s = "Apply";
    return s;
}
static const juce::String& close() {
    static const juce::String s = "Close";
    return s;
}
static const juce::String& add() {
    static const juce::String s = "Add";
    return s;
}
static const juce::String& remove() {
    static const juce::String s = "Remove";
    return s;
}
static const juce::String& delete_() {
    static const juce::String s = "Delete";
    return s;
}
static const juce::String& rename() {
    static const juce::String s = "Rename";
    return s;
}
static const juce::String& tempo() {
    static const juce::String s = "Tempo";
    return s;
}

} // namespace Buttons

// -----------------------------------------------------------------------------
// Status Messages
// -----------------------------------------------------------------------------
namespace Status {

static const juce::String& ready() {
    static const juce::String s = "Ready";
    return s;
}
static const juce::String& loading() {
    static const juce::String s = "Loading...";
    return s;
}
static const juce::String& saving() {
    static const juce::String s = "Saving...";
    return s;
}
static const juce::String& processing() {
    static const juce::String s = "Processing...";
    return s;
}
static const juce::String& noAudioDevice() {
    static const juce::String s = "No audio device";
    return s;
}
static const juce::String& deviceError() {
    static const juce::String s = "Audio device error";
    return s;
}

} // namespace Status

// -----------------------------------------------------------------------------
// Error Messages
// -----------------------------------------------------------------------------
namespace Errors {

static const juce::String& fileNotFound() {
    static const juce::String s = "File not found";
    return s;
}
static const juce::String& invalidFormat() {
    static const juce::String s = "Invalid file format";
    return s;
}
static const juce::String& loadFailed() {
    static const juce::String s = "Failed to load file";
    return s;
}
static const juce::String& saveFailed() {
    static const juce::String s = "Failed to save file";
    return s;
}
static const juce::String& audioDeviceError() {
    static const juce::String s = "Audio device error";
    return s;
}
static const juce::String& aiGenerationFailed() {
    static const juce::String s = "AI generation failed";
    return s;
}

} // namespace Errors

} // namespace UIStrings
