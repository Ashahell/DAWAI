# DAW-AI UI Overhaul Plan: ACE Studio-Inspired Design

**Date**: February 27, 2026  
**Goal**: Transform DAW-AI's UI to match ACE Studio's clean, professional layout while preserving all DAW-AI features

---

## 1. Executive Summary

This plan outlines a comprehensive UI overhaul to transform DAW-AI into a modern, professional DAW that matches ACE Studio's aesthetic and workflow while retaining our unique features (plugin hosting, full routing matrix, ACE-Step integration, etc.).

**Key Principles:**
- Single-window layout with clearly defined zones
- Dark theme throughout
- Collapsible/expandable panels
- Side panels for libraries and effects
- Keyboard-driven workflow matching ACE Studio shortcuts

---

## 2. Target UI Layout (ACE Studio Style)

### 2.1 Overall Structure

```
┌─────────────────────────────────────────────────────────────────────────────┐
│  TITLE BAR & TRANSPORT  (fixed top)                                         │
│  [Menu] [Project Name] [Tempo] [Time Sig] [◀◀][▶][■][●][Loop][Metro][Mix] │
├─────────────────────────────────────────────────────────────────────────────┤
│  TOOLBAR  (optional, below title bar)                                        │
│  [Select][Draw][Slice][Zoom] | [Snap] | [AI Tools]                         │
├──────────────────────┬────────────────────────────────────────────────────────┤
│                      │                                                        │
│   GLOBAL TRACKS     │   TIMELINE / ARRANGEMENT CANVAS                       │
│   (collapsible)     │   - Time ruler (bars/beats)                          │
│   - Tempo Track     │   - Track headers (left column)                       │
│   - Time Sig Track  │   - Clip grid (scrollable)                            │
│   - Chord Track     │                                                        │
│                      │                                                        │
├──────────────────────┴────────────────────────────────────────────────────────┤
│  CLIP EDITOR / PIANO ROLL / AUDIO EDITOR (collapsible bottom)               │
│   - Toolbar                                                                 │
│   - Note grid / Waveform                                                    │
│   - Parameter lanes                                                         │
└─────────────────────────────────────────────────────────────────────────────┘

SIDE PANELS (toggle with shortcuts):
┌──────────────┐                     ┌──────────────┐
│   MIXER      │                     │  VOICE/INST  │
│   (left)     │                     │   LIBRARY    │
│   [M]        │                     │   [Shift+S]  │
└──────────────┘                     └──────────────┘

┌──────────────┐
│   FX PANEL   │
│   (right)    │
│   [F]        │
└──────────────┘
```

### 2.2 Zone Definitions

| Zone | Description | Collapsible |
|------|-------------|-------------|
| **Title Bar & Transport** | Menu, project name, tempo, time sig, transport controls | No (fixed) |
| **Toolbar** | Edit tools, snap, AI tools | Yes |
| **Global Tracks** | Tempo, Time Sig, Chord tracks | Yes |
| **Canvas** | Main arrangement area with track headers + clip grid | No |
| **Clip Editor** | Piano Roll or Audio Editor | Yes (bottom) |
| **Mixer Panel** | Channel strips with faders | Yes (left side) |
| **FX Panel** | Per-track effects chain | Yes (right side) |
| **Voice/Instrument Library** | AI voices, instruments | Yes (right side) |
| **Prompt Panel** | ACE-Step generation UI | Yes (right side) |

---

## 3. Current State Analysis

### 3.1 Existing Components

| Component | Location | Status |
|-----------|----------|--------|
| MainWindow | src/MainWindow.h | DocumentWindow with menu bar |
| DAWLayout | src/ui/DAWLayout.h | Main container, contains views |
| TimelineView | src/ui/TimelineView.h | Track arrangement view |
| SessionView | src/ui/SessionView.h | Clip launcher view |
| MixerConsole | src/ui/MixerConsole.h | Mixer panel |
| PianoRoll | src/ui/PianoRoll.h | MIDI editor |
| TrackHeader | src/ui/TrackHeader.h | Track header component |
| TransportControlsComponent | src/ui/DAWLayout.h | Transport bar |
| PromptPanel | src/ui/PromptPanel.h | AI generation panel |
| PluginBrowser | src/ui/PluginBrowser.h | VST plugin browser |
| ClipBrowser | src/ui/ClipBrowser.h | Audio file browser |

### 3.2 Components to CREATE

| Component | Purpose |
|-----------|---------|
| GlobalTracksPanel | Tempo, Time Sig, Chord tracks above canvas |
| VoiceLibraryPanel | ACE voices (ACE Studio style) |
| InstrumentLibraryPanel | ACE instruments |
| FXPanel | Side panel for track effects |
| ClipEditorContainer | Unified bottom panel for PianoRoll/AudioEditor |
| NewTrackHeader | ACE Studio style with hover reveal |

### 3.3 Components to MODIFY

| Component | Changes |
|-----------|---------|
| MainWindow | Add custom title bar area, reorganize panels |
| DAWLayout | Restructure to 4-zone layout |
| TimelineView | Add global tracks support, improve time ruler |
| MixerConsole | Make collapsible side panel |
| PianoRoll | Integrate into bottom clip editor |
| TrackHeader | ACE Studio style (hover for M/S/FX) |
| TransportControlsComponent | Add tempo/time sig controls, match ACE |

---

## 4. Implementation Phases

### Phase 1: Core Layout Restructure (Priority: Critical)

**Goal**: Establish the ACE Studio 4-zone layout

#### 1.1 MainWindow Redesign
- Replace standard menu bar with integrated menu + project name
- Add transport controls to title bar area
- Implement collapsible side panels

#### 1.2 DAWLayout Restructure
```
Current:  [MenuBar] → [Content: TimelineView | Mixer | etc]

Target:   [TitleBar+Transport]
          [GlobalTracks?]
          [TrackHeaders | Canvas]
          [ClipEditor?] (collapsible)
          + SidePanels: Mixer | FX | Library | Prompt
```

#### 1.3 Files to Modify:
- `src/MainWindow.h` - Add transport, side panel management
- `src/ui/DAWLayout.h` - Complete restructure
- `src/ui/TimelineView.h` - Add global track rendering
- `src/ui/TrackHeader.h` - ACE Studio style redesign

#### 1.4 Files to Create:
- `src/ui/GlobalTracksPanel.h` - Tempo, Time Sig, Chord tracks
- `src/ui/ClipEditorContainer.h` - Unified bottom panel

---

### Phase 2: Track Headers (Priority: High)

**Goal**: Implement ACE Studio-style track headers

#### 2.1 New TrackHeader Design
```
┌─────────────────────────────────┐
│ [🎤] Track Name          [M][S][FX] │  ← Hover reveals M/S/FX
│ [1]                                 │  ← Track index
└─────────────────────────────────┘
```

#### 2.2 Features
- Icon/image on left (click opens Voice/Instrument Library)
- Track name (double-click to rename)
- Track index number
- Mute button (triangle, visible on hover)
- Solo button (visible on hover)
- FX button (visible on hover, opens FX Panel)
- Right-click context menu

#### 2.3 Files to Modify:
- `src/ui/TrackHeader.h` - Complete redesign

---

### Phase 3: Mixer Panel (Priority: High)

**Goal**: Convert MixerConsole to collapsible side panel

#### 3.1 MixerPanel Design
- Opens from left side of track list (ACE Studio style)
- Toggle with `M` key (match ACE Studio)
- Contains: Master fader + per-track channel strips
- Per-channel: Fader, Pan, Solo, FX button

#### 3.2 Files to Modify:
- `src/ui/MixerConsole.h` - Make collapsible, side-panel mode
- `src/ui/DAWLayout.h` - Add mixer toggle

---

### Phase 4: Global Tracks (Priority: Medium)

**Goal**: Implement Tempo, Time Sig, Chord tracks above canvas

#### 4.1 GlobalTracksPanel
- Collapsible section above main track list
- Three track types:
  - **Tempo Track**: Visual representation of tempo changes
  - **Time Signature Track**: Time sig changes visualization
  - **Chord Track**: Chord progression display, piano playback

#### 4.2 Files to Create:
- `src/ui/GlobalTracksPanel.h` - Complete implementation
- `src/project/TempoMap.h` - May need enhancements
- `src/project/ChordTrack.h` - New component

---

### Phase 5: Clip Editor (Priority: High)

**Goal**: Implement collapsible bottom panel for Piano Roll / Audio Editor

#### 5.1 ClipEditorContainer Design
```
┌──────────────────────────────────────────────────────┐
│  [Piano Roll] [Audio Editor]  │ Tools │ Grid │  [×] │
├──────────────────────────────────────────────────────┤
│                                                       │
│   [Piano Keyboard] │ [Note Grid / Waveform]          │
│                    │                                  │
├──────────────────────────────────────────────────────┤
│  [Parameter Lanes: Velocity|Pitch|CC]               │
└──────────────────────────────────────────────────────┘
```

#### 5.2 Toggle Behavior
- Double-click MIDI clip → Opens Piano Roll
- Double-click Audio clip → Opens Audio Editor
- `Shift+Tab` to toggle (match ACE Studio)

#### 5.3 Files to Modify:
- `src/ui/PianoRoll.h` - Integrate into container
- `src/ui/WaveformDisplay.h` - Integrate as Audio Editor

#### 5.4 Files to Create:
- `src/ui/AudioEditorView.h` - New audio editing view

---

### Phase 6: Voice/Instrument Libraries (Priority: Medium)

**Goal**: Implement ACE Studio-style library panels

#### 6.1 VoiceLibraryPanel
- **Tabs**: Pre-made | Cloned | Community | Saved Blends
- **Voice Card**: Name, genre tags, language indicators, preview button
- **Drag-drop**: Onto canvas = new track, onto track header = replace

#### 6.2 InstrumentLibraryPanel
- **Tabs**: Pre-made Instruments | Ensemble Presets
- **Categories**: Violin, Viola, Cello, Sax, Trumpet, Duduk, etc.
- **Drag-drop behavior**: Same as voice library

#### 6.3 Integration with DAW-AI
- Since we don't have ACE voices, integrate with our existing:
  - Plugin Browser (VST instruments)
  - Sample Browser
  - ACE-Step Prompt Panel (for generation)

#### 6.4 Files to Create:
- `src/ui/VoiceLibraryPanel.h` - New
- `src/ui/InstrumentLibraryPanel.h` - New
- `src/ui/LibraryBrowser.h` - Unified browser base

---

### Phase 7: FX Panel (Priority: Medium)

**Goal**: Implement side panel for track effects

#### 7.1 FXPanel Design
- Opens as side panel from right (or from Mixer)
- Per-track insert effects chain
- Built-in effects (replicate ACE):
  - EQ
  - Compressor
  - Reverb
- For DAW-AI: Also show VST plugins

#### 7.2 Files to Create:
- `src/ui/FXPanel.h` - New component
- `src/ui/EffectRack.h` - Per-effect enable/bypass

---

### Phase 8: Transport Controls (Priority: High)

**Goal**: Match ACE Studio transport bar

#### 8.1 Transport Bar Layout
```
[Return to Start][Play/Stop][Continue][Record][Loop][Metronome] 
[Tempo: 120.0] [Time Sig: 4/4] [Mixer Toggle] [Export]
```

#### 8.2 Features to Match
- Tempo: drag or double-click to edit (range 1-360 BPM)
- Time Signature: drag or double-click to edit
- Loop: toggle + visual loop brace on timeline
- Metronome: toggle with visual indicator

#### 8.3 Files to Modify:
- `src/ui/TransportControlsComponent` (in DAWLayout.h)
- `src/engine/Transport.h` - May need additional methods

---

### Phase 9: Toolbar & Tools (Priority: Medium)

**Goal**: Add editing tools like ACE Studio

#### 9.1 Tool Palette
| Tool | Shortcut | Function |
|------|----------|----------|
| Select/Move | V | Select and move clips/notes |
| Draw/Brush | B | Draw clips/notes |
| Slice | X | Split clips/notes |
| Zoom | Z | Zoom tool |

#### 9.2 Grid & Snap Menu
- Auto-Narrow / Auto-Medium / Auto-Wide
- 1-16 Cell/Beat
- Snap Off

#### 9.3 Files to Modify:
- `src/ui/TimelineView.h` - Add tool handling
- `src/ui/PianoRoll.h` - Add tool handling

---

### Phase 10: Theme & Styling (Priority: High)

**Goal**: Implement dark theme matching ACE Studio

#### 10.1 Color Palette
| Element | Color | Notes |
|---------|-------|-------|
| Background (main) | ~#1a1a1a | Dark grey |
| Background (secondary) | ~#252525 | Slightly lighter |
| Background (tracks) | ~#2d2d2d | Track alternating |
| Accent | ~#0078d4 | Blue selection |
| Text (primary) | ~#ffffff | White |
| Text (secondary) | ~#888888 | Grey labels |
| Timeline | ~#333333 | Grid lines |
| Clips (MIDI) | ~#4a9eff | Blue |
| Clips (Audio) | ~#4aff4a | Green |
| Transport Active | ~#00ff00 | Green |
| Record Active | ~#ff0000 | Red |

#### 10.2 Implementation
- Use ThemeManager (already exists in `src/app/ThemeManager.h`)
- Add ACE Studio-inspired theme variant

---

## 5. Keyboard Shortcuts (ACE Studio Match)

Implement these shortcuts to match ACE Studio:

| Function | Windows | Mac | Status |
|----------|---------|-----|--------|
| Play/Stop | Space | Space | ✅ Existing |
| Continue | Shift+Space | Shift+Space | ✅ Existing |
| Return to start | Enter | Enter | ✅ Existing |
| Record | R | R | ✅ Existing |
| Loop toggle | L | L | ✅ Existing |
| Mixer toggle | M | M | ✅ Added |
| Open Library | Shift+S | Shift+S | ✅ Added |
| Toggle Clip Editor | Shift+Tab | Shift+Tab | ✅ Added |
| Export Audio | Ctrl+Shift+R | ⌘+Shift+R | ✅ Existing |
| Export MIDI | Ctrl+Shift+E | ⌘+Shift+E | 🔲 Add |
| Split clip | Ctrl+E | ⌘+E | 🔲 Add |
| Consolidate clips | Ctrl+J | ⌘+J | 🔲 Add |
| Undo | Ctrl+Z | ⌘+Z | ✅ Existing |
| Redo | Ctrl+Shift+Z | ⌘+Shift+Z | ✅ Existing |
| Note move tool | V | V | 🔲 PianoRoll |
| Note brush tool | B | B | 🔲 PianoRoll |
| Note slice tool | X | X | 🔲 PianoRoll |
| Zoom horizontal | Ctrl+Wheel | ⌘+Wheel | 🔲 Add |
| Zoom vertical | Ctrl+Shift+Wheel | Opt+Wheel | 🔲 Add |

---

## 6. DAW-AI Features to Preserve

While matching ACE Studio's UI, ensure these DAW-AI features remain accessible:

| Feature | Location | Preservation Method |
|---------|----------|---------------------|
| **Plugin Hosting** | PluginBrowser | Keep as separate panel or integrate into Library |
| **ACE-Step Generation** | PromptPanel | Keep as side panel, enhance |
| **Routing Matrix** | RoutingMatrixView | Menu or toolbar access |
| **Modulation System** | ModulationSystem | Menu or FX panel integration |
| **Automation** | AutomationEditor | Integrate into Clip Editor |
| **Spectrum Analyzer** | SpectrumAnalyzer | Toggle in View menu |
| **System Monitor** | SystemMonitorView | Toggle in View menu |
| **Preferences** | PreferencesDialog | Keep in File menu |
| **Project Backup** | ProjectBackupManager | Keep in File menu |

---

## 7. File Changes Summary

### New Files to Create

| File | Purpose |
|------|---------|
| `src/ui/GlobalTracksPanel.h` | Tempo, Time Sig, Chord tracks |
| `src/ui/ClipEditorContainer.h` | Unified bottom panel |
| `src/ui/AudioEditorView.h` | Audio waveform editor |
| `src/ui/VoiceLibraryPanel.h` | Voice browser |
| `src/ui/InstrumentLibraryPanel.h` | Instrument browser |
| `src/ui/LibraryBrowser.h` | Base class for libraries |
| `src/ui/FXPanel.h` | Side effects panel |
| `src/ui/EffectRack.h` | Per-effect rack |
| `src/ui/ACELayoutTheme.h` | Theme constants |

### Files to Modify

| File | Changes |
|------|---------|
| `src/MainWindow.h` | Side panels, transport, menu integration |
| `src/ui/DAWLayout.h` | Complete restructure to 4-zone layout |
| `src/ui/TimelineView.h` | Global tracks, tools, snap |
| `src/ui/TrackHeader.h` | ACE Studio style redesign |
| `src/ui/MixerConsole.h` | Collapsible side panel mode |
| `src/ui/PianoRoll.h` | Integrate into ClipEditorContainer |
| `src/ui/TransportControlsComponent` | ACE Studio transport bar |
| `src/app/ThemeManager.h` | Add ACE Studio dark theme |
| `src/app/KeyboardManager.h` | Add new shortcuts |

---

## 8. Implementation Priority Order

1. **Phase 1**: Core Layout Restructure
2. **Phase 8**: Transport Controls (critical for daily use)
3. **Phase 2**: Track Headers
4. **Phase 5**: Clip Editor Container
5. **Phase 3**: Mixer Panel
6. **Phase 10**: Dark Theme
7. **Phase 9**: Toolbar & Tools
8. **Phase 4**: Global Tracks
9. **Phase 6**: Libraries
10. **Phase 7**: FX Panel

---

## 9. Testing Checklist

- [ ] Single-window layout renders correctly
- [ ] All panels collapse/expand properly
- [ ] Transport controls work with keyboard shortcuts
- [ ] Track headers show mute/solo/FX on hover
- [ ] Mixer opens from left side with M key
- [ ] Clip Editor opens from bottom on double-click
- [ ] Library panels open with Shift+S
- [ ] Dark theme applied consistently
- [ ] All DAW-AI features accessible through new UI
- [ ] Performance: smooth scrolling, no lag

---

## 10. Risk Mitigation

| Risk | Mitigation |
|------|------------|
| Large refactor breaks existing functionality | Work in feature branches, test frequently |
| Theme changes affect existing components | Use ThemeManager for all colors |
| Shortcut conflicts | Document all shortcuts, check for overlaps |
| Panel state persistence | Save/restore panel states in Project/Preferences |

---

## Implementation Progress

### Completed (Feb 27, 2026)

| Phase | Status | Notes |
|-------|--------|-------|
| Phase 1: Core Layout Restructure | ✅ DONE | Added ClipEditorContainer, restructured DAWLayout |
| Phase 2: Transport Controls | ✅ DONE | ACE Studio style transport bar with bars:beats:ticks, tempo slider, metronome, loop |
| Phase 3: Track Headers | ✅ DONE | Hover reveal for M/S/FX buttons, track index, icon placeholder |
| Phase 4: Global Tracks | ✅ DONE | Created GlobalTracksPanel.h with Tempo, Time Sig, Chord tracks |
| Phase 5: Mixer Panel | ✅ DONE | ACE Studio styling, header bar, proper layout |
| Phase 6: Voice/Instrument Libraries | ✅ DONE | Created VoiceLibraryPanel.h, InstrumentLibraryPanel.h |
| Phase 7: FX Panel | ✅ DONE | Created FXPanel.h with effect chain management |
| Phase 9: Keyboard Shortcuts | ✅ DONE | Added M (mixer), Shift+S (library), Shift+Tab (clip editor) |
| Phase 10: Dark Theme | ✅ DONE | Added ACE Studio theme in ThemeManager |
| WaveformDisplay Bug Fix | ✅ DONE | Fixed getCentre().y() → getCentreY() errors |

### Completed (Feb 28, 2026)

| Fix | Status | Notes |
|-----|--------|-------|
| JUCE Upgrade 7.0.10 → 8.0.12 | ✅ DONE | Major version upgrade, VS2022/2026 support, MIDI 2.0 |
| Button/Label Dragging Fix | ✅ DONE | Added setInterceptsMouseClicks(false,false) to all labels |
| Timer Safety Fix | ✅ DONE | Added stopTimer() in destructor, safety checks in callbacks |
| Component Bounds Fix | ✅ DONE | All labels positioned within parent component bounds |

### Files Created
- `src/ui/ClipEditorContainer.h` - Collapsible bottom panel for Piano Roll / Audio Editor
- `src/ui/GlobalTracksPanel.h` - Tempo, Time Sig, Chord tracks panel
- `src/ui/VoiceLibraryPanel.h` - Voice library browser
- `src/ui/InstrumentLibraryPanel.h` - Instrument library browser
- `src/ui/FXPanel.h` - Effects chain panel

### Files Modified
- `src/ui/DAWLayout.h` - Added ClipEditorContainer, GlobalTracksPanel, enhanced TransportControlsComponent, setInterceptsMouseClicks on labels
- `src/ui/TrackHeader.h` - Complete redesign with hover reveal, setInterceptsMouseClicks on labels
- `src/ui/MixerConsole.h` - ACE Studio styling with header, dark theme colors
- `src/ui/WaveformDisplay.h` - Fixed bounds.getCentre().y() → getCentreY()
- `src/ui/GlobalTracksPanel.h` - Added setInterceptsMouseClicks on all labels
- `src/app/ThemeManager.h` - Added ACE Studio theme
- `src/MainWindow.h` - Added keyboard shortcuts, library panels, FX panel

### Build Status
✅ DAWAI.exe compiles successfully with JUCE 8.0.12

---

*This plan will be executed incrementally, starting with Phase 1 (Core Layout).*
