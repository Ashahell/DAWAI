#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Track.h"

class EffectSlot : public juce::Component {
public:
    EffectSlot() {
        addAndMakeVisible(bypassButton);
        addAndMakeVisible(effectName);
        addAndMakeVisible(removeButton);
        
        bypassButton.setButtonText("●");
        bypassButton.setClickingTogglesState(true);
        bypassButton.setToggleState(true, juce::dontSendNotification);
        bypassButton.setColour(juce::TextButton::buttonColourId, juce::Colours::green);
        
        effectName.setText("None", juce::dontSendNotification);
        effectName.setFont(juce::Font(11.0f));
        effectName.setColour(juce::Label::textColourId, juce::Colours::white);
        
        removeButton.setButtonText("×");
        removeButton.setVisible(false);
    }
    
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xFF2D2D2D));
        
        g.setColour(juce::Colours::grey.withAlpha(0.3f));
        g.drawLine(0, getHeight() - 1, getWidth(), getHeight() - 1);
    }
    
    void resized() override {
        auto area = getLocalBounds();
        area.removeFromTop(4);
        area.removeFromBottom(4);
        
        bypassButton.setBounds(area.getX() + 4, area.getY(), 20, area.getHeight() - 8);
        effectName.setBounds(bypassButton.getRight() + 4, area.getY(), area.getWidth() - 50, area.getHeight());
        removeButton.setBounds(effectName.getRight() + 4, area.getY(), 20, area.getHeight() - 8);
    }
    
    void setEffectName(const juce::String& name) {
        effectName.setText(name, juce::dontSendNotification);
    }
    
    bool isBypassed() const { return !bypassButton.getToggleState(); }
    
    juce::ToggleButton bypassButton;
    juce::Label effectName;
    juce::TextButton removeButton;
};

class FXPanel : public juce::Component, public juce::ListBoxModel {
public:
    FXPanel() {
        setSize(300, 500);
        
        addAndMakeVisible(headerBar);
        addAndMakeVisible(trackLabel);
        addAndMakeVisible(closeButton);
        addAndMakeVisible(addEffectButton);
        addAndMakeVisible(effectChainList);
        addAndMakeVisible(addSlotButton);
        
        headerBar.setText("FX PANEL", juce::dontSendNotification);
        headerBar.setFont(juce::Font(12.0f, juce::Font::bold));
        headerBar.setColour(juce::Label::textColourId, juce::Colours::white);
        
        trackLabel.setText("No Track Selected", juce::dontSendNotification);
        trackLabel.setFont(juce::Font(10.0f));
        trackLabel.setColour(juce::Label::textColourId, juce::Colours::grey);
        
        closeButton.setButtonText("×");
        closeButton.setTooltip("Close panel");
        closeButton.onClick = [this]() { setVisible(false); };
        
        addEffectButton.setButtonText("+ Add Effect");
        addEffectButton.setTooltip("Add new effect to chain");
        
        addSlotButton.setButtonText("+ Add Slot");
        addSlotButton.setTooltip("Add empty effect slot");
        
        effectChainList.setModel(this);
        effectChainList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xFF1A1A1A));
        effectChainList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xFF333333));
    }
    
    ~FXPanel() override = default;
    
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xFF1A1A1A));
        
        g.setColour(juce::Colour(0xFF333333));
        g.fillRect(0, 0, getWidth(), 40);
    }
    
    void resized() override {
        auto bounds = getLocalBounds();
        
        headerBar.setBounds(bounds.getX() + 10, bounds.getY() + 10, 120, 20);
        trackLabel.setBounds(bounds.getX() + 10, bounds.getY() + 28, 200, 14);
        closeButton.setBounds(bounds.getRight() - 30, bounds.getY() + 8, 24, 24);
        
        auto buttonRow = bounds;
        buttonRow.setY(44);
        buttonRow.setHeight(30);
        buttonRow.removeFromLeft(10);
        buttonRow.removeFromRight(10);
        
        addEffectButton.setBounds(buttonRow.getX(), buttonRow.getY(), 120, 26);
        addSlotButton.setBounds(buttonRow.getX() + 130, buttonRow.getY(), 100, 26);
        
        auto listArea = bounds;
        listArea.setY(80);
        listArea.setHeight(bounds.getHeight() - 120);
        listArea.removeFromLeft(10);
        listArea.removeFromRight(10);
        effectChainList.setBounds(listArea);
    }
    
    void setTrack(Track* track) {
        currentTrack = track;
        if (track) {
            trackLabel.setText("Track: " + track->getName(), juce::dontSendNotification);
            loadEffectsForTrack();
        } else {
            trackLabel.setText("No Track Selected", juce::dontSendNotification);
            effects.clear();
        }
        effectChainList.updateContent();
    }
    
    int getNumRows() override { return effects.size(); }
    
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override {
        if (rowIsSelected) {
            g.fillAll(juce::Colour(0xFF0078D4).withAlpha(0.3f));
        }
        
        g.setColour(juce::Colour(0xFF2D2D2D));
        g.fillRect(0, 0, width, height);
        
        if (rowNumber < effects.size()) {
            EffectItem effect = effects.getReference(rowNumber);
            
            g.setColour(effect.isBypassed ? juce::Colours::grey : juce::Colours::green);
            g.fillEllipse(4, height / 2 - 4, 8, 8);
            
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(11.0f));
            g.drawText(effect.name, 20, 4, width - 30, height - 8, juce::Justification::centredLeft);
        }
        
        g.setColour(juce::Colours::grey.withAlpha(0.3f));
        g.drawLine(0, height - 1, width, height - 1);
    }
    
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent& e) override {
        if (row >= 0 && row < effects.size()) {
            showEffectPicker(row);
        }
    }
    
    void showEffectPicker(int slot) {
        juce::PopupMenu menu;
        menu.addItem(1, "EQ");
        menu.addItem(2, "Compressor");
        menu.addItem(3, "Reverb");
        menu.addItem(4, "Delay");
        menu.addItem(5, "Chorus");
        menu.addItem(6, "Distortion");
        menu.addItem(7, "Filter");
        
        menu.showMenuAsync(juce::PopupMenu::Options(),
            [this, slot](int result) {
                if (result > 0) {
                    EffectItem newEffect;
                    switch (result) {
                        case 1: newEffect.name = "EQ"; break;
                        case 2: newEffect.name = "Compressor"; break;
                        case 3: newEffect.name = "Reverb"; break;
                        case 4: newEffect.name = "Delay"; break;
                        case 5: newEffect.name = "Chorus"; break;
                        case 6: newEffect.name = "Distortion"; break;
                        case 7: newEffect.name = "Filter"; break;
                    }
                    newEffect.isBypassed = false;
                    if (slot < effects.size()) {
                        effects.set(slot, newEffect);
                    } else {
                        effects.add(newEffect);
                    }
                    effectChainList.updateContent();
                }
            });
    }
    
private:
    struct EffectItem {
        juce::String name;
        bool isBypassed = false;
    };
    
    void loadEffectsForTrack() {
        effects.clear();
        for (int i = 0; i < 8; i++) {
            EffectItem effect;
            effect.name = "Slot " + juce::String(i + 1);
            effect.isBypassed = false;
            effects.add(effect);
        }
    }
    
    Track* currentTrack = nullptr;
    
    juce::Label headerBar;
    juce::Label trackLabel;
    juce::TextButton closeButton;
    juce::TextButton addEffectButton;
    juce::TextButton addSlotButton;
    juce::ListBox effectChainList;
    
    juce::Array<EffectItem> effects;
};
