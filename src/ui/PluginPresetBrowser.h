#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../engine/PresetManager.h"

class PluginPresetBrowser : public juce::Component,
                           private juce::Button::Listener,
                           private juce::ListBoxModel {
public:
    PluginPresetBrowser(PresetManager& presetManager);
    ~PluginPresetBrowser() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setPluginId(const juce::String& pluginId);
    juce::String getPluginId() const { return currentPluginId; }

    void refreshPresets();

    std::function<void(const juce::String& presetName)> onPresetSelected;
    std::function<void()> onPresetSaveRequested;

private:
    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int rowNumber, const juce::MouseEvent& e) override;

    void buttonClicked(juce::Button* button) override;

    PresetManager& presetManager;
    juce::String currentPluginId;

    juce::ListBox presetsList;
    juce::TextButton saveButton;
    juce::TextButton deleteButton;
    juce::TextButton renameButton;
    juce::TextButton closeButton;
    juce::Label titleLabel;
    juce::Label pluginLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginPresetBrowser)
};

inline PluginPresetBrowser::PluginPresetBrowser(PresetManager& pm)
    : presetManager(pm)
{
    titleLabel.setText("Plugin Presets", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    pluginLabel.setText("No plugin selected", juce::dontSendNotification);
    pluginLabel.setFont(juce::Font(12.0f));
    addAndMakeVisible(pluginLabel);

    presetsList.setModel(this);
    addAndMakeVisible(presetsList);

    saveButton.setButtonText("Save");
    saveButton.addListener(this);
    addAndMakeVisible(saveButton);

    deleteButton.setButtonText("Delete");
    deleteButton.addListener(this);
    addAndMakeVisible(deleteButton);

    renameButton.setButtonText("Rename");
    renameButton.addListener(this);
    addAndMakeVisible(renameButton);

    closeButton.setButtonText("Close");
    closeButton.addListener(this);
    addAndMakeVisible(closeButton);

    setOpaque(true);
}

inline PluginPresetBrowser::~PluginPresetBrowser() {
}

inline void PluginPresetBrowser::setPluginId(const juce::String& pluginId) {
    currentPluginId = pluginId;
    pluginLabel.setText("Plugin: " + pluginId, juce::dontSendNotification);
    refreshPresets();
}

inline void PluginPresetBrowser::refreshPresets() {
    presetsList.updateContent();
    repaint();
}

inline void PluginPresetBrowser::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey);
}

inline void PluginPresetBrowser::resized() {
    auto area = getLocalBounds();
    area.reduce(10, 10);

    titleLabel.setBounds(area.removeFromTop(25));

    pluginLabel.setBounds(area.removeFromTop(20));
    area.removeFromTop(5);

    presetsList.setBounds(area.removeFromTop(area.getHeight() - 80));

    auto buttonRow = area.removeFromBottom(30);
    saveButton.setBounds(buttonRow.removeFromLeft(70));
    deleteButton.setBounds(buttonRow.removeFromLeft(70));
    renameButton.setBounds(buttonRow.removeFromLeft(70));
    closeButton.setBounds(buttonRow.removeFromRight(70));
}

inline int PluginPresetBrowser::getNumRows() {
    if (currentPluginId.isEmpty()) return 0;
    return presetManager.getNumPresets(currentPluginId);
}

inline void PluginPresetBrowser::paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) {
    if (rowIsSelected) {
        g.fillAll(juce::Colours::highlight);
    } else {
        g.fillAll(rowNumber % 2 == 0 ? juce::Colours::darkgrey : juce::Colours::grey);
    }

    g.setColour(juce::Colours::white);
    g.setFont(14.0f);

    auto presets = presetManager.getPresets(currentPluginId);
    if (rowNumber >= 0 && rowNumber < presets.size()) {
        g.drawText(presets[rowNumber], 10, 0, width - 20, height, juce::Justification::centredLeft);
    }
}

inline void PluginPresetBrowser::listBoxItemDoubleClicked(int rowNumber, const juce::MouseEvent& e) {
    auto presets = presetManager.getPresets(currentPluginId);
    if (rowNumber >= 0 && rowNumber < presets.size()) {
        if (onPresetSelected) {
            onPresetSelected(presets[rowNumber]);
        }
    }
}

inline void PluginPresetBrowser::buttonClicked(juce::Button* button) {
    if (button == &closeButton) {
        setVisible(false);
    } else if (button == &saveButton) {
        if (onPresetSaveRequested) {
            onPresetSaveRequested();
        }
    } else if (button == &deleteButton) {
        int selectedRow = presetsList.getSelectedRow();
        if (selectedRow >= 0) {
            auto presets = presetManager.getPresets(currentPluginId);
            if (selectedRow < (int)presets.size()) {
                presetManager.deletePreset(currentPluginId, presets[selectedRow]);
                refreshPresets();
            }
        }
    } else if (button == &renameButton) {
    }
}
