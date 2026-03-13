# ACE Studio Replication — Implementation Plan
> **Scope:** Every UI/feature identified as "replicable" in the comparative analysis, with pseudocode, data structures, and precise engineering tasks.  
> **Basis:** DAW AI Architecture v3.2 + ACE Studio UI documentation.  
> **No fluff.** Each section answers: what to build, how to build it, what the hard parts are, and how long it takes.

---

## Contents

1. [Canvas / Arrangement View](#1-canvas--arrangement-view)
2. [Track Headers](#2-track-headers)
3. [Track Types & State Machine](#3-track-types--state-machine)
4. [Piano Roll — Note Editing](#4-piano-roll--note-editing)
5. [Piano Roll — Lyric System](#5-piano-roll--lyric-system)
6. [Piano Roll — Pitch Curve Drawing](#6-piano-roll--pitch-curve-drawing)
7. [Piano Roll — Vocal Parameter Lanes](#7-piano-roll--vocal-parameter-lanes)
8. [Audio Editor (Waveform Viewer)](#8-audio-editor-waveform-viewer)
9. [Mixer Panel](#9-mixer-panel)
10. [Built-in FX Rack (EQ / Compressor / Reverb)](#10-built-in-fx-rack)
11. [Stem Splitter (Demucs Integration)](#11-stem-splitter)
12. [Vocal → MIDI (Basic Pitch + Whisper)](#12-vocal--midi)
13. [Add a Layer — Context-Aware Generation](#13-add-a-layer)
14. [Chord Track](#14-chord-track)
15. [Tempo & Time Signature Change Tracks](#15-tempo--time-signature-change-tracks)
16. [Voice / Instrument Library Panel](#16-voice--instrument-library-panel)
17. [Vibrato Draw Tool](#17-vibrato-draw-tool)
18. [Keyboard Shortcuts (Complete Map)](#18-keyboard-shortcuts)

---

## 1. Canvas / Arrangement View

### What to Build

The main arrangement window: time ruler, scrollable track rows, clips on a grid, marker-line, playback timeline, grid/snap.

### Data Model

```cpp
// Already exists in DAW AI data model (v3.2). Relevant structs:

struct TimelineRegion {
    double startBeat;
    double endBeat;
};

struct Clip {
    ClipID          id;
    TrackID         trackId;
    double          startBeat;      // Position on timeline, in beats
    double          durationBeats;
    ClipType        type;           // MIDI | Audio | Generated
    bool            isActive;       // false = deactivated (key: 0)
    juce::Colour    colour;
};

struct Project {
    double          bpm;            // Overridden by TempoMap if present
    juce::String    timeSig;        // "4/4" etc. Overridden by TimeSigMap
    std::vector<Track>  tracks;
    std::vector<Clip>   clips;
    TempoMap        tempoMap;
    TimeSigMap      timeSigMap;
    ChordTrack      chordTrack;
};
```

### Canvas Component

```cpp
class CanvasComponent : public juce::Component,
                        public juce::ScrollBar::Listener,
                        public juce::Timer {
public:
    // --- Layout constants ---
    static constexpr int TRACK_HEADER_WIDTH = 180;   // px, fixed
    static constexpr int TIME_RULER_HEIGHT  = 28;    // px, fixed
    static constexpr int DEFAULT_TRACK_HEIGHT = 64;  // px, resizable
    static constexpr double DEFAULT_PIXELS_PER_BEAT = 40.0;

    // --- State ---
    double          pixelsPerBeat;      // Zoom level
    double          scrollX;            // Horizontal scroll position (beats)
    double          scrollY;            // Vertical scroll position (px)
    GridDivision    gridDivision;       // AUTO_NARROW | AUTO_MEDIUM | AUTO_WIDE | FIXED_N
    bool            snapEnabled;        // toggled by Ctrl/Cmd while editing

    // --- Subcomponents ---
    TimeRulerComponent      timeRuler;
    TrackHeaderListComponent headerList;
    ClipGridComponent       clipGrid;
    juce::ScrollBar         hScrollBar;
    juce::ScrollBar         vScrollBar;
    MarkerLineComponent     markerLine;  // Static, flash white↔blue
    TimelineComponent       timeline;    // Moving, visible only during playback

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseWheelMove(const juce::MouseEvent& e,
                        const juce::MouseWheelDetails& w) override;
};
```

### Time Ruler

```cpp
class TimeRulerComponent : public juce::Component {
public:
    // Displays bar numbers. Tick spacing determined by zoom level.
    // Algorithm: compute beatsPerTick from pixelsPerBeat such that
    // tick labels don't overlap (min label width ~40px).
    void paint(juce::Graphics& g) override {
        double beatsPerTick = computeBeatsPerTick(pixelsPerBeat);
        double firstVisibleBeat = scrollX;
        double lastVisibleBeat = scrollX + (getWidth() / pixelsPerBeat);

        double beat = ceil(firstVisibleBeat / beatsPerTick) * beatsPerTick;
        while (beat <= lastVisibleBeat) {
            float x = (float)((beat - scrollX) * pixelsPerBeat);
            bool isMeasure = fmod(beat, beatsPerMeasure) < 0.001;
            // Draw longer tick + bar number for measure boundaries
            // Draw shorter tick for beat subdivisions
            drawTick(g, x, isMeasure);
            beat += beatsPerTick;
        }
    }

    void mouseDown(const juce::MouseEvent& e) override {
        // Set marker-line to clicked position (clamped to bar/beat/subdivision)
        double beat = screenXToBeat(e.x);
        double snapped = snapBeat(beat, gridDivision);
        transport.setMarkerPosition(snapped);
    }

    void mouseDrag(const juce::MouseEvent& e) override {
        // Horizontal drag → scroll view
        if (dragMode == HORIZONTAL) {
            double delta = (e.x - dragStartX) / pixelsPerBeat;
            canvas.setScrollX(scrollX - delta);
        }
        // Vertical drag → zoom
        else if (dragMode == VERTICAL) {
            double zoomFactor = 1.0 + (e.y - dragStartY) * 0.01;
            canvas.setZoom(pixelsPerBeat * zoomFactor);
        }
    }

private:
    double computeBeatsPerTick(double pxPerBeat) {
        // Target: ticks spaced at least 40px apart
        static const double candidates[] = {0.25, 0.5, 1, 2, 4, 8, 16};
        for (double candidate : candidates) {
            if (candidate * pxPerBeat >= 40.0) return candidate;
        }
        return 16.0;
    }
};
```

### Grid & Snap

```cpp
enum class GridDivision {
    AUTO_NARROW, AUTO_MEDIUM, AUTO_WIDE,
    FIXED_1,  FIXED_2,  FIXED_3,  FIXED_4,
    FIXED_6,  FIXED_8,  FIXED_12, FIXED_16,
    SNAP_OFF
};

// Context menu: right-click on blank canvas area
void CanvasComponent::showGridSnapMenu(juce::Point<int> pos) {
    juce::PopupMenu menu;
    menu.addItem(1, "Auto-Narrow",  true, gridDivision == AUTO_NARROW);
    menu.addItem(2, "Auto-Medium",  true, gridDivision == AUTO_MEDIUM);
    menu.addItem(3, "Auto-Wide",    true, gridDivision == AUTO_WIDE);
    menu.addSeparator();
    for (int n : {1,2,3,4,6,8,12,16}) {
        menu.addItem(10+n, juce::String(n) + " Cell/Beat",
                     true, gridDivision == FIXED_N(n));
    }
    menu.addSeparator();
    menu.addItem(30, "Snap Off", true, gridDivision == SNAP_OFF);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({pos,{1,1}}),
        [this](int result) { applyGridSelection(result); });
}

double snapBeat(double rawBeat, GridDivision div, double pixelsPerBeat) {
    if (div == SNAP_OFF) return rawBeat;
    double cellsPerBeat = gridDivisionToCellsPerBeat(div, pixelsPerBeat);
    return round(rawBeat * cellsPerBeat) / cellsPerBeat;
}

// Auto-mode: adapt grid cell size to zoom so cells are always ~20–60px wide
double gridDivisionToCellsPerBeat(GridDivision div, double pxPerBeat) {
    if (div == SNAP_OFF) return 0;
    if (div == FIXED_N(n)) return (double)n;

    // Auto modes: find largest cell count where cellWidth >= minPx
    double minPx = (div == AUTO_NARROW) ? 10.0 :
                   (div == AUTO_MEDIUM) ? 20.0 : 40.0;
    for (int n : {16,12,8,6,4,3,2,1}) {
        if (pxPerBeat / n >= minPx) return (double)n;
    }
    return 1.0;
}
```

### Clip Rendering

```cpp
void ClipGridComponent::paintClip(juce::Graphics& g, const Clip& clip) {
    juce::Rectangle<float> bounds = clipBoundsOnScreen(clip);

    // Background
    g.setColour(clip.isActive ? clip.colour : clip.colour.withAlpha(0.4f));
    g.fillRoundedRectangle(bounds, 3.0f);

    // Border
    g.setColour(juce::Colours::white.withAlpha(0.3f));
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);

    // Content preview
    if (clip.type == ClipType::Audio) {
        drawWaveformPreview(g, clip, bounds);
    } else if (clip.type == ClipType::MIDI) {
        drawMidiPreview(g, clip, bounds);      // Draw note pitchmap
    } else if (clip.type == ClipType::Generated) {
        if (clip.isGenerating) {
            drawGenerationProgress(g, clip.generationProgress, bounds);
        } else {
            drawWaveformPreview(g, clip, bounds);
        }
    }

    // Clip name
    g.setColour(juce::Colours::white);
    g.setFont(10.0f);
    g.drawText(clip.name, bounds.reduced(4, 2).toNearestInt(),
               juce::Justification::topLeft, true);
}

// Clip drag/move/resize
void ClipGridComponent::mouseDrag(const juce::MouseEvent& e) {
    if (dragMode == MOVE_CLIP) {
        double newBeat = screenXToBeat(e.x) - dragOffsetBeats;
        double snapped = snapEnabled ? snapBeat(newBeat, gridDivision, pxPerBeat)
                                     : newBeat;
        int newTrack = screenYToTrackIndex(e.y);
        undoManager.perform(new MoveClipAction(dragClipId, snapped, newTrack));
    }
    else if (dragMode == RESIZE_LEFT || dragMode == RESIZE_RIGHT) {
        // Resize clip from left or right edge
        resizeClipDrag(e);
    }
}
```

### Marker-Line & Timeline

```cpp
// MarkerLine: static, flashes between white and blue
// Blue = can start playback here; white = editing reference
class MarkerLineComponent : public juce::Component, juce::Timer {
    bool flashState = false;
    
    void timerCallback() override {
        flashState = !flashState;
        repaint();
    }
    void paint(juce::Graphics& g) override {
        g.setColour(flashState ? juce::Colours::white : juce::Colour(0xff6699ff));
        g.drawVerticalLine(0, 0, getHeight());
    }
    void start() { startTimer(500); }   // 0.5s flash period
};

// TimelineCursor: moving, only visible during playback
// Updated by timer polling transport.samplePosition
class TimelineComponent : public juce::Component, juce::Timer {
    void timerCallback() override {
        if (!transport.isPlaying()) { setVisible(false); return; }
        setVisible(true);
        double posBeats = transport.getPositionBeats();
        int x = TRACK_HEADER_WIDTH + (int)((posBeats - scrollX) * pixelsPerBeat);
        setBounds(x, 0, 1, getHeight());
    }
};
```

### Keyboard shortcuts — Canvas layer

```cpp
bool CanvasComponent::keyPressed(const juce::KeyPress& key) override {
    if (key == juce::KeyPress::spaceKey) {
        transport.togglePlayStop();    return true;
    }
    if (key == juce::KeyPress(juce::KeyPress::spaceKey, juce::ModifierKeys::shiftModifier, 0)) {
        transport.resumeFromLastPause(); return true;
    }
    if (key == juce::KeyPress::returnKey) {
        transport.returnToBeginning();   return true;
    }
    if (key == juce::KeyPress('e', juce::ModifierKeys::ctrlModifier, 0)) {
        splitSelectedClips();            return true;
    }
    if (key == juce::KeyPress('j', juce::ModifierKeys::ctrlModifier, 0)) {
        consolidateSelectedClips();      return true;
    }
    if (key == juce::KeyPress('0')) {
        deactivateSelectedClips();       return true;
    }
    // Ctrl+D = duplicate
    if (key == juce::KeyPress('d', juce::ModifierKeys::ctrlModifier, 0)) {
        duplicateSelectedClips();        return true;
    }
    return false;
}
```

**Effort:** 6–8 weeks for a complete, functional arrangement canvas. Does not include the clip editor (piano roll, audio editor) — those are separate.

---

## 2. Track Headers

### Layout

```
┌──────────────────────────────────────────────────┐
│ [IMG]  Track Name               [idx] [▽] [FX]   │
│        [Voice/Instrument type]                   │
└──────────────────────────────────────────────────┘
```

- Width: fixed (matches TRACK_HEADER_WIDTH = 180px)
- Height: matches track row height (resizable, default 64px)
- Image/icon: left-aligned, square thumbnail (if source loaded, shows voice/instrument image)
- Track name: editable by double-click
- Track index: right side, numerical, non-editable
- Mute (▽ triangle): always visible; click to toggle mute
- Solo button: visible on hover only
- FX button: visible on hover only

### Component

```cpp
class TrackHeaderComponent : public juce::Component {
    Track&              track;
    bool                isHovered = false;
    bool                isNameEditing = false;
    juce::TextEditor    nameEditor;   // shown only during rename

    void paint(juce::Graphics& g) override {
        // Background: tinted by track colour, slightly darker than clip area
        g.setColour(track.colour.darker(0.4f));
        g.fillAll();

        // Track image (if loaded)
        if (track.hasSource()) {
            g.drawImageWithin(track.sourceThumb,
                              4, 4, 48, getHeight()-8,
                              juce::RectanglePlacement::centred);
        } else {
            // Draw + icon for empty track
            drawAddSourceIcon(g, {4,4,48, getHeight()-8});
        }

        // Track name
        if (!isNameEditing) {
            g.setColour(juce::Colours::white);
            g.setFont(12.0f);
            g.drawText(track.name, 56, 6, getWidth()-72, 18,
                       juce::Justification::left, true);
        }

        // Track index
        g.setColour(juce::Colours::white.withAlpha(0.5f));
        g.setFont(10.0f);
        g.drawText(juce::String(track.displayIndex),
                   getWidth()-36, 6, 28, 16,
                   juce::Justification::right, true);

        // Mute button (▽)
        drawMuteButton(g, track.isMuted);

        // Solo / FX: only on hover
        if (isHovered) {
            drawSoloButton(g, track.isSoloed);
            drawFXButton(g);
        }
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override {
        // If click is on image area → open source library
        if (imageArea().contains(e.position.toInt()) && track.hasSource()) {
            openSourceLibrary(track);
            return;
        }
        // If click is on name area → start inline rename
        if (nameArea().contains(e.position.toInt())) {
            beginRename();
        }
    }

    void mouseDown(const juce::MouseEvent& e) override {
        if (e.mods.isRightButtonDown()) {
            showContextMenu();
            return;
        }
        // Select track (unless click was on image)
        if (!imageArea().contains(e.position.toInt())) {
            bool addToSelection = e.mods.isShiftDown();
            canvas.selectTrack(track.id, addToSelection);
        }
    }

    // Context menu
    void showContextMenu() {
        juce::PopupMenu menu;
        menu.addItem(1, "Rename");
        menu.addItem(2, "Delete");
        menu.addItem(3, "Duplicate");
        menu.addItem(4, "Copy");
        menu.addItem(5, "Cut");
        menu.addSeparator();
        if (track.type == TrackType::Vocal)
            menu.addItem(6, "Enable Choir Mode",
                         true, track.choirModeEnabled);
        if (track.type == TrackType::Instrument)
            menu.addItem(7, "Enable Ensembles",
                         true, track.ensemblesEnabled);
        menu.addItem(8, "Create Doubles");
        menu.showMenuAsync({}, [this](int r){ handleContextMenuResult(r); });
    }

    // Inline rename
    void beginRename() {
        isNameEditing = true;
        nameEditor.setBounds(nameArea());
        nameEditor.setText(track.name);
        nameEditor.selectAll();
        addAndMakeVisible(nameEditor);
        nameEditor.grabKeyboardFocus();
        nameEditor.onReturnKey = [this] { commitRename(); };
        nameEditor.onFocusLost = [this] { commitRename(); };
    }

    void commitRename() {
        undoManager.perform(new RenameTrackAction(track.id, nameEditor.getText()));
        isNameEditing = false;
        removeChildComponent(&nameEditor);
        repaint();
    }
};
```

### Track Drag to Reorder

```cpp
// Track reorder: drag track header vertically
void TrackHeaderListComponent::mouseDrag(const juce::MouseEvent& e) {
    if (!isDraggingTrack) return;
    int targetIndex = yToTrackIndex(e.y);
    if (targetIndex != dragSourceIndex) {
        showDropIndicatorAt(targetIndex);
        pendingDropIndex = targetIndex;
    }
}
void TrackHeaderListComponent::mouseUp(const juce::MouseEvent& e) {
    if (isDraggingTrack && pendingDropIndex != dragSourceIndex) {
        undoManager.perform(new ReorderTrackAction(
            dragTrackId, dragSourceIndex, pendingDropIndex));
    }
    isDraggingTrack = false;
}
```

**Effort:** 2–3 weeks.

---

## 3. Track Types & State Machine

ACE Studio's track type is implicit (determined by what's loaded). DAW AI should be explicit about this — each track has a `TrackType` enum, and transitions are governed by a state machine.

### State Machine

```
                  ┌─────────────────────────────────────┐
                  │                                     │
                  ▼                                     │
     ┌────────────────────┐   load AI voice    ┌───────────────────┐
     │  MIDI_NO_SOURCE    │ ──────────────────▶│   VOCAL_TRACK     │
     │  (piano fallback)  │                    │  (Verse25/24)     │
     └────────────────────┘   load instrument  └───────────────────┘
                │             ──────────────▶  ┌───────────────────┐
                │                              │ INSTRUMENT_TRACK  │
                │                              └───────────────────┘
                │
                │  import audio / record audio
                ▼
     ┌────────────────────┐
     │   AUDIO_TRACK      │
     └────────────────────┘
```

Choir Mode and Ensemble Mode are sub-states of VOCAL_TRACK and INSTRUMENT_TRACK, not separate track types.

### Track struct (extends v3.2 data model)

```cpp
enum class TrackType {
    MidiNoSource,    // MIDI clips, piano fallback
    Vocal,           // AI Voice loaded
    VocalChoir,      // Vocal + Choir Mode enabled
    Instrument,      // AI Instrument loaded
    InstrumentEnsemble, // Instrument + Ensemble enabled
    Audio,           // Audio clips
    ChordGlobal,     // Global Chord Track
    TempoGlobal,     // Global Tempo Track
    TimeSigGlobal,   // Global Time Sig Track
};

struct VocalSource {
    String      voiceModelId;
    String      voiceName;
    String      synthModelVersion;    // "verse25" | "verse24"
    juce::Image thumbnail;
    std::vector<String> supportedLanguages;
    bool        choirModeEnabled = false;

    // Choir mode config
    struct ChoirMember {
        String voiceModelId;
        float  offsetMs;      // Timing variation (Offset)
        float  spread;        // Stereo spread -1..+1
        float  gain;          // 0..2
    };
    std::vector<ChoirMember> choirMembers;

    // Blend voices
    struct BlendVoice {
        String voiceModelId;
        float  blendWeight;   // 0..1
    };
    std::vector<BlendVoice> blendVoices;
};

struct InstrumentSource {
    String      instrumentId;
    String      instrumentName;
    String      category;         // "strings" | "brass" | "woodwind"
    juce::Image thumbnail;
    bool        ensemblesEnabled = false;

    struct EnsembleMember {
        String  instrumentId;
        float   offsetMs;
        float   gain;
    };
    std::vector<EnsembleMember> ensembleMembers;
};

struct Track {
    TrackID     id;
    TrackType   type;
    String      name;
    int         displayIndex;
    juce::Colour colour;
    bool        isMuted;
    bool        isSoloed;
    bool        isFrozen;
    String      freezeAudioPath;
    int         manualLatencyOffsetSamples;

    // Source: only one is valid depending on type
    std::optional<VocalSource>      vocalSource;
    std::optional<InstrumentSource> instrumentSource;

    // Mixer state
    float   volume;      // 0..2 (1.0 = 0dB)
    float   pan;         // -1..+1
    bool    hasFX;

    // AI prompt
    String  prompt;
    PromptLevel promptLevel;  // TRACK | REGION | CLIP
};
```

### Source Load / Unload

```cpp
void TrackController::loadVoiceSource(TrackID id, const VoiceModel& voice) {
    Track& track = project.getTrack(id);
    track.vocalSource = VocalSource {
        .voiceModelId = voice.id,
        .voiceName = voice.name,
        .synthModelVersion = voice.defaultSynthVersion,
        .thumbnail = voice.thumbnail,
        .supportedLanguages = voice.languages,
    };
    track.type = TrackType::Vocal;
    listeners.trackTypeChanged(id, TrackType::Vocal);
    // Mark all clips on this track as needing re-render
    for (auto& clip : project.getClipsOnTrack(id)) {
        if (clip.type == ClipType::MIDI)
            clip.renderState = RenderState::Dirty;
    }
}

void TrackController::unloadSource(TrackID id) {
    Track& track = project.getTrack(id);
    track.vocalSource.reset();
    track.instrumentSource.reset();
    track.type = TrackType::MidiNoSource;
    listeners.trackTypeChanged(id, TrackType::MidiNoSource);
}
```

**Effort:** 1 week (data model + state machine). UI panels for source management (open library, swap source) are part of the library panel (Section 16).

---

## 4. Piano Roll — Note Editing

### Layout

```
┌──────────────────────────────────────────────────────────────┐
│  TOOLBAR: [tool selector] [grid snap] [scale/chord bg toggle]│
├────────┬─────────────────────────────────────────────────────┤
│ PIANO  │  NOTE GRID                                          │
│  KEYS  │  (pitch on Y axis, time on X axis)                  │
│  (left)│  Notes: horizontal bars                            │
│        │  Lyrics: below each note (small text)              │
│        │  Pitch curve: overlaid in pitch-edit mode          │
├────────┴─────────────────────────────────────────────────────┤
│  PARAMETER LANES (collapsible; vocal controls, breath etc.)  │
└──────────────────────────────────────────────────────────────┘
```

### Data Model

```cpp
struct Note {
    NoteID      id;
    int         pitch;           // MIDI note number 0..127
    double      startBeat;
    double      durationBeats;
    String      lyric;           // One syllable; "-" = melismatic continuation
    String      phoneme;         // Optional override
    String      language;        // per-note language code
    bool        isVoiceless;     // Breathy/aspirated consonant

    // Pitch data
    PitchCurve  aiPitchCurve;   // Generated by model; re-generated on render
    PitchCurve  userPitchCurve; // User-drawn overrides; empty = use AI
    PitchCurve  fixedSections;  // Ranges locked from AI regeneration

    // Vocal parameters (per-note envelope, Verse25)
    Envelope    powerEnvelope;
    Envelope    breathyEnvelope;
    Envelope    chestEnvelope;
    Envelope    softEnvelope;

    // Vibrato (if applied)
    std::optional<VibratoParams> vibrato;
};

struct BreathNote {
    double startBeat;
    double durationBeats;
};

struct MidiClipData {
    std::vector<Note>       notes;
    std::vector<BreathNote> breathNotes;
    // Sorted by startBeat for efficient range queries
};
```

### PianoRollComponent

```cpp
class PianoRollComponent : public juce::Component {
public:
    enum class Tool { Move, Brush, Slice, PitchBrush, FixedBrush,
                      PitchEraser, Vibrato, Modulation };

    Tool            activeTool = Tool::Move;
    MidiClipData&   clipData;
    double          pixelsPerBeat;
    double          pixelsPerSemitone;   // Vertical zoom
    double          scrollX;             // Beats
    double          scrollY;             // MIDI note at top of view
    GridDivision    gridDivision;
    bool            snapEnabled;
    bool            showScaleBackground;
    bool            showChordBackground;
    int             currentScale;        // Scale root + mode
    bool            showPitchCurves;     // Toggle

    // --- Key interaction points ---

    void mouseDown(const juce::MouseEvent& e) override {
        switch (activeTool) {
            case Tool::Move:
            {
                Note* hit = hitTestNote(e.position);
                if (hit) {
                    beginNoteDrag(hit, e);
                } else if (e.mods.isRightButtonDown()) {
                    // Right-click empty area: no action (or context menu)
                } else {
                    beginSelectionRect(e.position);
                }
                break;
            }
            case Tool::Brush:
            {
                if (e.mods.isRightButtonDown()) {
                    Note* hit = hitTestNote(e.position);
                    if (hit) deleteNote(hit->id);
                } else {
                    beginNoteCreate(e.position);
                }
                break;
            }
            case Tool::Slice:
                sliceNoteAt(e.position);
                break;
            case Tool::PitchBrush:
                beginPitchDraw(e.position, e.mods.isRightButtonDown());
                break;
            // etc.
        }
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override {
        // Double-click on empty area → create note (Move tool)
        if (activeTool == Tool::Move && !hitTestNote(e.position)) {
            createNoteAt(e.position, defaultNoteDuration());
        }
    }

    // --- Note CRUD ---

    void createNoteAt(juce::Point<float> pos, double duration) {
        int pitch = screenYToPitch(pos.y);
        double beat = snapBeat(screenXToBeat(pos.x), gridDivision, pixelsPerBeat);
        Note note;
        note.id = generateID();
        note.pitch = pitch;
        note.startBeat = beat;
        note.durationBeats = duration;
        note.lyric = "";   // Lyric assigned separately
        undoManager.perform(new AddNoteAction(clipId, note));
    }

    // Move notes with arrow keys
    bool keyPressed(const juce::KeyPress& key) override {
        auto sel = getSelectedNotes();
        if (sel.empty()) return false;

        if (key == juce::KeyPress::leftKey)  return moveNotesByBeats(sel, -gridSnap());
        if (key == juce::KeyPress::rightKey) return moveNotesByBeats(sel, +gridSnap());
        if (key == juce::KeyPress::upKey)    return moveNotesBySemitone(sel, +1);
        if (key == juce::KeyPress::downKey)  return moveNotesBySemitone(sel, -1);

        // Shift+Up/Down = octave
        if (key.isKeyCode(juce::KeyPress::upKey) && key.getModifiers().isShiftDown())
            return moveNotesBySemitone(sel, +12);
        if (key.isKeyCode(juce::KeyPress::downKey) && key.getModifiers().isShiftDown())
            return moveNotesBySemitone(sel, -12);

        // Shift+Left/Right = extend/shorten duration
        if (key.isKeyCode(juce::KeyPress::leftKey) && key.getModifiers().isShiftDown())
            return changeNotesDuration(sel, -gridSnap());
        if (key.isKeyCode(juce::KeyPress::rightKey) && key.getModifiers().isShiftDown())
            return changeNotesDuration(sel, +gridSnap());

        if (key == juce::KeyPress('u', juce::ModifierKeys::ctrlModifier, 0))
            return quantizeSelectedNotes(sel);

        return false;
    }
};
```

### Note Paint

```cpp
void PianoRollComponent::paintNote(juce::Graphics& g, const Note& note) {
    juce::Rectangle<float> r = noteBoundsOnScreen(note);

    // Color by voice language mismatch
    bool langMismatch = !isCompatibleLanguage(note.language,
                                               clipData.expectedLanguage);
    juce::Colour noteColour = langMismatch
        ? juce::Colours::red.withAlpha(0.8f)
        : trackColour.brighter(0.3f);

    g.setColour(noteColour);
    g.fillRoundedRectangle(r, 2.0f);

    // Lyric text below note
    if (r.getWidth() > 16.0f) {
        g.setColour(juce::Colours::white);
        g.setFont(9.0f);
        String lyricDisplay = note.lyric.isEmpty() ? u8"_" : note.lyric;
        g.drawText(lyricDisplay,
                   r.getX(), r.getBottom() + 1, r.getWidth(), 11,
                   juce::Justification::centred, true);
    }

    // Red warning above note for language mismatch
    if (langMismatch) {
        g.setColour(juce::Colours::red);
        g.fillEllipse(r.getRight() - 6, r.getY() - 4, 5, 5);
    }
}
```

### Monophony Enforcement (Vocal Tracks Only)

When notes overlap on a vocal track, the left note is trimmed:

```cpp
void enforceMonophony(std::vector<Note>& notes) {
    // Sort by startBeat
    std::sort(notes.begin(), notes.end(),
              [](const Note& a, const Note& b) { return a.startBeat < b.startBeat; });

    for (size_t i = 0; i + 1 < notes.size(); ++i) {
        double overlapStart = notes[i+1].startBeat;
        if (notes[i].startBeat + notes[i].durationBeats > overlapStart) {
            notes[i].durationBeats = overlapStart - notes[i].startBeat;
            if (notes[i].durationBeats <= 0.0)
                notes[i].durationBeats = 0.01; // Minimum non-zero duration
        }
    }
}

// Called after any note move or create on a vocal track
void PianoRollComponent::afterNoteEdit() {
    if (track.type == TrackType::Vocal || track.type == TrackType::VocalChoir) {
        enforceMonophony(clipData.notes);
    }
    markClipDirty(clipId);   // Trigger re-render
}
```

### Scale / Chord Background Highlighting

```cpp
void PianoRollComponent::paintBackground(juce::Graphics& g) {
    for (int midi = lowestVisibleNote; midi <= highestVisibleNote; ++midi) {
        float y = pitchToScreenY(midi);
        float h = pixelsPerSemitone;

        // Black/white key coloring
        bool isBlackKey = isBlackKeyMidi(midi);
        g.setColour(isBlackKey
            ? juce::Colour(0xff1e1e1e)
            : juce::Colour(0xff2b2b2b));
        g.fillRect(PIANO_KEY_WIDTH, y, getWidth() - PIANO_KEY_WIDTH, h);

        // Scale highlight overlay
        if (showScaleBackground && !isInScale(midi, currentScale)) {
            g.setColour(juce::Colours::black.withAlpha(0.25f));
            g.fillRect(PIANO_KEY_WIDTH, y, getWidth() - PIANO_KEY_WIDTH, h);
        }

        // Chord highlight overlay (from ChordTrack at current markerline)
        if (showChordBackground) {
            Chord currentChord = chordTrack.getChordAtBeat(markerBeat);
            if (!isInChord(midi, currentChord)) {
                g.setColour(juce::Colours::black.withAlpha(0.2f));
                g.fillRect(PIANO_KEY_WIDTH, y,
                           getWidth() - PIANO_KEY_WIDTH, h);
            }
        }
    }
}
```

**Effort:** 8–10 weeks for a complete, correct piano roll with all editing tools and vocal constraints.

---

## 5. Piano Roll — Lyric System

### Rules (from ACE Studio docs, implemented exactly)

1. Each note holds exactly one syllable.
2. `"-"` denotes a melismatic continuation (the previous syllable extends).
3. If a note has no lyric, a default lyric is used.
4. Language is a per-note attribute. Mismatched language shows red indicator.
5. Entering lyrics via line-by-line input: syllables auto-split and fill notes in order.
6. Entering lyrics via per-note input: double-click a note → type → syllables propagate right.

### Data

```cpp
struct SyllableEntry {
    String      text;    // The syllable text
    String      phoneme; // Optional IPA override
    String      language;
};

// Already on Note (Section 4):
// String lyric;      // text of the syllable
// String language;   // per-note
// bool isVoiceless;  // aspirated consonant flag
```

### Line-by-Line Entry

```cpp
class LyricsInputPanel : public juce::Component {
    juce::TextEditor    inputField;
    // Target: all notes in clip, or subset if notes are selected

    void onTextConfirmed(const String& rawText) {
        // Split by spaces and hyphens
        // Space = syllable boundary (new note)
        // Hyphen at end of word = melismatic continuation
        std::vector<String> syllables = splitLyrics(rawText);
        applyToNotes(syllables);
    }

    std::vector<String> splitLyrics(const String& text) {
        std::vector<String> result;
        // Tokenize: split on whitespace; each hyphen-separated segment
        // is one syllable per note, "-" inserted for melismatic extension.
        // Example: "a-ma-zing grace" → ["a", "-", "-", "grace"]
        // Wait — ACE Studio uses "-" to mean "same syllable continues":
        // notes in order: [note1=a] [note2=-] [note3=-] [note4=grace]
        // Meaning: note1-note2-note3 all sing "a" (melismatic), note4 = "grace"
        for (auto& token : tokenize(text)) {
            auto parts = splitOnHyphen(token);
            result.push_back(parts[0]);
            for (size_t i = 1; i < parts.size(); ++i)
                result.push_back("-");  // Melismatic continuation note
        }
        return result;
    }

    void applyToNotes(const std::vector<String>& syllables) {
        auto notes = getTargetNotes(); // Selected notes, or all in clip
        undoManager.beginNewTransaction("Set Lyrics");
        for (size_t i = 0; i < std::min(syllables.size(), notes.size()); ++i) {
            undoManager.perform(new SetLyricAction(notes[i]->id, syllables[i]));
        }
        // Extra syllables: discarded (matches ACE Studio behavior)
    }
};
```

### Per-Note Entry

```cpp
void PianoRollComponent::beginPerNoteLyricEntry(NoteID noteId) {
    Note* note = clipData.getNoteById(noteId);
    if (!note) return;

    // Show inline text editor positioned below the note
    lyricEditor.setBounds(noteLyricRect(*note));
    lyricEditor.setText(note->lyric == "-" ? "" : note->lyric);
    lyricEditor.selectAll();
    addAndMakeVisible(lyricEditor);
    lyricEditor.grabKeyboardFocus();
    currentLyricNoteId = noteId;

    lyricEditor.onReturnKey = [this] { commitLyricAndAdvance(); };
    lyricEditor.onTabKey    = [this] { commitLyricAndAdvance(); };
    lyricEditor.onEscapeKey = [this] { cancelLyricEdit(); };
}

void PianoRollComponent::commitLyricAndAdvance() {
    String text = lyricEditor.getText();
    // If multi-syllable text entered: first goes to current note, rest propagate right
    auto syllables = splitLyricsInline(text);
    Note* note = clipData.getNoteById(currentLyricNoteId);
    int idx = clipData.getNoteIndex(*note);

    undoManager.beginNewTransaction("Set Lyrics");
    for (size_t i = 0; i < syllables.size() && idx + (int)i < clipData.notes.size(); ++i) {
        undoManager.perform(new SetLyricAction(
            clipData.notes[idx + i].id, syllables[i]));
    }

    // Advance to next note
    if (idx + (int)syllables.size() < (int)clipData.notes.size()) {
        beginPerNoteLyricEntry(clipData.notes[idx + syllables.size()].id);
    } else {
        endLyricEntry();
    }
}
```

### Lyrics Panel (multi-note editor)

```cpp
// Opened by Ctrl+E with notes selected
class LyricsBulkPanel : public juce::Component {
    struct NoteRow {
        NoteID  noteId;
        String  lyric;
        bool    isMelismatic;
    };
    std::vector<NoteRow> rows;
    bool skipTenuto;         // "Skip Tenuto" toggle (skip melismatic notes)
    bool fillRest;           // "Fill the Rest Lyrics" toggle

    void applyChanges() {
        // Apply edited lyrics back to notes
        // skipTenuto: when true, filling lyrics skips '-' notes
        // fillRest: continues assigning beyond the selected range
        undoManager.beginNewTransaction("Bulk Set Lyrics");
        int fillIdx = 0;
        for (auto& row : rows) {
            if (skipTenuto && row.isMelismatic) continue;
            undoManager.perform(new SetLyricAction(row.noteId, row.lyric));
            fillIdx++;
        }
    }
};
```

**Effort:** 3–4 weeks including line-by-line, per-note, and bulk panel.

---

## 6. Piano Roll — Pitch Curve Drawing

### Data Model

```cpp
// PitchCurve: sampled at note-relative time positions
// Storage: sparse breakpoints, interpolated linearly between them
// Representation: deviation in semitones (float) at each time point

struct PitchPoint {
    double  beatOffset;    // Relative to note startBeat
    float   semitones;     // Deviation from MIDI note (can be negative)
    bool    isVoiceless;   // Breathy/aspirated quality
};

struct PitchCurve {
    std::vector<PitchPoint> points;
    bool isEmpty() const { return points.empty(); }

    float interpolateAt(double beatOffset) const {
        if (points.empty()) return 0.0f;
        // Binary search for surrounding breakpoints, then lerp
        auto it = std::lower_bound(points.begin(), points.end(), beatOffset,
            [](const PitchPoint& p, double t){ return p.beatOffset < t; });
        if (it == points.end()) return points.back().semitones;
        if (it == points.begin()) return it->semitones;
        auto prev = std::prev(it);
        double t = (beatOffset - prev->beatOffset) /
                   (it->beatOffset - prev->beatOffset);
        return juce::jmap((float)t, prev->semitones, it->semitones);
    }
};

// Per-note, two curves coexist:
// aiPitchCurve:   set by model on render; cannot be manually edited
// userPitchCurve: manually drawn; overrides AI where non-empty
// fixedSections:  ranges where AI curve is locked (not regenerated)
```

### Pitch Rendering

```cpp
void PianoRollComponent::paintPitchCurves(juce::Graphics& g) {
    if (!showPitchCurves) return;

    for (const Note& note : clipData.notes) {
        juce::Rectangle<float> noteBounds = noteBoundsOnScreen(note);
        float centerY = pitchToScreenY(note.pitch);

        // --- AI pitch: dark color ---
        if (!note.aiPitchCurve.isEmpty()) {
            juce::Path aiPath;
            bool first = true;
            // Sample curve at screen resolution (1 point per pixel)
            for (float px = noteBounds.getX(); px <= noteBounds.getRight(); px++) {
                double beat = screenXToBeat(px) - note.startBeat;
                float dev = note.aiPitchCurve.interpolateAt(beat);
                float y = centerY - dev * pixelsPerSemitone;
                if (first) { aiPath.startNewSubPath(px, y); first = false; }
                else        { aiPath.lineTo(px, y); }
            }
            g.setColour(juce::Colour(0xff3a5a3a));  // Dark green
            g.strokePath(aiPath, juce::PathStrokeType(1.5f));
        }

        // --- User pitch: bright color ---
        if (!note.userPitchCurve.isEmpty()) {
            juce::Path userPath;
            bool first = true;
            for (float px = noteBounds.getX(); px <= noteBounds.getRight(); px++) {
                double beat = screenXToBeat(px) - note.startBeat;
                float dev = note.userPitchCurve.interpolateAt(beat);
                float y = centerY - dev * pixelsPerSemitone;
                if (first) { userPath.startNewSubPath(px, y); first = false; }
                else        { userPath.lineTo(px, y); }
            }
            g.setColour(juce::Colours::white.withAlpha(0.9f));
            g.strokePath(userPath, juce::PathStrokeType(2.0f));
        }

        // --- Fixed sections: highlight overlay ---
        // Draw tinted overlay on note regions that are fixed (won't regenerate)
        // [omitted for brevity but follows same sampling pattern]
    }
}
```

### Pitch Brush Tool

```cpp
void PianoRollComponent::pitchBrushMouseDrag(const juce::MouseEvent& e) {
    Note* note = hitTestNote(e.position);
    if (!note) return;

    double beatOffset = screenXToBeat(e.x) - note->startBeat;
    beatOffset = juce::jlimit(0.0, note->durationBeats, beatOffset);

    float noteY = pitchToScreenY(note->pitch);
    float dev = (noteY - e.y) / pixelsPerSemitone;
    // Clamp to ±6 semitones (reasonable pitch deviation range)
    dev = juce::jlimit(-6.0f, 6.0f, dev);

    bool isVoiceless = e.mods.isAltDown();
    PitchPoint point { beatOffset, dev, isVoiceless };

    if (e.mods.isRightButtonDown()) {
        // Erase: remove user pitch points in this area
        eraseUserPitchAt(note->id, beatOffset, brushRadius);
    } else {
        // Draw: add/update user pitch point
        undoManager.perform(new SetPitchPointAction(note->id, point));
    }
}

void PianoRollComponent::pitchEraserDrag(const juce::MouseEvent& e) {
    Note* note = hitTestNote(e.position);
    if (!note) return;
    double beatOffset = screenXToBeat(e.x) - note->startBeat;
    eraseUserPitchAt(note->id, beatOffset, brushRadius);
}

void eraseUserPitchAt(NoteID id, double beat, double radius) {
    Note* note = clipData.getNoteById(id);
    auto& curve = note->userPitchCurve;
    curve.points.erase(
        std::remove_if(curve.points.begin(), curve.points.end(),
            [beat, radius](const PitchPoint& p) {
                return std::abs(p.beatOffset - beat) < radius;
            }),
        curve.points.end());
    // Note reverts to AI pitch where no user points exist
    markClipDirty(id);
}
```

**Effort:** 3–4 weeks.

---

## 7. Piano Roll — Vocal Parameter Lanes

### Overview

Parameter lanes appear below the note grid. Each lane shows an automatable envelope. Default state = "Auto" (AI-inferred). User-drawn envelope overrides AI.

ACE Studio (Verse25) has: Power, Soft, Breathy, Chest.
ACE Studio (Verse24) has: Air, Energy, Falsetto, Tension, Formant, Breath.

DAW AI should implement the lane infrastructure generically and populate it per-model.

### Data Model

```cpp
struct ParameterEnvelope {
    struct Point {
        double  beat;      // Timeline position (absolute, not note-relative)
        float   value;     // 0..1 normalized
        bool    isAuto;    // If true: this range uses AI-inferred value
    };
    String          paramId;    // "power" | "breathy" | "chest" | "soft" | etc.
    std::vector<Point> points;  // Sorted by beat

    // Returns true if the entire range [start,end] is in Auto mode
    bool isAutoRange(double start, double end) const;

    // Interpolate value at given beat
    float valueAt(double beat) const;
};

// Stored per MIDI clip:
struct MidiClipData {
    std::vector<Note>       notes;
    std::vector<BreathNote> breathNotes;
    std::map<String, ParameterEnvelope> paramEnvelopes; // keyed by paramId
};
```

### Lane Component

```cpp
class VocalParameterLane : public juce::Component {
    ParameterEnvelope& envelope;
    String             paramLabel;
    float              globalKnobOffset;  // The "Global Control Knob" offset

    void paint(juce::Graphics& g) override {
        // Background
        g.fillAll(juce::Colour(0xff1a1a2e));

        // Auto ranges: lighter background
        for (auto& range : getAutoRanges()) {
            float x1 = beatToScreenX(range.start);
            float x2 = beatToScreenX(range.end);
            g.setColour(juce::Colour(0xff252540));
            g.fillRect(x1, 0.f, x2 - x1, (float)getHeight());
        }

        // Envelope curve
        juce::Path path;
        // Sample at 1-beat resolution, or screen pixel resolution if zoomed in
        bool started = false;
        for (float px = 0; px < getWidth(); px++) {
            double beat = screenXToBeat(px);
            float val = (envelope.valueAt(beat) + globalKnobOffset);
            val = juce::jlimit(0.0f, 1.0f, val);
            float y = juce::jmap(val, 0.0f, 1.0f, (float)getHeight(), 0.0f);
            if (!started) { path.startNewSubPath(px, y); started = true; }
            else          { path.lineTo(px, y); }
        }
        g.setColour(juce::Colours::orange.withAlpha(0.8f));
        g.strokePath(path, juce::PathStrokeType(1.5f));

        // Fill below curve
        path.lineTo(getWidth(), getHeight());
        path.lineTo(0, getHeight());
        path.closeSubPath();
        g.setColour(juce::Colours::orange.withAlpha(0.15f));
        g.fillPath(path);

        // Label
        g.setColour(juce::Colours::white.withAlpha(0.6f));
        g.setFont(10.0f);
        g.drawText(paramLabel, 4, 2, 60, 14, juce::Justification::left);
    }

    void mouseDrag(const juce::MouseEvent& e) override {
        if (e.mods.isRightButtonDown()) {
            eraseEnvelopeAt(screenXToBeat(e.x));
        } else {
            double beat  = screenXToBeat(e.x);
            float  value = screenYToValue(e.y);
            undoManager.perform(new SetEnvelopePointAction(
                clipId, envelope.paramId, beat, value));
        }
    }
};
```

### Global Control Knob

```cpp
class GlobalKnobComponent : public juce::Slider {
    VocalParameterLane& lane;

    GlobalKnobComponent(VocalParameterLane& l) : lane(l) {
        setRange(-1.0, 1.0);
        setValue(0.0);
        setDoubleClickReturnValue(true, 0.0);
        setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        onValueChange = [this] {
            lane.globalKnobOffset = (float)getValue();
            lane.repaint();
        };
    }
};
```

**Note on DAW AI applicability:** ACE-Step's API accepts prompt text, not per-parameter vocal control values. These lanes exist in the UI but whether they affect generation depends entirely on whether ACE-Step's API supports passing them. For initial implementation, store them in the project file. Wire them to generation requests when/if the API supports it. Do not leave this undocumented — show a tooltip "This parameter is stored but may not affect current AI model."

**Effort:** 2–3 weeks for lane infrastructure + all six parameters.

---

## 8. Audio Editor (Waveform Viewer)

### What it is

When the marker-line is on an Audio clip, the Clip Editor shows an audio waveform with four toolbar actions: Gain, Stem Splitter, Tempo Analyzer, Vocal to MIDI.

### Waveform Display

The v3.2 architecture already includes a `WaveformRenderer` with mip-map caching. Use it.

```cpp
class AudioClipEditor : public juce::Component {
    AudioClipID         clipId;
    WaveformRenderer&   renderer;

    // Toolbar: 4 buttons
    juce::TextButton    gainButton     { "Gain" };
    juce::TextButton    stemSplitBtn   { "Stem Splitter" };
    juce::TextButton    tempoAnalyzeBtn{ "Tempo Analyzer" };
    juce::TextButton    vocalToMidiBtn { "Vocal to MIDI" };
    juce::Slider        gainSlider;    // Shown when gainButton active

    void paint(juce::Graphics& g) override {
        // Draw waveform from cached thumbnail
        const AudioClip& clip = project.getClip(clipId);
        renderer.drawWaveform(g, clip.audioFilePath,
                              /* timeRange */ {scrollX, scrollX + visibleDuration},
                              /* bounds    */ waveformArea(),
                              trackColour);
    }

    // Navigation (exact mirror of piano roll)
    void mouseWheelMove(const juce::MouseEvent& e,
                        const juce::MouseWheelDetails& w) override {
        if (e.mods.isCommandDown()) {
            // Ctrl/Cmd + scroll = horizontal zoom
            zoomHorizontal(w.deltaY);
        } else if (e.mods.isShiftDown()) {
            scrollX -= w.deltaX * visibleDuration * 0.2;
        } else {
            scrollX -= w.deltaY * visibleDuration * 0.2;
        }
        scrollX = juce::jmax(0.0, scrollX);
        repaint();
    }

    // Time ruler: drag horizontal = scroll, drag vertical = zoom
    // (Same behavior as main Canvas time ruler — shared component)
};
```

### Gain Control

```cpp
// Gain is a per-clip gain offset in dB
// Displayed as a draggable horizontal line on the waveform, or a slider
struct AudioClip {
    // ... existing fields ...
    float gainDb;  // Default 0.0
};

void AudioClipEditor::onGainDrag(float deltaY) {
    float newGain = clip.gainDb + deltaY * 0.1f;
    newGain = juce::jlimit(-24.0f, 24.0f, newGain);
    undoManager.perform(new SetClipGainAction(clipId, newGain));
}
```

### Tempo Analyzer

```cpp
void AudioClipEditor::analyzeTempoClicked() {
    // Run offline; result updates project tempo or shows in a popup
    auto& clip = project.getClip(clipId);
    
    // Use librosa-style onset detection via miniaudio + custom FFT
    // OR: submit to ACE-Step /analyze endpoint if available
    // v1.0: show result in popup dialog, let user decide whether to apply
    
    TempoAnalysisJob job;
    job.audioPath = clip.audioFilePath;
    job.onComplete = [this](double bpm, double confidence) {
        juce::MessageManager::callAsync([this, bpm, confidence] {
            showTempoResult(bpm, confidence);
        });
    };
    backgroundJobPool.submit(job);
}
```

**Effort:** 2 weeks (waveform already handled by WaveformRenderer; this is toolbar + gain + integration).

---

## 9. Mixer Panel

ACE Studio's mixer is deliberately basic. DAW AI's planned mixer is more capable. This section implements the ACE Studio-equivalent baseline that DAW AI starts with.

### Layout

```
[MASTER STRIP]
│  Volume fader
│  Level meter (L+R)

[TRACK STRIP 1..N]  (scrollable horizontally)
│  Track name (double-click to rename)
│  Volume fader (drag, double-click to reset to 0dB)
│  Pan knob (drag, double-click to center)
│  Solo [S] button
│  Mute button
│  FX button
│  Input channel selector
│  Level meter (L+R VU)
```

### Component

```cpp
class MixerPanel : public juce::Component {
    bool                isVisible = false;
    MasterStripComponent masterStrip;
    std::vector<std::unique_ptr<TrackStripComponent>> trackStrips;
    juce::ScrollBar     hScrollBar;

    void resized() override {
        // Mixer expands from left side of track list
        // Width: one strip per track * STRIP_WIDTH
        static constexpr int STRIP_WIDTH = 72;
        masterStrip.setBounds(0, 0, STRIP_WIDTH, getHeight());
        for (size_t i = 0; i < trackStrips.size(); ++i) {
            trackStrips[i]->setBounds(
                STRIP_WIDTH + i * STRIP_WIDTH - scrollOffset, 0,
                STRIP_WIDTH, getHeight() - 16);
        }
        hScrollBar.setBounds(0, getHeight()-16, getWidth(), 16);
    }
};

class TrackStripComponent : public juce::Component {
    Track& track;

    juce::Slider volumeFader;
    juce::Slider panKnob;
    juce::TextButton soloBtn  { "S" };
    juce::TextButton muteBtn  { "M" };
    juce::TextButton fxBtn    { "FX" };
    LevelMeterComponent levelMeter;

    TrackStripComponent(Track& t) : track(t) {
        volumeFader.setRange(0.0, 2.0);
        volumeFader.setValue(t.volume);
        volumeFader.setSliderStyle(juce::Slider::LinearVertical);
        volumeFader.onValueChange = [this] {
            undoManager.perform(new SetTrackVolumeAction(
                track.id, (float)volumeFader.getValue()));
        };
        volumeFader.onDoubleClick = [this] {
            volumeFader.setValue(1.0); // Reset to 0dB
        };

        panKnob.setRange(-1.0, 1.0);
        panKnob.setValue(t.pan);
        panKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        panKnob.onValueChange = [this] {
            undoManager.perform(new SetTrackPanAction(
                track.id, (float)panKnob.getValue()));
        };
        panKnob.onDoubleClick = [this] { panKnob.setValue(0.0); };

        soloBtn.onClick  = [this] { toggleSolo(); };
        muteBtn.onClick  = [this] { toggleMute(); };
        fxBtn.onClick    = [this] { openFXPanel(); };
    }

    void toggleSolo() {
        bool additive = juce::ModifierKeys::getCurrentModifiers().isCommandDown();
        if (!additive) clearOtherSolos();
        undoManager.perform(new SetTrackSoloAction(
            track.id, !track.isSoloed));
    }
};
```

### Level Meter

```cpp
class LevelMeterComponent : public juce::Component, juce::Timer {
    std::atomic<float> peakLeft  { -60.0f };
    std::atomic<float> peakRight { -60.0f };
    float displayLeft  = -60.0f;  // Smoothed for display (UI thread only)
    float displayRight = -60.0f;
    static constexpr float DECAY_RATE = 0.95f;  // Per 30ms timer tick

    // Called from audio thread (lock-free atomic write)
    void setPeak(float left, float right) {
        peakLeft.store(left, std::memory_order_relaxed);
        peakRight.store(right, std::memory_order_relaxed);
    }

    // Timer: 30ms refresh
    void timerCallback() override {
        float newL = peakLeft.load(std::memory_order_relaxed);
        float newR = peakRight.load(std::memory_order_relaxed);
        displayLeft  = std::max(newL, displayLeft  * DECAY_RATE);
        displayRight = std::max(newR, displayRight * DECAY_RATE);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        drawMeter(g, displayLeft,  0, getWidth()/2, getHeight());
        drawMeter(g, displayRight, getWidth()/2, getWidth()/2, getHeight());
    }

    void drawMeter(juce::Graphics& g, float dbValue,
                   int x, int w, int h) {
        float normalised = juce::jmap(dbValue, -60.0f, 0.0f, 0.0f, 1.0f);
        int filledH = (int)(normalised * h);
        g.setColour(dbValue > -6.0f ? juce::Colours::red :
                    dbValue > -12.0f ? juce::Colours::yellow :
                    juce::Colour(0xff44bb44));
        g.fillRect(x, h - filledH, w, filledH);
        g.setColour(juce::Colour(0xff1a1a1a));
        g.fillRect(x, 0, w, h - filledH);
    }
};
```

**Effort:** 3–4 weeks.

---

## 10. Built-in FX Rack

One EQ + one Compressor + one Reverb per track. Minimal, matching ACE Studio's feature set. No third-party plugins in the built-in rack.

### EQ (4-band parametric)

```cpp
struct EQBand {
    enum class Type { LowShelf, Peak, HighShelf, HighPass, LowPass };
    Type    type;
    float   frequencyHz;     // 20..20000
    float   gainDb;          // -18..+18 (n/a for HP/LP)
    float   q;               // 0.1..10.0
    bool    enabled;
};

struct BuiltinEQ {
    std::array<EQBand, 4> bands;
    bool                  enabled;

    // Coefficients: computed from bands using RBJ biquad formulas
    // One biquad per band; cascade in order
    std::array<juce::dsp::IIR::Filter<float>, 4> filters;

    void updateCoefficients(double sampleRate) {
        for (size_t i = 0; i < bands.size(); ++i) {
            if (!bands[i].enabled) continue;
            auto coeff = computeBiquadCoeff(bands[i], sampleRate);
            filters[i].coefficients = coeff;
        }
    }

    // Called on audio thread. MUST NOT allocate.
    void process(juce::dsp::ProcessContextReplacing<float>& ctx) {
        if (!enabled) return;
        for (auto& f : filters) f.process(ctx);
    }
};
```

### Compressor

```cpp
struct BuiltinCompressor {
    float   thresholdDb;     // -60..0
    float   ratio;           // 1..100
    float   attackMs;        // 0.1..200
    float   releaseMs;       // 10..2000
    float   kneeDb;          // 0..12
    float   makeupGainDb;    // 0..24
    bool    enabled;

    // Simple RMS + gain computer + gain smoother
    // Use juce::dsp::Compressor as base or implement from scratch
    juce::dsp::Compressor<float> impl;

    void updateParameters() {
        impl.setThreshold(thresholdDb);
        impl.setRatio(ratio);
        impl.setAttack(attackMs);
        impl.setRelease(releaseMs);
    }

    void process(juce::dsp::ProcessContextReplacing<float>& ctx) {
        if (!enabled) return;
        impl.process(ctx);
        // Apply makeup gain
        ctx.getOutputBlock().multiplyBy(
            juce::Decibels::decibelsToGain(makeupGainDb));
    }
};
```

### Reverb

```cpp
struct BuiltinReverb {
    float   roomSize;        // 0..1
    float   damping;         // 0..1
    float   wetLevel;        // 0..1 (ACE Studio: 10% = 10% wet)
    float   dryLevel;        // = 1 - wetLevel
    float   width;           // 0..1 (stereo spread)
    bool    enabled;

    juce::dsp::Reverb impl;

    void updateParameters() {
        juce::dsp::Reverb::Parameters p;
        p.roomSize    = roomSize;
        p.damping     = damping;
        p.wetLevel    = wetLevel;
        p.dryLevel    = dryLevel;
        p.width       = width;
        p.freezeMode  = 0.0f;
        impl.setParameters(p);
    }
};
```

### FX Panel UI

```cpp
class FXPanel : public juce::Component {
    TrackID trackId;

    EQComponent         eqUI;
    CompressorComponent compUI;
    ReverbComponent     reverbUI;
    juce::ToggleButton  masterEnableBtn;

    void resized() override {
        eqUI.setBounds(0, 40, getWidth(), 160);
        compUI.setBounds(0, 210, getWidth(), 120);
        reverbUI.setBounds(0, 340, getWidth(), 100);
    }
};

// Per-effect enable/disable (ACE Studio: click the white text rectangle)
// Implemented as a labelled toggle at the top of each effect section
class EffectHeaderComponent : public juce::Component {
    juce::String label;
    bool&        enabled;

    void mouseDown(const juce::MouseEvent&) override {
        undoManager.perform(new ToggleEffectAction(trackId, effectId));
    }
    void paint(juce::Graphics& g) override {
        g.setColour(enabled ? juce::Colours::white : juce::Colours::grey);
        g.setFont(11.0f);
        g.drawText(label, 8, 0, getWidth()-8, getHeight(),
                   juce::Justification::left);
    }
};
```

**Effort:** 4–5 weeks (DSP implementations, parameter UI, FX panel layout).

---

## 11. Stem Splitter

### Choice of Model

**Demucs v4 (htdemucs)** — Meta AI, MIT License. Separates: vocals, drums, bass, other. Optional fine-grained model: 6-stem (vocals, drums, bass, guitar, piano, other). Runs on CPU (slower) or GPU (faster). No network required after initial model download.

### Integration Architecture

```
User triggers stem split on audio clip
    → StemSplitJob submitted to OfflineJobQueue
    → OfflineJobQueue spawns worker thread
    → Worker thread: runs Demucs subprocess (or embedded via Python binding)
    → Each output stem file written to project audio directory
    → On completion: new Audio tracks created, each with one stem clip
    → UI: progress bar in clip → done → clip turns green
```

### Job Structure

```cpp
struct StemSplitJob {
    JobID       id;
    TrackID     sourceTrackId;
    ClipID      sourceClipId;
    String      inputAudioPath;
    StemModel   model;          // HTDEMUCS_4 | HTDEMUCS_6
    bool        useGpu;

    // Callback on completion (called on message thread)
    std::function<void(std::vector<StemResult>)> onComplete;
    std::function<void(float)>                   onProgress;
    std::atomic<bool>                            cancelled { false };
};

struct StemResult {
    String  stemName;       // "vocals" | "drums" | "bass" | "other"
    String  audioFilePath;
};
```

### Demucs Runner

Two approaches; choose one based on deployment:

**Option A: Subprocess (simplest, most portable)**
```cpp
class DemucsRunner {
    String  demucsPath;    // Path to demucs binary or Python script
    String  modelDir;      // Where model weights are cached

    void run(const StemSplitJob& job) {
        // Build command
        // demucs --two-stems vocals --out /tmp/stems input.wav
        // For 4-stem: demucs -n htdemucs --out /path input.wav
        juce::StringArray args;
        args.add(demucsPath);
        args.add("-n");
        args.add(modelForEnum(job.model));
        args.add("--out");
        args.add(job.outputDir);
        args.add(job.inputAudioPath);

        juce::ChildProcess proc;
        if (!proc.start(args)) {
            notifyFailure(job.id, "Failed to start Demucs process");
            return;
        }

        // Monitor stderr for progress (Demucs outputs progress to stderr)
        // Parse "100%|..." lines to extract float progress
        String output;
        while (proc.isRunning()) {
            if (job.cancelled.load()) {
                proc.kill();
                return;
            }
            output += proc.readAllProcessOutput();
            float pct = parseDemucsProgress(output);
            job.onProgress(pct);
            juce::Thread::sleep(100);
        }

        // Parse output directory for stem files
        auto stems = collectOutputStems(job.outputDir, job.model);
        job.onComplete(stems);
    }
};
```

**Option B: Python embedding via pybind11 (better UX, harder build)**
```cpp
// Embed Python interpreter; call demucs.separate() directly
// Avoids subprocess latency, enables progress callbacks
// Requires: pybind11 + Python 3.10+ + torch installed in bundled env
// This is a significant build system challenge for cross-platform distribution.
// Recommendation: ship Option A for v1.0; move to Option B if subprocess
// startup overhead (3–5s on first run) becomes a UX problem.
```

### On Completion: Create Stem Tracks

```cpp
void ProjectController::onStemSplitComplete(
    TrackID sourceTrackId, ClipID sourceClipId,
    const std::vector<StemResult>& stems)
{
    // Called on message thread
    undoManager.beginNewTransaction("Stem Split");

    auto& sourceTrack = project.getTrack(sourceTrackId);
    auto& sourceClip  = project.getClip(sourceClipId);

    for (const auto& stem : stems) {
        // Create new Audio Track
        Track newTrack;
        newTrack.id   = generateID();
        newTrack.name = sourceTrack.name + " - " + stem.stemName;
        newTrack.type = TrackType::Audio;
        newTrack.colour = stemColour(stem.stemName); // vocals=pink, drums=red, bass=blue

        // Create Audio Clip at same timeline position
        AudioClip clip;
        clip.id            = generateID();
        clip.trackId       = newTrack.id;
        clip.startBeat     = sourceClip.startBeat;
        clip.audioFilePath = stem.audioFilePath;
        clip.durationBeats = sourceClip.durationBeats;

        undoManager.perform(new AddTrackAction(newTrack));
        undoManager.perform(new AddClipAction(clip));
    }
}
```

### UI — Trigger Points

ACE Studio exposes stem splitting from the Audio Editor toolbar. DAW AI matches this plus adds a right-click context menu option on audio clips.

```cpp
// In AudioClipEditor toolbar:
stemSplitBtn.onClick = [this] {
    StemModelChooser dialog;
    // Show: "4 stems (vocals, drums, bass, other)"
    //       "6 stems (+ guitar, piano)"
    // Then submit job
    dialog.showAsync([this](StemModel model) {
        submitStemSplitJob(clipId, model);
    });
};

// In ClipGrid right-click context menu (for Audio clips):
if (clip.type == ClipType::Audio) {
    menu.addSubMenu("Split Stems", stemSubmenu);
}
```

### Model Download

On first use, models must be downloaded (~830MB for htdemucs_4, ~880MB for htdemucs_6). Handle gracefully:

```cpp
void StemSplitter::ensureModelAvailable(StemModel model,
    std::function<void()> onReady,
    std::function<void(float)> onProgress)
{
    String modelPath = getModelCachePath(model);
    if (juce::File(modelPath).exists()) {
        onReady();
        return;
    }
    // Show download dialog: "Demucs model (~830MB) must be downloaded. Continue?"
    showDownloadConfirmation([this, model, onReady, onProgress] {
        downloadModel(model, onProgress, onReady);
    });
}
```

**Effort:** 3 weeks (subprocess wrapper, output parsing, track creation, UI trigger points, model download dialog).

---

## 12. Vocal → MIDI

### Two-Phase Pipeline

```
Phase 1: Pitch extraction (melody to MIDI notes)
    → Basic Pitch (Spotify, Apache 2.0)
    → Produces: list of notes with start time, end time, pitch (float, not quantized)

Phase 2: Lyric transcription
    → Whisper (OpenAI, MIT)
    → Produces: word-level timestamps + text
    → Align words to notes using DTW (or simpler greedy nearest-neighbor for v1.0)

Phase 3: Combine → MidiClipData
    → Quantize pitches to nearest semitone
    → Assign lyrics to notes based on timestamp alignment
```

### Basic Pitch Integration

Basic Pitch is a Python library. Use subprocess approach matching Demucs:

```cpp
struct PitchExtractionResult {
    struct NoteEvent {
        double startSec;
        double endSec;
        int    midiPitch;
        float  confidence;
    };
    std::vector<NoteEvent> notes;
};

class BasicPitchRunner {
    void run(const String& audioPath,
             std::function<void(PitchExtractionResult)> onDone) {
        // Python script wrapper:
        // python -m basic_pitch --output-json /tmp/out.json input.wav
        juce::ChildProcess proc;
        juce::StringArray args {
            "python", "-m", "basic_pitch",
            "--save-midi", "--output-directory", tempDir,
            audioPath
        };
        // Parse output MIDI or JSON for note events
        // Basic pitch outputs a MIDI file; parse it with JUCE's MidiFile
        proc.start(args);
        waitForCompletion(proc);
        auto result = parseMidiOutput(tempDir + "/output.mid");
        onDone(result);
    }
};
```

### Whisper Integration

```cpp
struct TranscriptionResult {
    struct WordTimestamp {
        String word;
        double startSec;
        double endSec;
    };
    std::vector<WordTimestamp> words;
    String language;
};

class WhisperRunner {
    // Model options: tiny (75MB), base (145MB), small (465MB)
    // For singing: "small" recommended (better accuracy on melodic speech)
    // Use whisper.cpp (C++ port of OpenAI Whisper, MIT) to avoid Python subprocess
    // whisper.cpp: https://github.com/ggerganov/whisper.cpp
    // Provides: C API, runs on CPU+GPU, no Python required

    whisper_context* ctx;

    void init(WhisperModelSize size) {
        String modelPath = getWhisperModelPath(size);
        ctx = whisper_init_from_file(modelPath.toRawUTF8());
    }

    TranscriptionResult transcribe(const String& audioPath,
                                   const String& languageCode) {
        // Load audio as 16kHz mono float array (whisper.cpp requirement)
        auto samples = loadAudioAs16kMono(audioPath);

        whisper_full_params params = whisper_full_default_params(
            WHISPER_SAMPLING_GREEDY);
        params.language    = languageCode.toRawUTF8();
        params.word_thold  = 0.0f;   // Include all words regardless of confidence
        params.token_timestamps = true;

        whisper_full(ctx, params, samples.data(), (int)samples.size());

        TranscriptionResult result;
        int nSegments = whisper_full_n_segments(ctx);
        for (int s = 0; s < nSegments; ++s) {
            int nTokens = whisper_full_n_tokens(ctx, s);
            for (int t = 0; t < nTokens; ++t) {
                auto data = whisper_full_get_token_data(ctx, s, t);
                if (data.p < 0.3f) continue;  // Skip low-confidence tokens
                String text = whisper_full_get_token_text(ctx, s, t);
                if (text.startsWith("[")) continue;  // Skip special tokens
                result.words.push_back({
                    text.trim(),
                    (double)data.t0 / 100.0,
                    (double)data.t1 / 100.0
                });
            }
        }
        return result;
    }
};
```

**Important whisper.cpp build note:** This requires GGML as a dependency and has per-platform build considerations for GPU acceleration. Factor ~2 weeks for build system integration alone.

### Note-Word Alignment

```cpp
MidiClipData alignLyricsToNotes(
    const PitchExtractionResult& pitchResult,
    const TranscriptionResult& transcription,
    double bpm)
{
    MidiClipData clip;

    // Convert pitch events to beats
    auto secondsToBeats = [bpm](double sec) {
        return sec * bpm / 60.0;
    };

    for (const auto& note : pitchResult.notes) {
        Note n;
        n.id            = generateID();
        n.pitch         = note.midiPitch;
        n.startBeat     = secondsToBeats(note.startSec);
        n.durationBeats = secondsToBeats(note.endSec) - n.startBeat;
        // Leave lyric empty for now — will be filled by alignment
        clip.notes.push_back(n);
    }

    // Greedy alignment: for each word, find the nearest note by onset time
    // This is intentionally simple for v1.0; DTW can replace it in v1.1
    for (const auto& word : transcription.words) {
        double wordBeat = secondsToBeats(word.startSec);
        Note* nearest = nullptr;
        double minDist = 999999.0;
        for (auto& note : clip.notes) {
            double dist = std::abs(note.startBeat - wordBeat);
            if (dist < minDist) {
                minDist = dist;
                nearest = &note;
            }
        }
        if (nearest && nearest->lyric.isEmpty()) {
            nearest->lyric = word.word;
        }
    }

    // Fill remaining empty notes with "-" (melismatic)
    for (size_t i = 1; i < clip.notes.size(); ++i) {
        if (clip.notes[i].lyric.isEmpty()) {
            clip.notes[i].lyric = "-";
        }
    }

    return clip;
}
```

### UI

```cpp
// Trigger points (mirroring ACE Studio):
// 1. Drag audio clip onto a MIDI/Vocal track header
// 2. Button in Audio Editor toolbar
// 3. Right-click audio clip → AI Tools → Vocal to MIDI

class VocalToMIDIDialog : public juce::Component {
    juce::ComboBox  languageSelector;   // EN | ES | ZH | JA | Note Only
    juce::ToggleButton useOriginalPitch; // Apply extracted pitch as user pitch curve
    juce::TextButton   convertBtn { "Convert" };

    void convertClicked() {
        auto job = VocalToMIDIJob {
            .audioPath      = selectedAudioPath,
            .language       = languageSelector.getText(),
            .useOriginalPitch = useOriginalPitch.getToggleState(),
        };
        promptManager.submitVocalToMIDI(job, [this](MidiClipData result) {
            juce::MessageManager::callAsync([this, result] {
                createMIDIClipFromResult(result);
                dismiss();
            });
        });
    }
};
```

### "Note Only" Mode

For languages not in {EN, ES, ZH, JA}:

```cpp
if (job.language == "note_only") {
    // Skip Whisper entirely; only run Basic Pitch
    // All note lyrics left empty (or set to "-")
    auto pitchResult = basicPitch.run(job.audioPath);
    auto clipData = pitchToMidiClip(pitchResult, project.getBpm());
    return clipData;
}
```

**Effort:** 6–8 weeks. Breakdown: Basic Pitch subprocess (1 week), whisper.cpp integration + build (2 weeks), alignment algorithm (1 week), UI + job management (1 week), testing on real audio (2 weeks).

---

## 13. Add a Layer — Context-Aware Generation

### What it Does

User selects a region on the Canvas. A new stem is generated by ACE-Step, conditioned on the audio that already exists in that region.

### Requirements

ACE-Step must support audio conditioning in its API. The existing architecture uses ACE-Step's `lego` task mode for region generation. This extends it to pass existing audio as context.

### Job Extension

```cpp
struct GenerationRequest {
    // ... existing fields from PromptManager ...
    String          prompt;
    double          startBeat;
    double          durationBeats;
    double          bpm;
    String          timeSig;

    // NEW for Add a Layer:
    struct AudioContext {
        String  mixdownPath;      // Rendered mix of existing tracks in region
        std::vector<String> stemPaths; // Optional per-stem audio files
    };
    std::optional<AudioContext> audioContext;
    String  taskMode;     // "text2music" | "lego" | "continue" | "edit"
};
```

### Preparing the Context Mixdown

```cpp
void ProjectController::submitAddALayerJob(
    double startBeat, double endBeat, const String& prompt)
{
    // Step 1: Render existing tracks to audio for the selected region
    String mixPath = renderRegionToAudio(startBeat, endBeat);

    // Step 2: Submit generation job with audio context
    GenerationRequest req;
    req.prompt         = prompt;
    req.startBeat      = startBeat;
    req.durationBeats  = endBeat - startBeat;
    req.bpm            = project.getTempoAt(startBeat);
    req.timeSig        = project.getTimeSigAt(startBeat);
    req.taskMode       = "lego";
    req.audioContext   = { mixPath, {} };

    auto jobId = promptManager.submitJob(req);

    // Step 3: Create placeholder clip at selection
    GeneratedClip placeholder;
    placeholder.startBeat     = startBeat;
    placeholder.durationBeats = endBeat - startBeat;
    placeholder.isGenerating  = true;
    placeholder.jobId         = jobId;
    TrackID newTrack = createAudioTrack("Generated Layer");
    addClipToTrack(newTrack, placeholder);
}

String ProjectController::renderRegionToAudio(double startBeat, double endBeat) {
    // Offline render: use OfflineRenderer from v3.2 architecture
    // Configure renderer to process only the range [startBeat, endBeat]
    // Output to temp file; return path
    String outPath = project.audioDir + "/" + generateID() + "_context.wav";
    OfflineRenderJob job;
    job.startBeat   = startBeat;
    job.endBeat     = endBeat;
    job.outputPath  = outPath;
    job.includeAllTracks = true;
    offlineRenderer.render(job);
    return outPath;
}
```

### UI — Selection Mode

```cpp
// New canvas tool: "Add a Layer" selection
// User activates it from toolbar (or keyboard shortcut)
// Then drag on Canvas → creates selection rectangle

class AddLayerSelectionTool {
    void onDragEnd(double startBeat, double endBeat) {
        // Show a small popup near the selection:
        // [Prompt field] [stems dropdown: vocals/drums/bass/other/custom]
        // [Generate button]
        AddLayerPromptPopup popup;
        popup.onSubmit = [this, startBeat, endBeat](String prompt) {
            projectController.submitAddALayerJob(startBeat, endBeat, prompt);
        };
        popup.show(selectionBounds);
    }
};
```

**Effort:** 2–3 weeks (mostly OfflineRenderer integration + GenerationRequest extension + popup UI). The hard part is that OfflineRenderer must be robust enough to render a clean region mix without artifacts.

---

## 14. Chord Track

### What it Does

A global track (above the main track rows) that holds chord symbols along the timeline. During playback, it triggers a simple piano sample to play the chord. It does NOT re-voice MIDI clips (matching ACE Studio's behavior). Future enhancement: chord→MIDI re-voicing could be added in v1.2.

### Data Model

```cpp
struct ChordEvent {
    double          startBeat;
    double          durationBeats;
    ChordSymbol     chord;       // Root + quality (e.g., Cmaj7, Dmin, Gsus4)
};

struct ChordTrack {
    std::vector<ChordEvent> events;
    bool                    enabled;

    const ChordEvent* getChordAtBeat(double beat) const {
        for (const auto& e : events) {
            if (beat >= e.startBeat &&
                beat < e.startBeat + e.durationBeats)
                return &e;
        }
        return nullptr;
    }
};
```

### Chord Symbol

```cpp
struct ChordSymbol {
    int     root;        // 0=C, 1=C#, 2=D ... 11=B
    enum class Quality {
        Major, Minor, Dominant7, Major7, Minor7,
        Sus2, Sus4, Dim, Aug, HalfDim7, Dim7
    };
    Quality quality;
    int     bass;        // Bass note (for slash chords); -1 = same as root

    // Returns MIDI note numbers for 3 or 4 note voicing, octave 4
    std::vector<int> getVoicing() const {
        static const std::map<Quality, std::vector<int>> intervals = {
            { Quality::Major,       {0, 4, 7}    },
            { Quality::Minor,       {0, 3, 7}    },
            { Quality::Dominant7,   {0, 4, 7, 10}},
            { Quality::Major7,      {0, 4, 7, 11}},
            { Quality::Minor7,      {0, 3, 7, 10}},
            { Quality::Sus2,        {0, 2, 7}    },
            { Quality::Sus4,        {0, 5, 7}    },
            { Quality::Dim,         {0, 3, 6}    },
            { Quality::Aug,         {0, 4, 8}    },
            { Quality::HalfDim7,    {0, 3, 6, 10}},
            { Quality::Dim7,        {0, 3, 6, 9} },
        };
        std::vector<int> notes;
        int baseNote = 60 + root;  // Middle C + root
        for (int interval : intervals.at(quality)) {
            notes.push_back(baseNote + interval);
        }
        return notes;
    }

    String toString() const {
        static const char* roots[] = {"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
        static const std::map<Quality, String> qualNames = {
            {Quality::Major, ""}, {Quality::Minor, "m"}, {Quality::Dominant7, "7"},
            {Quality::Major7, "maj7"}, {Quality::Minor7, "m7"},
            {Quality::Sus2, "sus2"}, {Quality::Sus4, "sus4"},
            {Quality::Dim, "dim"}, {Quality::Aug, "aug"},
        };
        return roots[root] + qualNames.at(quality);
    }
};
```

### Chord Track Component

```cpp
class ChordTrackComponent : public juce::Component {
    ChordTrack& chordTrack;

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff1a2a1a));
        for (const auto& event : chordTrack.events) {
            float x1 = beatToScreenX(event.startBeat);
            float x2 = beatToScreenX(event.startBeat + event.durationBeats);
            // Draw chord block
            g.setColour(juce::Colour(0xff2a4a2a));
            g.fillRect(x1, 2.f, x2-x1, getHeight()-4.f);
            g.setColour(juce::Colours::lightgreen.withAlpha(0.7f));
            g.drawRect(x1, 2.f, x2-x1, getHeight()-4.f, 1.0f);
            // Chord name
            if (x2 - x1 > 20.0f) {
                g.setColour(juce::Colours::white);
                g.setFont(11.0f);
                g.drawText(event.chord.toString(),
                           (int)x1 + 4, 0, (int)(x2-x1)-8, getHeight(),
                           juce::Justification::centredLeft, true);
            }
        }
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override {
        // Double-click empty area → add chord
        double beat = screenXToBeat(e.x);
        showChordPicker(beat);
    }

    void mouseDown(const juce::MouseEvent& e) override {
        // Click chord block → select; right-click → context menu
        ChordEvent* hit = hitTestChord(e.x);
        if (hit && e.mods.isRightButtonDown()) {
            showChordContextMenu(*hit);
        }
    }
};
```

### Chord Picker

```cpp
class ChordPickerComponent : public juce::Component {
    // Root selector: 12 buttons (C, C#, D, ...)
    // Quality selector: dropdown
    // Preview button: plays the chord through piano sampler
    // OK / Cancel

    void rootButtonClicked(int root) {
        pendingChord.root = root;
        updatePreview();
    }
    void qualitySelected(ChordSymbol::Quality q) {
        pendingChord.quality = q;
        updatePreview();
    }
    void playPreview() {
        // Trigger internal piano sampler with chord voicing
        for (int midiNote : pendingChord.getVoicing()) {
            pianoSampler.noteOn(midiNote, 80);
        }
    }
};
```

### Piano Playback During Chord Track Playback

```cpp
class ChordTrackAudioSource : public juce::AudioSource {
    ChordTrack& chordTrack;
    juce::Synthesiser pianoSynth;  // Loaded with built-in piano sample set
    double sampleRate = 44100.0;

    void prepareToPlay(int blockSize, double sr) override {
        sampleRate = sr;
        pianoSynth.setCurrentPlaybackSampleRate(sr);
    }

    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override {
        // Get current playback position
        double currentBeat = transport.getPositionBeats();
        const ChordEvent* chord = chordTrack.getChordAtBeat(currentBeat);

        // Detect chord change (compare to lastChord)
        if (chord != lastChord) {
            // All notes off for previous chord
            if (lastChord) {
                for (int note : lastChord->chord.getVoicing()) {
                    pianoSynth.noteOff(1, note, 0.8f, false);
                }
            }
            // Notes on for new chord
            if (chord) {
                for (int note : chord->chord.getVoicing()) {
                    pianoSynth.noteOn(1, note, 0.8f);
                }
            }
            lastChord = chord;
        }

        pianoSynth.renderNextBlock(*info.buffer, info.startSample, info.numSamples);
    }
};
```

**Effort:** 2–3 weeks.

---

## 15. Tempo & Time Signature Change Tracks

### Data Model

Already in v3.2 architecture (`TempoMap`, `TimeSignatureMap`). This section covers the UI tracks.

```cpp
struct TempoEvent {
    double  startBeat;
    double  bpm;
    enum class CurveType { Step, Linear } curve;
};

struct TimeSigEvent {
    double  startBeat;
    int     numerator;
    int     denominator;   // Must be power of 2
};

struct TempoMap {
    std::vector<TempoEvent> events;     // Sorted by startBeat
    double bpmAt(double beat) const;
    double beatToSeconds(double beat) const;
    double secondsToBeat(double seconds) const;
};

struct TimeSigMap {
    std::vector<TimeSigEvent> events;
    TimeSigEvent sigAt(double beat) const;
    int beatsPerMeasure(double beat) const;
};
```

### Tempo Track Component

```cpp
class TempoTrackComponent : public juce::Component {
    TempoMap& tempoMap;

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff1a1a2a));
        for (size_t i = 0; i < tempoMap.events.size(); ++i) {
            const auto& e = tempoMap.events[i];
            float x = beatToScreenX(e.startBeat);
            // Draw vertical line at event start
            g.setColour(juce::Colours::cyan.withAlpha(0.7f));
            g.drawVerticalLine((int)x, 0, getHeight());
            // Draw BPM label
            g.setColour(juce::Colours::white);
            g.setFont(10.0f);
            g.drawText(juce::String(e.bpm, 1), (int)x + 3, 2, 40, 14,
                       juce::Justification::left);
        }
        // Draw connecting lines between events (showing tempo curve)
        paintTempoCurve(g);
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override {
        double beat = screenXToBeat(e.x);
        double currentBpm = tempoMap.bpmAt(beat);
        showBpmEditor(beat, currentBpm);
    }

    void showBpmEditor(double beat, double initialBpm) {
        auto* editor = new juce::AlertWindow("Set Tempo", "", juce::MessageBoxIconType::NoIcon);
        editor->addTextEditor("bpm", juce::String(initialBpm, 1), "BPM:");
        editor->addButton("OK", 1);
        editor->addButton("Cancel", 0);
        editor->enterModalState(true, juce::ModalCallbackFunction::create(
            [this, beat](int result, juce::AlertWindow* w) {
                if (result == 1) {
                    double bpm = w->getTextEditorContents("bpm").getDoubleValue();
                    bpm = juce::jlimit(1.0, 360.0, bpm);
                    undoManager.perform(new AddTempoEventAction(beat, bpm));
                }
            }), true);
    }
};
```

### Effect on MIDI Clips

When a tempo event is added/changed, existing MIDI clips must follow:

```cpp
void ProjectController::onTempoEventAdded(const TempoEvent& event) {
    // MIDI clips are stored in beats → they automatically follow tempo map.
    // No action needed: beat-based positions are tempo-map-independent.
    // Audio clips: DO NOT time-stretch (matching ACE Studio behavior).
    // Audio clips retain their original duration in samples;
    // they will drift out of sync if tempo changes significantly.
    // For v1.0: warn user when a tempo change may affect audio alignment.
    bool hasAudioClipsAfterEvent = project.hasAudioClipsAfterBeat(event.startBeat);
    if (hasAudioClipsAfterEvent) {
        showWarning("Tempo change may cause audio clips to fall out of sync. "
                    "Audio time-stretching is not yet supported.");
    }
}
```

**Effort:** 1–2 weeks (UI track components; data model already exists in v3.2).

---

## 16. Voice / Instrument Library Panel

The panel that shows available AI voices or instruments. Since DAW AI doesn't ship with ACE Studio voices, this panel serves as: (1) a browser for user-uploaded custom models, (2) a connection point for future model integration, and (3) a placeholder that works with whatever ACE-Step provides.

### Panel Structure

```cpp
class SourceLibraryPanel : public juce::Component {
    enum class Tab { Voices, Instruments, Samples, Templates };
    Tab     activeTab;
    juce::TabbedComponent tabBar;

    VoiceBrowserComponent    voiceBrowser;
    InstrumentBrowserComponent instrumentBrowser;
    SampleBrowserComponent   sampleBrowser;
    TemplateBrowserComponent templateBrowser;

    // Keyboard shortcut: Shift+S to toggle
    void setVisible(bool vis) override {
        juce::Component::setVisible(vis);
        if (vis) grabKeyboardFocus();
    }
};
```

### VoiceBrowserComponent

```cpp
class VoiceBrowserComponent : public juce::Component {
    std::vector<VoiceModel>  models;     // Loaded from local model directory
    juce::TextEditor          searchBox;
    juce::ListBox             modelList;

    void loadModels() {
        // Scan local model directory for voice model manifests
        // Each model: a directory with manifest.json and weights
        // manifest.json: { "id", "name", "languages", "thumbnailPath", "modelPath" }
        models.clear();
        auto modelDir = juce::File::getSpecialLocation(
            juce::File::userApplicationDataDirectory)
            .getChildFile("DAWAI/Models/Voices");
        for (auto& dir : modelDir.findChildFiles(juce::File::findDirectories, false)) {
            auto manifest = dir.getChildFile("manifest.json");
            if (manifest.existsAsFile()) {
                auto model = VoiceModel::fromManifest(manifest);
                models.push_back(model);
            }
        }
        modelList.updateContent();
    }

    // Drag model → Canvas creates a Vocal Track
    // OR: Drag model → existing track header replaces voice
    void mouseDrag(const juce::MouseEvent& e) override {
        int idx = modelList.getRowContainingPosition(e.x, e.y);
        if (idx < 0) return;
        auto& model = models[idx];
        auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this);
        juce::DynamicObject::Ptr data = new juce::DynamicObject();
        data->setProperty("type",    "voice_model");
        data->setProperty("modelId", model.id);
        container->startDragging(juce::var(data.get()),
                                 this, juce::ScaledImage(), true);
    }
};
```

### Drag-and-Drop Handling

```cpp
// In Canvas (accepts voice/instrument drops onto empty area → create track)
bool CanvasComponent::isInterestedInDragSource(
    const juce::DragAndDropTarget::SourceDetails& details) override
{
    auto type = details.description.getProperty("type", "");
    return type == "voice_model" || type == "instrument_model" ||
           type == "audio_file";
}

void CanvasComponent::itemDropped(
    const juce::DragAndDropTarget::SourceDetails& details) override
{
    auto type = details.description.getProperty("type", "").toString();
    double dropBeat = screenXToBeat(details.localPosition.x);
    int    trackIdx = screenYToTrackIndex(details.localPosition.y);

    if (type == "voice_model") {
        String modelId = details.description.getProperty("modelId", "").toString();
        TrackID tid = findOrCreateEmptyMIDITrack(trackIdx);
        trackController.loadVoiceSource(tid, voiceLibrary.getModel(modelId));
    }
}

// In TrackHeaderComponent (accepts drops onto track header → replace source)
void TrackHeaderComponent::itemDropped(
    const juce::DragAndDropTarget::SourceDetails& details) override
{
    auto type = details.description.getProperty("type", "").toString();
    if (type == "voice_model") {
        String modelId = details.description.getProperty("modelId", "").toString();
        trackController.loadVoiceSource(track.id, voiceLibrary.getModel(modelId));
    }
    else if (type == "instrument_model") {
        String modelId = details.description.getProperty("modelId", "").toString();
        trackController.loadInstrumentSource(track.id,
                                              instrumentLibrary.getModel(modelId));
    }
}
```

**Effort:** 2–3 weeks.

---

## 17. Vibrato Draw Tool

### Data Model

```cpp
struct VibratoParams {
    double  startBeatOffset;      // Within the note
    double  lengthBeats;
    float   amplitude;            // Semitones (0..2)
    float   rate;                 // Hz (typical: 4–8)
    float   phase;                // Radians (controls curve start shape)
    bool    isFixed;              // Locked from AI regeneration
};

// Vibrato is rendered as a sinusoidal deviation on the user pitch curve
// when assembling the pitch data sent to the render engine
```

### Vibrato Tool Interaction (Drag Right-to-Left)

ACE Studio's vibrato tool: drag from right to left to create vibrato. Before releasing:
- Horizontal drag → adjusts length
- Vertical drag → adjusts amplitude

```cpp
class VibratoTool {
    enum class Phase { Idle, Dragging, Adjusting };
    Phase    phase = Phase::Idle;
    NoteID   targetNote;
    float    startX, startY;
    float    dragX,  dragY;
    VibratoParams pending;

    void mouseDown(const juce::MouseEvent& e) {
        // Must click on an existing note
        Note* note = pianoRoll.hitTestNote(e.position);
        if (!note) return;
        targetNote = note->id;
        startX = e.x;
        startY = e.y;
        phase  = Phase::Dragging;
        pending = VibratoParams();
    }

    void mouseDrag(const juce::MouseEvent& e) {
        if (phase != Phase::Dragging) return;
        float dx = e.x - startX;
        float dy = e.y - startY;

        // Drag must be right-to-left (dx < 0)
        // Horizontal distance → length
        // Vertical distance → amplitude
        pending.lengthBeats = pianoRoll.screenDXToBeats(-dx);
        pending.amplitude   = juce::jlimit(0.0f, 2.0f, -dy * 0.02f);
        pending.startBeatOffset = pianoRoll.screenXToBeat(startX)
                                - pianoRoll.getNoteStartBeat(targetNote);
        pending.rate = 5.5f;  // Default rate; adjustable after creation

        // Live preview: draw vibrato curve on note while dragging
        pianoRoll.setVibratoPreview(targetNote, pending);
        pianoRoll.repaint();
    }

    void mouseUp(const juce::MouseEvent& e) {
        if (phase != Phase::Dragging) return;
        if (pending.lengthBeats > 0.001) {
            undoManager.perform(new AddVibratoAction(targetNote, pending));
        }
        pianoRoll.clearVibratoPreview();
        phase = Phase::Idle;
    }
};
```

### Vibrato Handles (Post-Creation)

After vibrato is created on a note, two handles appear:

```cpp
void PianoRollComponent::paintVibratoHandles(juce::Graphics& g, const Note& note) {
    if (!note.vibrato) return;
    const VibratoParams& v = *note.vibrato;

    float startX = beatToScreenX(note.startBeat + v.startBeatOffset);
    float noteY  = pitchToScreenY(note.pitch);

    // Amplitude handle: square at top-left, drag vertically
    juce::Rectangle<float> ampHandle {startX - 4, noteY - v.amplitude * pixelsPerSemitone - 4, 8, 8};
    g.setColour(juce::Colours::yellow);
    g.fillRect(ampHandle);

    // Phase handle: circle at bottom-left, drag horizontally
    float phaseX = startX + v.phase * 5.0f;  // visual offset
    g.setColour(juce::Colours::cyan);
    g.fillEllipse(phaseX - 4, noteY + 2, 8, 8);
}

// Dragging amplitude handle
void vibratoHandleAmplitudeDrag(NoteID noteId, float deltaY) {
    Note* note = clipData.getNoteById(noteId);
    if (!note || !note->vibrato) return;
    float newAmp = note->vibrato->amplitude - deltaY / pixelsPerSemitone;
    newAmp = juce::jlimit(0.0f, 2.0f, newAmp);
    undoManager.perform(new SetVibratoAmplitudeAction(noteId, newAmp));
}
```

### Vibrato → Pitch Curve Conversion (for Rendering)

Before sending to ACE-Step, vibrato params are expanded into the user pitch curve:

```cpp
PitchCurve expandVibratoToPitchCurve(const VibratoParams& v,
                                      double startBeat, double durationBeats,
                                      double sampleIntervalBeats)
{
    PitchCurve curve;
    double end = startBeat + v.startBeatOffset + v.lengthBeats;
    end = std::min(end, startBeat + durationBeats);

    for (double t = startBeat + v.startBeatOffset; t < end;
         t += sampleIntervalBeats)
    {
        double elapsed = t - (startBeat + v.startBeatOffset);
        float phase = (float)(elapsed * v.rate * 2.0 * M_PI) + v.phase;
        float dev   = v.amplitude * std::sin(phase);
        curve.points.push_back({t - startBeat, dev, false});
    }
    return curve;
}
```

**Effort:** 2 weeks.

---

## 18. Keyboard Shortcuts (Complete Map)

All shortcuts from ACE Studio's docs, implemented in DAW AI. These map exactly to the documented ACE Studio shortcut set plus DAW AI-specific additions.

```cpp
class KeyboardShortcutManager {
public:
    void registerAll(juce::ApplicationCommandManager& commandManager) {
        using K = juce::KeyPress;
        using M = juce::ModifierKeys;

        // --- General ---
        reg(CommandIDs::Copy,        K('c', M::ctrlModifier, 0));
        reg(CommandIDs::Paste,       K('v', M::ctrlModifier, 0));
        reg(CommandIDs::Cut,         K('x', M::ctrlModifier, 0));
        reg(CommandIDs::Duplicate,   K('d', M::ctrlModifier, 0));
        reg(CommandIDs::Undo,        K('z', M::ctrlModifier, 0));
        reg(CommandIDs::Redo,        K('z', M::ctrlModifier | M::shiftModifier, 0));
        reg(CommandIDs::Delete,      K::backspaceKey);
        reg(CommandIDs::Delete,      K::deleteKey);  // macOS

        // --- Window and Views ---
        reg(CommandIDs::ToggleLibrary,    K('s', M::shiftModifier, 0));
        reg(CommandIDs::ToggleClipEditor, K(K::tabKey, M::shiftModifier, 0));
        reg(CommandIDs::ToggleMixer,      K('m', 0, 0));

        // --- Transport ---
        reg(CommandIDs::PlayStop,     K::spaceKey);
        reg(CommandIDs::ContinuePlay, K(K::spaceKey, M::shiftModifier, 0));
        reg(CommandIDs::ReturnToZero, K::returnKey);
        reg(CommandIDs::ExportAudio,  K('r', M::ctrlModifier | M::shiftModifier, 0));
        reg(CommandIDs::ExportMIDI,   K('e', M::ctrlModifier | M::shiftModifier, 0));
        reg(CommandIDs::ToggleRecord, K('r', 0, 0));
        reg(CommandIDs::ToggleLoop,   K('l', M::ctrlModifier, 0));

        // --- Zoom ---
        // Ctrl+MouseWheel for H zoom; Ctrl+Shift+MouseWheel for V zoom
        // These are handled in mouseWheelMove(), not via command manager

        // --- Clip Editing ---
        reg(CommandIDs::SplitClip,     K('e', M::ctrlModifier, 0));
        reg(CommandIDs::ConsolidateClips, K('j', M::ctrlModifier, 0));
        reg(CommandIDs::DeactivateClips,  K('0', 0, 0));

        // --- Piano Roll Tools ---
        reg(CommandIDs::PRToolMove,       K('v', 0, 0));
        reg(CommandIDs::PRToolBrush,      K('b', 0, 0));
        reg(CommandIDs::PRToolSlice,      K('x', 0, 0));
        reg(CommandIDs::PRToolPitchBrush, K('1', 0, 0));
        reg(CommandIDs::PRToolFixedBrush, K('2', 0, 0));
        reg(CommandIDs::PRToolPitchEraser,K('3', 0, 0));
        reg(CommandIDs::PRToolVibrato,    K('4', 0, 0));
        reg(CommandIDs::PRToolModulation, K('5', 0, 0));

        // Piano roll navigation (handled in keyPressed() of PianoRollComponent):
        // ←↑→↓ = move note
        // Shift+↑↓ = octave
        // Shift+←→ = duration

        reg(CommandIDs::OpenLyricsPanel, K('e', M::ctrlModifier, 0));
        reg(CommandIDs::QuantizeNotes,   K('u', M::ctrlModifier, 0));

        // --- Virtual MIDI Keyboard ---
        reg(CommandIDs::ToggleVirtualKeyboard, K('/', 0, 0));

        // --- DAW AI Specific ---
        reg(CommandIDs::GenerateSelection, K('g', M::ctrlModifier, 0));
        reg(CommandIDs::CancelGeneration,  K(K::escapeKey, 0, 0));
        reg(CommandIDs::AddLayer,          K('l', M::ctrlModifier | M::shiftModifier, 0));
    }

    // Note: Ctrl on Windows/Linux = Cmd on macOS
    // JUCE handles this automatically if you register with ctrlModifier;
    // it maps to Cmd on macOS. No platform-specific handling needed for
    // the common cases above.
};
```

### Context-Sensitive Shortcut Dispatch

Some shortcuts have different effects depending on which component has focus:

```cpp
// Ctrl+E: Split clip (when Canvas focused) vs Open Lyrics Panel (when Piano Roll focused)
// This is handled by checking which component has keyboard focus when the command fires

class ApplicationCommandTarget : public juce::ApplicationCommandTarget {
    void getCommandInfo(juce::CommandID id, juce::ApplicationCommandInfo& info) override {
        switch(id) {
            case CommandIDs::SplitClip:
                // Active only when canvas has focus and clips are selected
                info.setActive(canvas.hasFocus() && canvas.hasSelectedClips());
                break;
            case CommandIDs::OpenLyricsPanel:
                // Active only when piano roll has focus and notes are selected
                info.setActive(pianoRoll.hasFocus() && pianoRoll.hasSelectedNotes());
                break;
        }
    }

    void perform(const juce::ApplicationCommandTarget::InvocationInfo& info) override {
        switch(info.commandID) {
            case CommandIDs::SplitClip:
                canvas.splitSelectedClips(); break;
            case CommandIDs::OpenLyricsPanel:
                pianoRoll.openLyricsPanel(); break;
            // ...
        }
    }
};
```

**Effort:** 1 week to wire up and test all shortcuts.

---

## Summary: Realistic Timeline

Organized by dependency order. Each item assumes one focused developer.

| # | Feature | Effort | Notes |
|---|---|---|---|
| 1 | Canvas / Arrangement View | 6–8 weeks | Foundation — must be first |
| 2 | Track Headers | 2–3 weeks | Depends on Canvas |
| 3 | Track Types & State Machine | 1 week | Depends on Track Headers |
| 4 | Piano Roll — Note Editing | 8–10 weeks | Large subproject |
| 5 | Piano Roll — Lyric System | 3–4 weeks | Depends on Piano Roll |
| 6 | Piano Roll — Pitch Curves | 3–4 weeks | Depends on Piano Roll |
| 7 | Piano Roll — Vocal Parameter Lanes | 2–3 weeks | Depends on Piano Roll |
| 8 | Audio Editor | 2 weeks | Depends on WaveformRenderer (existing) |
| 9 | Mixer Panel | 3–4 weeks | Partially parallelizable with Piano Roll |
| 10 | Built-in FX Rack (EQ/Comp/Reverb) | 4–5 weeks | Depends on Mixer |
| 11 | Stem Splitter (Demucs) | 3 weeks | Independent; needs build toolchain |
| 12 | Vocal → MIDI (Basic Pitch + Whisper) | 6–8 weeks | Mostly integration + build |
| 13 | Add a Layer | 2–3 weeks | Depends on OfflineRenderer |
| 14 | Chord Track | 2–3 weeks | Depends on Canvas |
| 15 | Tempo & Time Sig Tracks | 1–2 weeks | Data model already exists |
| 16 | Library Panel | 2–3 weeks | Depends on Track Types |
| 17 | Vibrato Draw Tool | 2 weeks | Depends on Pitch Curves |
| 18 | Keyboard Shortcuts | 1 week | Final integration |
| **TOTAL** | | **~55–77 developer-weeks** | **~14–19 months, 1 dev** |

With a team of 3, many items parallelize:
- Dev 1: Canvas → Piano Roll → Lyric System → Pitch Curves
- Dev 2: Mixer → FX Rack → Audio Editor → Library Panel
- Dev 3: Stem Splitter → Vocal→MIDI → Add a Layer → Chord/Tempo Tracks

**Team of 3: ~7–9 months to complete all of the above.**

This is the ACE Studio-replicable feature set only. It does not include the deeper DAW AI architecture components already planned (plugin hosting, modulation system, clip launcher, routing graph). Those are on top of this.

---

## Implementation Progress (Feb 27, 2026)

### Completed

| Feature | Status | Notes |
|---------|--------|-------|
| Piano Roll - Note Editing | ✅ Done | Move, Brush, Slice, PitchBrush tools implemented |
| Piano Roll - Toolbar | ✅ Done | Tool buttons, grid snap dropdown |
| Piano Roll - Pitch Curves | ✅ Done | AI/User curve rendering, Vibrato params |
| Piano Roll - Lyrics | ✅ Done | LyricsInputPanel, LyricEditor, bulk editor |
| Built-in FX Rack | ✅ Done | EQ (4-band), Compressor, Reverb DSP classes |
| Voice/Instrument Library | ✅ Done | VoiceLibraryPanel.h, InstrumentLibraryPanel.h |
| FX Panel | ✅ Done | FXPanel.h with effect chain management |
| Global Tracks | ✅ Done | GlobalTracksPanel.h with Tempo/Time Sig/Chord |
| Chord Track | ✅ Done | ChordTrack.h with chord picker, voicing |
| Vocal Parameter Lanes | ✅ Done | VocalParameterLanes.h infrastructure |
| Keyboard Shortcuts | ✅ Done | M, Shift+S, Shift+Tab added |
| Audio Editor | ✅ Done | AudioClipEditor.h with Gain, Stem Split, Tempo, Vocal→MIDI |
| Mixer Panel | ✅ Done | MixerConsole.h with MasterStrip, volume/pan/mute/solo |
| Add a Layer | ✅ Done | AddLayerHandler.h with selection, context mixdown |
| Stem Splitter | ✅ Done | Engine integration (Demucs) - StemSplitter.h + StemSplitter.cpp |
| Vocal to MIDI | ✅ Done | Engine integration (Basic Pitch + Whisper) - VocalToMIDI.h + VocalToMIDI.cpp |

### Files Created

- `src/ui/PianoRoll.h` - Enhanced with note editing tools, pitch curves, vibrato
- `src/engine/BuiltinFX.h` - EQ, Compressor, Reverb DSP implementations
- `src/ui/VoiceLibraryPanel.h` - Voice browser
- `src/ui/InstrumentLibraryPanel.h` - Instrument browser
- `src/ui/FXPanel.h` - Effects chain panel
- `src/ui/GlobalTracksPanel.h` - Global tracks panel
- `src/ui/LyricEditor.h` - Lyrics input, bulk editor, per-note editor
- `src/ui/VocalParameterLanes.h` - Parameter lane infrastructure
- `src/project/ChordTrack.h` - Chord track data model and UI
- `src/ui/AudioClipEditor.h` - Audio Editor with Gain, Stem Split, Tempo, Vocal→MIDI
- `src/ui/MixerConsole.h` - Mixer with MasterStrip, volume/pan/mute/solo/meter
- `src/ui/AddLayerHandler.h` - Add a Layer with selection, context mixdown
- `src/engine/StemSplitter.h` - Demucs integration header
- `src/engine/StemSplitter.cpp` - Demucs subprocess integration, model download
- `src/engine/VocalToMIDI.h` - Basic Pitch + Whisper integration header
- `src/engine/VocalToMIDI.cpp` - Basic Pitch subprocess, MIDI parsing, Whisper integration
- `src/project/Clip.h` - Added gainDb property
- `src/app/DawLogger.h` - Logging framework
- `src/app/ThemeColors.h` - Color constants

### Build Status
✅ DAWAI.exe compiles successfully

### Windows 11 UI Styling (Feb 28, 2026)

Applied Windows 11 native styling to the DAW application:

| Component | Status | Notes |
|----------|--------|-------|
| Window Frame | ✅ | JUCE-drawn title bar with visible controls |
| Background Color | ✅ | Orange theme (0xFFFF8C00) |
| Buttons | ✅ | Increased width to 50px, ASCII text labels |
| Track Labels | ✅ | Aligned with timeline tracks |
| Fonts | ✅ | Increased title size to 28pt |

**Files Modified:**
- `src/MainWindow.h` - Window configuration, title bar settings
- `src/main.cpp` - Global LookAndFeel
- `src/app/Windows11LookAndFeel.h` - Custom Windows 11 styling
- `src/ui/DAWLayout.h` - Layout with orange theme, track alignment fixes
- `src/ui/GlobalTracksPanel.h` - Added setOpaque(true)

**Key Changes:**
1. Changed from native title bar to JUCE-drawn title bar (visible controls)
2. Applied orange background theme (0xFFFF8C00)
3. Changed button text from Unicode symbols to ASCII (Play, Stop, Rec, Loop, Metro)
4. Increased button widths to fit text (50px)
5. Fixed track label alignment - now aligns with timeline tracks (after 30px ruler)
6. Added setOpaque(true) to prevent transparency issues
7. Added explicit paint() method with solid fill color

### Python Dependencies Required

For full functionality, install:
```
pip install demucs basic-pitch whisper librosa
```

---

*Implementation Plan v1.0 — February 2026*  
*Covers: every ACE Studio-replicable feature confirmed in the Competitive Analysis v2*  
*Does not cover: SVS, AI instruments, voice cloning, voice changer — confirmed non-replicable*