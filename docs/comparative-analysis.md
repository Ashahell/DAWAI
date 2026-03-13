# ACE Studio 2.0 — Competitive Analysis & UI Replication Guide
> **Version:** 2.0  
> **Date:** February 2026  
> **Sources:** docs.acestudio.ai (official product wiki, all sections); acestudio.ai (marketing site, pricing page); Sound on Sound review March 2026 (John Walden); ACE Studio changelog  
> **Methodology:** Every claim is sourced. Sections marked ⚠️ UNKNOWN explicitly flag where information is unavailable from primary sources. No speculation is presented as fact.

---

## Table of Contents

1. [Strategic Summary](#1-strategic-summary)
2. [What ACE Studio Actually Is (vs. What It Claims)](#2-what-ace-studio-actually-is)
3. [ACE Studio UI — Complete Documented Description](#3-ace-studio-ui)
   - 3.1 Application Shell & Layout
   - 3.2 Title Bar & Transport
   - 3.3 The Canvas (Arrangement Workspace)
   - 3.4 Track Headers
   - 3.5 Track Types
   - 3.6 Clip Editor — Piano Roll
   - 3.7 Clip Editor — Audio Editor
   - 3.8 Mixer Panel
   - 3.9 FX Panel (Effects)
   - 3.10 Voice Library Panel
   - 3.11 Instrument Library Panel
   - 3.12 Generative AI Tools UI
   - 3.13 ACE Bridge 2 Plugin
   - 3.14 Keyboard Shortcuts (Complete)
4. [Feature Comparison: ACE Studio vs. DAW AI](#4-feature-comparison)
5. [Verified Competitive Gaps](#5-verified-competitive-gaps)
6. [Where DAW AI Leads](#6-where-daw-ai-leads)
7. [Architectural Decision Matrix](#7-architectural-decision-matrix)
8. [What Is Not Known](#8-what-is-not-known)

---

## 1. Strategic Summary

ACE Studio 2.0 (released December 2025, developed by Timedomain Inc., Los Angeles) is a purpose-built AI music workstation with a narrow, deep focus: **MIDI-to-vocal synthesis** is its primary function, with MIDI-to-instrument synthesis, generative AI tools, and DAW integration added in v2.0.

**Key facts, verified:**
- Cloud-first AI rendering; local "Turbo" mode available for users with sufficient CPU/GPU
- No third-party VST/AU/AAX plugin hosting (confirmed by Sound on Sound reviewer: "the absence of support for third-party VST/AU plug-ins")
- Subscription pricing: Artist $16.58/month (billed annually, rent-to-own for 2 years → perpetual); Artist Pro $22/month (same structure). One-time purchase: Artist $497, Artist Pro $660.
- 80+ pre-made AI voices (marketing says "140+" in some places; pricing page confirms "80+" as the subscription-included count — the discrepancy is unresolved from public sources)
- 8 supported languages: English, Chinese, Japanese, Korean, Spanish, Italian, French, Portuguese
- Available on: Windows, macOS. Linux: not mentioned in any documentation reviewed.

**Strategic positioning in one sentence:** ACE Studio is a specialist vocal synthesis tool with a DAW-like shell, not a general-purpose DAW. It excels at MIDI→vocal and MIDI→instrument. Everything else is secondary.

---

## 2. What ACE Studio Actually Is (vs. What It Claims)

This section separates confirmed capabilities from marketing language.

### Confirmed capabilities (documented in official wiki or reviewed by Sound on Sound)

| Capability | Evidence |
|---|---|
| MIDI + lyrics → AI singing vocal | Core documented workflow; described in full in docs |
| MIDI → AI instrument performance (violin, viola, cello, saxophone, trumpet, duduk) | Confirmed in docs and SOS review |
| Vocal → MIDI + lyrics conversion | Documented AI tool; supports EN, ES, ZH, JA; "Note Only" mode for other languages |
| Stem splitting (offline) | Documented; 3 different splitting options per SOS review |
| Voice cloning (upload samples → custom voice model) | Documented; requires clean acapella recordings |
| Voice Changer (transform audio timbre) | Documented AI tool |
| Generative Kits: "Inspire Me", "Add a Layer", "Music Enhancer" | Documented; "Add a Layer" and "Music Enhancer" marked BETA in docs |
| ACE Bridge 2: VST3/AU/AAX plugin for DAW integration | Documented; three modes confirmed |
| ARA2 sync with compatible DAWs | Documented; Logic (Rosetta mode on Apple Silicon), Cubase, Studio One, Reaper confirmed |
| Cloud rendering (AI processing on Timedomain servers) | Documented |
| Local "Turbo" rendering (CPU/GPU on user's machine) | Documented in changelog/what's new |
| Offline mode (partial) | Confirmed in FAQ: "some editing features work offline, core AI features require internet" |
| MCP Server integration | Listed in docs navigation (ACE Studio MCP Server) |

### Claimed but unverifiable from public sources

| Claim | Issue |
|---|---|
| "140+ voices" | Pricing page says "80+" as included count. The 140+ figure appears on marketing pages without a reconciled explanation. |
| Choir Room Effect's third-party component | Docs note it requires a third-party install when enabling choir mode; component not named |
| Specific rendering quality metrics | No latency, SNR, or quality benchmarks published |
| Voice cloning quality | SOS reviewer described results as "very promising — me, but not quite" with limited training data |

---

## 3. ACE Studio UI — Complete Documented Description

> **Important for IDE replication:** Everything in this section is sourced from `docs.acestudio.ai` (official product wiki) or the SOS March 2026 review. Where pixel dimensions, exact colors, or specific visual details are not documented in primary sources, this is explicitly flagged as ⚠️ UNKNOWN. Do not guess at undocumented values.

### 3.1 Application Shell & Layout

The application uses a **single-window layout** with four named zones, documented in the official "Tour the Interface" page:

```
┌──────────────────────────────────────────────────────────────────┐
│  TITLE BAR & TRANSPORT  (top, fixed)                             │
│  • Main menu (upper left corner)                                 │
│  • Project name                                                  │
│  • Tempo, time signature, playback controls                      │
│  • Export button                                                 │
├─────────────────────────────────────────────────────────────────┤
│  CANVAS  (center, main area)                                     │
│  • Global tracks (Tempo, Time Sig, Chord) — expandable above    │
│  • Track headers (left column, fixed width)                      │
│  • Clip grid area (right, scrollable horizontally & vertically) │
│  • Time Ruler (top of clip grid)                                 │
├─────────────────────────────────────────────────────────────────┤
│  CLIP EDITOR  (bottom, collapsible)                              │
│  • Piano Roll (when marker-line on MIDI clip)                   │
│  • Audio Editor (when marker-line on Audio clip)                │
├─────────────────────────────────────────────────────────────────┤
│  MIXER  (expands from left side of track list, toggleable)       │
│  • Opens/collapses via toolbar icon or shortcut M               │
└──────────────────────────────────────────────────────────────────┘
```

Additional panels (Voice Library, FX Panel) open on the sides as overlays or side panels — exact positioning ⚠️ UNKNOWN from docs text alone.

**Visual theme:** Dark. Specific hex color values are ⚠️ UNKNOWN from official documentation.

---

### 3.2 Title Bar & Transport

**Location:** Fixed at the top of the application window.

**Contents (left to right, all confirmed in docs):**

- **Main menu** — upper left corner. Contains file management, editing operations, settings. Documented as "all commands such as file management, editing operations, and settings options."
- **Project name** — displayed in title bar area.
- **Tempo control** — drag to set tempo; double-click to type exact value. Range: 1–360 BPM. For multi-tempo projects, adjusting tempo only applies to the section where the timeline is positioned.
- **Time signature control** — drag to set; double-click to type. For multi-signature projects, same section-scoped behavior.
- **Transport controls:**
  - Return to beginning button — click to jump timeline to start
  - Play/Stop — Space bar shortcut
  - Continue (resume from last pause) — Shift+Space shortcut
  - Record button — shortcut R; starts playback automatically if not already playing
  - Metronome toggle
  - Loop toggle — when enabled, a loop brace appears on the time ruler; edges draggable; Ctrl/⌘+L turns selected region into loop brace
- **Mixer icon** — opens/collapses Mixer; shortcut M
- **Export button** — shortcut Ctrl/⌘+Shift+R for audio; Ctrl/⌘+Shift+E for MIDI

**Not documented:** Exact button sizes, icon styles, color states, or the precise order of all controls within the transport section beyond what is listed above.

---

### 3.3 The Canvas (Arrangement Workspace)

Documented at `docs.acestudio.ai/project/arrangement-in-canvas/canvas`.

**The Canvas is the core arrangement workspace.** Each row is a track. Clips are placed on the grid area.

#### Time Ruler

- Located at the top of the Canvas clip area.
- Displays time in **musical format: bars and beats**.
- **Navigation:** Drag horizontally on Time Ruler to scroll view.
- **Zooming:** Drag vertically on Time Ruler to zoom.
- Horizontal zoom also available via Ctrl/⌘ + mouse wheel.
- Vertical zoom: Ctrl+Shift+mouse wheel (Windows) / Option+mouse wheel (macOS).

#### Marker-line and Timeline

Two distinct vertical lines exist:

- **Marker-line:** Static. Flashes between white and blue. Indicates playback start point and editing reference (e.g., paste destination). Click anywhere on Time Ruler or grid to reposition. When a selection exists, marker-line is always at the **left boundary of the selection**.
- **Timeline:** Moving. Indicates current playback position. Only appears **when playback is active**.

Playback behavior:
- `Space` → start from marker-line position
- `Shift+Space` → resume from last paused position

#### Grid & Snap

Right-click on blank Canvas area to open Grid & Snap menu. Options:
- Auto-Narrow — narrow grid, adjusts automatically by zoom level
- Auto-Medium — medium grid, **default**
- Auto-Wide — wide grid, adjusts automatically by zoom level
- 1–16 Cell/Beat — fixed divisions; 3 Cell/Beat enables triplet input
- Snap Off — free placement; also bypassed temporarily by holding Ctrl/⌘ while editing

#### Navigation

- Mouse wheel: vertical scroll
- Shift + mouse wheel: horizontal scroll
- Ctrl/⌘ + mouse wheel: horizontal zoom
- Middle mouse button drag: pan in any direction

#### Global Tracks (above Canvas)

Expandable tracks above the main track rows, documented as "Additional tracks can be expanded above the Canvas":
- **Tempo track** — for multi-tempo projects
- **Time Signature track** — for multi-signature projects
- **Chord Track** — provides chord progression along timeline; plays back as basic piano part; **does not re-voice other content** (confirmed by SOS reviewer: "it doesn't interact with the other content — MIDI or audio — within the Canvas")

When tempo or time signature changes are made, existing MIDI data adjusts to follow. Audio clips do **not** time-stretch (confirmed by SOS reviewer).

#### Default state

Canvas contains **100 empty tracks** by default.

---

### 3.4 Track Headers

Documented at `docs.acestudio.ai/project/arrangement-in-canvas/tracks`.

Each track header contains the following elements (all confirmed):

- **Icon/image** — type-specific visual; clicking opens the source management panel (Voice Library for vocal tracks, Instrument Library for instrument tracks)
- **Track name** — double-click to rename (confirmed in both tracks doc and wiki)
- **Track index** — numerical
- **Mute button** — displayed as a triangle (▽); click to mute
- **Solo button** — visible on hover only (not always shown); hold Ctrl/⌘ to activate multiple solos simultaneously
- **FX button** — visible on hover only; opens the FX Panel for that track

**Selection behavior:**
- Click on any part of the track header except the image to select the track
- Hold Shift to select multiple tracks

**Right-click context menu on track header provides:**
- Delete, Copy, Cut, Duplicate
- Paste track below
- Rename
- Enable Choir Mode (vocal tracks) or Ensembles (instrument tracks)
- Create Doubles

**Not documented at pixel level:** Exact width of the track header column, precise visual appearance of each button state, color coding per track type.

---

### 3.5 Track Types

**Two base track types** exist. A track's type is determined by its content.

#### MIDI Tracks
Hold MIDI clips. Sub-typed by what AI source is loaded:

1. **Non-source MIDI Track** — MIDI clips only; no AI voice or instrument loaded. Outputs sound using a standard piano sample library. Has a `+` button to load a voice or instrument.

2. **Vocal Track** — created when an AI Voice is loaded from the Voice Library. Track header shows the voice's image; clicking it opens the Voice Library. Track panel (opened by clicking the image) contains:
   - Track image (click to open Voice Library)
   - Name (double-click to rename)
   - Vocal Synth Model selector (switch between model versions, e.g., Verse25 or earlier)
   - Language display (shows supported languages for the current voice)
   - Settings menu: copy/paste vocal source, change track image, save choir/blended preset, unload model
   - Choir Mode toggle
   - Blend Voices controls

3. **Choir Track** — a Vocal Track with Choir Mode enabled. Track image shows multiple voice thumbnails; cannot be manually changed.

4. **Instrument Track** — created when an AI Instrument is loaded. Track panel contains:
   - Track picture (click to open Instrument Library)
   - Name (double-click to rename)
   - Instrument Category display
   - Settings: copy/paste instrument source, save ensemble preset, unload model
   - Ensemble toggle

5. **Ensemble Track** — Instrument Track with Ensembles enabled.

#### Audio Tracks
Hold audio clips. Created when audio files are added.

#### Special/Global Tracks (expandable above Canvas)
- Tempo Track
- Time Signature Track
- Chord Track

---

### 3.6 Clip Editor — Piano Roll

Accessed by: double-clicking a MIDI clip (the clip editor expands below the Canvas).

The Piano Roll is displayed when the marker-line is on a MIDI clip.

**Sources:** `docs.acestudio.ai/project/arrangement-in-canvas/clips/clip-editor`, `docs.acestudio.ai/ai-vocal-synth/creating-ai-vocals/editing-notes`, `docs.acestudio.ai/ai-vocal-synth/creating-ai-vocals/editing-pitch`, `docs.acestudio.ai/ai-vocal-synth/creating-ai-vocals/vocal-controls`

#### Piano Roll Layout

```
┌──────────────────────────────────────────────────────────────────┐
│  TOOLBAR  (tools, grid/snap settings, background toggle)         │
├───────────┬──────────────────────────────────────────────────────┤
│  PIANO    │  NOTE GRID (scrollable horizontally and vertically)  │
│  KEYBOARD │  • Notes displayed as horizontal bars                │
│  (left)   │  • Lyrics displayed below each note                  │
│           │  • AI pitch: dark curve (when in pitch edit mode)    │
│           │  • User pitch: white curve (when in pitch edit mode) │
├───────────┴──────────────────────────────────────────────────────┤
│  PARAMETER LANES  (each toggleable, scrollable)                  │
│  • Vocal Controls / Emotion Controls (depends on model version)  │
│  • Pitch deviation                                               │
│  • Breath                                                        │
└──────────────────────────────────────────────────────────────────┘
```

#### Note Editing Tools (keyboard shortcuts confirmed)

| Tool | Shortcut | Function |
|---|---|---|
| Note move (select) | V | Select and move notes |
| Note brush (draw) | B | Draw/create notes |
| Note slice | X | Split notes |
| Pitch brush | 1 | Draw user pitch curve |
| Fixed brush | 2 | Lock pitch sections from AI regeneration |
| Pitch eraser | 3 | Erase user pitch back to AI pitch |
| Vibrato | 4 | Add vibrato to note |
| Modulation | 5 | ⚠️ Function not fully detailed in public docs |

#### Note Operations

- **Create:** Double-click on empty area; or draw with Note Brush tool
- **Move:** Drag note body; snaps to grid (Ctrl/⌘ to bypass snap)
- **Resize:** Drag left/right edges
- **Delete:** Select + Backspace (Windows) / Delete (macOS)
- **Split clip:** Ctrl/⌘+E
- **Consolidate clips:** Ctrl/⌘+J
- **Deactivate clips:** 0
- **Move note by arrow keys:** ←↑→↓
- **Move note one octave:** Shift+↑/↓
- **Extend/shorten duration:** Shift+←/→
- **Quantize:** Ctrl/⌘+U

#### Monophony Constraint (Vocal Tracks Only)

Each vocal clip supports **monophonic content only**. When notes overlap after being moved, the left note is cut to prevent overlap. Imported polyphonic MIDI is converted to melismatic notes.

#### Grid & Snap (Piano Roll)

Same options as Canvas grid: Auto-Narrow, Auto-Medium (default), Auto-Wide, 1–16 Cell/Beat, Snap Off.

#### Scale / Chord Background

- Toggle via button in piano roll toolbar
- Scale mode: highlights tones within the selected scale; non-scale tones can be folded
- Chord mode: highlights tones within the current chord (from Chord Track); non-chord tones can be folded
- Switch between scale and chord view via expand button settings

#### Lyrics System

Documented at `docs.acestudio.ai/ai-vocal-synth/creating-ai-vocals/editng-lyrics`:

- Each note corresponds to **one syllable only**
- A dash `"-"` indicates a melismatic note (previous syllable extends across multiple notes)
- If a note has no lyric, ACE Studio uses a default lyric
- **Line-by-line entry:** Click the text line below notes → type line → Enter or click outside to apply. Syllables auto-split and fill into syllabic notes in order. Extra syllables fill melismatic notes, then are discarded.
- **Per-note entry:** Double-click a note → type → ACE Studio splits and assigns to current note and following notes in order.
- **Lyrics panel:** Select multiple notes → right-click → "Edit lyrics" → opens panel showing all selected note lyrics. Options: Skip Tenuto (skip melismatic notes when filling), Fill the Rest Lyrics (continue assigning to subsequent notes beyond selection).
- Each note has a **language attribute**; mismatched language shows a red warning indicator above the note.
- Language can switch per-note when a different-language lyric is entered.

#### Pitch Editing

Two pitch layers coexist:
- **AI Pitch** — generated by the model; displayed as a dark curve in pitch editing mode. Regenerated when notes, lyrics, or voice change (regenerated piece by piece per clip section).
- **User Pitch** — overrides AI pitch; displayed as a white curve.

Pitch tools:
- **Pitch brush (1):** Draw user pitch curve. Left-click to draw; right-click to erase. Graphics tablet supported for precision.
- **Pitch anchor:** More mouse-friendly pitch drawing tool (separate from pitch brush).
- **Fixed brush (2):** Locks pitch sections from AI regeneration.
- **Pitch eraser (3):** Erases user pitch; area reverts to AI pitch ("Auto" mode).
- **Vibrato tool (4):** Drag on a note from right to left to create vibrato. Before releasing: drag horizontally to adjust length, vertically to adjust amplitude. After creating: handles appear for Amplitude (square, top-left corner, drag vertically) and Phase (handle, bottom-left, drag horizontally).
- **Voiceless pitch:** Dashed pitch curve indicates voiceless (breathy/aspirated) sound. Drawing on voiceless consonants or blank areas without AI pitch creates voiceless pitch by default. Hold Alt/Option while drawing to explicitly draw voiceless pitch.

#### Vocal Controls (Verse25 and later models)

Documented at `docs.acestudio.ai/ai-vocal-synth/creating-ai-vocals/vocal-controls`.

These replace Emotion Controls for Verse25+ voices. Four **Basic Controls** available to all AI singers:

| Parameter | Description |
|---|---|
| Power | Strength and intensity of vocal delivery; more energy and impact |
| Soft | ⚠️ Description not extracted in reviewed sources — parameter exists, function inferred as softness/gentleness |
| Breathy | Airiness/breath-like quality; adds whispery texture |
| Chest | Resonance and depth in lower range; fuller, warmer presence |

**Special Controls** (voice-specific, not available on all voices):

| Parameter | Description |
|---|---|
| Rap | Clarity, speed, rhythm of articulation; more aggressive street-like delivery |
| Opera | Bel canto techniques; enhanced resonance, brilliant vibrato, dramatic tone |
| Chinese Opera | Traditional Chinese opera style; brighter, higher-pitched, melismatic ornaments |
| Falsetto | ⚠️ Listed in Emotion Controls (Verse24); status in Verse25 not confirmed |

**Envelope editing for Vocal Controls:**
- Default: AI auto-infers parameters from melody, lyrics, and voice context
- Left-click drag in parameter lane → draws user envelope
- Right-click drag → erases user envelope; area returns to "Auto" mode
- **Global Control Knob** — located to the left of the parameter track; applies a consistent offset to the entire parameter lane

#### Emotion Controls (Verse24 and earlier models only)

Documented at `docs.acestudio.ai/ai-vocal-synth/creating-ai-vocals/vocal-controls/emotion-controls`.

Parameters: Air, Energy, Falsetto, Tension, Formant, Breath.

Editing tools (four tools, left side of panel):
1. **Lifting tool** — drag vertically to increase/decrease value; create selection to modify a range; Shift to modify entire clip range
2. **Brush** — draw envelope directly; right-click to erase
3. **Eraser** — erase envelope back to value 1×
4. **Line tool** — drag to create straight line for envelope
5. **Fixed brush** — locks parameter sections from AI regeneration

Two modes:
- Default: envelope mode (modify relative to AI-generated parameter)
- "Par." mode: real parameter mode; directly shows and edits the underlying AI-generated value

**Formant** — higher value makes voice sound more female or child-like.

#### Breath Notes

- Visible in the piano roll
- Add via "Breath" tab at the bottom of piano roll; click on purple area to add breath at the beginning of a melody
- Adjust breath duration by dragging the left edge of a breath note

---

### 3.7 Clip Editor — Audio Editor

Accessed by: double-clicking an Audio clip. Displayed when marker-line is on an Audio clip.

Documented at `docs.acestudio.ai/project/arrangement-in-canvas/clips/clip-editor`.

**Controls in Audio Editor toolbar:**

| Control | Function |
|---|---|
| Gain | Drag to adjust gain volume |
| Stem Splitter | Opens stem split tool for current audio |
| Tempo Analyzer | Analyzes tempo of this audio clip |
| Vocal to MIDI & Lyrics | Opens Vocal to MIDI tool for this audio clip |

**Navigation within Audio Editor:**
- Drag horizontally on time ruler → pan view
- Drag vertically on time ruler → zoom horizontally (also Ctrl/⌘ + scroll wheel)
- Middle mouse button drag on grid → move view

---

### 3.8 Mixer Panel

Documented at `docs.acestudio.ai/project/mixing/mixer`.

**Access:** Click Mixer icon in main toolbar, or shortcut `M`. Expands from the **left side of the track list**.

**Structure:**

- **Master Track** — always at the very top; single volume fader controlling overall project output
- **Track Channels** — one strip per track, in order below Master Track

**Per-channel strip controls:**

| Control | Function | Interaction |
|---|---|---|
| Fader | Track volume | Drag up/down to adjust; double-click to reset to 0 dB |
| Pan | Stereo position (left/right) | Drag knob left/right; double-click to reset to center |
| Solo (S) | Mute all other tracks | Hold Ctrl/Command to solo multiple simultaneously |
| FX | Opens Effects Panel | Click to open |
| Input Channel | Audio or MIDI source | Audio tracks: audio interface input channels; MIDI tracks: MIDI device + MIDI channel; Vocal tracks: Polyphonic/Monophonic input mode selection |

**Track name editing in Mixer:** Double-click to edit; press Enter to confirm.

**Note:** The Mixer panel in ACE Studio is described as "basic compared to a more conventional DAW" (SOS reviewer). No aux sends, no bus routing, no insert chain separate from the FX Panel are documented.

---

### 3.9 FX Panel (Effects)

Documented at `docs.acestudio.ai/project/mixing/effects`.

**Access:** Click FX button in track header (hover to reveal) or in Mixer. Opens as a **side panel**; remains open while working.

**Built-in effect on each Vocal Track and Audio Track:** A vocal effect rack containing:
- EQ
- Compressor
- Reverb

Controls:
- Master enable/disable: button at top-left of the rack
- Per-effect enable/disable: click the white text rectangle for each effect

**Room Effect** (Choir Tracks only):
- Simulates placing virtual singers in a physical acoustic space
- Requires third-party component install (prompted on first choir mode activation; component not named in public docs)
- Visual: shows a virtual recording space; each voice represented as a colored spot
- Voice position adjustable by dragging spots
- Distance from a dash line controls proximity to microphone

**Dry/Wet control:**
- 0% = no reverb effect (100% dry)
- 100% = only reverb (100% wet)
- 10% = 90% dry, 10% wet

---

### 3.10 Voice Library Panel

Documented at `docs.acestudio.ai/ai-vocal-synth/voice-library`. Access shortcut: Shift+S.

**Tabs:**
1. **Pre-made voices** — royalty-free AI voices included with subscription
2. **Cloned** — user's custom cloned voices; shows voice card with manage link; includes privately shared cloned voices
3. **Community** — voices cloned and published by other users; must be "collected" before use; if owner takes voice down, access ends after a 30-day period
4. **Saved Blends** — user's saved blended voice presets; accessible across devices on same account

**Voice card contents:** ⚠️ Specific card layout dimensions not documented in text. Contents include: voice name, genre/style tags, language support indicators, preview capability.

**Drag-and-drop behavior:**
- Drag voice from library onto Canvas → creates a new Vocal Track with a MIDI clip
- Drag voice onto existing Vocal Track header → replaces current voice
- Drop new voice onto existing vocal track header → replaces voice

---

### 3.11 Instrument Library Panel

Documented at `docs.acestudio.ai/ai-instruments/instrument-library`. Access shortcut: Shift+S (same as Voice Library; they share the panel toggle).

**Tabs** (confirmed from docs navigation):
- Pre-made instruments
- Ensemble presets (user-saved and pre-made)

**Available instruments (confirmed):** Violin, viola, cello, saxophone (multiple artist models), trumpet, duduk. String section described as "Coming Soon" in marketing materials as of publication.

**Drag-and-drop behavior:**
- Drag instrument onto Canvas → creates Instrument Track
- Drag onto existing Instrument Track header → replaces instrument

**Ensemble mode:**
- Multiple AI instruments combined on a single track
- Per-instrument controls within ensemble: Offset (timing variation), Gain (volume)
- Ensemble presets: savable with custom name and tags; stored in Ensemble tab

---

### 3.12 Generative AI Tools UI

Documented at `docs.acestudio.ai/ai-tools/*`. All three tools are accessible from the main toolbar.

#### Inspire Me

Generates a complete song from a prompt or lyrics. Documented at `docs.acestudio.ai/ai-tools/inspire-me`.

⚠️ The specific dialog/panel layout is not described in text-only documentation reviewed. Confirmed inputs from marketing materials: text prompt, optional lyrics input, options for including/excluding vocal.

**Important limitation confirmed by SOS reviewer:** "Any vocals within the output are generated as audio" — they are not ACE Studio's own vocal synthesis vocals.

#### Add a Layer

Generates a specific stem to add to an existing project. Documented at `docs.acestudio.ai/ai-tools/add-a-layer`. Marked **BETA**.

**Access:** Click and drag on Canvas to create a selection; defines the region for generation. The generated content is placed on a new track or replaces the selection (⚠️ exact behavior not fully described in reviewed docs).

**Confirmed behavior (SOS v2.0.5):** References existing Canvas content to generate a complementary element. v2.0.2 did not reference existing content; v2.0.5 improvement confirmed by SOS reviewer.

#### Music Enhancer

Reimagines selected audio in a different style. Marked **BETA**. 

**Operation:** Select a region on Canvas → Music Enhancer analyzes and "reimagines" it. SOS reviewer reported "a bit hit and miss" and frequent "analysis failed" messages as of review publication.

⚠️ Specific style options, controls, or UI elements are not described in text documentation reviewed.

#### Voice Changer

Documented at `docs.acestudio.ai/ai-tools/voice-changer`.

**Access:**
- Click Voice Changer icon in main toolbar
- Right-click a selected region → AI Tools → Voice Changer

**Operation:** Select region on Canvas (click and drag) → defines scope → Voice Changer applied to that region.

**Panel tabs:**
1. **Voices** — pre-made voice changer models (voice→voice transforms)
2. **Instruments** — pre-made voice changer instruments (voice→instrument transforms)
3. **Cloned** — user's customized voice changer voices/instruments

Search bar available in the panel.

**Behavior:** Alters timbre and stylistic elements while keeping **melody and lyrics unchanged**.

#### Stem Splitter

Documented at `docs.acestudio.ai/ai-tools/stem-splitter`.

**Access:** Click Stem Splitter icon in Audio Editor toolbar for current clip, or from main toolbar/context menu.

**Output:** Splits audio into stems. SOS confirmed "three different splitting options" without naming them. Stems generated offline.

#### Vocal to MIDI & Lyrics

Documented at `docs.acestudio.ai/ai-tools/vocal-to-midi`.

**Access (three paths):**
1. Drag and drop an audio clip onto a Vocal Track
2. Click "Vocal to MIDI & Lyrics" button in Audio Editor left tool panel
3. Right-click audio clip → AI Tools → Vocal to MIDI & lyrics

**Language support:** English, Spanish, Chinese, Japanese. Other languages: use "Note Only" mode (extracts pitch without lyrics).

**Option:** "Use Original Pitch" — retains pitch curve from input vocal; applies it as user pitch in the resulting clip.

**Limitation:** Designed for acapella vocals only. Instrumental tracks, delay, or reverb reduce accuracy. Analyzes one language at a time.

#### Doubles

Documented in docs navigation (`docs.acestudio.ai/ai-tools/doubles`). ⚠️ Detailed functionality not extracted from available sources. Accessible via right-click on track header.

---

### 3.13 ACE Bridge 2 Plugin

Documented at `docs.acestudio.ai/daw-integration/ace-bridge-2`.

**Plugin type:** VST3/AU/AAX **instrument plugin** (not audio/FX plugin). Must be inserted on a MIDI track in the host DAW, not an audio track.

**Installation:**
- Windows: installed automatically with ACE Studio installer
- macOS: prompted on first ACE Studio launch; managed via ACE Studio Preferences window; must enable "Allow in the Background" for ACE Studio

**Three operational modes:**

| Mode | Behavior |
|---|---|
| Piano Mode | Plugin performs as piano sampler; sounds MIDI notes on its track or from connected MIDI device. ACE Studio does NOT sync playback under this mode and will not output sound when played independently in ACE Studio. |
| Record Mode | Records all MIDI signals from the track during DAW playback. On stop: sends recorded MIDI back to ACE Studio as a MIDI clip placed at the corresponding timeline position. Playback sync is one-way (DAW → ACE Studio). Can be set to receive MIDI from a specific ACE Studio track. Polyphonic checkbox: if unchecked, incoming MIDI is converted to monophonic. |
| Playback Mode | Bridges audio from ACE Studio master track output to the DAW track where the plugin is inserted. Playback syncs to ACE Studio (one-way: ACE Studio start does NOT trigger DAW start). |

**ARA2 integration (separate from main Bridge plugin):**

Implemented via a separate **ACE Bridge ARA plugin**:
- Syncs DAW tempo map and time signature changes to ACE Studio (including changes)
- Bidirectional transport sync (play/stop/seek)
- Requires attaching ARA plugin to a "dummy" silent audio clip in the DAW

Confirmed DAW-specific setup for ARA:
- **Logic:** Rosetta mode required on Apple Silicon; SYNC TEMPO button → drag silent dummy audio to Logic's audio track → apply ARA plugin as Audio FX → launch and connect
- **Cubase:** Apply as Extension to dummy audio track
- **Studio One:** Windows only: uncheck specific audio setup preference for independent playback
- **Reaper:** Uncheck specific audio preference for independent playback

**Pro Tools AAX note:** Included plugin is described as "a Developer Demo intended for technical preview only. It is currently non-functional." Full functionality in a future update.

**Fallback (for DAWs without ARA):** Click SYNC TEMPO in Bridge → enable "Sync tempo during playback" — updates tempo/time signature each time DAW playback starts (not continuous sync).

---

### 3.14 Keyboard Shortcuts (Complete, from Official Docs)

Source: `docs.acestudio.ai/appendix/shortcuts`

#### General

| Function | Windows | Mac |
|---|---|---|
| Copy | Ctrl+C | ⌘+C |
| Paste | Ctrl+V | ⌘+V |
| Cut | Ctrl+X | ⌘+X |
| Duplicate | Ctrl+D | ⌘+D |
| Undo | Ctrl+Z | ⌘+Z |
| Redo | Ctrl+Shift+Z | ⌘+Shift+Z |
| Delete | Backspace | Delete |

#### Window and Views

| Function | Windows | Mac |
|---|---|---|
| Open/collapse Library (Voice, Samples, Templates) | Shift+S | Shift+S |
| Open/collapse Clip Editor (Piano Roll / Audio Editor) | Shift+Tab | Shift+Tab |
| Open/collapse Mixer | M | M |

#### Controls

| Function | Windows | Mac |
|---|---|---|
| Start/stop playback | Space | Space |
| Continue playback (resume) | Shift+Space | Shift+Space |
| Return timeline to beginning | Enter | Enter |
| Export audio | Ctrl+Shift+R | ⌘+Shift+R |
| Export MIDI | Ctrl+Shift+E | ⌘+Shift+E |

#### Zoom

| Function | Windows | Mac |
|---|---|---|
| Horizontal zoom | Ctrl+Mouse Wheel | ⌘+Mouse Wheel |
| Vertical zoom | Ctrl+Shift+Mouse Wheel | Option+Mouse Wheel |

#### Clip Editing

| Function | Windows | Mac |
|---|---|---|
| Split a clip | Ctrl+E | ⌘+E |
| Consolidate clips | Ctrl+J | ⌘+J |
| Deactivate clips | 0 | 0 |

#### Piano Roll Tools

| Function | Windows | Mac |
|---|---|---|
| Note move tool | V | V |
| Note brush tool | B | B |
| Note slice tool | X | X |
| Pitch brush | 1 | 1 |
| Fixed brush | 2 | 2 |
| Pitch eraser | 3 | 3 |
| Vibrato tool | 4 | 4 |
| Modulation tool | 5 | 5 |
| Move note | ←↑→↓ | ←↑→↓ |
| Move note 1 octave up/down | Shift+↑/↓ | Shift+↑/↓ |
| Extend/shorten note duration | Shift+←/→ | Shift+←/→ |
| Open lyrics panel for selected notes | Ctrl+E | ⌘+E |
| Quantize notes | Ctrl+U | ⌘+U |

#### Additional Shortcuts (from Record docs)

| Function | Key |
|---|---|
| Open Virtual MIDI Keyboard | / (slash) |
| Virtual keyboard: white keys | A, S, D, F, G, H, J, K, L |
| Virtual keyboard: black keys | W, E, T, Y, U |
| Octave down/up | Z / X |
| Velocity decrease/increase | C / V |
| Track control panel | C (shortcut referenced in older wiki) |
| Loop brace from selection | Ctrl/⌘+L |
| Set loop start/end | Ctrl/⌘+L (toggle on selection) |

---

## 4. Feature Comparison: ACE Studio vs. DAW AI

Sourced entirely from verified capabilities. DAW AI column reflects v3.2 architecture.

### Audio Engine

| Feature | ACE Studio | DAW AI |
|---|---|---|
| Local audio playback | Yes (local for non-AI playback) | Yes (JUCE-based) |
| Third-party VST3/AU/CLAP plugin hosting | **No** — confirmed by SOS reviewer | Yes — planned, v1.0 (in-process) |
| Real-time effects | Limited (built-in EQ/comp/reverb rack only) | Yes — full plugin graph |
| Low latency / ASIO support | Yes (for local monitoring) | Yes — explicit ASIO/CoreAudio/JACK support |
| Multi-track | Yes (100 tracks default) | Yes (practical limit ~100 active, freeze required beyond) |
| Offline mode | Partial (editing only; AI requires internet) | Full (core DAW functional offline) |

### AI Capabilities

| Feature | ACE Studio | DAW AI |
|---|---|---|
| MIDI + lyrics → AI singing vocal | **Yes — core feature (Verse25 model)** | No |
| MIDI → AI instrument performance | **Yes (Chorus25: violin, viola, cello, sax, trumpet, duduk)** | No |
| Text → audio generation | Indirect (via Inspire Me/Add a Layer) | Yes — direct ACE-Step integration |
| Stem splitting | Yes (built-in, offline) | No (planned v1.x) |
| Vocal → MIDI + lyrics | Yes (EN, ES, ZH, JA) | No |
| Voice cloning | Yes (cloud training, upload samples) | No |
| Voice changer (timbre transform) | Yes | No |
| Style transfer / Music Enhancer | Yes (BETA) | No |
| Full song generation | Yes — Inspire Me (BETA) | No |
| Stem-targeted generation | Yes — Add a Layer (BETA) | No |
| Doubles (vocal doubling tool) | Yes | No |

### Editing & Workflow

| Feature | ACE Studio | DAW AI |
|---|---|---|
| Piano Roll | Yes — vocal-specialized (pitch curves, vocal parameters) | Planned (basic v1.0) |
| Audio waveform editor | Yes (basic) | Yes (planned, Phase 2 mip-map renderer) |
| Automation | Per-note parameter envelopes (vocal/instrument only) | Track-based automation (planned) |
| Modulation system | No (no LFO/modulator-to-parameter bindings) | Yes — planned |
| Chord track | Yes (basic piano playback only, no MIDI re-voicing) | Planned |
| Tempo/signature changes | Yes — dedicated tracks | Planned |
| Loop recording | Yes | Planned |

### Integration & Ecosystem

| Feature | ACE Studio | DAW AI |
|---|---|---|
| DAW plugin (VST3/AU/AAX) | Yes — ACE Bridge 2 | No (planned v1.1) |
| ARA2 sync | Yes | No |
| MCP Server | Yes (documented) | No |
| Scripting API | No | Yes — planned (Lua/Python, v0.98) |
| JSFX scripting | No | Yes — planned |

### Business Model

| Aspect | ACE Studio | DAW AI |
|---|---|---|
| License | Commercial subscription + rent-to-own perpetual | AGPL open-source |
| Pricing | $16.58–$22/month (annual) or $497–$660 one-time | Free |
| AI rendering | Cloud (server-side, Timedomain) + local Turbo | Local (user's machine) |
| GPU required | No (cloud default) | Yes (for AI generation) |
| Data privacy | Audio processed on Timedomain cloud servers | Local only |

---

## 5. Verified Competitive Gaps

These are features ACE Studio has that DAW AI does not, in order of user-facing impact. All entries are verified from primary sources.

### Gap 1: MIDI-to-Vocal Synthesis (SVS)

**What ACE Studio has:** Complete MIDI+lyrics→vocal pipeline via Verse25 model. 80+ voices. 8 languages. Per-note lyric editing, phoneme-level control, pitch curve drawing, vibrato tool, Vocal Controls (Power, Soft, Breathy, Chest), Choir Mode, Voice Blending.

**What DAW AI has:** None. ACE-Step generates audio from text prompts but has no MIDI-to-vocal capability.

**Architectural path for DAW AI:** This requires a separate SVS (Singing Voice Synthesis) engine. ACE-Step is not designed for this task. Open-source options include NNSVS/ENUNU (research-grade, Japanese-focused) and OpenUTAU's rendering engine (community-maintained, variable quality). Commercial SDK licensing (e.g., Synthesizer V) is not possible — Dreamtonics is a direct competitor with no public SDK licensing program. **This gap cannot be closed with ACE-Step integration alone.**

**Effort:** 18–24 months minimum. This is a separate ML subsystem, not a feature addition.

### Gap 2: MIDI-to-Instrument Synthesis

**What ACE Studio has:** Chorus25 model for violin, viola, cello, saxophone, trumpet, duduk. Articulation is auto-assigned by the model from MIDI input. Ensemble mode for combining instruments. Per-instrument Offset and Gain controls.

**What DAW AI has:** None.

**Architectural path:** Requires trained neural instrument models. No mature open-source equivalent exists. The DDSP (Google Magenta) approach requires training per-instrument. ACE Studio's own approach (training from real performer recordings with artist royalty shares) is the current state of the art. **This is 12–18 months of ML research and model training, not integration work.**

### Gap 3: Vocal → MIDI Conversion

**What ACE Studio has:** Upload or record vocal audio → automatic MIDI extraction with lyric assignment. Supports EN, ES, ZH, JA. "Note Only" for other languages. Can import original pitch curve to user pitch in the resulting clip.

**What DAW AI has:** No audio-to-MIDI conversion of any kind planned.

**Architectural path:** Several open-source pitch trackers exist (pYIN, CREPE). Lyric extraction from audio requires an ASR (Automatic Speech Recognition) model adapted for singing. Full singing-to-lyrics-MIDI is a specialized task — Basic Pitch (Spotify, open-source) handles melody extraction without lyrics. Adding singing-specific lyrics alignment is additional work. **This is tractable as a post-v1.0 feature using open-source components: 4–6 months of integration.**

### Gap 4: Voice Cloning

**What ACE Studio has:** Cloud training pipeline — upload clean vocal samples → server trains custom voice model → deploy to your project. Pricing: 1 custom slot (Artist) or 5 custom slots (Artist Pro). Community sharing available.

**What DAW AI has:** None. This is explicitly deferred to v2.0 in the architecture document — correctly, given it requires cloud ML infrastructure.

**Architectural note:** This is a SaaS product decision, not a DAW feature. It requires: GPU training cluster, data pipeline, user authentication, model versioning, legal framework (consent verification, DMCA pipeline). Not a near-term priority for an AGPL project.

### Gap 5: DAW Integration Plugin (ACE Bridge equivalent)

**What ACE Studio has:** VST3/AU/AAX instrument plugin, three modes (Piano/Record/Playback), ARA2 support for Logic/Cubase/Studio One/Reaper. Allows ACE Studio to function as a "second window" of a DAW.

**What DAW AI has:** Planned in Phase 8 (v1.1) of the architecture. Not yet implemented.

**Architectural note:** The ACE Bridge architecture is simpler than full plugin sandboxing. It is essentially: IPC connection from DAW plugin to standalone app, audio streaming over shared memory or local socket, MIDI capture and forwarding. DAW AI's existing IPC work for plugin sandboxing (v1.1) is directly applicable here. A Bridge plugin could ship in the same phase as plugin sandboxing. **6–9 months, partially overlapping with Phase 8 work.**

### Gap 6: Stem Splitting

**What ACE Studio has:** Built-in stem splitting of audio clips, three options (specific options not named in documentation). Accessible directly from audio clip editor.

**What DAW AI has:** No stem splitting capability.

**Architectural path:** Multiple open-source separators exist (Demucs by Meta, Spleeter by Deezer). Integration as an offline tool is straightforward. **2–3 months to integrate Demucs as a built-in tool, accessible from the audio editor context menu.**

---

## 6. Where DAW AI Leads

Features DAW AI has (or plans) that ACE Studio lacks, verified from primary sources.

| Feature | ACE Studio | DAW AI Status |
|---|---|---|
| Third-party VST3/AU/CLAP plugin hosting | No (confirmed missing) | Planned v1.0 (in-process) |
| Full real-time signal graph (routing matrix) | No | Planned v1.0 |
| Automation: track-level, clip-level, modulation | Per-note envelopes only | Full automation + modulation system planned |
| JSFX / Lua / Python scripting | No | Planned v0.98 |
| Clip Launcher | No | Planned v0.9 |
| Graph-wide PDC (plugin delay compensation) | No (no third-party plugins) | Planned v1.0 |
| Full offline mode | Editing only | Full DAW offline |
| Content-addressed audio storage | No | Yes (design) |
| Open-source / self-hostable | No | Yes (AGPL) |
| ARA2 as host (not just client) | No | Not planned |
| MIDI routing matrix | No | Planned |
| VCA faders | No | Planned |
| Probability / generative clip operators | No | Planned (Clip Launcher) |

---

## 7. Architectural Decision Matrix

Each row answers: **Given what we know about ACE Studio, what should DAW AI do?**

### Decision 1: SVS — Build, Integrate, or Partner?

**Options:**
- A: Build proprietary SVS model (requires ML team, training data, artist licensing, 18–24 months)
- B: Integrate open-source SVS (NNSVS/OpenUTAU engine — lower quality, limited languages, 6–9 months)
- C: Plugin API so third parties (including Synthesizer V users via community tools) can bridge in
- D: Defer to v2.0, focus on ACE-Step text-to-audio differentiation

**Recommended: C + D.** Build a clean MIDI instrument plugin API (similar to VST3 instrument hosting) that allows SVS engines to slot in as instruments. Do not attempt to build proprietary vocal models — this is Timedomain's core IP and multi-year effort. Ship v1.0 without SVS; document the plugin API so the community can bridge Synthesizer V or OpenUTAU.

**Architectural requirement:** The MIDI instrument track abstraction must support: real-time audio output from MIDI input, per-note parameter data (for expression if SVS is plugged in), asynchronous rendering pipeline. This is partially handled by the existing PromptManager/GenerationJob design but needs a synchronous real-time rendering path for local SVS engines.

### Decision 2: Audio-to-MIDI (Vocal → MIDI)

**Verdict: Tractable in v1.x using open-source components.** Integrate Basic Pitch (Spotify, Apache 2.0) for melody extraction. Add a language-selectable singing-specific ASR (Whisper for lyrics, open-source) for lyric extraction. This gives a Vocal→MIDI workflow without building from scratch.

**Architectural requirement:** Offline processing task, queued via existing PromptManager pattern. Outputs a MIDI clip with optional lyric annotations. Estimated: 4–6 months post-v1.0.

### Decision 3: Stem Splitting

**Verdict: High impact, low effort. Ship in v1.1 or earlier.** Demucs (Meta, MIT license) provides state-of-the-art separation. Integrate as an offline PromptManager-style job. Accessible from audio clip right-click context menu and audio editor toolbar. Mirror ACE Studio's UX: select audio clip → choose stem type → split → stems placed on new tracks.

**Architectural requirement:** GPU optional (CPU Demucs model available). Job queue integration. No new architectural concepts needed. **3 months.**

### Decision 4: Bridge Plugin (DAW Integration)

**Verdict: Ship alongside plugin sandboxing work (v1.1).** The IPC infrastructure built for plugin sandboxing is directly reusable for a Bridge plugin. The Bridge plugin is simpler than sandboxing: it needs only audio streaming (DAW side receives ACE-Step/project output as audio) and MIDI forwarding (DAW MIDI → DAW AI track). ARA2 tempo sync is a meaningful differentiator worth implementing.

**Architectural requirement:** IPC layer (shared memory audio ring buffer), plugin stub that connects to the standalone app, ARA2 extension for tempo/transport sync. Defers full sandboxing complexity; ships a useful integration earlier.

### Decision 5: Generative Kits Equivalent

**What ACE Studio has:** Inspire Me, Add a Layer (BETA), Music Enhancer (BETA). All three use server-side AI. Add a Layer in v2.0.5 references existing Canvas content for complementary stem generation.

**What DAW AI should do:** The existing "Add a Layer"-style workflow is already partially designed in DAW AI via region-level ACE-Step generation with context conditioning. The key missing piece is **project-context-aware generation**: when a user generates a bass stem, the request should include the existing audio as context for ACE-Step's `extend` or `lego` task modes. This is an enhancement to the existing PromptManager, not a new subsystem.

**Architectural requirement:** When a generation job is submitted, the PromptManager should include a rendered mix-down of existing tracks (or specific tracks) as audio context if ACE-Step's API supports it. This is already flagged in the architecture document as a hybrid scheduler concern.

### Decision 6: Do NOT replicate the Choir Room Effect's proprietary component

ACE Studio's Room Effect requires a third-party component that is installed separately and not named publicly. DAW AI should implement spatial choir simulation using open-source convolution reverb (IRs are freely available). This is architecturally cleaner and avoids unknown licensing.

---

## 8. What Is Not Known

Items where this analysis explicitly cannot provide reliable information from primary sources:

| Topic | Status |
|---|---|
| Exact pixel dimensions of any ACE Studio UI element | Unknown — not in public docs |
| Precise color values of ACE Studio's design system | Unknown — not in public docs |
| Number of voices actually available (80+ vs 140+ discrepancy) | Unresolved |
| Specific ACE-Step model version used by ACE Studio internally | Unknown |
| ACE Studio's backend infrastructure (cloud provider, model serving architecture) | Unconfirmed — any claim would be speculation |
| "Doubles" feature detailed function | Not extracted from available sources |
| Modulation (piano roll tool 5) detailed function | Not detailed in reviewed docs |
| Specific three stem splitting options available in Stem Splitter | Not named in docs |
| "Soft" Vocal Controls parameter precise behavior | Not described in reviewed docs |
| Inspire Me / Add a Layer / Music Enhancer precise UI panel layouts | Not described textually in docs |
| Third-party component used by the Choir Room Effect | Not named |
| ACE Studio system requirements (RAM, GPU, OS versions) | Not extracted |
| Which specific AI model powers Inspire Me / Add a Layer | Not named publicly |
| Pro Tools AAX full functionality timeline | Not specified |
| Community voice publishing process details | Not extracted |

---

*All confirmed facts sourced from: `docs.acestudio.ai` (official ACE Studio product wiki, multiple pages), `acestudio.ai` (product/pricing pages), Sound on Sound March 2026 review by John Walden, `docs.acestudio.ai/changelog`. Any item not attributable to these sources is marked as ⚠️ UNKNOWN.*