#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>

class MidiDevicePanel : public juce::Component,
                      private juce::Button::Listener,
                      private juce::ComboBox::Listener {
public:
    explicit MidiDevicePanel(juce::MidiDeviceManager& midiManager);
    ~MidiDevicePanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void refreshDevices();

private:
    void buttonClicked(juce::Button* button) override;
    void comboBoxChanged(juce::ComboBox* comboBox) override;

    juce::MidiDeviceManager& midiManager;

    juce::Label titleLabel;
    juce::ComboBox inputDeviceBox;
    juce::Label inputDeviceLabel;
    juce::TextButton inputEnabledButton;
    
    juce::ComboBox outputDeviceBox;
    juce::Label outputDeviceLabel;
    juce::TextButton outputEnabledButton;
    
    juce::TextButton refreshButton;
    juce::TextButton closeButton;

    static constexpr int labelWidth = 120;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiDevicePanel)
};

inline MidiDevicePanel::MidiDevicePanel(juce::MidiDeviceManager& midi)
    : midiManager(midi)
{
    titleLabel.setText("MIDI Device Settings", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    inputDeviceLabel.setText("Input Device:", juce::dontSendNotification);
    addAndMakeVisible(inputDeviceLabel);
    
    inputDeviceBox.addListener(this);
    addAndMakeVisible(inputDeviceBox);

    inputEnabledButton.setButtonText("Input On");
    inputEnabledButton.setClickingTogglesState(true);
    inputEnabledButton.addListener(this);
    addAndMakeVisible(inputEnabledButton);

    outputDeviceLabel.setText("Output Device:", juce::dontSendNotification);
    addAndMakeVisible(outputDeviceLabel);
    
    outputDeviceBox.addListener(this);
    addAndMakeVisible(outputDeviceBox);

    outputEnabledButton.setButtonText("Output On");
    outputEnabledButton.setClickingTogglesState(true);
    outputEnabledButton.addListener(this);
    addAndMakeVisible(outputEnabledButton);

    refreshButton.setButtonText("Refresh");
    refreshButton.addListener(this);
    addAndMakeVisible(refreshButton);

    closeButton.setButtonText("Close");
    closeButton.addListener(this);
    addAndMakeVisible(closeButton);

    setOpaque(true);
    refreshDevices();
}

inline MidiDevicePanel::~MidiDevicePanel() {
}

inline void MidiDevicePanel::refreshDevices() {
    inputDeviceBox.clear();
    outputDeviceBox.clear();

    auto inputDevices = midiManager.getAvailableInputDevices();
    inputDeviceBox.addItem("None", 1);
    for (int i = 0; i < inputDevices.size(); ++i) {
        inputDeviceBox.addItem(inputDevices[i].name, i + 2);
    }

    auto outputDevices = midiManager.getAvailableOutputDevices();
    outputDeviceBox.addItem("None", 1);
    for (int i = 0; i < outputDevices.size(); ++i) {
        outputDeviceBox.addItem(outputDevices[i].name, i + 2);
    }
}

inline void MidiDevicePanel::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey);
}

inline void MidiDevicePanel::resized() {
    auto area = getLocalBounds();
    area.reduce(15, 15);

    titleLabel.setBounds(area.removeFromTop(30));

    area.removeFromTop(10);
    auto row1 = area.removeFromTop(25);
    inputDeviceLabel.setBounds(row1.removeFromLeft(labelWidth));
    inputDeviceBox.setBounds(row1.removeFromLeft(row1.getWidth() - 80));
    inputEnabledButton.setBounds(row1);

    area.removeFromTop(5);
    auto row2 = area.removeFromTop(25);
    outputDeviceLabel.setBounds(row2.removeFromLeft(labelWidth));
    outputDeviceBox.setBounds(row2.removeFromLeft(row2.getWidth() - 80));
    outputEnabledButton.setBounds(row2);

    area.removeFromTop(15);
    auto buttonRow = area.removeFromTop(30);
    refreshButton.setBounds(buttonRow.removeFromLeft(100));
    closeButton.setBounds(buttonRow.removeFromRight(80));
}

inline void MidiDevicePanel::buttonClicked(juce::Button* button) {
    if (button == &refreshButton) {
        refreshDevices();
    } else if (button == &closeButton) {
        setVisible(false);
    }
}

inline void MidiDevicePanel::comboBoxChanged(juce::ComboBox* comboBox) {
}
