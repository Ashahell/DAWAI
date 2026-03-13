#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "../project/Project.h"
#include "../engine/Transport.h"
#include "../engine/AudioManager.h"
#include "../engine/AudioSettings.h"
#include "../engine/AudioEngine.h"
#include "../app/DawLogger.h"
#include "../app/Constants.h"
#include "TimelineView.h"
#include "SessionView.h"
#include "MixerConsole.h"
#include "PianoRoll.h"
#include "ClipEditorContainer.h"
#include "GlobalTracksPanel.h"
#include "PromptPanel.h"

// CRITICAL FIX: Helper to force string uniqueness and prevent sharing
inline juce::String makeUniqueString(const char* text)
{
    // Force allocation of new string data to prevent reference counting issues
    return juce::String(text);
}

class TransportControlsComponent : public juce::Component, private juce::Timer {
public:
    TransportControlsComponent(Transport& transport)
        : transport(transport)
    {
        setOpaque(true);
        setBufferedToImage(false);
        
        // CRITICAL FIX: Initialize each button in separate scope with unique names
        // This prevents JUCE's internal string caching from sharing data
        
        {
            auto text = juce::String::fromUTF8("\xE2\x8F\xAE"); // ⏮
            rewindButton.setButtonText(text);
            rewindButton.setComponentID("RewindButton");
            rewindButton.setName("RewindButton");
            rewindButton.setTooltip("Return to beginning (Enter)");
            rewindButton.onClick = [this, &transport]() { transport.rewind(); };
            addAndMakeVisible(rewindButton);
        }
        
        {
            auto text = juce::String::fromUTF8("\xE2\x96\xB6"); // ▶
            playButton.setButtonText(text);
            playButton.setComponentID("PlayButton");
            playButton.setName("PlayButton");
            playButton.setTooltip("Play/Stop (Space)");
            playButton.onClick = [this, &transport]() { 
                if (transport.isPlaying()) {
                    transport.stop();
                }
                else {
                    // 1. Rebuild the audio graph (set by MainWindow).
                    if (onPlaybackStartCallback)
                        onPlaybackStartCallback();

                    // 2. FIX: Apply the current track/clip selection to the engine
                    //    so only selected content plays. Must happen AFTER the graph
                    //    rebuild above (which replaces all AudioClipPlayer nodes) and
                    //    BEFORE transport.setPlaying() so the engine has the right
                    //    mute state from the very first audio callback.
                    if (onApplySelectionCallback)
                        onApplySelectionCallback();

                    transport.setPosition(0);
                    transport.setPlaying(true);
                }
            };
            addAndMakeVisible(playButton);
        }
        
        {
            auto text = juce::String::fromUTF8("\xE2\x96\xA0"); // ■
            stopButton.setButtonText(text);
            stopButton.setComponentID("StopButton");
            stopButton.setName("StopButton");
            stopButton.setTooltip("Stop");
            stopButton.onClick = [this, &transport]() { transport.stop(); };
            addAndMakeVisible(stopButton);
        }
        
        {
            auto text = juce::String::fromUTF8("\xE2\x8F\xAD"); // ⏭
            continueButton.setButtonText(text);
            continueButton.setComponentID("ContinueButton");
            continueButton.setName("ContinueButton");
            continueButton.setTooltip("Continue from last position (Shift+Space)");
            continueButton.onClick = [this, &transport]() { transport.setPlaying(true); };
            addAndMakeVisible(continueButton);
        }
        
        {
            auto text = juce::String::fromUTF8("\xE2\x96\xAA"); // ○
            recordButton.setButtonText(text);
            recordButton.setComponentID("RecordButton");
            recordButton.setName("RecordButton");
            recordButton.setTooltip("Record (R)");
            recordButton.setColour(juce::TextButton::buttonColourId, juce::Colours::red);
            recordButton.onClick = [this, &transport]() { transport.setRecording(!transport.isRecording()); };
            addAndMakeVisible(recordButton);
        }
        
        {
            auto text = juce::String::fromUTF8("\xF0\x9F\x94\x81"); // 🔁
            loopButton.setButtonText(text);
            loopButton.setComponentID("LoopButton");
            loopButton.setName("LoopButton");
            loopButton.setTooltip("Loop (L)");
            loopButton.setClickingTogglesState(true);
            loopButton.setColour(juce::TextButton::buttonColourId, juce::Colours::grey);
            loopButton.onClick = [this, &transport]() { 
                transport.setLoopEnabled(loopButton.getToggleState()); 
            };
            addAndMakeVisible(loopButton);
        }
        
        {
            auto text = juce::String::fromUTF8("\xF0\x9F\x94\x94"); // 🔔
            metronomeButton.setButtonText(text);
            metronomeButton.setComponentID("MetronomeButton");
            metronomeButton.setName("MetronomeButton");
            metronomeButton.setTooltip("Metronome (M)");
            metronomeButton.setClickingTogglesState(true);
            metronomeButton.setToggleState(true, juce::dontSendNotification);
            metronomeButton.setColour(juce::TextButton::buttonColourId, juce::Colours::grey);
            metronomeButton.onClick = [this, &transport]() { 
                transport.setMetronomeEnabled(metronomeButton.getToggleState()); 
            };
            addAndMakeVisible(metronomeButton);
        }

        // Time display
        timeDisplay.setJustification(juce::Justification::centred);
        timeDisplay.setReadOnly(true);
        timeDisplay.setComponentID("TimeDisplay");
        timeDisplay.setName("TimeDisplay");
        timeDisplay.setColour(juce::TextEditor::backgroundColourId, juce::Colours::black);
        timeDisplay.setColour(juce::TextEditor::textColourId, juce::Colours::green);
        timeDisplay.setFont(juce::Font(16.0f));
        timeDisplay.setInterceptsMouseClicks(false, false);
        timeDisplay.setBufferedToImage(false);
        addAndMakeVisible(timeDisplay);

        // Labels with unique IDs and forced string copying
        {
            auto text = makeUniqueString("BPM");
            tempoLabel.setText(text, juce::dontSendNotification);
            tempoLabel.setComponentID("TempoLabel");
            tempoLabel.setName("TempoLabel");
            tempoLabel.setJustificationType(juce::Justification::centred);
            tempoLabel.setFont(juce::Font(11.0f));
            tempoLabel.setInterceptsMouseClicks(false, false);
            tempoLabel.setBufferedToImage(false);
            tempoLabel.setPaintingIsUnclipped(true);
            addAndMakeVisible(tempoLabel);
        }

        tempoSlider.setRange(AudioSettings::getInstance().getMinTempo(), 
                            AudioSettings::getInstance().getMaxTempo(), 0.1);
        tempoSlider.setValue(transport.getTempo());
        tempoSlider.setComponentID("TempoSlider");
        tempoSlider.setName("TempoSlider");
        tempoSlider.setTooltip("Tempo - drag or double-click to edit");
        tempoSlider.onValueChange = [this, &transport]() {
            transport.setTempo(tempoSlider.getValue());
        };
        addAndMakeVisible(tempoSlider);

        {
            auto text = makeUniqueString("4/4");
            timeSigLabel.setText(text, juce::dontSendNotification);
            timeSigLabel.setComponentID("TimeSigLabel");
            timeSigLabel.setName("TimeSigLabel");
            timeSigLabel.setJustificationType(juce::Justification::centred);
            timeSigLabel.setFont(juce::Font(11.0f));
            timeSigLabel.setTooltip("Time Signature");
            timeSigLabel.setInterceptsMouseClicks(false, false);
            timeSigLabel.setBufferedToImage(false);
            timeSigLabel.setPaintingIsUnclipped(true);
            addAndMakeVisible(timeSigLabel);
        }
        
        {
            auto text = makeUniqueString("Time Sig");
            timeSigButton.setButtonText(text);
            timeSigButton.setComponentID("TimeSigButton");
            timeSigButton.setName("TimeSigButton");
            timeSigButton.setClickingTogglesState(true);
            addAndMakeVisible(timeSigButton);
        }

        startTimer(100);
    }

    ~TransportControlsComponent() override {
        stopTimer();
    }

    void resized() override
    {
        auto area = getLocalBounds();
        area.removeFromTop(6);
        area.removeFromBottom(6);
        area.removeFromLeft(10);
        area.removeFromRight(10);

        auto buttonHeight = 40;
        auto buttonWidth = 60;

        rewindButton.setBounds(area.getX(), area.getY(), buttonWidth, buttonHeight);
        playButton.setBounds(rewindButton.getRight() + 2, area.getY(), buttonWidth, buttonHeight);
        stopButton.setBounds(playButton.getRight() + 2, area.getY(), buttonWidth, buttonHeight);
        continueButton.setBounds(stopButton.getRight() + 2, area.getY(), buttonWidth, buttonHeight);
        recordButton.setBounds(continueButton.getRight() + 10, area.getY(), buttonWidth, buttonHeight);
        loopButton.setBounds(recordButton.getRight() + 10, area.getY(), buttonWidth, buttonHeight);
        metronomeButton.setBounds(loopButton.getRight() + 10, area.getY(), buttonWidth, buttonHeight);

        int timeDisplayWidth = 140;
        timeDisplay.setBounds(area.getRight() - timeDisplayWidth, area.getY(), timeDisplayWidth, buttonHeight);

        int tempoWidth = 120;
        int tempoSliderY = area.getY() + 6;
        tempoSlider.setBounds(area.getRight() - timeDisplayWidth - tempoWidth - 20, tempoSliderY, tempoWidth, buttonHeight - 12);
        
        tempoLabel.repaint();
        tempoLabel.setBounds(tempoSlider.getX(), area.getY() + 2, tempoWidth, 12);
        tempoLabel.repaint();

        int timeSigWidth = 60;
        timeSigButton.setBounds(tempoSlider.getX() - timeSigWidth - 10, area.getY(), timeSigWidth, buttonHeight);
        
        timeSigLabel.repaint();
        timeSigLabel.setBounds(timeSigButton.getX(), area.getY() + 2, timeSigWidth, 12);
        timeSigLabel.repaint();
    }

private:
    void timerCallback() override
    {
        if (!isShowing() || !isVisible()) return;
        
        double seconds = transport.getDisplayTimeSeconds();
        double bpm = transport.getTempo();
        double beatsPerSecond = bpm / 60.0;
        double totalBeats = seconds * beatsPerSecond;
        
        int beats = (int)totalBeats % 4 + 1;
        int bars = (int)(totalBeats / 4) + 1;
        int ticks = (int)((totalBeats - floor(totalBeats)) * 480);
        
        juce::String timeStr = juce::String::formatted("%03d:%01d.%03d", bars, beats, ticks);
        
        if (timeDisplay.getText() != timeStr) {
            timeDisplay.setText(timeStr, juce::dontSendNotification);
        }

        bool isPlaying = transport.isPlaying();
        juce::String playText = isPlaying ? "[]" : ">"; 
        if (playButton.getButtonText() != playText) {
            playButton.setButtonText(playText);
        }
        
        juce::Colour playColour = isPlaying ? juce::Colours::green : juce::Colours::grey;
        if (playButton.findColour(juce::TextButton::buttonColourId) != playColour) {
            playButton.setColour(juce::TextButton::buttonColourId, playColour);
        }

        bool isRecording = transport.isRecording();
        juce::Colour recordColour = isRecording ? juce::Colours::red : juce::Colours::red.withAlpha(0.4f);
        if (recordButton.findColour(juce::TextButton::buttonColourId) != recordColour) {
            recordButton.setColour(juce::TextButton::buttonColourId, recordColour);
        }

        bool isLooping = transport.isLoopEnabled();
        juce::Colour loopColour = isLooping ? juce::Colours::orange : juce::Colours::grey;
        if (loopButton.findColour(juce::TextButton::buttonColourId) != loopColour) {
            loopButton.setColour(juce::TextButton::buttonColourId, loopColour);
        }
        
        bool isMetronomeOn = transport.isMetronomeEnabled();
        metronomeButton.setToggleState(isMetronomeOn, juce::dontSendNotification);
        juce::Colour metroColour = isMetronomeOn ? juce::Colours::yellow : juce::Colours::grey;
        if (metronomeButton.findColour(juce::TextButton::buttonColourId) != metroColour) {
            metronomeButton.setColour(juce::TextButton::buttonColourId, metroColour);
        }
    }

    Transport& transport;
    juce::TextButton rewindButton, playButton, stopButton, continueButton, recordButton;
    juce::TextButton loopButton, metronomeButton;
    juce::TextEditor timeDisplay;
    juce::Label tempoLabel, timeSigLabel;
    juce::Slider tempoSlider;
    juce::TextButton timeSigButton;
public:
    std::function<void()> onPlaybackStartCallback;  // Callback for when play starts
    // FIX: called after graph rebuild, before transport starts — applies the
    // current track/clip selection to the audio engine so only selected
    // tracks/clips are heard. Set by DAWLayout constructor.
    std::function<void()> onApplySelectionCallback;
private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransportControlsComponent)
};

class TrackListComponent : public juce::Component, public juce::ListBoxModel {
public:
    TrackListComponent(Project& project)
        : project(project), listBox("Track List", this)
    {
        setOpaque(true);
        setBufferedToImage(false);
        
        listBox.setRowHeight(40);
        listBox.setColour(juce::ListBox::backgroundColourId, juce::Colours::darkgrey);
        listBox.setColour(juce::ListBox::outlineColourId, juce::Colours::black);
        listBox.setMultipleSelectionEnabled(false);
        listBox.setBufferedToImage(false);
        addAndMakeVisible(listBox);
    }

    void setOnSelectionChanged(std::function<void(int)> callback) {
        selectionChangedCallback = callback;
    }

    int getNumRows() override
    {
        return project.getNumTracks();
    }

    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override
    {
        if (rowIsSelected) {
            g.fillAll(juce::Colours::blue.withAlpha(0.3f));
        }

        auto track = project.getTrack(rowNumber);
        if (track.isValid()) {
            // CRITICAL FIX: Force string copies to prevent sharing
            juce::String name = juce::String(track.getProperty("name", "Track " + juce::String(rowNumber + 1)).toString().getCharPointer());
            juce::String type = juce::String(track.getProperty("type", "Audio").toString().getCharPointer());

            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(14.0f));
            g.drawText(name, 10, 5, width - 20, 15, juce::Justification::centredLeft);

            g.setColour(juce::Colours::grey);
            g.setFont(juce::Font(10.0f));
            g.drawText(type, 10, 22, width - 20, 15, juce::Justification::centredLeft);
        }
    }

    void listBoxItemClicked(int rowNumber, const juce::MouseEvent& e) override
    {
        listBox.selectRow(rowNumber, false, false);
        if (selectionChangedCallback) {
            selectionChangedCallback(rowNumber);
        }
        
        if (e.mods.isRightButtonDown()) {
            showContextMenu(rowNumber);
        }
    }

    void selectedRowsChanged(int lastSelectedRow) override {
        if (selectionChangedCallback) {
            selectionChangedCallback(lastSelectedRow);
        }
    }

    void showContextMenu(int row)
    {
        juce::PopupMenu menu;
        menu.addItem(1, "Rename Track");
        menu.addItem(2, "Delete Track");
        menu.addSeparator();
        menu.addItem(3, "Change Color");
        menu.addSeparator();
        menu.addItem(4, "Add Audio Track Above");
        menu.addItem(5, "Add Audio Track Below");
        menu.addItem(6, "Add MIDI Track Above");
        menu.addItem(7, "Add MIDI Track Below");
        menu.addSeparator();
        menu.addItem(8, "Duplicate Track");
        menu.addSeparator();
        menu.addItem(9, "Load Existing Clip...");
        
        menu.showMenuAsync(juce::PopupMenu::Options(),
            [this, row](int result) {
                handleContextMenuAction(row, result);
            });
    }

    void handleContextMenuAction(int row, int result)
    {
        switch (result) {
            case 1: // Rename Track
                {
                    auto track = project.getTrack(row);
                    if (track.isValid()) {
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::InfoIcon,
                            "Rename Track",
                            "Enter new name for track " + juce::String(row + 1));
                    }
                }
                break;
            case 2:
                if (row >= 0 && row < project.getNumTracks()) {
                    project.removeTrack(row);
                    update();
                }
                break;
            case 3: // Change Color
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::InfoIcon,
                        "Change Track Color",
                        "Select new color for track " + juce::String(row + 1));
                }
                break;
            case 4:
                project.addTrack("Audio " + juce::String(project.getNumTracks() + 1), Track::Type::Audio);
                update();
                break;
            case 5:
                project.addTrack("Audio " + juce::String(project.getNumTracks() + 1), Track::Type::Audio);
                update();
                break;
            case 6:
                project.addTrack("MIDI " + juce::String(project.getNumTracks() + 1), Track::Type::Midi);
                update();
                break;
            case 7:
                project.addTrack("MIDI " + juce::String(project.getNumTracks() + 1), Track::Type::Midi);
                update();
                break;
            case 8: // Duplicate Track
                {
                    auto sourceTrack = project.getTrack(row);
                    if (sourceTrack.isValid()) {
                        juce::String name = sourceTrack.getProperty("name", "Track").toString();
                        project.addTrack(name + " (copy)", Track::Type::Audio);
                        update();
                    }
                }
                break;
            case 9: // Load Existing Clip
                {
                    loadExistingClip(row);
                }
                break;
        }
    }
    
    void loadExistingClip(int trackIndex)
    {
        juce::FileChooser chooser("Select Audio File to Load",
                                  juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
                                  "*.wav,*.mp3,*.flac,*.aiff,*.ogg");
        
        if (chooser.browseForFileToOpen()) {
            juce::File file = chooser.getResult();
            if (file.exists()) {
                // Get the selected track
                auto track = project.getTrack(trackIndex);
                if (track.isValid()) {
                    // Create a new clip in the track
                    juce::String clipId = juce::Uuid().toString();
                    auto trackWrapper = Track(track);
                    auto clip = trackWrapper.addClip(clipId);
                    
                    if (clip.isValid()) {
                        clip.setProperty("source", file.getFullPathName(), nullptr);
                        clip.setProperty("start", 0.0, nullptr);
                        
                        // Set duration based on audio file
                        auto formatManager = std::make_unique<juce::AudioFormatManager>();
                        formatManager->registerBasicFormats();
                        auto reader = formatManager->createReaderFor(file);
                        if (reader) {
                            double duration = reader->lengthInSamples / reader->sampleRate;
                            clip.setProperty("duration", duration, nullptr);
                            delete reader;
                        } else {
                            clip.setProperty("duration", 30.0, nullptr); // Default 30 seconds
                        }
                        
                        // Get track name for clip naming
                        juce::String trackName = track.getProperty("name", "Track").toString();
                        clip.setProperty("name", trackName + " - " + file.getFileNameWithoutExtension(), nullptr);
                        
                        // Notify project changed - rebuild audio graph so the new clip is available for playback
                        if (onClipLoadedCallback)
                            onClipLoadedCallback();
                        update();
                        
                        // Show confirmation
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::InfoIcon,
                            "Clip Loaded",
                            "Loaded '" + file.getFileName() + "' into track " + juce::String(trackIndex + 1));
                    }
                }
            }
        }
    }
    
    // ... rest of the file

    void resized() override
    {
        listBox.setBounds(getLocalBounds());
    }

    void update()
    {
        listBox.updateContent();
        repaint();
    }
    
    void zoomIn() {
        int currentHeight = listBox.getRowHeight();
        listBox.setRowHeight(juce::jmin(Constants::UI::kMaxTrackHeight, currentHeight + 10));
    }
    
    void zoomOut() {
        int currentHeight = listBox.getRowHeight();
        listBox.setRowHeight(juce::jmax(Constants::UI::kMinTrackHeight, currentHeight - 10));
    }
    
    // Set row height directly to sync with TimelineView track height
    void setRowHeight(int height) {
        listBox.setRowHeight(height);
    }
    
    int getRowHeight() const { return listBox.getRowHeight(); }
    
    int getSelectedTrack() const { return listBox.getSelectedRow(); }
    
    void setOnClipLoaded(std::function<void()> callback) { onClipLoadedCallback = callback; }

private:
    Project& project;
    juce::ListBox listBox;
    std::function<void(int)> selectionChangedCallback;
    std::function<void()> onClipLoadedCallback;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackListComponent)
};

class ToolbarComponent : public juce::Component {
public:
    ToolbarComponent(Project& project)
        : project(project)
    {
        setOpaque(true);
        setBufferedToImage(false);
        
        // CRITICAL FIX: Initialize each button with unique string and ID
        
        {
            auto text = makeUniqueString("+ Track");
            addTrackButton.setButtonText(text);
            addTrackButton.setComponentID("AddTrackButton");
            addTrackButton.setName("AddTrackButton");
            addTrackButton.setTooltip("Add new track");
            addAndMakeVisible(addTrackButton);
        }

        {
            auto text = makeUniqueString("- Track");
            deleteTrackButton.setButtonText(text);
            deleteTrackButton.setComponentID("DeleteTrackButton");
            deleteTrackButton.setName("DeleteTrackButton");
            deleteTrackButton.setTooltip("Delete selected track");
            deleteTrackButton.setEnabled(false);
            addAndMakeVisible(deleteTrackButton);
        }

        {
            auto text = makeUniqueString("Pointer");
            pointerTool.setButtonText(text);
            pointerTool.setComponentID("PointerTool");
            pointerTool.setName("PointerTool");
            pointerTool.setToggleable(true);
            pointerTool.setToggleState(true, juce::dontSendNotification);
            addAndMakeVisible(pointerTool);
        }

        {
            auto text = makeUniqueString("Pencil");
            pencilTool.setButtonText(text);
            pencilTool.setComponentID("PencilTool");
            pencilTool.setName("PencilTool");
            pencilTool.setToggleable(true);
            addAndMakeVisible(pencilTool);
        }

        {
            auto text = makeUniqueString("Eraser");
            eraserTool.setButtonText(text);
            eraserTool.setComponentID("EraserTool");
            eraserTool.setName("EraserTool");
            eraserTool.setToggleable(true);
            addAndMakeVisible(eraserTool);
        }

        {
            auto text = makeUniqueString("Zoom");
            zoomTool.setButtonText(text);
            zoomTool.setComponentID("ZoomTool");
            zoomTool.setName("ZoomTool");
            zoomTool.setToggleable(true);
            addAndMakeVisible(zoomTool);
        }

        // Add Zoom In (+) and Zoom Out (-) buttons
        {
            auto text = makeUniqueString("+");
            zoomInButton.setButtonText(text);
            zoomInButton.setComponentID("ZoomIn");
            zoomInButton.setName("ZoomIn");
            zoomInButton.setTooltip("Zoom In (Ctrl++)");
            addAndMakeVisible(zoomInButton);
        }
        {
            auto text = makeUniqueString("-");
            zoomOutButton.setButtonText(text);
            zoomOutButton.setComponentID("ZoomOut");
            zoomOutButton.setName("ZoomOut");
            zoomOutButton.setTooltip("Zoom Out (Ctrl+-)");
            addAndMakeVisible(zoomOutButton);
        }

        {
            auto text = juce::String::fromUTF8("\xF0\x9F\xA4\x94"); // 🤞 AI icon
            aiButton.setButtonText(text + " AI");
            aiButton.setComponentID("AIButton");
            aiButton.setName("AIButton");
            aiButton.setTooltip("Open AI Generation Panel (Ctrl+G)");
            // AI button hidden - use AI menu or Ctrl+G instead
        }
    }

    void setOnAddTrack(std::function<void()> callback) { addTrackButton.onClick = callback; }
    void setOnDeleteTrack(std::function<void()> callback) { deleteTrackButton.onClick = callback; }
    void setOnAIButton(std::function<void()> callback) { 
        aiButtonCallback = callback;
        aiButton.onClick = callback;
    }
    void setOnToolChanged(std::function<void(TimelineView::Tool)> callback) { 
        toolChangedCallback = callback;
        pointerTool.onClick = [this]() { if (toolChangedCallback) toolChangedCallback(TimelineView::Tool::Pointer); };
        pencilTool.onClick = [this]() { if (toolChangedCallback) toolChangedCallback(TimelineView::Tool::Pencil); };
        eraserTool.onClick = [this]() { if (toolChangedCallback) toolChangedCallback(TimelineView::Tool::Eraser); };
        zoomTool.onClick = [this]() { if (toolChangedCallback) toolChangedCallback(TimelineView::Tool::Zoom); };
    }
    void setOnZoomIn(std::function<void()> callback) { 
        zoomInCallback = callback;
        zoomInButton.onClick = callback;
    }
    void setOnZoomOut(std::function<void()> callback) { 
        zoomOutCallback = callback;
        zoomOutButton.onClick = callback;
    }
    void setDeleteEnabled(bool enabled) { deleteTrackButton.setEnabled(enabled); }

    void resized() override
    {
        auto area = getLocalBounds();
        area.removeFromTop(6);
        area.removeFromBottom(6);
        area.removeFromLeft(4);

        int buttonWidth = 70;
        int buttonHeight = 28;

        addTrackButton.setBounds(area.getX(), area.getY(), buttonWidth, buttonHeight);
        deleteTrackButton.setBounds(addTrackButton.getRight() + 10, area.getY(), buttonWidth, buttonHeight);

        int toolX = deleteTrackButton.getRight() + 30;
        pointerTool.setBounds(toolX, area.getY(), buttonWidth, buttonHeight);
        pencilTool.setBounds(pointerTool.getRight(), area.getY(), buttonWidth, buttonHeight);
        eraserTool.setBounds(pencilTool.getRight(), area.getY(), buttonWidth, buttonHeight);
        zoomTool.setBounds(eraserTool.getRight(), area.getY(), buttonWidth, buttonHeight);
        
        // Zoom in/out buttons
        int zoomX = zoomTool.getRight() + 10;
        zoomInButton.setBounds(zoomX, area.getY(), 30, buttonHeight);
        zoomOutButton.setBounds(zoomInButton.getRight(), area.getY(), 30, buttonHeight);

        int aiX = area.getRight() - 80;
        aiButton.setBounds(aiX, area.getY(), 70, buttonHeight);
    }

private:
    Project& project;
    juce::TextButton addTrackButton, deleteTrackButton;
    juce::TextButton pointerTool, pencilTool, eraserTool, zoomTool;
    juce::TextButton zoomInButton, zoomOutButton;
    juce::TextButton aiButton;
    std::function<void()> aiButtonCallback;
    std::function<void(TimelineView::Tool)> toolChangedCallback;
    std::function<void()> zoomInCallback;
    std::function<void()> zoomOutCallback;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ToolbarComponent)
};

class DAWLayout : public juce::Component {
public:
    DAWLayout(Project& project, Transport& transport, AudioManager& audioManager)
        : project(project), transport(transport), audioManager(audioManager),
          transportControls(transport),
          toolbar(project),
          trackList(project),
          timelineView(project, transport),
          sessionView(project, transport),
          pianoRoll(project, transport),
          clipEditor(project, transport),
          mixerConsole(project),
          globalTracksPanel(project, transport)
    {
        LOG_INFO("DAWLayout: Constructor - transport address = " + juce::String((int64_t)&transport));
        setOpaque(true);
        setBufferedToImage(false);
        
        setSize(1400, 900);

        // CRITICAL FIX: Initialize title label with unique string and proper settings
        {
            auto text = makeUniqueString("DAW AI - Digital Audio Workstation");
            titleLabel.setText(text, juce::dontSendNotification);
            titleLabel.setComponentID("TitleLabel");
            titleLabel.setName("TitleLabel");
            titleLabel.setFont(juce::Font(28.0f, juce::Font::bold));
            titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xFF000000));
            titleLabel.setInterceptsMouseClicks(false, false);
            titleLabel.setBufferedToImage(false);
            titleLabel.setPaintingIsUnclipped(true);
            addAndMakeVisible(titleLabel);
        }

        addAndMakeVisible(transportControls);
        addAndMakeVisible(toolbar);
        addAndMakeVisible(globalTracksPanel);
        addAndMakeVisible(trackList);
        addAndMakeVisible(timelineView);
        addAndMakeVisible(sessionView);
        addAndMakeVisible(clipEditor);
        addAndMakeVisible(mixerConsole);

        // Create PromptPanel as a child component (properly clipped to content area)
        // Position below toolbar (y=150+) so it doesn't overlap transport/toolbar
        promptPanel = std::make_unique<PromptPanel>(project);
        promptPanel->setBounds(getWidth() - 320, 160, 300, 380);
        addChildComponent(promptPanel.get());
        promptPanel->hide();
        
        // Wire up PromptPanel's clip-added callback to rebuild audio graph.
        // onJobComplete already runs on the message thread via callAsync,
        // so no need to double-post here.
        promptPanel->setOnClipAdded([this]() {
            trackList.update();
            if (projectChangedCallback)
                projectChangedCallback();
        });

        // BUG FIX #2: wire up TimelineView's clip-moved callback so that when
        // the user commits a drag (mouseUp), the audio graph is rebuilt with the
        // updated "start" sample values. Without this, AudioClipPlayer keeps the
        // baked-in start position from when the graph was last built, and the clip
        // always plays from its original position regardless of where it was dragged.
        timelineView.setOnClipMoved([this]() {
            if (projectChangedCallback)
                projectChangedCallback();
        });
        
        // Wire up clip deleted callback to rebuild audio graph when clips are deleted
        timelineView.setOnClipDeleted([this]() {
            if (projectChangedCallback)
                projectChangedCallback();
        });

        // FIX: wire the selection-apply callback into the play button.
        // After MainWindow rebuilds the graph (onPlaybackStartCallback), this runs
        // and tells the engine which tracks/clips to mute based on the UI selection.
        // Without this the engine has no selection state and plays everything.
        transportControls.onApplySelectionCallback = [this]() {
            updateAudioEngineSelection(audioEngine);
        };

        transportControls.setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xFFFF8C00));
        toolbar.setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xFFFF9A40));

        toolbar.setOnAddTrack([this]() {
            this->project.addTrack("Audio " + juce::String(this->project.getNumTracks() + 1), Track::Type::Audio);
            trackList.update();
            timelineView.repaint();
            mixerConsole.updateFromProject();
        });

        toolbar.setOnDeleteTrack([this]() {
            int selected = trackList.getSelectedTrack();
            if (selected >= 0) {
                this->project.removeTrack(selected);
                trackList.update();
                timelineView.repaint();
                mixerConsole.updateFromProject();
            }
        });

        toolbar.setOnToolChanged([this](TimelineView::Tool tool) {
            timelineView.setCurrentTool(tool);
        });

        // Zoom in/out buttons
        toolbar.setOnZoomIn([this]() {
            zoomIn();
        });
        toolbar.setOnZoomOut([this]() {
            zoomOut();
        });

        trackList.setOnSelectionChanged([this](int selectedRow) {
            toolbar.setDeleteEnabled(selectedRow >= 0);
            // Sync track selection to timeline view
            timelineView.selectTrack(selectedRow);
        });
        
        // Wire up clip loaded callback to rebuild audio graph when new clip is loaded
        trackList.setOnClipLoaded([this]() {
            if (projectChangedCallback)
                projectChangedCallback();
        });

        showTimeline = true;
        showMixer = true;
        showTrackList = true;
        showClipEditor = false;
        currentViewMode = ViewMode::Arrangement;

        sessionView.setVisible(false);
        pianoRoll.setVisible(false);
        clipEditor.setVisible(false);

        auto track1 = project.addTrack("Audio 1", Track::Type::Audio);
        auto track2 = project.addTrack("Audio 2", Track::Type::Audio);
        auto track3 = project.addTrack("Audio 3", Track::Type::Audio);
        
        auto clips1 = track1.getChildWithName("Clips");
        if (!clips1.isValid()) {
            clips1 = juce::ValueTree("Clips");
            track1.addChild(clips1, -1, nullptr);
        }
        juce::ValueTree clip1("Clip");
        clip1.setProperty("name", "Drums", nullptr);
        clip1.setProperty("start", 0.0, nullptr);
        clip1.setProperty("duration", 4.0, nullptr);
        clips1.addChild(clip1, -1, nullptr);
        
        auto clips2 = track2.getChildWithName("Clips");
        if (!clips2.isValid()) {
            clips2 = juce::ValueTree("Clips");
            track2.addChild(clips2, -1, nullptr);
        }
        juce::ValueTree clip2("Clip");
        clip2.setProperty("name", "Bass", nullptr);
        clip2.setProperty("start", 4.0, nullptr);
        clip2.setProperty("duration", 8.0, nullptr);
        clips2.addChild(clip2, -1, nullptr);
        
        auto clips3 = track3.getChildWithName("Clips");
        if (!clips3.isValid()) {
            clips3 = juce::ValueTree("Clips");
            track3.addChild(clips3, -1, nullptr);
        }
        juce::ValueTree clip3("Clip");
        clip3.setProperty("name", "Melody", nullptr);
        clip3.setProperty("start", 0.0, nullptr);
        clip3.setProperty("duration", 12.0, nullptr);
        clips3.addChild(clip3, -1, nullptr);
        
        trackList.update();
        mixerConsole.updateFromProject();
        
        // Initialize timeline with proper time range and zoom
        timelineView.setTimeRange(0.0, AudioSettings::defaultTimelineDurationSeconds);
        timelineView.setZoomLevel(getWidth() / AudioSettings::defaultTimelineDurationSeconds);
    }

    ~DAWLayout() override = default;

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xFFFF8C00));
    }

    void resized() override
    {
        auto area = getLocalBounds();

        int titleBarHeight = 40;
        int transportHeight = 60;
        int gapAfterTransport = 10;
        int toolbarHeight = 40;
        int toolbarY = titleBarHeight + transportHeight + gapAfterTransport;
        
        repaint();
        
        titleLabel.setBounds(area.getX() + 10, area.getY() + 5, 400, titleBarHeight - 5);
        transportControls.setBounds(area.getX(), area.getY() + titleBarHeight, area.getWidth(), transportHeight);
        toolbar.setBounds(area.getX(), toolbarY, area.getWidth(), toolbarHeight);

        int globalTracksHeight = 0;
        int trackListWidth = 300;
        int contentStartY = toolbar.getBottom();
        
        int clipEditorHeight = showClipEditor ? 300 : 0;
        int mixerHeight = showMixer ? 200 : 0;
        
        // Reserve space at bottom for mixer
        int mainAreaHeight = area.getHeight() - contentStartY - clipEditorHeight - mixerHeight;

        globalTracksPanel.setBounds(area.getX() + trackListWidth, contentStartY, 
                                    area.getWidth() - trackListWidth, globalTracksHeight);
        globalTracksPanel.setVisible(globalTracksHeight > 0);

        int rulerHeight = 30;
        int trackAreaHeight = mainAreaHeight - globalTracksHeight - rulerHeight;
        
        auto mainArea = area;
        mainArea.setY(contentStartY + globalTracksHeight + rulerHeight);
        mainArea.setHeight(trackAreaHeight);

        trackList.setBounds(area.getX(), contentStartY + globalTracksHeight + rulerHeight, trackListWidth, trackAreaHeight);

        auto contentArea = mainArea;
        contentArea.setX(trackListWidth);
        contentArea.setWidth(area.getWidth() - trackListWidth);

        timelineView.setBounds(contentArea.getX(), contentStartY + globalTracksHeight, contentArea.getWidth(), trackAreaHeight + rulerHeight);
        sessionView.setBounds(contentArea);
        pianoRoll.setBounds(contentArea);
        
        clipEditor.setBounds(area.getX(), contentStartY + globalTracksHeight + rulerHeight + trackAreaHeight, area.getWidth(), clipEditorHeight);
        
        // Position mixer at the bottom, spanning full width
        int mixerY = area.getBottom() - mixerHeight;
        mixerConsole.setBounds(area.getX(), mixerY, area.getWidth(), mixerHeight);
    }

    Project& getProject() { return project; }
    Transport& getTransport() { return transport; }
    AudioManager& getAudioManager() { return audioManager; }
    TimelineView& getTimelineView() { return timelineView; }
    TrackListComponent& getTrackList() { return trackList; }
    PromptPanel* getPromptPanel() const { return promptPanel.get(); }
    
    void showPromptPanel(int selectedTrackIndex = -1) {
        if (promptPanel) {
            promptPanel->show(selectedTrackIndex);
        }
    }
    
    void hidePromptPanel() {
        if (promptPanel) {
            promptPanel->hide();
        }
    }
    
    void refreshAll() {
        trackList.update();
        timelineView.repaint();
        mixerConsole.updateFromProject();
        // Notify that project changed (e.g., clips added) so audio graph can be rebuilt
        if (projectChangedCallback) {
            projectChangedCallback();
        }
    }
    
    // Callback for when project content changes (tracks/clips added/modified)
    void setOnProjectChanged(std::function<void()> callback) {
        projectChangedCallback = callback;
    }
    
    // Update audio engine with current selection state - call this before playback
    void updateAudioEngineSelection(AudioEngine* audioEngine) {
        LOG_INFO("DAWLayout: updateAudioEngineSelection called");
        if (audioEngine != nullptr) {
            // Reset all clips to start from position 0 so they all play together
            audioEngine->resetAllClipsToStart();
            LOG_INFO("DAWLayout: resetAllClipsToStart called");
            
            int selectedTrack = timelineView.getSelectedTrackIndex();
            const auto& selectedClips = timelineView.getSelectedClips();
            audioEngine->setSelectionState(selectedTrack, selectedClips);
            LOG_INFO("DAWLayout: Updated audio engine selection - track=" + juce::String(selectedTrack) + 
                    ", clips=" + juce::String((int)selectedClips.size()));
        }
    }
    
    // Previously this cleared selections before playback so "all clips play".
    // That was wrong — it defeated selection-filtered playback. Now a no-op.
    // Kept so existing MainWindow call sites compile without changes.
    void clearSelectionsForPlayback() {}
    
    void zoomIn() {
        timelineView.setZoomLevel(timelineView.getZoomLevel() * 1.25);
        int newTrackHeight = timelineView.getTrackHeight() + 10;
        timelineView.setTrackHeight(newTrackHeight);  // Scale Y-axis
        // Update timeline view height based on new track height and number of tracks
        int numTracks = project.getNumTracks();
        int rulerHeight = 30;
        int newTrackAreaHeight = numTracks * newTrackHeight;
        timelineView.setBounds(timelineView.getX(), timelineView.getY(), timelineView.getWidth(), newTrackAreaHeight + rulerHeight);
        timelineView.resized();
        // Sync track list height with timeline view
        trackList.setRowHeight(newTrackHeight);
    }
    
    void zoomOut() {
        timelineView.setZoomLevel(timelineView.getZoomLevel() * 0.8);
        int newTrackHeight = juce::jmax(Constants::UI::kMinTrackHeight, timelineView.getTrackHeight() - 10);
        timelineView.setTrackHeight(newTrackHeight);  // Scale Y-axis
        // Update timeline view height based on new track height and number of tracks
        int numTracks = project.getNumTracks();
        int rulerHeight = 30;
        int newTrackAreaHeight = numTracks * newTrackHeight;
        timelineView.setBounds(timelineView.getX(), timelineView.getY(), timelineView.getWidth(), newTrackAreaHeight + rulerHeight);
        timelineView.resized();
        // Sync track list height with timeline view
        trackList.setRowHeight(newTrackHeight);
    }
    void fitToWindow() { 
        timelineView.setTimeRange(0.0, AudioSettings::defaultTimelineDurationSeconds);
        timelineView.setZoomLevel(getWidth() / AudioSettings::defaultTimelineDurationSeconds);
    }

    void setShowTimeline(bool show) { 
        showTimeline = show; 
        timelineView.setVisible(show);
        resized();
    }
    void setShowMixer(bool show) { 
        showMixer = show; 
        mixerConsole.setVisible(show);
        if (show) {
            mixerConsole.updateFromProject();
        }
        resized();
    }
    void setShowTrackList(bool show) { 
        showTrackList = show; 
        trackList.setVisible(show);
        resized();
    }
    void setShowClipEditor(bool show) { 
        showClipEditor = show; 
        clipEditor.setVisible(show);
        resized();
    }
    void toggleClipEditor() {
        setShowClipEditor(!showClipEditor);
    }

    void setOnAIButton(std::function<void()> callback) {
        toolbar.setOnAIButton(callback);
    }

    bool isShowTimeline() const { return showTimeline; }
    bool isShowMixer() const { return showMixer; }
    bool isShowTrackList() const { return showTrackList; }
    bool isShowClipEditor() const { return showClipEditor; }

    ClipEditorContainer& getClipEditor() { return clipEditor; }

    enum class ViewMode { Arrangement, Session, PianoRoll };
    ViewMode getViewMode() const { return currentViewMode; }
    void setViewMode(ViewMode mode) {
        currentViewMode = mode;
        timelineView.setVisible(mode == ViewMode::Arrangement);
        sessionView.setVisible(mode == ViewMode::Session);
        pianoRoll.setVisible(mode == ViewMode::PianoRoll);
        resized();
    }

private:
    Project& project;
    Transport& transport;
    AudioManager& audioManager;

    bool showTimeline = true;
    bool showMixer = true;
    bool showTrackList = true;
    bool showClipEditor = false;
    ViewMode currentViewMode = ViewMode::Arrangement;

    juce::Label titleLabel;
    TransportControlsComponent transportControls;
    ToolbarComponent toolbar;
    GlobalTracksPanel globalTracksPanel;
    TrackListComponent trackList;
    TimelineView timelineView;
    SessionView sessionView;
    PianoRoll pianoRoll;
    ClipEditorContainer clipEditor;
    MixerConsole mixerConsole;
    std::unique_ptr<PromptPanel> promptPanel;
    std::function<void()> projectChangedCallback;
    AudioEngine* audioEngine = nullptr;
    
public:
    // Method for MainWindow to set the playback start callback
    void setOnPlaybackStart(std::function<void()> callback) {
        transportControls.onPlaybackStartCallback = callback;
    }
    
    // Method for MainWindow to set the clip loaded callback
    void setOnClipLoaded(std::function<void()> callback) {
        trackList.setOnClipLoaded(callback);
    }
    
    // FIX: MainWindow must call this after constructing DAWLayout so the play
    // button can apply the current track/clip selection to the audio engine
    // before each playback session starts.
    void setAudioEngine(AudioEngine* engine) {
        audioEngine = engine;
    }
    
private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DAWLayout)
};