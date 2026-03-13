#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Project.h"

class LyricsInputPanel : public juce::Component {
public:
    LyricsInputPanel() {
        setSize(400, 120);
        
        addAndMakeVisible(titleLabel);
        addAndMakeVisible(inputField);
        addAndMakeVisible(applyButton);
        addAndMakeVisible(cancelButton);
        
        titleLabel.setText("Enter Lyrics", juce::dontSendNotification);
        titleLabel.setFont(juce::Font(14.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        
        inputField.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF333333));
        inputField.setColour(juce::TextEditor::textColourId, juce::Colours::white);
        inputField.setFont(juce::Font(14.0f));
        
        applyButton.setButtonText("Apply");
        applyButton.onClick = [this]() { applyLyrics(); };
        
        cancelButton.setButtonText("Cancel");
        cancelButton.onClick = [this]() { setVisible(false); };
    }
    
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xFF1A1A1A));
        
        g.setColour(juce::Colour(0xFF333333));
        g.fillRect(0, 0, getWidth(), 40);
        
        g.setColour(juce::Colours::grey.withAlpha(0.3f));
        g.drawLine(0, getHeight() - 1, getWidth(), getHeight() - 1);
    }
    
    void resized() override {
        auto bounds = getLocalBounds();
        
        titleLabel.setBounds(bounds.getX() + 10, bounds.getY() + 10, 200, 20);
        
        auto inputArea = bounds;
        inputArea.setY(44);
        inputArea.setHeight(40);
        inputArea.removeFromLeft(10);
        inputArea.removeFromRight(10);
        inputField.setBounds(inputArea);
        
        auto buttonRow = bounds;
        buttonRow.setY(bounds.getBottom() - 40);
        buttonRow.setHeight(32);
        buttonRow.removeFromLeft(10);
        buttonRow.removeFromRight(10);
        
        cancelButton.setBounds(buttonRow.getX(), buttonRow.getY(), 80, 28);
        applyButton.setBounds(buttonRow.getRight() - 80, buttonRow.getY(), 80, 28);
    }
    
    void setTargetClipId(int clipId) {
        targetClipId = clipId;
    }
    
    std::function<void(int, const juce::String&)> onApply;
    std::function<void()> onCancel;

private:
    void applyLyrics() {
        juce::String text = inputField.getText();
        if (onApply && targetClipId >= 0) {
            onApply(targetClipId, text);
        }
        setVisible(false);
    }
    
    int targetClipId = -1;
    
    juce::Label titleLabel;
    juce::TextEditor inputField;
    juce::TextButton applyButton;
    juce::TextButton cancelButton;
};

class LyricsBulkPanel : public juce::Component, public juce::ListBoxModel {
public:
    LyricsBulkPanel() {
        setSize(500, 400);
        
        addAndMakeVisible(titleLabel);
        addAndMakeVisible(noteList);
        addAndMakeVisible(skipTenutoToggle);
        addAndMakeVisible(fillRestToggle);
        addAndMakeVisible(applyButton);
        addAndMakeVisible(closeButton);
        
        titleLabel.setText("Bulk Lyrics Editor", juce::dontSendNotification);
        titleLabel.setFont(juce::Font(14.0f, juce::Font::bold));
        titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        
        noteList.setModel(this);
        noteList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xFF1A1A1A));
        noteList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xFF333333));
        
        skipTenutoToggle.setButtonText("Skip Tenuto (-)");
        skipTenutoToggle.setTooltip("Skip melismatic notes (marked with -)");
        
        fillRestToggle.setButtonText("Fill Rest");
        fillRestToggle.setTooltip("Continue filling beyond selected range");
        
        applyButton.setButtonText("Apply Changes");
        applyButton.onClick = [this]() { applyChanges(); };
        
        closeButton.setButtonText("Close");
        closeButton.onClick = [this]() { setVisible(false); };
    }
    
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xFF1A1A1A));
        
        g.setColour(juce::Colour(0xFF333333));
        g.fillRect(0, 0, getWidth(), 40);
    }
    
    void resized() override {
        auto bounds = getLocalBounds();
        
        titleLabel.setBounds(bounds.getX() + 10, bounds.getY() + 10, 200, 20);
        closeButton.setBounds(bounds.getRight() - 70, bounds.getY() + 8, 60, 24);
        
        auto optionsRow = bounds;
        optionsRow.setY(44);
        optionsRow.setHeight(30);
        optionsRow.removeFromLeft(10);
        skipTenutoToggle.setBounds(optionsRow.getX(), optionsRow.getY(), 150, 26);
        fillRestToggle.setBounds(optionsRow.getX() + 160, optionsRow.getY(), 100, 26);
        
        auto listArea = bounds;
        listArea.setY(80);
        listArea.setHeight(bounds.getHeight() - 130);
        listArea.removeFromLeft(10);
        listArea.removeFromRight(10);
        noteList.setBounds(listArea);
        
        auto buttonRow = bounds;
        buttonRow.setY(bounds.getBottom() - 40);
        buttonRow.setHeight(32);
        buttonRow.removeFromLeft(10);
        buttonRow.removeFromRight(10);
        applyButton.setBounds(buttonRow.getRight() - 120, buttonRow.getY(), 120, 28);
    }
    
    void setNotes(std::vector<NoteData> notes) {
        this->notes = notes;
        noteList.updateContent();
    }
    
    int getNumRows() override { return notes.size(); }
    
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override {
        if (rowIsSelected) {
            g.fillAll(juce::Colour(0xFF0078D4).withAlpha(0.3f));
        }
        
        if (rowNumber < notes.size()) {
            auto& note = notes[rowNumber];
            
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(12.0f));
            g.drawText(juce::String(note.noteIndex), 10, 4, 40, height - 8, juce::Justification::centredLeft);
            
            g.setColour(note.isMelismatic ? juce::Colours::grey : juce::Colours::white);
            g.setFont(juce::Font(12.0f));
            g.drawText(note.lyric.isEmpty() ? "(empty)" : note.lyric, 60, 4, width - 70, height - 8, juce::Justification::centredLeft);
        }
        
        g.setColour(juce::Colours::grey.withAlpha(0.3f));
        g.drawLine(0, height - 1, width, height - 1);
    }
    
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent& e) override {
        if (row >= 0 && row < notes.size()) {
            showLyricEditorForRow(row);
        }
    }
    
    std::function<void(const std::vector<NoteData>&)> onApply;

private:
    struct NoteData {
        int noteIndex;
        juce::String lyric;
        bool isMelismatic;
    };
    
    void showLyricEditorForRow(int row) {
    }
    
    void applyChanges() {
        std::vector<NoteData> result;
        
        bool skipTenuto = skipTenutoToggle.getToggleState();
        bool fillRest = fillRestToggle.getToggleState();
        
        int fillIdx = 0;
        for (size_t i = 0; i < notes.size(); ++i) {
            if (skipTenuto && notes[i].isMelismatic) continue;
            if (fillIdx < (int)notes.size()) {
                result.push_back(notes[fillIdx]);
                fillIdx++;
            }
        }
        
        if (onApply) {
            onApply(result);
        }
        
        setVisible(false);
    }
    
    std::vector<NoteData> notes;
    
    juce::Label titleLabel;
    juce::ListBox noteList;
    juce::ToggleButton skipTenutoToggle;
    juce::ToggleButton fillRestToggle;
    juce::TextButton applyButton;
    juce::TextButton closeButton;
};

class LyricEditorComponent : public juce::Component {
public:
    LyricEditorComponent() {
        setSize(200, 24);
        
        addAndMakeVisible(editor);
        
        editor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF333333));
        editor.setColour(juce::TextEditor::textColourId, juce::Colours::white);
        editor.setFont(juce::Font(11.0f));
        editor.setJustification(juce::Justification::centred);
        
        editor.onReturnKey = [this]() { commitAndAdvance(); };
        editor.onFocusLost = [this]() { commit(); };
    }
    
    void resized() override {
        editor.setBounds(getLocalBounds());
    }
    
    void setNoteData(const juce::String& lyric, int noteIndex) {
        currentNoteIndex = noteIndex;
        editor.setText(lyric == "-" ? "" : lyric, juce::dontSendNotification);
        editor.selectAll();
    }
    
    std::function<void(int, const juce::String&)> onCommit;
    std::function<void(int)> onAdvance;

private:
    void commit() {
        juce::String text = editor.getText();
        if (text.isEmpty()) {
            text = "-";
        }
        if (onCommit) {
            onCommit(currentNoteIndex, text);
        }
    }
    
    void commitAndAdvance() {
        commit();
        if (onAdvance) {
            onAdvance(currentNoteIndex);
        }
    }
    
    int currentNoteIndex = 0;
    juce::TextEditor editor;
};
