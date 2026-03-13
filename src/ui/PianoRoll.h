#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Project.h"
#include "../engine/Transport.h"

class PianoRoll : public juce::Component,
                  public juce::Timer {
public:
    enum class Tool { Move, Brush, Slice, PitchBrush, FixedBrush, PitchEraser, Vibrato, Modulation };
    
    struct PitchPoint {
        double beatOffset;
        float semitones;
        bool isVoiceless;
    };
    
    struct PitchCurve {
        std::vector<PitchPoint> points;
        bool isEmpty() const { return points.empty(); }
        
        float interpolateAt(double beatOffset) const {
            if (points.empty()) return 0.0f;
            if (points.size() == 1) return points[0].semitones;
            
            for (size_t i = 0; i + 1 < points.size(); ++i) {
                if (beatOffset >= points[i].beatOffset && beatOffset < points[i + 1].beatOffset) {
                    float t = (float)((beatOffset - points[i].beatOffset) / 
                                     (points[i + 1].beatOffset - points[i].beatOffset));
                    return points[i].semitones + t * (points[i + 1].semitones - points[i].semitones);
                }
            }
            return points.back().semitones;
        }
        
        void addPoint(double beatOffset, float semitones, bool voiceless = false) {
            PitchPoint p;
            p.beatOffset = beatOffset;
            p.semitones = semitones;
            p.isVoiceless = voiceless;
            points.push_back(p);
            std::sort(points.begin(), points.end(),
                [](const PitchPoint& a, const PitchPoint& b) { return a.beatOffset < b.beatOffset; });
        }
        
        void removePointsNear(double beatOffset, double radius) {
            points.erase(
                std::remove_if(points.begin(), points.end(),
                    [beatOffset, radius](const PitchPoint& p) {
                        return std::abs(p.beatOffset - beatOffset) < radius;
                    }),
                points.end());
        }
    };
    
    struct VibratoParams {
        double startBeatOffset;
        double lengthBeats;
        float amplitude;
        float rate;
        float phase;
        bool isFixed;
    };
    
    struct Note {
        int id;
        int pitch;
        double startBeat;
        double durationBeats;
        juce::String lyric;
        juce::String language;
        bool isSelected;
        bool isVoiceless;
        PitchCurve aiPitchCurve;
        PitchCurve userPitchCurve;
        std::optional<VibratoParams> vibrato;
    };
    
    struct MidiClipData {
        std::vector<Note> notes;
    };

    PianoRoll(Project& project, Transport& transport)
        : project(project), transport(transport)
    {
        setOpaque(true);
        startTimer(30);
        
        addAndMakeVisible(toolbar);
        
        pointerTool.setButtonText("V");
        pointerTool.setTooltip("Select/Move (V)");
        pointerTool.setClickingTogglesState(true);
        pointerTool.setToggleState(true, juce::dontSendNotification);
        
        brushTool.setButtonText("B");
        brushTool.setTooltip("Brush/Draw (B)");
        brushTool.setClickingTogglesState(true);
        
        sliceTool.setButtonText("X");
        sliceTool.setTooltip("Slice (X)");
        sliceTool.setClickingTogglesState(true);
        
        pitchBrushTool.setButtonText("1");
        pitchBrushTool.setTooltip("Pitch Brush");
        pitchBrushTool.setClickingTogglesState(true);
        
        eraserTool.setButtonText("E");
        eraserTool.setTooltip("Eraser");
        eraserTool.setClickingTogglesState(true);
        
        quantizeButton.setButtonText("Q");
        quantizeButton.setTooltip("Quantize (Ctrl+U)");
        
        pointerTool.onClick = [this]() { setActiveTool(Tool::Move); };
        brushTool.onClick = [this]() { setActiveTool(Tool::Brush); };
        sliceTool.onClick = [this]() { setActiveTool(Tool::Slice); };
        pitchBrushTool.onClick = [this]() { setActiveTool(Tool::PitchBrush); };
        eraserTool.onClick = [this]() { setActiveTool(Tool::PitchEraser); };
        quantizeButton.onClick = [this]() { quantizeSelectedNotes(); };
        
        toolbar.addAndMakeVisible(pointerTool);
        toolbar.addAndMakeVisible(brushTool);
        toolbar.addAndMakeVisible(sliceTool);
        toolbar.addAndMakeVisible(pitchBrushTool);
        toolbar.addAndMakeVisible(eraserTool);
        toolbar.addAndMakeVisible(quantizeButton);
        
        snapCombo.addItem("Snap: 1/4", 1);
        snapCombo.addItem("Snap: 1/8", 2);
        snapCombo.addItem("Snap: 1/16", 3);
        snapCombo.addItem("Snap: 1/32", 4);
        snapCombo.addItem("Snap Off", 5);
        snapCombo.setSelectedId(2);
        toolbar.addAndMakeVisible(snapCombo);
    }

    ~PianoRoll() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xFF1A1A1A));
        
        drawPianoKeys(g);
        drawGrid(g);
        drawNotes(g);
        drawSelection(g);
        
        if (showPitchCurves) {
            drawPitchCurves(g);
        }
    }

    void resized() override
    {
        toolbar.setBounds(0, 0, getWidth(), 32);
        
        int toolX = 10;
        pointerTool.setBounds(toolX, 4, 28, 24);
        brushTool.setBounds(toolX + 30, 4, 28, 24);
        sliceTool.setBounds(toolX + 60, 4, 28, 24);
        pitchBrushTool.setBounds(toolX + 90, 4, 28, 24);
        eraserTool.setBounds(toolX + 120, 4, 28, 24);
        quantizeButton.setBounds(toolX + 160, 4, 28, 24);
        snapCombo.setBounds(toolX + 200, 4, 100, 24);
        
        noteArea.setBounds(PIANO_KEY_WIDTH, 32, getWidth() - PIANO_KEY_WIDTH, getHeight() - 32);
    }
    
    void setActiveTool(Tool tool) {
        activeTool = tool;
        pointerTool.setToggleState(tool == Tool::Move, juce::dontSendNotification);
        brushTool.setToggleState(tool == Tool::Brush, juce::dontSendNotification);
        sliceTool.setToggleState(tool == Tool::Slice, juce::dontSendNotification);
        pitchBrushTool.setToggleState(tool == Tool::PitchBrush, juce::dontSendNotification);
        eraserTool.setToggleState(tool == Tool::PitchEraser, juce::dontSendNotification);
    }
    
    void setTrackIndex(int index) { 
        trackIndex = index; 
        loadClipData();
        repaint(); 
    }
    
    void setClipData(MidiClipData* data) {
        clipData = data;
        repaint();
    }
    
    void setShowPitchCurves(bool show) {
        showPitchCurves = show;
        repaint();
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!noteArea.contains(e.getPosition())) return;
        
        auto pos = e.getPosition();
        int pitch = screenYToPitch(pos.y - 32);
        double beat = screenXToBeat(pos.x - PIANO_KEY_WIDTH);
        
        switch (activeTool) {
            case Tool::Move:
                handleMoveToolMouseDown(e, pos);
                break;
            case Tool::Brush:
                handleBrushToolMouseDown(e, pos, pitch, beat);
                break;
            case Tool::Slice:
                handleSliceToolMouseDown(pos, pitch, beat);
                break;
            case Tool::PitchEraser:
                handleEraserToolMouseDown(pos, pitch, beat);
                break;
            default:
                break;
        }
    }
    
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!noteArea.contains(e.getPosition())) return;
        
        auto pos = e.getPosition();
        
        switch (activeTool) {
            case Tool::Move:
                handleMoveToolMouseDrag(e, pos);
                break;
            case Tool::Brush:
                handleBrushToolMouseDrag(e, pos);
                break;
            case Tool::PitchBrush:
                handlePitchBrushMouseDrag(e, pos);
                break;
            default:
                break;
        }
    }
    
    void mouseUp(const juce::MouseEvent& e) override
    {
        isDragging = false;
        dragStartBeat = -1;
        selectedNotes.clear();
    }
    
    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress('v', juce::ModifierKeys::noModifiers, 0)) {
            setActiveTool(Tool::Move); return true;
        }
        if (key == juce::KeyPress('b', juce::ModifierKeys::noModifiers, 0)) {
            setActiveTool(Tool::Brush); return true;
        }
        if (key == juce::KeyPress('x', juce::ModifierKeys::noModifiers, 0)) {
            setActiveTool(Tool::Slice); return true;
        }
        if (key == juce::KeyPress('1', juce::ModifierKeys::noModifiers, 0)) {
            setActiveTool(Tool::PitchBrush); return true;
        }
        if (key == juce::KeyPress('e', juce::ModifierKeys::noModifiers, 0)) {
            setActiveTool(Tool::PitchEraser); return true;
        }
        
        if (key == juce::KeyPress::leftKey) {
            return moveNotesByBeats(-getGridSnap());
        }
        if (key == juce::KeyPress::rightKey) {
            return moveNotesByBeats(getGridSnap());
        }
        if (key == juce::KeyPress::upKey) {
            return moveNotesBySemitone(1);
        }
        if (key == juce::KeyPress::downKey) {
            return moveNotesBySemitone(-1);
        }
        
        if (key.isKeyCode(juce::KeyPress::upKey) && key.getModifiers().isShiftDown()) {
            return moveNotesBySemitone(12);
        }
        if (key.isKeyCode(juce::KeyPress::downKey) && key.getModifiers().isShiftDown()) {
            return moveNotesBySemitone(-12);
        }
        
        if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) {
            deleteSelectedNotes();
            return true;
        }
        
        if (key == juce::KeyPress('u', juce::ModifierKeys::ctrlModifier, 0)) {
            quantizeSelectedNotes();
            return true;
        }
        
        return false;
    }

private:
    static constexpr int PIANO_KEY_WIDTH = 60;
    
    void drawPianoKeys(juce::Graphics& g)
    {
        g.fillAll(juce::Colour(0xFF1A1A1A));
        
        for (int i = 0; i < 128; ++i) {
            int y = 32 + (127 - i) * keyHeight;
            bool isBlackKey = isMidiBlackKey(i);
            
            if (isBlackKey) {
                g.setColour(juce::Colour(0xFF0A0A0A));
                g.fillRect(0, y, PIANO_KEY_WIDTH - 10, keyHeight);
            } else {
                g.setColour(juce::Colour(0xFF2A2A2A));
                g.fillRect(0, y, PIANO_KEY_WIDTH, keyHeight);
                g.setColour(juce::Colour(0xFF3A3A3A));
                g.drawRect(0.0f, (float)y, (float)PIANO_KEY_WIDTH, (float)keyHeight, 1.0f);
            }
            
            if (i % 12 == 0) {
                g.setColour(isBlackKey ? juce::Colours::white : juce::Colours::grey);
                juce::String noteName = getMidiNoteName(i);
                g.setFont(juce::Font(9.0f));
                g.drawText(noteName, 4, y + 1, 50, 14, juce::Justification::centredLeft);
            }
        }
    }

    void drawGrid(juce::Graphics& g)
    {
        int startX = PIANO_KEY_WIDTH;
        
        for (int beat = 0; beat < numBeats; ++beat) {
            int x = startX + beat * pixelsPerBeat;
            bool isWholeBeat = (beat % 4 == 0);
            
            g.setColour(isWholeBeat ? juce::Colour(0xFF333333) : juce::Colour(0xFF252525));
            g.drawVerticalLine(x, 32.0f, (float)getHeight());
            
            for (int sub = 1; sub < 4; ++sub) {
                int subX = startX + beat * pixelsPerBeat + sub * pixelsPerBeat / 4;
                g.setColour(juce::Colour(0xFF202020));
                g.drawVerticalLine(subX, 32.0f, (float)getHeight());
            }
        }
        
        for (int i = 0; i < 128; ++i) {
            int y = 32 + (127 - i) * keyHeight;
            bool isBlackKey = isMidiBlackKey(i);
            
            g.setColour(isBlackKey ? juce::Colour(0xFF151515) : juce::Colour(0xFF1E1E1E));
            g.drawHorizontalLine(y, (float)startX, (float)getWidth());
        }
        
        g.setColour(juce::Colour(0xFF444444));
        g.drawHorizontalLine(32, 0, getWidth());
    }

    void drawNotes(juce::Graphics& g)
    {
        if (!clipData) return;
        
        for (const auto& note : clipData->notes) {
            int x = PIANO_KEY_WIDTH + (int)(note.startBeat * pixelsPerBeat);
            int y = 32 + (127 - note.pitch) * keyHeight;
            int w = (int)(note.durationBeats * pixelsPerBeat);
            int h = keyHeight - 1;
            
            if (x + w < PIANO_KEY_WIDTH || x > getWidth()) continue;
            if (y + h < 32 || y > getHeight()) continue;
            
            juce::Colour noteColour = getTrackColour().brighter(0.3f);
            
            if (note.isSelected) {
                g.setColour(noteColour);
            } else {
                g.setColour(noteColour.withAlpha(0.8f));
            }
            g.fillRoundedRectangle((float)x, (float)y + 1, (float)w - 1, (float)h - 1, 2.0f);
            
            g.setColour(juce::Colours::white.withAlpha(0.5f));
            g.drawRoundedRectangle((float)x, (float)y + 1, (float)w - 1, (float)h - 1, 2.0f, 1.0f);
            
            if (w > 20) {
                g.setColour(juce::Colours::white);
                g.setFont(juce::Font(9.0f));
                juce::String displayLyric = note.lyric.isEmpty() ? "_" : note.lyric;
                g.drawText(displayLyric, x + 2, y + 1, w - 4, h - 2, juce::Justification::centred, true);
            }
        }
    }
    
    void drawSelection(juce::Graphics& g)
    {
        if (isDragging && dragStartBeat >= 0) {
            double startBeat = juce::jmin(dragStartBeat, dragCurrentBeat);
            double endBeat = juce::jmax(dragStartBeat, dragCurrentBeat);
            
            int x = PIANO_KEY_WIDTH + (int)(startBeat * pixelsPerBeat);
            int w = (int)((endBeat - startBeat) * pixelsPerBeat);
            
            g.setColour(juce::Colour(0x400078D4));
            g.fillRect((float)x, 32.0f, (float)w, (float)(getHeight() - 32));
        }
    }
    
    void drawPitchCurves(juce::Graphics& g)
    {
        if (!showPitchCurves || !clipData) return;
        
        for (auto& note : clipData->notes) {
            int x = PIANO_KEY_WIDTH + (int)(note.startBeat * pixelsPerBeat);
            int y = 32 + (127 - note.pitch) * keyHeight;
            int w = (int)(note.durationBeats * pixelsPerBeat);
            int h = keyHeight;
            
            if (x + w < PIANO_KEY_WIDTH || x > getWidth()) continue;
            if (y + h < 32 || y > getHeight()) continue;
            
            float centerY = y + h / 2.0f;
            
            if (!note.aiPitchCurve.isEmpty()) {
                drawPitchCurve(g, note.aiPitchCurve, x, centerY, w, h, juce::Colour(0xFF3A5A3A), false);
            }
            
            if (!note.userPitchCurve.isEmpty()) {
                drawPitchCurve(g, note.userPitchCurve, x, centerY, w, h, juce::Colours::white.withAlpha(0.9f), true);
            }
            
            if (note.vibrato && note.vibrato->lengthBeats > 0.001) {
                drawVibratoCurve(g, *note.vibrato, x, centerY, w, h);
            }
        }
    }
    
    void drawPitchCurve(juce::Graphics& g, const PitchCurve& curve, int noteX, float centerY, int w, int h, juce::Colour colour, bool isUser) {
        juce::Path path;
        bool started = false;
        
        for (int px = 0; px < w; px += 2) {
            double beatOffset = (double)px / pixelsPerBeat;
            float dev = curve.interpolateAt(beatOffset);
            float y = centerY - dev * pixelsPerSemitone;
            
            if (!started) {
                path.startNewSubPath((float)(noteX + px), y);
                started = true;
            } else {
                path.lineTo((float)(noteX + px), y);
            }
        }
        
        g.setColour(colour);
        g.strokePath(path, juce::PathStrokeType(isUser ? 2.0f : 1.5f));
    }
    
    void drawVibratoCurve(juce::Graphics& g, const VibratoParams& v, int noteX, float centerY, int w, int h) {
        juce::Path path;
        bool started = false;
        
        int startX = (int)(v.startBeatOffset * pixelsPerBeat);
        int endX = startX + (int)(v.lengthBeats * pixelsPerBeat);
        
        for (int px = startX; px < endX && px < w; px += 2) {
            double elapsed = (double)(px - startX) / pixelsPerBeat;
            float phase = (float)(elapsed * v.rate * 2.0 * 3.14159) + v.phase;
            float dev = v.amplitude * std::sin(phase);
            float y = centerY - dev * pixelsPerSemitone;
            
            int drawX = noteX + px;
            if (drawX < PIANO_KEY_WIDTH) continue;
            
            if (!started) {
                path.startNewSubPath((float)drawX, y);
                started = true;
            } else {
                path.lineTo((float)drawX, y);
            }
        }
        
        g.setColour(juce::Colours::yellow.withAlpha(0.8f));
        g.strokePath(path, juce::PathStrokeType(2.0f));
    }

    bool isMidiBlackKey(int midiNote) const
    {
        int note = midiNote % 12;
        return (note == 1 || note == 3 || note == 6 || note == 8 || note == 10);
    }

    juce::String getMidiNoteName(int midiNote) const
    {
        static const char* noteNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        int octave = (midiNote / 12) - 1;
        int note = midiNote % 12;
        return juce::String(noteNames[note]) + juce::String(octave);
    }
    
    int screenYToPitch(int screenY) {
        return 127 - ((screenY - 32) / keyHeight);
    }
    
    double screenXToBeat(int screenX) {
        return (double)(screenX - PIANO_KEY_WIDTH) / pixelsPerBeat;
    }
    
    int pitchToScreenY(int pitch) {
        return 32 + (127 - pitch) * keyHeight;
    }
    
    double beatToScreenX(double beat) {
        return PIANO_KEY_WIDTH + beat * pixelsPerBeat;
    }
    
    double getGridSnap() {
        switch (snapCombo.getSelectedId()) {
            case 1: return 0.25;
            case 2: return 0.125;
            case 3: return 0.0625;
            case 4: return 0.03125;
            default: return 0.0;
        }
    }
    
    double snapToGrid(double beat) {
        double snap = getGridSnap();
        if (snap <= 0.0) return beat;
        return std::round(beat / snap) * snap;
    }
    
    void loadClipData() {
        clipData = nullptr;
    }
    
    juce::Colour getTrackColour() {
        return juce::Colour(0xFF4A9EFF);
    }
    
    void handleMoveToolMouseDown(const juce::MouseEvent& e, juce::Point<int> pos) {
        Note* hit = hitTestNote(pos.x, pos.y - 32);
        
        if (hit) {
            if (!e.mods.isShiftDown()) {
                clearSelection();
            }
            hit->isSelected = true;
            selectedNotes.push_back(hit);
            isDragging = true;
            dragStartBeat = hit->startBeat;
            dragStartPitch = hit->pitch;
            dragStartX = pos.x;
            dragStartY = pos.y;
        } else {
            if (!e.mods.isShiftDown()) {
                clearSelection();
            }
            isDragging = true;
            dragStartBeat = snapToGrid(screenXToBeat(pos.x - PIANO_KEY_WIDTH));
            dragCurrentBeat = dragStartBeat;
        }
        repaint();
    }
    
    void handleMoveToolMouseDrag(const juce::MouseEvent& e, juce::Point<int> pos) {
        if (!isDragging) return;
        
        double deltaBeat = screenXToBeat(pos.x - PIANO_KEY_WIDTH) - screenXToBeat(dragStartX - PIANO_KEY_WIDTH);
        int deltaPitch = screenYToPitch(dragStartY - 32) - screenYToPitch(pos.y - 32);
        
        for (auto note : selectedNotes) {
            note->startBeat = snapToGrid(dragStartBeat + deltaBeat);
            note->pitch = juce::jlimit(0, 127, dragStartPitch + deltaPitch);
        }
        
        dragCurrentBeat = screenXToBeat(pos.x - PIANO_KEY_WIDTH);
        repaint();
    }
    
    void handleBrushToolMouseDown(const juce::MouseEvent& e, juce::Point<int> pos, int pitch, double beat) {
        if (!clipData) {
            clipData = &currentClipData;
        }
        
        beat = snapToGrid(beat);
        
        Note newNote;
        newNote.id = nextNoteId++;
        newNote.pitch = pitch;
        newNote.startBeat = beat;
        newNote.durationBeats = 0.5;
        newNote.lyric = "";
        newNote.language = "en";
        newNote.isSelected = false;
        newNote.isVoiceless = false;
        
        clipData->notes.push_back(newNote);
        
        isDragging = true;
        dragStartBeat = beat;
        dragCurrentBeat = beat;
        
        repaint();
    }
    
    void handleBrushToolMouseDrag(const juce::MouseEvent& e, juce::Point<int> pos) {
        if (!isDragging || !clipData) return;
        
        double beat = snapToGrid(screenXToBeat(pos.x - PIANO_KEY_WIDTH));
        
        if (!clipData->notes.empty()) {
            Note& lastNote = clipData->notes.back();
            if (std::abs(lastNote.startBeat - beat) > 0.01) {
                Note newNote;
                newNote.id = nextNoteId++;
                newNote.pitch = lastNote.pitch;
                newNote.startBeat = beat;
                newNote.durationBeats = 0.5;
                newNote.lyric = "";
                newNote.language = "en";
                newNote.isSelected = false;
                newNote.isVoiceless = false;
                
                clipData->notes.push_back(newNote);
            }
        }
        
        repaint();
    }
    
    void handleSliceToolMouseDown(juce::Point<int> pos, int pitch, double beat) {
        if (!clipData) return;
        
        beat = snapToGrid(beat);
        
        for (auto& note : clipData->notes) {
            if (note.pitch == pitch && beat >= note.startBeat && beat < note.startBeat + note.durationBeats) {
                double originalDuration = note.durationBeats;
                note.durationBeats = beat - note.startBeat;
                
                if (originalDuration - note.durationBeats > 0.05) {
                    Note newNote;
                    newNote.id = nextNoteId++;
                    newNote.pitch = note.pitch;
                    newNote.startBeat = beat;
                    newNote.durationBeats = originalDuration - note.durationBeats;
                    newNote.lyric = note.lyric;
                    newNote.language = note.language;
                    newNote.isSelected = false;
                    newNote.isVoiceless = note.isVoiceless;
                    
                    clipData->notes.push_back(newNote);
                }
                break;
            }
        }
        
        repaint();
    }
    
    void handleEraserToolMouseDown(juce::Point<int> pos, int pitch, double beat) {
        if (!clipData) return;
        
        for (auto it = clipData->notes.begin(); it != clipData->notes.end(); ++it) {
            if (it->pitch == pitch && beat >= it->startBeat && beat < it->startBeat + it->durationBeats) {
                clipData->notes.erase(it);
                break;
            }
        }
        
        repaint();
    }
    
    void handlePitchBrushMouseDrag(const juce::MouseEvent& e, juce::Point<int> pos) {
    }
    
    Note* hitTestNote(int x, int y) {
        if (!clipData) return nullptr;
        
        double beat = screenXToBeat(x - PIANO_KEY_WIDTH);
        int pitch = screenYToPitch(y - 32);
        
        for (auto& note : clipData->notes) {
            if (note.pitch == pitch && beat >= note.startBeat && beat < note.startBeat + note.durationBeats) {
                return &note;
            }
        }
        
        return nullptr;
    }
    
    void clearSelection() {
        if (!clipData) return;
        for (auto& note : clipData->notes) {
            note.isSelected = false;
        }
        selectedNotes.clear();
    }
    
    void deleteSelectedNotes() {
        if (!clipData) return;
        
        clipData->notes.erase(
            std::remove_if(clipData->notes.begin(), clipData->notes.end(),
                [](const Note& n) { return n.isSelected; }),
            clipData->notes.end());
        
        selectedNotes.clear();
        repaint();
    }
    
    bool moveNotesByBeats(double deltaBeat) {
        if (selectedNotes.empty()) return false;
        
        for (auto note : selectedNotes) {
            note->startBeat = snapToGrid(note->startBeat + deltaBeat);
            note->startBeat = juce::jmax(0.0, note->startBeat);
        }
        
        repaint();
        return true;
    }
    
    bool moveNotesBySemitone(int deltaSemitone) {
        if (selectedNotes.empty()) return false;
        
        for (auto note : selectedNotes) {
            note->pitch = juce::jlimit(0, 127, note->pitch + deltaSemitone);
        }
        
        repaint();
        return true;
    }
    
    void quantizeSelectedNotes() {
        if (!clipData || selectedNotes.empty()) return;
        
        double snap = getGridSnap();
        if (snap <= 0.0) return;
        
        for (auto note : selectedNotes) {
            note->startBeat = std::round(note->startBeat / snap) * snap;
        }
        
        repaint();
    }

    void timerCallback() override
    {
    }

    Project& project;
    Transport& transport;
    int trackIndex = 0;
    int keyHeight = 12;
    int pixelsPerBeat = 40;
    int pixelsPerSemitone = 8;
    int numBeats = 64;
    
    Tool activeTool = Tool::Move;
    bool showPitchCurves = false;
    
    juce::Component toolbar;
    juce::ToggleButton pointerTool, brushTool, sliceTool, pitchBrushTool, eraserTool;
    juce::TextButton quantizeButton;
    juce::ComboBox snapCombo;
    
    MidiClipData* clipData = nullptr;
    MidiClipData currentClipData;
    
    int nextNoteId = 1;
    
    bool isDragging = false;
    double dragStartBeat = -1;
    double dragCurrentBeat = 0;
    int dragStartPitch = 60;
    int dragStartX = 0;
    int dragStartY = 0;
    
    std::vector<Note*> selectedNotes;
    
    juce::Rectangle<int> noteArea;
};
