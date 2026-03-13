#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "engine/PluginManager.h"

class PluginBrowser : public juce::Component,
                      public juce::ListBoxModel,
                      public juce::ChangeListener
{
public:
    explicit PluginBrowser(PluginManager& pluginManager);
    ~PluginBrowser() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void scanForPlugins();
    void loadSelectedPlugin();

    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent& e) override;

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    std::function<void(std::unique_ptr<juce::AudioPluginInstance>)> onPluginSelected;

private:
    PluginManager& pluginManager;
    juce::ListBox pluginList;
    juce::TextButton scanButton{"Scan Plugins"};
    juce::TextButton loadButton{"Load Selected"};
    juce::TextButton cancelButton{"Close"};
    juce::Label statusLabel;
    juce::Label infoLabel;
    juce::ComboBox formatFilter;

    juce::Array<juce::PluginDescription> availablePlugins;
    int selectedIndex = -1;

    void updatePluginList();
};

inline PluginBrowser::PluginBrowser(PluginManager& pm)
    : pluginManager(pm)
{
    addAndMakeVisible(pluginList);
    pluginList.setModel(this);
    pluginList.setMultipleSelectionEnabled(false);

    addAndMakeVisible(scanButton);
    scanButton.onClick = [this] { scanForPlugins(); };

    addAndMakeVisible(loadButton);
    loadButton.onClick = [this] { loadSelectedPlugin(); };
    loadButton.setEnabled(false);

    addAndMakeVisible(cancelButton);
    cancelButton.onClick = [this] { setVisible(false); };

    addAndMakeVisible(statusLabel);
    statusLabel.setText("Click 'Scan Plugins' to find available plugins", juce::dontSendNotification);

    addAndMakeVisible(infoLabel);
    infoLabel.setText("", juce::dontSendNotification);

    addAndMakeVisible(formatFilter);
    formatFilter.addItem("All Formats", 1);
    formatFilter.addItem("VST3", 2);
    formatFilter.addItem("VST2", 3);
    formatFilter.setSelectedId(1);

    pluginManager.addChangeListener(this);
}

inline PluginBrowser::~PluginBrowser()
{
    pluginManager.removeChangeListener(this);
}

inline void PluginBrowser::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::darkgrey);
}

inline void PluginBrowser::resized()
{
    auto bounds = getLocalBounds();
    bounds.reduce(10, 10);

    auto topRow = bounds.removeFromTop(30);
    formatFilter.setBounds(topRow.removeFromLeft(150));
    topRow.removeFromLeft(10);
    scanButton.setBounds(topRow.removeFromLeft(120));

    bounds.removeFromTop(10);
    auto listBounds = bounds.removeFromTop(bounds.getHeight() - 120);
    pluginList.setBounds(listBounds);

    bounds.removeFromTop(10);
    auto infoBounds = bounds.removeFromTop(40);
    infoLabel.setBounds(infoBounds);

    auto buttonRow = bounds.removeFromBottom(30);
    cancelButton.setBounds(buttonRow.removeFromRight(80));
    buttonRow.removeFromRight(10);
    loadButton.setBounds(buttonRow.removeFromRight(120));

    statusLabel.setBounds(bounds);
}

inline void PluginBrowser::scanForPlugins()
{
    statusLabel.setText("Scanning for plugins...", juce::dontSendNotification);
    scanButton.setEnabled(false);

    std::thread([this]() {
        pluginManager.scanForPlugins();
        juce::MessageManager::callAsync([this]() {
            statusLabel.setText("Scan complete.", juce::dontSendNotification);
            scanButton.setEnabled(true);
            updatePluginList();
        });
    }).detach();
}

inline void PluginBrowser::updatePluginList()
{
    availablePlugins = pluginManager.getAvailablePlugins();
    pluginList.updateContent();
    pluginList.repaint();
}

inline void PluginBrowser::loadSelectedPlugin()
{
    if (selectedIndex < 0 || selectedIndex >= availablePlugins.size())
        return;

    auto desc = availablePlugins[selectedIndex];
    juce::String errorMessage;

    auto plugin = pluginManager.createPluginInstance(desc, 44100.0, 512, errorMessage);

    if (plugin != nullptr) {
        if (onPluginSelected) {
            onPluginSelected(std::move(plugin));
        }
        setVisible(false);
    } else {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon,
            "Plugin Load Error",
            "Failed to load plugin: " + errorMessage);
    }
}

inline int PluginBrowser::getNumRows()
{
    return availablePlugins.size();
}

inline void PluginBrowser::paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
    if (rowNumber >= availablePlugins.size())
        return;

    juce::PluginDescription desc = availablePlugins[rowNumber];

    if (rowIsSelected) {
        g.fillAll(juce::Colours::blue);
    }

    g.setColour(rowIsSelected ? juce::Colours::white : juce::Colours::lightgrey);
    g.setFont(14.0f);

    auto text = desc.name + " - " + desc.pluginFormatName;
    g.drawText(text, 10, 0, width - 20, height, juce::Justification::centredLeft);
}

inline void PluginBrowser::listBoxItemDoubleClicked(int row, const juce::MouseEvent& e)
{
    selectedIndex = row;
    loadSelectedPlugin();
}

inline void PluginBrowser::changeListenerCallback(juce::ChangeBroadcaster* source)
{
    updatePluginList();
    statusLabel.setText("Found " + juce::String(availablePlugins.size()) + " plugins", juce::dontSendNotification);
}
