#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Project.h"
#include "../engine/Transport.h"

class GlobalTracksPanel : public juce::Component, private juce::Timer {
public:
    GlobalTracksPanel(Project& project, Transport& transport)
        : project(project), transport(transport)
    {
        setOpaque(true);
        setSize(800, 60);
        
        addAndMakeVisible(collapseButton);
        collapseButton.setButtonText("▼");
        collapseButton.setClickingTogglesState(true);
        collapseButton.setToggleState(false, juce::dontSendNotification);
        collapseButton.onClick = [this]() {
            isCollapsed = collapseButton.getToggleState();
            collapseButton.setButtonText(isCollapsed ? "▶" : "▼");
            setVisible(!isCollapsed);
            if (onCollapseChanged) onCollapseChanged(!isCollapsed);
        };
        
        tempoLabel.setText("TEMPO", juce::dontSendNotification);
        tempoLabel.setFont(juce::Font(9.0f, juce::Font::bold));
        tempoLabel.setColour(juce::Label::textColourId, juce::Colours::grey);
        tempoLabel.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(tempoLabel);
        
        timeSigPanelLabel.setText("TIME SIG", juce::dontSendNotification);
        timeSigPanelLabel.setFont(juce::Font(9.0f, juce::Font::bold));
        timeSigPanelLabel.setColour(juce::Label::textColourId, juce::Colours::grey);
        timeSigPanelLabel.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(timeSigPanelLabel);
        
        chordPanelLabel.setText("CHORD", juce::dontSendNotification);
        chordPanelLabel.setFont(juce::Font(9.0f, juce::Font::bold));
        chordPanelLabel.setColour(juce::Label::textColourId, juce::Colours::grey);
        chordPanelLabel.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(chordPanelLabel);
        
        tempoValueLabel.setText("120.0", juce::dontSendNotification);
        tempoValueLabel.setFont(juce::Font(11.0f, juce::Font::bold));
        tempoValueLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        tempoValueLabel.setJustificationType(juce::Justification::centred);
        tempoValueLabel.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(tempoValueLabel);
        
        timeSigValueLabel.setText("4/4", juce::dontSendNotification);
        timeSigValueLabel.setFont(juce::Font(11.0f, juce::Font::bold));
        timeSigValueLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        timeSigValueLabel.setJustificationType(juce::Justification::centred);
        timeSigValueLabel.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(timeSigValueLabel);
        
        chordValueLabel.setText("C", juce::dontSendNotification);
        chordValueLabel.setFont(juce::Font(11.0f, juce::Font::bold));
        chordValueLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        chordValueLabel.setJustificationType(juce::Justification::centred);
        chordValueLabel.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(chordValueLabel);
        
        startTimer(100);
    }
    
    ~GlobalTracksPanel() override = default;
    
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xFF1A1A1A));
        
        g.setColour(juce::Colours::grey.withAlpha(0.3f));
        g.drawLine(0, getHeight() - 1, getWidth(), getHeight() - 1);
        
        g.setColour(juce::Colour(0xFF333333));
        g.fillRect(tempoTrackArea.getX(), tempoTrackArea.getY(), tempoTrackArea.getWidth(), tempoTrackArea.getHeight());
        g.fillRect(timeSigTrackArea.getX(), timeSigTrackArea.getY(), timeSigTrackArea.getWidth(), timeSigTrackArea.getHeight());
        g.fillRect(chordTrackArea.getX(), chordTrackArea.getY(), chordTrackArea.getWidth(), chordTrackArea.getHeight());
    }
    
    void resized() override {
        auto area = getLocalBounds();
        area.removeFromTop(2);
        area.removeFromBottom(2);
        
        collapseButton.setBounds(area.getX() + 4, area.getY(), 20, area.getHeight() - 4);
        
        int labelWidth = 50;
        int valueWidth = 50;
        int trackHeight = area.getHeight() - 20;
        
        tempoLabel.setBounds(area.getX() + 28, area.getY() + 2, labelWidth, 12);
        tempoTrackArea = {area.getX() + 28, tempoLabel.getBottom() + 2, area.getWidth() - 100, trackHeight};
        
        tempoValueLabel.setBounds(tempoTrackArea.getX() + 4, tempoTrackArea.getY() + 2, valueWidth, trackHeight - 4);
        
        int secondX = tempoTrackArea.getRight() + 10;
        timeSigPanelLabel.setBounds(secondX, area.getY() + 2, labelWidth, 12);
        timeSigTrackArea = {secondX, timeSigPanelLabel.getBottom() + 2, 80, trackHeight};
        
        timeSigValueLabel.setBounds(timeSigTrackArea.getX() + 4, timeSigTrackArea.getY() + 2, 40, trackHeight - 4);
        
        int thirdX = timeSigTrackArea.getRight() + 10;
        chordPanelLabel.setBounds(thirdX, area.getY() + 2, labelWidth, 12);
        chordTrackArea = {thirdX, chordPanelLabel.getBottom() + 2, 80, trackHeight};
        
        chordValueLabel.setBounds(chordTrackArea.getX() + 4, chordTrackArea.getY() + 2, 40, trackHeight - 4);
    }
    
    void setCollapsed(bool collapsed) {
        isCollapsed = collapsed;
        collapseButton.setToggleState(collapsed, juce::dontSendNotification);
        collapseButton.setButtonText(collapsed ? "▶" : "▼");
        setVisible(!collapsed);
    }
    
    bool isCollapsedState() const { return isCollapsed; }
    
    std::function<void(bool)> onCollapseChanged;
    
private:
    void timerCallback() override {
        double tempo = transport.getTempo();
        tempoValueLabel.setText(juce::String(tempo, 1), juce::dontSendNotification);
        
        int timeSigNumerator = 4;
        int timeSigDenominator = 4;
        timeSigValueLabel.setText(juce::String(timeSigNumerator) + "/" + juce::String(timeSigDenominator), 
                                   juce::dontSendNotification);
        
        juce::String currentChord = getCurrentChord();
        chordValueLabel.setText(currentChord, juce::dontSendNotification);
    }
    
    juce::String getCurrentChord() {
        double currentTime = transport.getDisplayTimeSeconds();
        return "C";
    }
    
    Project& project;
    Transport& transport;
    bool isCollapsed = false;
    
    juce::TextButton collapseButton;
    juce::Label tempoLabel, timeSigPanelLabel, chordPanelLabel;
    juce::Label tempoValueLabel, timeSigValueLabel, chordValueLabel;
    juce::Rectangle<int> tempoTrackArea, timeSigTrackArea, chordTrackArea;
};
