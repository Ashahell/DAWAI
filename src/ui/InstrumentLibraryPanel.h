#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class InstrumentLibraryPanel : public juce::Component, public juce::ListBoxModel {
public:
    InstrumentLibraryPanel() {
        setSize(400, 500);
        
        addAndMakeVisible(headerBar);
        addAndMakeVisible(instrumentList);
        addAndMakeVisible(searchBox);
        addAndMakeVisible(previewButton);
        addAndMakeVisible(addToTrackButton);
        addAndMakeVisible(closeButton);
        
        headerBar.setText("INSTRUMENT LIBRARY", juce::dontSendNotification);
        headerBar.setFont(juce::Font(12.0f, juce::Font::bold));
        headerBar.setColour(juce::Label::textColourId, juce::Colours::white);
        
        searchBox.setTextToShowWhenEmpty("Search instruments...", juce::Colours::grey);
        searchBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF333333));
        searchBox.setColour(juce::TextEditor::textColourId, juce::Colours::white);
        
        previewButton.setButtonText("▶ Preview");
        previewButton.setTooltip("Preview selected instrument");
        
        addToTrackButton.setButtonText("+ Add to Track");
        addToTrackButton.setTooltip("Add instrument to selected track");
        
        closeButton.setButtonText("×");
        closeButton.setTooltip("Close panel");
        closeButton.onClick = [this]() { setVisible(false); };
        
        instrumentList.setModel(this);
        instrumentList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xFF1A1A1A));
        instrumentList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xFF333333));
        
        populateInstruments();
    }
    
    ~InstrumentLibraryPanel() override = default;
    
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
        instrumentList.setBounds(listArea);
    }
    
    int getNumRows() override { return instruments.size(); }
    
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override {
        if (rowIsSelected) {
            g.fillAll(juce::Colour(0xFF0078D4).withAlpha(0.3f));
        }
        
        if (rowNumber < instruments.size()) {
            InstrumentItem inst = instruments.getReference(rowNumber);
            
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(13.0f));
            g.drawText(inst.name, 10, 4, width - 20, 16, juce::Justification::centredLeft);
            
            g.setColour(juce::Colours::grey);
            g.setFont(juce::Font(10.0f));
            g.drawText(inst.category, 10, 22, width - 20, 12, juce::Justification::centredLeft);
            
            g.setColour(juce::Colour(0xFF888888));
            g.drawText(inst.tags, width - 80, 4, 70, 16, juce::Justification::centredRight);
        }
        
        g.setColour(juce::Colours::grey.withAlpha(0.3f));
        g.drawLine(0, height - 1, width, height - 1);
    }
    
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent& e) override {
        if (row >= 0 && row < instruments.size()) {
            if (onInstrumentSelected) onInstrumentSelected(row);
        }
    }
    
    std::function<void(int)> onInstrumentSelected;
    
private:
    struct InstrumentItem {
        juce::String name;
        juce::String category;
        juce::String tags;
    };
    
    void populateInstruments() {
        instruments.add({"Violin", "Strings", "Solo"});
        instruments.add({"Viola", "Strings", "Solo"});
        instruments.add({"Cello", "Strings", "Solo"});
        instruments.add({"Double Bass", "Strings", "Solo"});
        instruments.add({"Saxophone", "Woodwind", "Solo"});
        instruments.add({"Trumpet", "Brass", "Solo"});
        instruments.add({"Flute", "Woodwind", "Solo"});
        instruments.add({"Clarinet", "Woodwind", "Solo"});
        instruments.add({"Piano", "Keys", "Solo"});
        instruments.add({"Electric Piano", "Keys", "Synth"});
        instruments.add({"Organ", "Keys", "Classic"});
        instruments.add({"Synth Pad", "Synth", "Ambient"});
        instruments.add({"Synth Lead", "Synth", "Electronic"});
        instruments.add({"Drum Kit", "Percussion", "Drums"});
        instruments.add({"Acoustic Guitar", "Guitar", "Solo"});
        instruments.add({"Electric Guitar", "Guitar", "Rock"});
    }
    
    juce::Label headerBar;
    juce::ListBox instrumentList;
    juce::TextEditor searchBox;
    juce::TextButton previewButton;
    juce::TextButton addToTrackButton;
    juce::TextButton closeButton;
    
    juce::Array<InstrumentItem> instruments;
};
