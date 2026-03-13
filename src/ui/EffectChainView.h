#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

class EffectChainView : public juce::Component,
                      private juce::Button::Listener,
                      private juce::ListBoxModel {
public:
    EffectChainView();
    ~EffectChainView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setProcessor(juce::AudioProcessor* processor);
    juce::AudioProcessor* getProcessor() const { return processor; }

    void addPlugin(const juce::String& pluginId);
    void removePlugin(int index);
    void movePlugin(int fromIndex, int toIndex);

    std::function<void(int)> onPluginSelected;
    std::function<void(int)> onPluginBypassToggled;
    std::function<void(int)> onPluginRemoved;

private:
    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int rowNumber, const juce::MouseEvent& e) override;

    void buttonClicked(juce::Button* button) override;

    juce::AudioProcessor* processor = nullptr;
    juce::StringArray plugins;

    juce::Label titleLabel;
    juce::ListBox pluginList;
    juce::TextButton addButton;
    juce::TextButton removeButton;
    juce::TextButton moveUpButton;
    juce::TextButton moveDownButton;
    juce::TextButton closeButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EffectChainView)
};

inline EffectChainView::EffectChainView() {
    titleLabel.setText("Effect Chain", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    pluginList.setModel(this);
    addAndMakeVisible(pluginList);

    addButton.setButtonText("+ Add");
    addButton.addListener(this);
    addAndMakeVisible(addButton);

    removeButton.setButtonText("- Remove");
    removeButton.addListener(this);
    addAndMakeVisible(removeButton);

    moveUpButton.setButtonText("Up");
    moveUpButton.addListener(this);
    addAndMakeVisible(moveUpButton);

    moveDownButton.setButtonText("Down");
    moveDownButton.addListener(this);
    addAndMakeVisible(moveDownButton);

    closeButton.setButtonText("X");
    closeButton.addListener(this);
    addAndMakeVisible(closeButton);

    setOpaque(true);
}

inline EffectChainView::~EffectChainView() {
}

inline void EffectChainView::setProcessor(juce::AudioProcessor* proc) {
    processor = proc;
    pluginList.updateContent();
    repaint();
}

inline void EffectChainView::addPlugin(const juce::String& pluginId) {
    plugins.add(pluginId);
    pluginList.updateContent();
}

inline void EffectChainView::removePlugin(int index) {
    if (index >= 0 && index < plugins.size()) {
        plugins.remove(index);
        pluginList.updateContent();
        if (onPluginRemoved) {
            onPluginRemoved(index);
        }
    }
}

inline void EffectChainView::movePlugin(int fromIndex, int toIndex) {
    if (fromIndex >= 0 && fromIndex < plugins.size() &&
        toIndex >= 0 && toIndex < plugins.size()) {
        plugins.swap(fromIndex, toIndex);
        pluginList.updateContent();
    }
}

inline void EffectChainView::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey);
}

inline void EffectChainView::resized() {
    auto area = getLocalBounds();
    area.reduce(10, 10);

    closeButton.setBounds(area.getWidth() - 30, 0, 30, 25);
    titleLabel.setBounds(area.removeFromTop(25));

    area.removeFromTop(5);
    pluginList.setBounds(area.removeFromTop(area.getHeight() - 50));

    auto buttonRow = area.removeFromBottom(30);
    addButton.setBounds(buttonRow.removeFromLeft(60));
    removeButton.setBounds(buttonRow.removeFromLeft(80));
    moveUpButton.setBounds(buttonRow.removeFromLeft(50));
    moveDownButton.setBounds(buttonRow.removeFromLeft(50));
}

inline int EffectChainView::getNumRows() {
    return plugins.size();
}

inline void EffectChainView::paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) {
    if (rowIsSelected) {
        g.fillAll(juce::Colours::highlight);
    } else {
        g.fillAll(rowNumber % 2 == 0 ? juce::Colours::darkgrey : juce::Colours::grey);
    }

    g.setColour(juce::Colours::white);
    g.setFont(14.0f);

    if (rowNumber >= 0 && rowNumber < plugins.size()) {
        g.drawText(plugins[rowNumber], 10, 0, width - 20, height, juce::Justification::centredLeft);
    }
}

inline void EffectChainView::listBoxItemDoubleClicked(int rowNumber, const juce::MouseEvent& e) {
    if (onPluginSelected) {
        onPluginSelected(rowNumber);
    }
}

inline void EffectChainView::buttonClicked(juce::Button* button) {
    if (button == &closeButton) {
        setVisible(false);
    } else if (button == &removeButton) {
        int selected = pluginList.getSelectedRow();
        if (selected >= 0) {
            removePlugin(selected);
        }
    } else if (button == &moveUpButton) {
        int selected = pluginList.getSelectedRow();
        if (selected > 0) {
            movePlugin(selected, selected - 1);
        }
    } else if (button == &moveDownButton) {
        int selected = pluginList.getSelectedRow();
        if (selected >= 0 && selected < plugins.size() - 1) {
            movePlugin(selected, selected + 1);
        }
    } else if (button == &addButton) {
    }
}
