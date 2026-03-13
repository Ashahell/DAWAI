# DAW-AI Architecture Documentation

## System Overview

DAW-AI is a digital audio workstation built on the JUCE framework, featuring AI-powered audio generation capabilities. The architecture follows a modular design with clear separation of concerns between audio processing, UI, and project management.

---

## Core Architecture Layers

```
┌─────────────────────────────────────────────────────────┐
│                    USER INTERFACE                        │
│  (Components, Panels, Menus, Visual Feedback)           │
└─────────────────────┬───────────────────────────────────┘
                      │
┌─────────────────────▼───────────────────────────────────┐
│                 APPLICATION LAYER                        │
│  (DAWLayout, MainWindow, Project, Transport)            │
└─────────────────────┬───────────────────────────────────┘
                      │
┌─────────────────────▼───────────────────────────────────┐
│                 AUDIO ENGINE LAYER                       │
│  (AudioEngine, AudioGraph, ClipPlayers, Mixer)          │
└─────────────────────┬───────────────────────────────────┘
                      │
┌─────────────────────▼───────────────────────────────────┐
│                DATA/PROJECT LAYER                        │
│  (Project, Tracks, Clips, Undo/Redo)                    │
└─────────────────────┬───────────────────────────────────┘
                      │
┌─────────────────────▼───────────────────────────────────┐
│                  AI LAYER (Optional)                     │
│  (ACEStep Client, Stem Splitter, Lyrics Generator)      │
└─────────────────────────────────────────────────────────┘
```

---

## GUI Layout & Schematic

### Main Window Layout

```
┌─────────────────────────────────────────────────────────────────────────────────┐
│                          MAIN WINDOW (MainWindow)                               │
│  ┌───────────────────────────────────────────────────────────────────────────┐  │
│  │                           TITLE BAR                                        │  │
│  └───────────────────────────────────────────────────────────────────────────┘  │
│  ┌─────────────┬─────────────────────────────────────────────────────────────┐  │
│  │             │                                                             │  │
│  │  TRACK      │                      TIMELINE VIEW                          │  │
│  │  LIST       │                     (Main Arrangement)                      │  │
│  │  (300px)    │                                                             │  │
│  │             │  ┌─────────────────────────────────────────────────────┐    │  │
│  │             │  │ RULER (Time Markers)                                │    │  │
│  │             │  └─────────────────────────────────────────────────────┘    │  │
│  │             │  ┌─────────────────────────────────────────────────────┐    │  │
│  │             │  │ Track 1: [Clip 1]─────────── [Clip 2]────────────── │    │  │
│  │             │  ├─────────────────────────────────────────────────────┤    │  │
│  │  Track 1    │  │ Track 2: [Clip 3]────────────────────────────────── │    │  │
│  │  Track 2    │  ├─────────────────────────────────────────────────────┤    │  │
│  │  Track 3    │  │ Track 3: [Clip 4]─────────── [Clip 5]────────────── │    │  │
│  │             │  └─────────────────────────────────────────────────────┘    │  │
│  │             │                                                             │  │
│  │             │  ┌─────────────────────────────────────────────────────┐    │  │
│  │             │  │ SESSION VIEW (Optional Tab)                         │    │  │
│  │             │  └─────────────────────────────────────────────────────┘    │  │
│  │             │                                                             │  │
│  └─────────────┴─────────────────────────────────────────────────────────────┘  │
│  ┌───────────────────────────────────────────────────────────────────────────┐  │
│  │                        CLIP EDITOR (Optional)                            │  │
│  │                     (MIDI/Audio waveform editing)                         │  │
│  └───────────────────────────────────────────────────────────────────────────┘  │
│  ┌───────────────────────────────────────────────────────────────────────────┐  │
│  │                         MIXER CONSOLE                                     │  │
│  │  ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────────────┐   │  │
│  │  │Track1│ │Track2│ │Track3│ │Track4│ │Track5│ │Track6│ │    MASTER    │   │  │
│  │  │ [M]  │ │ [M]  │ │ [M]  │ │ [M]  │ │ [M]  │ │ [M]  │ │   [FADER]    │   │  │
│  │  │ [S]  │ │ [S]  │ │ [S]  │ │ [S]  │ │ [S]  │ │ [S]  │ └──────────────┘   │  │
│  │  └──────┘ └──────┘ └──────┘ └──────┘ └──────┘ └──────┘                    │  │
│  └───────────────────────────────────────────────────────────────────────────┘  │
│  ┌───────────────────────────────────────────────────────────────────────────┐  │
│  │  [▶ PLAY] [■ STOP] [⏺ REC]  ──○───  [BPM: 120] [QUANTIZE: 1/4]  [Master] │  │
│  │                         TRANSPORT CONTROLS                                │  │
│  └───────────────────────────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────────────────────────┘
```

### Track Component Details (TrackListComponent)

```
┌─────────────────────── TRACK LIST PANEL (300px wide) ─────────────────────────┐
│                                                                               │
│  ┌─────────────────────────────────────────────────────────────────────────┐  │
│  │ TRACK 1                          [M][S][FX]                            │  │
│  │ Audio Track                    ▄▄▄▄▄▄▄▄▄▄▄▄▄▄                          │  │
│  └─────────────────────────────────────────────────────────────────────────┘  │
│  ┌─────────────────────────────────────────────────────────────────────────┐  │
│  │ TRACK 2                          [M][S][FX]                            │  │
│  │ MIDI Track                      ▄▄▄▄▄▄▄▄▄▄▄▄▄▄                          │  │
│  └─────────────────────────────────────────────────────────────────────────┘  │
│  ┌─────────────────────────────────────────────────────────────────────────┐  │
│  │ TRACK 3                          [M][S][FX]                            │  │
│  │ Audio Track                      ▄▄▄▄▄▄▄▄▄▄▄▄▄▄                          │  │
│  └─────────────────────────────────────────────────────────────────────────┘  │
│                                                                               │
│  RIGHT-CLICK MENU:                                                            │
│  ┌──────────────────────────────────┐                                         │
│  │ Rename Track                     │                                         │
│  │ Delete Track                     │                                         │
│  │ ──────────────────────────────── │                                         │
│  │ Change Color                     │                                         │
│  │ ──────────────────────────────── │                                         │
│  │ Add Audio Track Above            │                                         │
│  │ Add Audio Track Below            │                                         │
│  │ Add MIDI Track Above             │                                         │
│  │ Add MIDI Track Below             │                                         │
│  │ ──────────────────────────────── │                                         │
│  │ Duplicate Track                  │                                         │
│  │ ──────────────────────────────── │                                         │
│  │ Load Existing Clip... ◄── NEW    │                                         │
│  └──────────────────────────────────┘                                         │
└────────────────────────────────────────────────────────────────────────────────┘
```

### Timeline View Details

```
┌──────────────────────────── TIMELINE VIEW ─────────────────────────────────────┐
│  TIME:    0:00    0:10    0:20    0:30    0:40    0:50    1:00                │
│  MARKER:  |───────|───────|───────|───────|───────|───────|                   │
│  ───────────────────────────────────────────────────────────────────────────  │
│                                                                               │
│  TRK 1  │░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░│   │
│         │[Clip 1 - Audio.mp3]░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░│   │
│  ───────────────────────────────────────────────────────────────────────────  │
│                                                                               │
│  TRK 2  │░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░│   │
│         │░░░░░░░░░░░[MIDI Clip]░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░│   │
│  ───────────────────────────────────────────────────────────────────────────  │
│                                                                               │
│  TRK 3  │░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░│   │
│         │[Generated]░░░░░[Clip 2]░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░│   │
│  ───────────────────────────────────────────────────────────────────────────  │
│                                                                               │
│  ZOOM: ◄─────○─────►  TRACK HEIGHT: ◄───○───►                                │
│  0.5x    1x    2x    4x          Small    Large                              │
└────────────────────────────────────────────────────────────────────────────────┘
```

---

## Complete Data Flows

### 1. Audio Playback Data Flow

```
User Clicks Play
    ↓
Transport.setPlaying(true)
    ↓
AudioEngine.audioDeviceIOCallback
    ↓
ProjectAudioGraph.getClipPlayersForSelection
    ↓
For each clip player: clipPlayer->processBlock
    ↓
Mix into output buffer
    ↓
Send to audio device
```

### 2. Clip Loading Data Flow (Right-Click Menu)

```
User Right-Clicks Track
    ↓
"Load Existing Clip..." selected
    ↓
FileChooser opens → user selects file
    ↓
Track.addClip() creates clip entry
    ↓
Clip properties set (source, duration, etc.)
    ↓
Project notifies listeners (audio graph rebuild)
```

### 3. AI Generation Flow

```
User enters prompt in PromptPanel
    ↓
PromptPanel submits generation job
    ↓
ACEStepClient calls API
    ↓
Audio file received and saved
    ↓
Clip added to selected track
    ↓
Timeline/Graph updated
```

### 4. Project Save/Load Data Flow

```
User selects File > Save
    ↓
MainWindow.saveProject()
    ↓
Project.getValueTree()
    ↓
Convert to XML
    ↓
Write .daw file to disk
```

### 5. Clip Move/Drag Data Flow

```
User drags clip in timeline
    ↓
TimelineView.mouseDown() on clip
    ↓
TimelineView.mouseDrag() updates position
    ↓
TimelineView.mouseUp() commits change
    ↓
Project.clip.setProperty("start", newPosition)
    ↓
ProjectAudioGraph.rebuildGraph()
```

### 6. Transport Position Update Flow

```
AudioEngine.audioDeviceIOCallback
    ↓
Transport.advance(numSamples)
    ↓
ThreadState.setSamplePosition()
    ↓
AudioClipPlayers observe position
    ↓
TimelineView updates playhead
```

---

## Component Interaction Diagram

```
                              ┌─────────────────────┐
                              │   MAIN WINDOW       │
                              │                     │
                              │  ┌───────────────┐  │
                              │  │ DAW LAYOUT    │  │
                              │  └───────┬───────┘  │
                              └──────────┼──────────┘
                                         │
                    ┌────────────────────┼────────────────────┐
                    │                    │                    │
                    ▼                    ▼                    ▼
           ┌──────────────┐      ┌──────────────┐     ┌──────────────┐
           │  TRACK LIST  │      │ TIMELINE VIEW│     │ MIXER CONSOLE│
           │              │      │              │     │              │
           │  ┌────────┐  │      │  ┌────────┐  │     │  ┌────────┐  │
           │  │Tracks  │  │      │  │Clips   │  │     │  │Faders  │  │
           │  └────────┘  │      │  └────────┘  │     │  └────────┘  │
           └──────┬───────┘      └──────┬───────┘     └──────┬───────┘
                  │                     │                    │
                  └─────────────────────┼────────────────────┘
                                        │
                                        ▼
                              ┌─────────────────────┐
                              │   PROJECT           │
                              │   (ValueTree)       │
                              │                     │
                              │  ┌───────────────┐  │
                              │  │ Tracks        │  │
                              │  │  ├─ Clips     │  │
                              │  └───────────────┘  │
                              └──────────┬──────────┘
                                         │
                                         ▼
                              ┌─────────────────────┐
                              │   AUDIO ENGINE      │
                              │   (Real-time)       │
                              │                     │
                              │  ┌───────────────┐  │
                              │  │ Audio Graph   │  │
                              │  │ Clip Players  │  │
                              │  └───────────────┘  │
                              └──────────┬──────────┘
                                         │
                                         ▼
                              ┌─────────────────────┐
                              │   AUDIO DEVICE      │
                              │   (Output)          │
                              └─────────────────────┘
```

---

## Panel-Zones and Responsibilities

| Panel | Zone | Width | Height | Responsibilities |
|-------|------|-------|--------|------------------|
| Track List | Left | 300px | Full | Track management, right-click menu, selection |
| Timeline View | Center | Variable | Full | Clip visualization, arrangement, playback |
| Clip Editor | Below Timeline | Full | Variable | Detailed clip editing (MIDI/Audio) |
| Mixer Console | Bottom | Full | 150px | Volume/pan control, effects, master bus |
| Transport | Bottom | Full | 50px | Play/stop, recording, BPM, quantize |
| PromptPanel | Modal Overlay | 400px | 500px | AI audio generation interface

---

## File Structure

```
DAW-AI/
├── src/
│   ├── main.cpp                    # Application entry point
│   ├── MainWindow.h                # Main window component
│   ├── project/                    # Project data model
│   │   ├── Project.h
│   │   ├── Track.h
│   │   ├── Clip.h
│   │   └── UndoableActions.h
│   ├── engine/                     # Audio engine
│   │   ├── AudioEngine.h
│   │   ├── ProjectAudioGraph.h
│   │   ├── AudioClipPlayer.h
│   │   ├── Transport.h
│   │   └── StemSplitter.h
│   ├── ui/                         # UI components
│   │   ├── DAWLayout.h
│   │   ├── TimelineView.h
│   │   ├── TrackListComponent
│   │   ├── PromptPanel.h
│   │   └── MixerConsole.h
│   ├── ai/                         # AI integration
│   │   ├── ACEStepClient.h
│   │   └── StemSplitter.h
│   └── app/                        # Application utilities
│       ├── Constants.h
│       ├── UIStrings.h
│       └── DawLogger.h
├── tests/                          # Unit tests
│   ├── engine/
│   │   ├── test_constants.cpp
│   │   ├── test_track.cpp
│   │   └── test_audio_engine.cpp
├── docs/                           # Documentation
│   ├── IMPLEMENTATION.md
│   ├── REFACTORING_PROGRESS.md
│   ├── CODE_REVIEW.md
│   ├── SESSION_CONTEXT.md
│   └── ARCHITECTURE.md
```

---

## Build System

### CMake Configuration
- JUCE framework integration
- Platform-specific compilation flags
- Test executable configuration

### Dependencies
- JUCE (core framework)
- ACEStep API (AI audio generation)
- Demucs (stem splitting)
- Catch2 (testing)

---

## Testing Strategy

### Unit Tests
- Constants validation
- Track helper methods
- Audio engine pre-allocation

### Integration Tests
- Audio playback
- Clip loading
- UI interactions

---

## Future Architectural Improvements

1. **Decouple Audio Engine from Project**
   - Extract project-specific logic from AudioEngine
   - Create pure audio processing interfaces

2. **Plugin Architecture**
   - Support for VST3 plugins
   - Effect chain management

3. **Multi-threading Improvements**
   - Background audio processing
   - Async project operations

4. **Memory Management**
   - Smart pointers for audio buffers
   - Reference counting for clips

---

## Version History

- **v0.1** - Initial implementation (Feb 2026)
- **v0.2** - Code quality improvements (Mar 12, 2026)
- **v0.3** - User features: Load existing clips, playback fix (Mar 12, 2026)

---

*Architecture Document generated by Sisyphus AI Agent*
