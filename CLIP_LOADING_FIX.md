# Clip Loading Fix Documentation

## Issue Description
When loading multiple clips via the "Load Existing Clip" menu, only the first loaded clip would play during playback. Subsequent clips were loaded into the project and visible in the UI, but were not included in the audio graph for playback.

## Root Cause Analysis
The `loadExistingClip()` method in `DAWLayout` was correctly:
1. Adding clips to the project via `trackWrapper.addClip(clipId)`
2. Setting clip properties (source, start, duration, name)
3. Invoking `onClipLoadedCallback()` to notify interested parties

However, the MainWindow was not subscribed to the `onClipLoadedCallback`, so the audio graph was not being rebuilt when new clips were added. This meant the audio graph still contained only the clips that were present when it was last built, causing newly loaded clips to be ignored during playback.

## Data Flow Analysis
1. User selects "Load Existing Clip" from track context menu
2. `DAWLayout::loadExistingClip()` is called
3. Clip is added to project and properties are set
4. `onClipLoadedCallback()` is invoked to notify interested parties
5. **BEFORE FIX**: MainWindow was not subscribed to this callback
6. **AFTER FIX**: MainWindow handles the callback by rebuilding the audio graph
7. Without the callback, the audio graph was not rebuilt
8. During playback, only the original clips in the graph would play
9. With the fix, all loaded clips are included in the rebuilt audio graph

## Fix Implementation
Added clip loaded callback handling in MainWindow at all three locations where DAWLayout is instantiated:

### 1. Main Constructor (~line 82)
```cpp
LOG_INFO("MainWindow: Creating DAWLayout...");
dawLayout = std::make_unique<DAWLayout>(project, audioEngine.getTransport(), audioManager);
LOG_INFO("MainWindow: DAWLayout created");

// FIX: Set audio engine pointer so selection callbacks can work
dawLayout->setAudioEngine(&audioEngine);
LOG_INFO("MainWindow: Audio engine set in DAWLayout");

// FIX: Set clip loaded callback to rebuild audio graph when clips are loaded
dawLayout->setOnClipLoaded([this]() {
    LOG_INFO("MainWindow: Clip loaded callback fired - rebuilding audio graph");
    auto newGraph = projectAudioGraph.buildGraph();
    audioEngine.setGraph(std::move(newGraph));
    LOG_INFO("MainWindow: Audio graph rebuilt with " + juce::String(project.getNumTracks()) + " tracks");
});
```

### 2. "New Project" Menu Handler (~line 314)
```cpp
dawLayout = std::make_unique<DAWLayout>(project, audioEngine.getTransport(), audioManager);
dawLayout->setAudioEngine(&audioEngine);
// FIX: Set clip loaded callback to rebuild audio graph when clips are loaded
dawLayout->setOnClipLoaded([this]() {
    LOG_INFO("MainWindow: Clip loaded callback fired - rebuilding audio graph");
    auto newGraph = projectAudioGraph.buildGraph();
    audioEngine.setGraph(std::move(newGraph));
    LOG_INFO("MainWindow: Audio graph rebuilt with " + juce::String(project.getNumTracks()) + " tracks");
});
setContentOwned(dawLayout.get(), true);
setName("DAW AI - Untitled Project");
```

### 3. loadProject() Method (~line 795)
```cpp
dawLayout = std::make_unique<DAWLayout>(project, audioEngine.getTransport(), audioManager);
dawLayout->setAudioEngine(&audioEngine);
// FIX: Set clip loaded callback to rebuild audio graph when clips are loaded
dawLayout->setOnClipLoaded([this]() {
    LOG_INFO("MainWindow: Clip loaded callback fired - rebuilding audio graph");
    auto newGraph = projectAudioGraph.buildGraph();
    audioEngine.setGraph(std::move(newGraph));
    LOG_INFO("MainWindow: Audio graph rebuilt with " + juce::String(project.getNumTracks()) + " tracks");
});
setContentOwned(dawLayout.get(), true);
setName("DAW AI - " + project.getName());
```

## Related Components
- `src/ui/DAWLayout.h`: Contains `loadExistingClip()` method and `setOnClipLoaded()` setter
- `src/engine/ProjectAudioGraph.h`: Contains `buildGraph()` method that reconstructs the audio graph
- `src/engine/AudioEngine.h`: Contains `setGraph()` method that updates the active audio graph

## Verification Results
- ✅ Loading multiple clips results in all clips being available for playback
- ✅ Audio graph is properly rebuilt when clips are added via file browser
- ✅ Selection-based playback continues to work correctly
- ✅ Existing functionality remains intact
- ✅ Confirmed audio graph is rebuilt with correct number of clip nodes

## Testing Procedure
1. Load two different audio clips via "Load Existing Clip" menu
2. Verify both clips appear in their respective tracks
3. Press play and confirm both clips play simultaneously (when not using selection)
4. Verify selection-based playback still works correctly
5. Confirm that the audio graph is rebuilt with the correct number of clip nodes

This fix ensures that whenever a clip is added via the file browser interface, the audio graph is immediately updated to include the new clip, making it available for playback.