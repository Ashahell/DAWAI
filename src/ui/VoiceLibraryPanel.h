#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class VoiceLibraryPanel : public juce::Component, public juce::ListBoxModel {
public:
    VoiceLibraryPanel() {
        setSize(400, 500);
        
        addAndMakeVisible(headerBar);
        addAndMakeVisible(voiceList);
        addAndMakeVisible(searchBox);
        addAndMakeVisible(previewButton);
        addAndMakeVisible(addToTrackButton);
        addAndMakeVisible(closeButton);
        
        headerBar.setText("VOICE LIBRARY", juce::dontSendNotification);
        headerBar.setFont(juce::Font(12.0f, juce::Font::bold));
        headerBar.setColour(juce::Label::textColourId, juce::Colours::white);
        
        searchBox.setTextToShowWhenEmpty("Search voices...", juce::Colours::grey);
        searchBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF333333));
        searchBox.setColour(juce::TextEditor::textColourId, juce::Colours::white);
        
        previewButton.setButtonText("▶ Preview");
        previewButton.setTooltip("Preview selected voice");
        
        addToTrackButton.setButtonText("+ Add to Track");
        addToTrackButton.setTooltip("Add voice to selected track");
        
        closeButton.setButtonText("×");
        closeButton.setTooltip("Close panel");
        closeButton.onClick = [this]() { setVisible(false); };
        
        voiceList.setModel(this);
        voiceList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xFF1A1A1A));
        voiceList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xFF333333));
        
        populateVoices();
    }
    
    ~VoiceLibraryPanel() override = default;
    
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xFF1A1A1A));
        
        g.setColour(juce::Colour(0xFF333333));
        g.fillRect(0, 0, getWidth(), 40);
    }
    
    void resized() override {
        auto bounds = getLocalBounds();
        
        headerBar.setBounds(bounds.getX() + 10, bounds.getY() + 10, 200, 20);
        closeButton.setBounds(bounds.getRight() - 30, bounds.getY() + 8, 24, 24);
        
        auto searchArea = bounds;
        searchArea.setY(44);
        searchArea.setHeight(30);
        searchArea.removeFromLeft(10);
        searchArea.removeFromRight(10);
        searchBox.setBounds(searchArea);
        
        auto buttonRow = bounds;
        buttonRow.setY(bounds.getBottom() - 40);
        buttonRow.setHeight(32);
        buttonRow.removeFromLeft(10);
        buttonRow.removeFromRight(10);
        
        previewButton.setBounds(buttonRow.getX(), buttonRow.getY(), 100, 28);
        addToTrackButton.setBounds(buttonRow.getRight() - 130, buttonRow.getY(), 130, 28);
        
        auto listArea = bounds;
        listArea.setY(80);
        listArea.setHeight(bounds.getHeight() - 130);
        listArea.removeFromLeft(10);
        listArea.removeFromRight(10);
        voiceList.setBounds(listArea);
    }
    
    int getNumRows() override { return voices.size(); }
    
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override {
        if (rowIsSelected) {
            g.fillAll(juce::Colour(0xFF0078D4).withAlpha(0.3f));
        }
        
        if (rowNumber < voices.size()) {
            VoiceItem voice = voices.getReference(rowNumber);
            
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(13.0f));
            g.drawText(voice.name, 10, 4, width - 20, 16, juce::Justification::centredLeft);
            
            g.setColour(juce::Colours::grey);
            g.setFont(juce::Font(10.0f));
            g.drawText(voice.genre, 10, 22, width - 20, 12, juce::Justification::centredLeft);
            
            g.setColour(juce::Colour(0xFF888888));
            g.drawText(voice.language, width - 60, 4, 50, 16, juce::Justification::centredRight);
        }
        
        g.setColour(juce::Colours::grey.withAlpha(0.3f));
        g.drawLine(0, height - 1, width, height - 1);
    }
    
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent& e) override {
        if (row >= 0 && row < voices.size()) {
            if (onVoiceSelected) onVoiceSelected(row);
        }
    }
    
    std::function<void(int)> onVoiceSelected;
    
private:
    struct VoiceItem {
        juce::String name;
        juce::String genre;
        juce::String language;
    };
    
    void populateVoices() {
        voices.add({"Classic Vocals", "Classical", "EN"});
        voices.add({"Jazz Singer", "Jazz", "EN"});
        voices.add({"Pop Voice", "Pop", "EN"});
        voices.add({"Soul Voice", "R&B", "EN"});
        voices.add({"Opera Singer", "Classical", "IT"});
        voices.add({"Folk Voice", "Folk", "EN"});
        voices.add({"Rock Vocal", "Rock", "EN"});
        voices.add({"Electronic Voice", "Electronic", "EN"});
    }
    
    juce::Label headerBar;
    juce::ListBox voiceList;
    juce::TextEditor searchBox;
    juce::TextButton previewButton;
    juce::TextButton addToTrackButton;
    juce::TextButton closeButton;
    
    juce::Array<VoiceItem> voices;
};
