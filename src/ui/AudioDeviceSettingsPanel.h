#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>

class AudioDeviceSettingsPanel : public juce::Component,
                               private juce::Button::Listener,
                               private juce::ComboBox::Listener {
public:
    explicit AudioDeviceSettingsPanel(juce::AudioDeviceManager& dm);
    ~AudioDeviceSettingsPanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void refreshDevices();

    std::function<void()> onDeviceChanged;

private:
    void buttonClicked(juce::Button* button) override;
    void comboBoxChanged(juce::ComboBox* comboBox) override;

    juce::AudioDeviceManager& deviceManager;

    juce::Label titleLabel;
    juce::ComboBox outputDeviceBox;
    juce::Label outputDeviceLabel;
    
    juce::ComboBox inputDeviceBox;
    juce::Label inputDeviceLabel;
    
    juce::ComboBox sampleRateBox;
    juce::Label sampleRateLabel;
    
    juce::ComboBox bufferSizeBox;
    juce::Label bufferSizeLabel;
    
    juce::TextButton refreshButton;
    juce::TextButton closeButton;

    static constexpr int labelWidth = 120;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioDeviceSettingsPanel)
};

inline AudioDeviceSettingsPanel::AudioDeviceSettingsPanel(juce::AudioDeviceManager& dm)
    : deviceManager(dm)
{
    titleLabel.setText("Audio Device Settings", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    outputDeviceLabel.setText("Output Device:", juce::dontSendNotification);
    addAndMakeVisible(outputDeviceLabel);
    
    outputDeviceBox.addListener(this);
    addAndMakeVisible(outputDeviceBox);

    inputDeviceLabel.setText("Input Device:", juce::dontSendNotification);
    addAndMakeVisible(inputDeviceLabel);
    
    inputDeviceBox.addListener(this);
    addAndMakeVisible(inputDeviceBox);

    sampleRateLabel.setText("Sample Rate:", juce::dontSendNotification);
    addAndMakeVisible(sampleRateLabel);
    
    sampleRateBox.addListener(this);
    addAndMakeVisible(sampleRateBox);

    bufferSizeLabel.setText("Buffer Size:", juce::dontSendNotification);
    addAndMakeVisible(bufferSizeLabel);
    
    bufferSizeBox.addListener(this);
    addAndMakeVisible(bufferSizeBox);

    refreshButton.setButtonText("Refresh");
    refreshButton.addListener(this);
    addAndMakeVisible(refreshButton);

    closeButton.setButtonText("Close");
    closeButton.addListener(this);
    addAndMakeVisible(closeButton);

    setOpaque(true);
    refreshDevices();
}

inline AudioDeviceSettingsPanel::~AudioDeviceSettingsPanel() {
}

inline void AudioDeviceSettingsPanel::refreshDevices() {
    outputDeviceBox.clear();
    inputDeviceBox.clear();
    sampleRateBox.clear();
    bufferSizeBox.clear();

    // Get current device setup
    auto currentSetup = deviceManager.getCurrentDeviceTypeObject();
    
    // Get output devices - use the device manager's built-in method
    juce::StringArray outputDevices = deviceManager.getOutputDeviceNames();
    for (int i = 0; i < outputDevices.size(); ++i) {
        outputDeviceBox.addItem(outputDevices[i], i + 1);
    }
    
    // Get input devices
    juce::StringArray inputDevices = deviceManager.getInputDeviceNames();
    inputDeviceBox.addItem("None", 1);
    for (int i = 0; i < inputDevices.size(); ++i) {
        inputDeviceBox.addItem(inputDevices[i], i + 2);
    }

    sampleRateBox.addItem("44100", 1);
    sampleRateBox.addItem("48000", 2);
    sampleRateBox.addItem("88200", 3);
    sampleRateBox.addItem("96000", 4);
    sampleRateBox.setSelectedId(2);

    bufferSizeBox.addItem("64", 1);
    bufferSizeBox.addItem("128", 2);
    bufferSizeBox.addItem("256", 3);
    bufferSizeBox.addItem("512", 4);
    bufferSizeBox.addItem("1024", 5);
    bufferSizeBox.addItem("2048", 6);
    bufferSizeBox.setSelectedId(3);
}

inline void AudioDeviceSettingsPanel::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey);
}

inline void AudioDeviceSettingsPanel::resized() {
    auto area = getLocalBounds();
    area.reduce(15, 15);

    titleLabel.setBounds(area.removeFromTop(30));

    area.removeFromTop(10);
    auto row1 = area.removeFromTop(25);
    outputDeviceLabel.setBounds(row1.removeFromLeft(labelWidth));
    outputDeviceBox.setBounds(row1);

    area.removeFromTop(5);
    auto row2 = area.removeFromTop(25);
    inputDeviceLabel.setBounds(row2.removeFromLeft(labelWidth));
    inputDeviceBox.setBounds(row2);

    area.removeFromTop(5);
    auto row3 = area.removeFromTop(25);
    sampleRateLabel.setBounds(row3.removeFromLeft(labelWidth));
    sampleRateBox.setBounds(row3);

    area.removeFromTop(5);
    auto row4 = area.removeFromTop(25);
    bufferSizeLabel.setBounds(row4.removeFromLeft(labelWidth));
    bufferSizeBox.setBounds(row4);

    area.removeFromTop(15);
    auto buttonRow = area.removeFromTop(30);
    refreshButton.setBounds(buttonRow.removeFromLeft(100));
    closeButton.setBounds(buttonRow.removeFromRight(80));
}

inline void AudioDeviceSettingsPanel::buttonClicked(juce::Button* button) {
    if (button == &refreshButton) {
        refreshDevices();
    } else if (button == &closeButton) {
        setVisible(false);
    }
}

inline void AudioDeviceSettingsPanel::comboBoxChanged(juce::ComboBox* comboBox) {
    if (onDeviceChanged) {
        onDeviceChanged();
    }
}
