#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../app/KeyboardManager.h"

class KeyboardShortcutsPanel : public juce::Component,
                              private juce::Button::Listener {
public:
    KeyboardShortcutsPanel();
    ~KeyboardShortcutsPanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void buttonClicked(juce::Button* button) override;
    void rebuildList();

    KeyboardManager& keyboardManager;

    juce::ListBox shortcutsList;
    juce::TextButton resetButton;
    juce::TextButton closeButton;
    juce::Label titleLabel;

    class ShortcutsListModel;
    std::unique_ptr<ShortcutsListModel> listModel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KeyboardShortcutsPanel)
};

class KeyboardShortcutsPanel::ShortcutsListModel : public juce::ListBoxModel {
public:
    ShortcutsListModel(KeyboardManager& km) : keyboardManager(km) {}

    int getNumRows() override {
        return keyboardManager.getBindingsForCommand("").size();
    }

    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override {
        if (rowIsSelected) {
            g.fillAll(juce::Colours::highlight);
        } else {
            g.fillAll(rowNumber % 2 == 0 ? juce::Colours::darkgrey : juce::Colours::grey);
        }

        g.setColour(juce::Colours::white);
        g.setFont(14.0f);

        auto bindings = keyboardManager.getBindingsForCommand("");
        if (rowNumber < bindings.size()) {
            auto& binding = bindings.getReference(rowNumber);
            g.drawText(binding.description, 10, 0, width - 20, height, juce::Justification::centredLeft);
        }
    }

private:
    KeyboardManager& keyboardManager;
};

inline KeyboardShortcutsPanel::KeyboardShortcutsPanel()
    : keyboardManager(KeyboardManager::getInstance())
{
    titleLabel.setText("Keyboard Shortcuts", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    listModel = std::make_unique<ShortcutsListModel>(keyboardManager);
    shortcutsList.setModel(listModel.get());
    addAndMakeVisible(shortcutsList);

    resetButton.setButtonText("Reset to Defaults");
    resetButton.addListener(this);
    addAndMakeVisible(resetButton);

    closeButton.setButtonText("Close");
    closeButton.addListener(this);
    addAndMakeVisible(closeButton);

    setOpaque(true);
    rebuildList();
}

inline KeyboardShortcutsPanel::~KeyboardShortcutsPanel() {
}

inline void KeyboardShortcutsPanel::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey.darker());
}

inline void KeyboardShortcutsPanel::resized() {
    auto area = getLocalBounds();
    area.reduce(10, 10);

    titleLabel.setBounds(area.removeFromTop(30));

    area.removeFromTop(10);
    shortcutsList.setBounds(area.removeFromTop(area.getHeight() - 80));

    auto buttonRow = area.removeFromBottom(30);
    resetButton.setBounds(buttonRow.removeFromLeft(150));
    closeButton.setBounds(buttonRow.removeFromRight(80));
}

inline void KeyboardShortcutsPanel::buttonClicked(juce::Button* button) {
    if (button == &closeButton) {
        setVisible(false);
    } else if (button == &resetButton) {
        keyboardManager.loadDefaultBindings();
        rebuildList();
    }
}

inline void KeyboardShortcutsPanel::rebuildList() {
    shortcutsList.updateContent();
}
