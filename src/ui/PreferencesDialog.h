#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class PreferencesDialog : public juce::Component
{
public:
    PreferencesDialog();
    ~PreferencesDialog() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    enum class Section {
        Audio,
        MIDI,
        General,
        Plugins,
        Advanced
    };

    void setCurrentSection(Section section);
    Section getCurrentSection() const { return currentSection; }

    struct AudioSettings {
        double sampleRate = 44100.0;
        int bufferSize = 512;
        int inputChannels = 2;
        int outputChannels = 2;
        bool autoOpenDevice = true;
        bool resetDeviceOnPlayback = false;
    };

    struct MidiSettings {
        bool midiEnabled = true;
        bool midiClockEnabled = false;
        bool mtcEnabled = false;
    };

    struct GeneralSettings {
        bool autoSaveEnabled = true;
        int autoSaveIntervalMinutes = 5;
        int undoLevels = 100;
        bool showSplashScreen = true;
        bool checkForUpdates = true;
    };

    AudioSettings getAudioSettings() const;
    void setAudioSettings(const AudioSettings& settings);

    MidiSettings getMidiSettings() const;
    void setMidiSettings(const MidiSettings& settings);

    GeneralSettings getGeneralSettings() const;
    void setGeneralSettings(const GeneralSettings& settings);

    std::function<void()> onSettingsChanged;

private:
    Section currentSection = Section::Audio;

    juce::ComboBox sampleRateBox;
    juce::ComboBox bufferSizeBox;
    juce::ComboBox inputChannelsBox;
    juce::ComboBox outputChannelsBox;
    juce::ToggleButton autoOpenDeviceToggle;
    juce::ToggleButton resetDeviceToggle;

    juce::ToggleButton midiEnabledToggle;
    juce::ToggleButton midiClockToggle;
    juce::ToggleButton mtcToggle;

    juce::ToggleButton autoSaveToggle;
    juce::Slider autoSaveIntervalSlider;
    juce::Slider undoLevelsSlider;
    juce::ToggleButton showSplashToggle;
    juce::ToggleButton checkUpdatesToggle;

    juce::TextButton saveButton;
    juce::TextButton cancelButton;
    juce::TextButton applyButton;

    AudioSettings audioSettings;
    MidiSettings midiSettings;
    GeneralSettings generalSettings;

    void setupAudioSection();
    void setupMidiSection();
    void setupGeneralSection();
};

inline PreferencesDialog::PreferencesDialog()
{
    setSize(600, 450);

    addAndMakeVisible(sampleRateBox);
    sampleRateBox.addItem("22050 Hz", 1);
    sampleRateBox.addItem("44100 Hz", 2);
    sampleRateBox.addItem("48000 Hz", 3);
    sampleRateBox.addItem("88200 Hz", 4);
    sampleRateBox.addItem("96000 Hz", 5);
    sampleRateBox.setSelectedId(2);

    addAndMakeVisible(bufferSizeBox);
    bufferSizeBox.addItem("64 samples", 1);
    bufferSizeBox.addItem("128 samples", 2);
    bufferSizeBox.addItem("256 samples", 3);
    bufferSizeBox.addItem("512 samples", 4);
    bufferSizeBox.addItem("1024 samples", 5);
    bufferSizeBox.addItem("2048 samples", 6);
    bufferSizeBox.setSelectedId(4);

    addAndMakeVisible(autoOpenDeviceToggle);
    autoOpenDeviceToggle.setButtonText("Auto-open audio device on startup");
    autoOpenDeviceToggle.setToggleState(true, juce::dontSendNotification);

    addAndMakeVisible(resetDeviceToggle);
    resetDeviceToggle.setButtonText("Reset audio device when playback starts/stops");

    addAndMakeVisible(midiEnabledToggle);
    midiEnabledToggle.setButtonText("Enable MIDI input");
    midiEnabledToggle.setToggleState(true, juce::dontSendNotification);

    addAndMakeVisible(autoSaveToggle);
    autoSaveToggle.setButtonText("Enable auto-save");
    autoSaveToggle.setToggleState(true, juce::dontSendNotification);

    addAndMakeVisible(saveButton);
    saveButton.setButtonText("Save");
    saveButton.onClick = [this] {
        if (onSettingsChanged) onSettingsChanged();
        setVisible(false);
    };

    addAndMakeVisible(cancelButton);
    cancelButton.setButtonText("Cancel");
    cancelButton.onClick = [this] { setVisible(false); };

    addAndMakeVisible(applyButton);
    applyButton.setButtonText("Apply");
    applyButton.onClick = [this] {
        if (onSettingsChanged) onSettingsChanged();
    };
}

inline PreferencesDialog::~PreferencesDialog() = default;

inline void PreferencesDialog::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::darkgrey);

    g.setColour(juce::Colours::white);
    g.setFont(20.0f);
    g.drawText("Preferences", 20, 20, 200, 30, juce::Justification::left);

    g.setFont(14.0f);
    g.setColour(juce::Colours::lightgrey);

    g.drawText("Sample Rate:", 30, 80, 120, 25, juce::Justification::right);
    g.drawText("Buffer Size:", 30, 115, 120, 25, juce::Justification::right);
    g.drawText("Input Channels:", 30, 150, 120, 25, juce::Justification::right);
    g.drawText("Output Channels:", 30, 185, 120, 25, juce::Justification::right);
}

inline void PreferencesDialog::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromBottom(60);

    sampleRateBox.setBounds(160, 75, 150, 25);
    bufferSizeBox.setBounds(160, 110, 150, 25);
    inputChannelsBox.setBounds(160, 145, 150, 25);
    outputChannelsBox.setBounds(160, 180, 150, 25);
    autoOpenDeviceToggle.setBounds(160, 215, 300, 25);
    resetDeviceToggle.setBounds(160, 245, 300, 25);

    auto buttonRow = getLocalBounds().removeFromBottom(50);
    buttonRow.removeFromLeft(20);
    buttonRow.removeFromRight(20);

    cancelButton.setBounds(buttonRow.removeFromRight(80));
    buttonRow.removeFromRight(10);
    applyButton.setBounds(buttonRow.removeFromRight(80));
    buttonRow.removeFromRight(10);
    saveButton.setBounds(buttonRow.removeFromRight(80));
}

inline void PreferencesDialog::setCurrentSection(Section section)
{
    currentSection = section;
    repaint();
}

inline PreferencesDialog::AudioSettings PreferencesDialog::getAudioSettings() const
{
    AudioSettings settings;
    switch (sampleRateBox.getSelectedId()) {
        case 1: settings.sampleRate = 22050.0; break;
        case 2: settings.sampleRate = 44100.0; break;
        case 3: settings.sampleRate = 48000.0; break;
        case 4: settings.sampleRate = 88200.0; break;
        case 5: settings.sampleRate = 96000.0; break;
    }
    switch (bufferSizeBox.getSelectedId()) {
        case 1: settings.bufferSize = 64; break;
        case 2: settings.bufferSize = 128; break;
        case 3: settings.bufferSize = 256; break;
        case 4: settings.bufferSize = 512; break;
        case 5: settings.bufferSize = 1024; break;
        case 6: settings.bufferSize = 2048; break;
    }
    settings.autoOpenDevice = autoOpenDeviceToggle.getToggleState();
    settings.resetDeviceOnPlayback = resetDeviceToggle.getToggleState();
    return settings;
}

inline void PreferencesDialog::setAudioSettings(const AudioSettings& settings)
{
    audioSettings = settings;
}

inline PreferencesDialog::MidiSettings PreferencesDialog::getMidiSettings() const
{
    MidiSettings settings;
    settings.midiEnabled = midiEnabledToggle.getToggleState();
    settings.midiClockEnabled = midiClockToggle.getToggleState();
    settings.mtcEnabled = mtcToggle.getToggleState();
    return settings;
}

inline void PreferencesDialog::setMidiSettings(const MidiSettings& settings)
{
    midiSettings = settings;
}

inline PreferencesDialog::GeneralSettings PreferencesDialog::getGeneralSettings() const
{
    GeneralSettings settings;
    settings.autoSaveEnabled = autoSaveToggle.getToggleState();
    settings.autoSaveIntervalMinutes = (int)autoSaveIntervalSlider.getValue();
    settings.undoLevels = (int)undoLevelsSlider.getValue();
    settings.showSplashScreen = showSplashToggle.getToggleState();
    settings.checkForUpdates = checkUpdatesToggle.getToggleState();
    return settings;
}

inline void PreferencesDialog::setGeneralSettings(const GeneralSettings& settings)
{
    generalSettings = settings;
}

inline void PreferencesDialog::setupAudioSection()
{
}

inline void PreferencesDialog::setupMidiSection()
{
}

inline void PreferencesDialog::setupGeneralSection()
{
}
