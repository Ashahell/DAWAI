#pragma once

#include <juce_core/juce_core.h>
#include <vector>

struct ChordSymbol {
    int root;
    enum class Quality {
        Major, Minor, Dominant7, Major7, Minor7,
        Sus2, Sus4, Dim, Aug, HalfDim7, Dim7
    };
    Quality quality = Quality::Major;
    int bass;
    
    ChordSymbol() : root(0), bass(-1) {}
    ChordSymbol(int r, Quality q, int b = -1) : root(r), quality(q), bass(b) {}
    
    std::vector<int> getVoicing() const {
        static const std::map<Quality, std::vector<int>> intervals = {
            { Quality::Major,       {0, 4, 7} },
            { Quality::Minor,       {0, 3, 7} },
            { Quality::Dominant7,   {0, 4, 7, 10} },
            { Quality::Major7,      {0, 4, 7, 11} },
            { Quality::Minor7,       {0, 3, 7, 10} },
            { Quality::Sus2,         {0, 2, 7} },
            { Quality::Sus4,          {0, 5, 7} },
            { Quality::Dim,           {0, 3, 6} },
            { Quality::Aug,           {0, 4, 8} },
            { Quality::HalfDim7,      {0, 3, 6, 10} },
            { Quality::Dim7,         {0, 3, 6, 9} }
        };
        std::vector<int> notes;
        int baseNote = 60 + root;
        auto it = intervals.find(quality);
        if (it != intervals.end()) {
            for (int interval : it->second) {
                notes.push_back(baseNote + interval);
            }
        }
        if (bass >= 0) {
            notes.insert(notes.begin(), 48 + bass);
        }
        return notes;
    }
    
    juce::String toString() const {
        static const char* roots[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
        static const std::map<Quality, juce::String> qualNames = {
            {Quality::Major, ""}, {Quality::Minor, "m"}, {Quality::Dominant7, "7"},
            {Quality::Major7, "maj7"}, {Quality::Minor7, "m7"},
            {Quality::Sus2, "sus2"}, {Quality::Sus4, "sus4"},
            {Quality::Dim, "dim"}, {Quality::Aug, "aug"},
            {Quality::HalfDim7, "m7b5"}, {Quality::Dim7, "dim7"}
        };
        juce::String result = roots[root % 12];
        auto it = qualNames.find(quality);
        if (it != qualNames.end()) {
            result += it->second;
        }
        if (bass >= 0 && bass != root) {
            result += "/" + juce::String(roots[bass % 12]);
        }
        return result;
    }
};

struct ChordEvent {
    double startBeat;
    double durationBeats;
    ChordSymbol chord;
};

class ChordTrack {
public:
    std::vector<ChordEvent> events;
    bool enabled = true;
    
    ChordTrack() {
        addDefaultChord();
    }
    
    void addDefaultChord() {
        ChordEvent event;
        event.startBeat = 0.0;
        event.durationBeats = 4.0;
        event.chord = ChordSymbol(0, ChordSymbol::Quality::Major);
        events.push_back(event);
    }
    
    const ChordEvent* getChordAtBeat(double beat) const {
        for (const auto& e : events) {
            if (beat >= e.startBeat && beat < e.startBeat + e.durationBeats) {
                return &e;
            }
        }
        return nullptr;
    }
    
    void addChord(double startBeat, const ChordSymbol& chord, double durationBeats) {
        ChordEvent event;
        event.startBeat = startBeat;
        event.durationBeats = durationBeats;
        event.chord = chord;
        events.push_back(event);
        sortEvents();
    }
    
    void removeChordAt(double beat) {
        events.erase(
            std::remove_if(events.begin(), events.end(),
                [beat](const ChordEvent& e) {
                    return beat >= e.startBeat && beat < e.startBeat + e.durationBeats;
                }),
            events.end());
    }
    
    void clear() {
        events.clear();
    }

private:
    void sortEvents() {
        std::sort(events.begin(), events.end(),
            [](const ChordEvent& a, const ChordEvent& b) {
                return a.startBeat < b.startBeat;
            });
    }
};

class ChordTrackComponent : public juce::Component {
public:
    ChordTrackComponent(ChordTrack& track, std::function<void(double)> onChordChange)
        : chordTrack(track), onChordChangeCallback(onChordChange)
    {
        setSize(800, 30);
    }
    
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xFF1A2A1A));
        
        for (const auto& event : chordTrack.events) {
            int x1 = beatToScreenX(event.startBeat);
            int x2 = beatToScreenX(event.startBeat + event.durationBeats);
            
            g.setColour(juce::Colour(0xFF2A4A2A));
            g.fillRect(x1, 2, x2 - x1, getHeight() - 4);
            
            g.setColour(juce::Colours::lightgreen.withAlpha(0.7f));
            g.drawRect((float)x1, 2.0f, (float)(x2 - x1), (float)getHeight() - 4, 1.0f);
            
            if (x2 - x1 > 30) {
                g.setColour(juce::Colours::white);
                g.setFont(juce::Font(11.0f));
                g.drawText(event.chord.toString(),
                          x1 + 4, 0, x2 - x1 - 8, getHeight(),
                          juce::Justification::centredLeft, true);
            }
        }
    }
    
    void resized() override {
    }
    
    void mouseDoubleClick(const juce::MouseEvent& e) override {
        double beat = screenXToBeat(e.x);
        showChordPicker(beat);
    }
    
    void mouseDown(const juce::MouseEvent& e) override {
        ChordEvent* hit = hitTestChord(e.x);
        if (hit && e.mods.isRightButtonDown()) {
            showChordContextMenu(hit, e.getScreenPosition());
        }
    }

private:
    int beatToScreenX(double beat) const {
        return 60 + (int)(beat * pixelsPerBeat);
    }
    
    double screenXToBeat(int x) const {
        return (double)(x - 60) / pixelsPerBeat;
    }
    
    ChordEvent* hitTestChord(int x) {
        double beat = screenXToBeat(x);
        for (auto& event : chordTrack.events) {
            if (beat >= event.startBeat && beat < event.startBeat + event.durationBeats) {
                return &event;
            }
        }
        return nullptr;
    }
    
    void showChordPicker(double beat) {
        juce::AlertWindow* aw = new juce::AlertWindow("Add Chord", "", juce::MessageBoxIconType::NoIcon);
        aw->addButton("C Major", 0);
        aw->addButton("C Minor", 1);
        aw->addButton("C7", 2);
        aw->addButton("Cmaj7", 3);
        aw->addButton("Cm7", 4);
        aw->addButton("D Major", 5);
        aw->addButton("Cancel", 100);
        
        aw->enterModalState(true, juce::ModalCallbackFunction::create(
            [this, beat, aw](int result, juce::AlertWindow*) {
                if (result < 100) {
                    ChordSymbol::Quality q = ChordSymbol::Quality::Major;
                    int root = result;
                    if (result == 1) { root = 0; q = ChordSymbol::Quality::Minor; }
                    else if (result == 2) { root = 0; q = ChordSymbol::Quality::Dominant7; }
                    else if (result == 3) { root = 0; q = ChordSymbol::Quality::Major7; }
                    else if (result == 4) { root = 0; q = ChordSymbol::Quality::Minor7; }
                    else if (result == 5) { root = 2; }
                    
                    ChordSymbol chord(root, q);
                    chordTrack.addChord(beat, chord, 4.0);
                    repaint();
                    if (onChordChangeCallback) onChordChangeCallback(beat);
                }
            }), true);
    }
    
    void showChordContextMenu(ChordEvent* event, juce::Point<int> screenPos) {
        juce::PopupMenu menu;
        menu.addItem(1, "Delete Chord");
        menu.addItem(2, "Edit Chord");
        
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(juce::Rectangle<int>(screenPos, {1,1})),
            [this, event](int result) {
                if (result == 1) {
                    chordTrack.removeChordAt(event->startBeat);
                    repaint();
                }
            });
    }
    
    ChordTrack& chordTrack;
    std::function<void(double)> onChordChangeCallback;
    int pixelsPerBeat = 40;
};
