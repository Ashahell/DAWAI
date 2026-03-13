# Code Refactoring Progress Log

**Date**: March 12, 2026

---

## Session 7: Playback & Drag Bug Fixes (Mar 12)

### 1. Clip Horizontal Drag Fix
- **Problem:** Clips couldn't be dragged horizontally - no visual update during drag
- **Solution:** Added explicit `repaint()` call in `mouseDrag()` after updating ValueTree
- **Files Modified:** `src/ui/TimelineView.h`

### 2. Audio Graph Not Rebuilding After Loading Clips
- **Problem:** Loading clip via right-click didn't make it available for playback
- **Solution:** Added `setOnClipLoaded()` callback to TrackListComponent and wired to `projectChangedCallback`
- **Files Modified:** `src/ui/DAWLayout.h`

### 3. Audio Graph Not Rebuilding After Deleting Clips
- **Problem:** Deleting clips left stale nodes in audio graph
- **Solution:** Added `setOnClipDeleted()` callback to TimelineView with wiring
- **Files Modified:** `src/ui/TimelineView.h`, `src/ui/DAWLayout.h`

### 4. Selection-Based Playback Fix
- **Problem:** Can't play just selected track/clip - all clips play
- **Solution:** Fixed `getClipPlayersForSelection()` logic with proper priority: clips > track > all
- **Files Modified:** `src/engine/ProjectAudioGraph.h`

---

## Session 6: User Features & Bug Fixes (Mar 12)

### 1. Right-Click "Load Existing Clip" Menu
- Added "Load Existing Clip..." menu item to Track List context menu
- Opens file browser for WAV/MP3/FLAC/AIFF/OGG files
- Creates clip in selected track at position 0
- Automatically reads audio duration and names clip

**Files Modified:** `src/ui/DAWLayout.h`

### 2. Audio Playback Fix - Track Selection Mismatch
- **Problem:** Generated clips weren't playing because PromptPanel adds clips to its own track selection, but AudioEngine filters by TimelineView's selection
- **Solution:** Changed `ProjectAudioGraph::getClipPlayersForSelection()` to play ALL clips regardless of selection
- **Reason:** Selection is for editing/highlighting, not playback filtering

**Files Modified:** `src/engine/ProjectAudioGraph.h`

### 3. PromptPanel Centering
- Changed PromptPanel to center on screen instead of positioning on right side

**Files Modified:** `src/ui/PromptPanel.h`

---

## Session 5: Code Review Fixes & Best Practices (Mar 12)

### Problem
Code review identified multiple code quality issues:
- Magic numbers scattered throughout codebase (59+ locations)
- UI strings not centralized
- Duplicate clip iteration patterns in Track
- Debug logging in real-time audio callbacks (performance impact)
- No error handling for audio file loading
- Heap allocation in real-time audio callback (could cause glitches)

### Fixes Applied

1. **Constants.h** - Created centralized constants file:
   - UI namespace: track heights, mixer dimensions, waveform settings
   - Timeline namespace: zoom levels, view duration
   - Audio namespace: sample rates, buffer sizes, waveform cache
   - Transport namespace: BPM ranges, slider ranges, quantization
   - MIDI namespace: note count, note duration
   - Files namespace: recent files, auto-save
   - Colors namespace: track colors

2. **UIStrings.h** - Created centralized UI strings file

3. **Track.h** - Added helper methods to eliminate duplicate patterns:
   - `getNumClipsWithSources()` - Count clips with audio sources
   - `getClipWithSourceAtIndex()` - Get clip by index with source
   - `getClipIndexWithSource()` - Get index of clip with specific source

4. **Debug Logging Guards** - Wrapped audio callback logging with `#ifdef DEBUG`:
   - AudioClipPlayer.h - Added guards around processBlock logging
   - ProjectAudioGraph.h - Added guards around audio graph operations
   - AudioEngine.h - Added guards around audio engine callbacks

5. **Error Handling** - Added `readResult` check in AudioClipPlayer::loadAudioFile()

6. **Pre-allocated Buffer** - Added `mPreallocatedBuffer` member to AudioEngine.h:
   - Pre-allocates audio buffer at initialization
   - Reuses buffer in processBlock instead of heap allocation
   - Avoids real-time memory allocation that could cause audio glitches

7. **BestPractices.md** - Created comprehensive coding guidelines document

8. **Constants Usage** - Replaced magic numbers throughout codebase:
   - TimelineView.h: Uses Constants::Timeline::kDefaultViewDuration, kDefaultPixelsPerSecond, Constants::UI::kDefaultTrackHeight, kTrackZoneWidth, kWaveformHeaderHeight, kWaveformClipPadding
   - DAWLayout.h: Uses Constants::UI::kMaxTrackHeight (100), kMinTrackHeight (20)
   - TransportBarView.h: Uses Constants::Transport::kMinBpmSlider (40.0), kMaxBpmSlider (240.0), kDefaultBPM (120.0), kDefaultTempoSliderRange (0.1)

### Files Created
- src/app/Constants.h
- src/app/UIStrings.h
- BEST_PRACTICES.md

### Files Modified
- src/project/Track.h - Added helper methods
- src/engine/AudioClipPlayer.h - Debug guards, error handling
- src/engine/AudioEngine.h - Pre-allocated buffer, debug guards
- src/engine/ProjectAudioGraph.h - Debug guards, playback logic fix
- src/ui/TimelineView.h - Constants usage
- src/ui/DAWLayout.h - Constants usage, new menu item
- src/ui/TransportBarView.h - Constants usage
- src/ui/PromptPanel.h - Centering fix
- CODE_REVIEW.md - Updated implementation status

### Key Insight
Real-time audio callbacks must never allocate memory on the heap. Pre-allocation and buffer reuse is essential for glitch-free audio playback.

---

## Session 1: Initial Analysis and Core Fixes (Feb 26)

### Problem
Code review identified multiple code quality issues:
- Magic numbers scattered throughout codebase (59+ locations)
- UI strings not centralized
- Duplicate clip iteration patterns in Track
- Debug logging in real-time audio callbacks (performance impact)
- No error handling for audio file loading
- Heap allocation in real-time audio callback (could cause glitches)

### Fixes Applied

1. **Constants.h** - Created centralized constants file:
   - UI namespace: track heights, mixer dimensions, waveform settings
   - Timeline namespace: zoom levels, view duration
   - Audio namespace: sample rates, buffer sizes, waveform cache
   - Transport namespace: BPM ranges, slider ranges, quantization
   - MIDI namespace: note count, note duration
   - Files namespace: recent files, auto-save
   - Colors namespace: track colors

2. **UIStrings.h** - Created centralized UI strings file

3. **Track.h** - Added helper methods to eliminate duplicate patterns:
   - `getNumClipsWithSources()` - Count clips with audio sources
   - `getClipWithSourceAtIndex()` - Get clip by index with source
   - `getClipIndexWithSource()` - Get index of clip with specific source

4. **Debug Logging Guards** - Wrapped audio callback logging with `#ifdef DEBUG`:
   - AudioClipPlayer.h - Added guards around processBlock logging
   - ProjectAudioGraph.h - Added guards around audio graph operations
   - AudioEngine.h - Added guards around audio engine callbacks

5. **Error Handling** - Added `readResult` check in AudioClipPlayer::loadAudioFile()

6. **Pre-allocated Buffer** - Added `mPreallocatedBuffer` member to AudioEngine.h:
   - Pre-allocates audio buffer at initialization
   - Reuses buffer in processBlock instead of heap allocation
   - Avoids real-time memory allocation that could cause audio glitches

7. **BestPractices.md** - Created comprehensive coding guidelines document

8. **Constants Usage** - Replaced magic numbers throughout codebase:
   - TimelineView.h: Uses Constants::Timeline::kDefaultViewDuration, kDefaultPixelsPerSecond, Constants::UI::kDefaultTrackHeight, kTrackZoneWidth, kWaveformHeaderHeight, kWaveformClipPadding
   - DAWLayout.h: Uses Constants::UI::kMaxTrackHeight (100), kMinTrackHeight (20)
   - TransportBarView.h: Uses Constants::Transport::kMinBpmSlider (40.0), kMaxBpmSlider (240.0), kDefaultBPM (120.0), kDefaultTempoSliderRange (0.1)

### Files Created
- src/app/Constants.h
- src/app/UIStrings.h
- BEST_PRACTICES.md

### Files Modified
- src/project/Track.h - Added helper methods
- src/engine/AudioClipPlayer.h - Debug guards, error handling
- src/engine/AudioEngine.h - Pre-allocated buffer, debug guards
- src/engine/ProjectAudioGraph.h - Debug guards
- src/ui/TimelineView.h - Constants usage
- src/ui/DAWLayout.h - Constants usage
- src/ui/TransportBarView.h - Constants usage
- CODE_REVIEW.md - Updated implementation status

### Key Insight
Real-time audio callbacks must never allocate memory on the heap. Pre-allocation and buffer reuse is essential for glitch-free audio playback.

---

## Session 1: Initial Analysis and Core Fixes (Feb 26)

### Completed
1. **AudioSettings Class** - Created singleton for centralized audio settings
2. **Stub Implementations** - Fixed empty Cut/Copy/Paste/Rename/About handlers
3. **Magic Numbers** - Replaced with named constants
4. **Project Migration** - Implemented migrateFromVersion()
5. **Audio Device Error Handling** - Added user-friendly error dialogs
6. **Memory Management** - Fixed addToDesktop() call

---

## Session 2: Format Manager Consolidation (Feb 26)

### Completed
- **AudioFormatManagerService** - Created singleton service for audio format management
- **AudioFileImporter** - Updated to use service
- **WaveformCache** - Updated to use service
- **AudioClipPlayer** - Updated to use service
- **AudioManager** - Updated to use service + AudioSettings

---

## Session 3: Complete Implementation (Feb 27)

### Completed
1. **TrackFreezer** - Now uses AudioFormatManagerService, implemented renderFrozenAudio()
2. **MipMapWaveformCache** - Now uses AudioFormatManagerService, fixed magic number
3. **AudioRecorder** - Implemented empty stubs (audioDeviceAboutToStart, audioDeviceStopped), fixed magic number for bit depth
4. **PluginManager** - Implemented addChangeListener, removeChangeListener, scanForPluginsAsync with proper logging
5. **Magic Numbers Fixed** - Updated in multiple files:
   - AudioClipPlayer.h - sampleRate
   - Metronome.h - sampleRate, tempo
   - AudioEngine.h - sampleRate, bufferSize, channel counts
   - MasterBusProcessor.h - sampleRate
   - GraphSwapper.h - sampleRate, blockSize
   - Project.h - sampleRate in initializeEmptyProject and getSampleRate
   - AudioThreadState.h - sampleRate

6. **JUCE Leak Detection Macros Added** to:
   - TrackFreezer
   - ExportPipeline
   - AudioEngine
   - AudioRecorder
   - Metronome
   - MasterBusProcessor
   - AudioClipPlayer

---

## Session 4: Audio Playback Bug Fix (Mar 10)

### Problem
No audio was playing when clicking Play on a generated clip. The AudioClipPlayer.processBlock() was being called but outputting silence.

### Root Causes Found

1. **AudioProcessorGraph had no I/O nodes** - Graph was processing but not routing audio to output
2. **clipInfo.player was never set** - In ProjectAudioGraph::buildClipNodes(), the player was added to the graph but clipInfo.player remained null
3. **Transport didn't reset to position 0** - Playback started from previous position instead of 0
4. **releaseResources() cleared audio buffer** - When graph->addNode() was called, JUCE internally invoked releaseResources() on AudioClipPlayer, clearing the loaded audio buffer
5. **Static player ID definition in header** - ODR violation risk

### Fixes Applied

1. **MainWindow.h** - Modified Play button and spacebar handler to reset position to 0
2. **ProjectAudioGraph.h** - Added getFirstClipPlayer() method and fixed clipInfo.player initialization using dynamic_cast from node->getProcessor()
3. **AudioEngine.h** - Modified to directly call clipPlayer->processBlock() instead of routing through AudioProcessorGraph
4. **AudioClipPlayer.h** - Fixed releaseResources() to NOT clear audioBuffer (audio persists across graph reconfigurations)
5. **AudioClipPlayer.h** - Added player ID tracking for debugging
6. **DawLogger.h** - Log file now clears on each session start

### Key Insight
The audio loaded correctly (1,441,152 samples) but releaseResources() was called immediately after by JUCE's graph infrastructure, clearing the buffer. The fix: audio data should persist even when the graph is reconfigured.

### Files Modified
- src/MainWindow.h
- src/engine/ProjectAudioGraph.h
- src/engine/AudioEngine.h
- src/engine/AudioClipPlayer.h
- src/app/DawLogger.h

---

## Session 4: Audio Playback & Stem Splitting Fixes (Mar 10-11)

### Problem
No audio was playing when clicking Play. Also, stem splitting was requested but full audio was played instead of just the selected stem.

### Root Causes Found

1. **AudioProcessorGraph had no I/O nodes** - Graph was processing but not routing audio to output
2. **clipInfo.player was never set** - Player added to graph but clipInfo.player remained null
3. **Transport didn't reset to position 0** - Playback started from previous position
4. **releaseResources() cleared audio buffer** - JUCE's graph infrastructure called releaseResources() after addNode(), clearing the buffer
5. **Static player ID definition in header** - ODR violation risk
6. **Stem splitting not implemented** - ACE-Step server ignores stem_class parameter
7. **Clip not visible in timeline** - Duration was set to 0 instead of actual audio file duration
8. **Timeline not self-sufficient** - Relied on fragile callback chain for repaints
9. **UI calls off message thread** - ValueTree changes from worker thread needed MessageManager::callAsync

### Fixes Applied

1. **MainWindow.h**
   - Reset position to 0 on Play (spacebar and menu)
   - Wrapped projectChangedCallback in MessageManager::callAsync for thread safety

2. **ProjectAudioGraph.h**
   - Fixed clipInfo.player initialization using dynamic_cast
   - Added getFirstClipPlayer() method
   - Added debug logging for player IDs

3. **AudioEngine.h**
   - Modified to directly call clipPlayer->processBlock() instead of routing through AudioProcessorGraph

4. **AudioClipPlayer.h**
   - releaseResources() no longer clears audioBuffer (audio persists across graph reconfigurations)
   - Added player ID tracking for debugging
   - Added comprehensive debug logging

5. **DawLogger.h**
   - Log file now clears on each session start

6. **TimelineView.h**
   - Added juce::ValueTree::Listener inheritance
   - Listens to project.getTracks() for automatic clip visibility updates
   - Repaints when clips are added/removed/modified
   - Debug logging for clip drawing

7. **DAWLayout.h**
   - Wrapped onClipAdded callback in MessageManager::callAsync

8. **PromptPanel.h**
   - Added client-side stem splitting using Demucs
   - Fixed duration calculation to use actual audio file duration (not requested duration)
   - Stem file is copied to user-specified filename

### Key Insight
Audio loaded correctly (1,441,152 samples) but releaseResources() was called by JUCE's graph infrastructure immediately after, clearing the buffer. Audio data must persist across graph reconfigurations.

### Files Modified
- src/MainWindow.h
- src/engine/ProjectAudioGraph.h
- src/engine/AudioEngine.h
- src/engine/AudioClipPlayer.h
- src/app/DawLogger.h
- src/ui/TimelineView.h
- src/ui/DAWLayout.h
- src/ui/PromptPanel.h

---

## Build Status

| Date | Status | Notes |
|------|--------|-------|
| Feb 26, 2026 | ✅ PASSING | DAWAI.exe (3.4 MB) |
| Feb 27, 2026 | ✅ PASSING | DAWAI.exe |
| Mar 10, 2026 | ✅ PASSING | Audio playback fixed |
| Mar 11, 2026 | ✅ PASSING | Stem splitting + timeline visibility fixed |
| Mar 12, 2026 | ✅ PASSING | Code review fixes + constants |

---

## Remaining Considerations (Low Priority)

### New Files
- src/engine/AudioSettings.h
- src/engine/AudioFormatManagerService.h

### Modified Files
- src/engine/SystemMonitor.h
- src/engine/Transport.h
- src/engine/AudioFileImporter.h
- src/engine/AudioClipPlayer.h
- src/engine/AudioManager.h
- src/engine/TrackFreezer.h
- src/engine/AudioRecorder.h
- src/engine/Metronome.h
- src/engine/AudioEngine.h
- src/engine/MasterBusProcessor.h
- src/engine/GraphSwapper.h
- src/engine/AudioThreadState.h
- src/engine/PluginManager.h
- src/ui/WaveformCache.h
- src/ui/MipMapWaveformCache.h
- src/MainWindow.h
- src/ui/DAWLayout.h
- src/ui/TimelineView.h
- src/project/Project.h
- src/app/ExportPipeline.h

---

## Architecture Summary

### Singletons Created
1. **AudioSettings** - Centralized audio settings (sample rate, buffer size, bit depth, channels, tempo)
2. **AudioFormatManagerService** - Centralized audio format management for reading

### Constants Available
- `AudioSettings::defaultSampleRate` (44100.0)
- `AudioSettings::defaultBufferSize` (512)
- `AudioSettings::defaultBitDepth` (24)
- `AudioSettings::defaultInputChannels` (0)
- `AudioSettings::defaultOutputChannels` (2)
- `AudioSettings::defaultTempo` (120.0)
- `AudioSettings::defaultTimelineDurationSeconds` (60.0)
- `AudioSettings::defaultEndPositionSeconds` (300.0)

---

## Build Status

| Date | Status | Notes |
|------|--------|-------|
| Feb 26, 2026 | ✅ PASSING | DAWAI.exe (3.4 MB) |
| Feb 27, 2026 | ✅ PASSING | DAWAI.exe |
| Mar 10, 2026 | ✅ PASSING | Audio playback fixed |
| Mar 11, 2026 | ✅ PASSING | Stem splitting + timeline visibility fixed |

---

## Remaining Considerations (Low Priority)

1. **CLAP Plugin Format** - Contains extensive stub implementations that return dummy values
2. **Large Inline Implementations** - 99 header files with inline implementations (affects compile times)
3. **Additional leak detection** - Could add to more classes if needed
