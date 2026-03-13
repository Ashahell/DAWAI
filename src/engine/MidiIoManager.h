#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <functional>
#include <atomic>
#include "../app/DawLogger.h"

class MidiIoManager : private juce::MidiInputCallback
{
public:
    MidiIoManager();
    ~MidiIoManager() override;

    bool initialize();
    void shutdown();

    juce::StringArray getMidiInputDevices() const;
    juce::StringArray getMidiOutputDevices() const;

    bool openMidiInput(int deviceIndex);
    bool openMidiOutput(int deviceIndex);
    void closeMidiInput();
    void closeMidiOutput();

    bool isMidiInputOpen() const { return midiInputOpen.load(); }
    bool isMidiOutputOpen() const { return midiOutputOpen.load(); }

    void sendMidiMessage(const juce::MidiMessage& message);

    std::function<void(const juce::MidiMessage&)> onMidiMessageReceived;
    std::function<void(const juce::MidiMessage&)> onMidiMessageSent;

    int getMidiInputDeviceIndex() const { return currentInputDevice; }
    int getMidiOutputDeviceIndex() const { return currentOutputDevice; }

private:
    void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message) override;

    std::unique_ptr<juce::MidiInput> midiInput;
    std::unique_ptr<juce::MidiOutput> midiOutput;
    std::atomic<bool> midiInputOpen{false};
    std::atomic<bool> midiOutputOpen{false};
    int currentInputDevice = -1;
    int currentOutputDevice = -1;
};

inline MidiIoManager::MidiIoManager()
{
}

inline MidiIoManager::~MidiIoManager()
{
    shutdown();
}

inline bool MidiIoManager::initialize()
{
    return true;
}

inline void MidiIoManager::shutdown()
{
    closeMidiInput();
    closeMidiOutput();
}

inline juce::StringArray MidiIoManager::getMidiInputDevices() const
{
    return juce::MidiInput::getDevices();
}

inline juce::StringArray MidiIoManager::getMidiOutputDevices() const
{
    return juce::MidiOutput::getDevices();
}

inline bool MidiIoManager::openMidiInput(int deviceIndex)
{
    if (deviceIndex < 0 || deviceIndex >= juce::MidiInput::getDevices().size()) {
        return false;
    }

    closeMidiInput();

    auto deviceName = juce::MidiInput::getDevices()[deviceIndex];
    midiInput = juce::MidiInput::openDevice(deviceName, this);

    if (midiInput != nullptr) {
        midiInput->start();
        midiInputOpen.store(true);
        currentInputDevice = deviceIndex;
        LOG_INFO("MidiIoManager: Opened MIDI input: " + deviceName);
        return true;
    }

    LOG_ERROR("MidiIoManager: Failed to open MIDI input: " + deviceName);
    return false;
}

inline bool MidiIoManager::openMidiOutput(int deviceIndex)
{
    if (deviceIndex < 0 || deviceIndex >= juce::MidiOutput::getDevices().size()) {
        return false;
    }

    closeMidiOutput();

    auto deviceName = juce::MidiOutput::getDevices()[deviceIndex];
    midiOutput = juce::MidiOutput::openDevice(deviceName);

    if (midiOutput != nullptr) {
        midiOutputOpen.store(true);
        currentOutputDevice = deviceIndex;
        LOG_INFO("MidiIoManager: Opened MIDI output: " + deviceName);
        return true;
    }

    LOG_ERROR("MidiIoManager: Failed to open MIDI output: " + deviceName);
    return false;
}

inline void MidiIoManager::closeMidiInput()
{
    if (midiInput != nullptr) {
        midiInput->stop();
        midiInput.reset();
        midiInputOpen.store(false);
        currentInputDevice = -1;
        LOG_DEBUG("MidiIoManager: Closed MIDI input");
    }
}

inline void MidiIoManager::closeMidiOutput()
{
    if (midiOutput != nullptr) {
        midiOutput.reset();
        midiOutputOpen.store(false);
        currentOutputDevice = -1;
        LOG_DEBUG("MidiIoManager: Closed MIDI output");
    }
}

inline void MidiIoManager::handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message)
{
    if (onMidiMessageReceived) {
        onMidiMessageReceived(message);
    }
}

inline void MidiIoManager::sendMidiMessage(const juce::MidiMessage& message)
{
    if (midiOutput != nullptr && midiOutputOpen.load()) {
        midiOutput->sendMessageNow(message);
        
        if (onMidiMessageSent) {
            onMidiMessageSent(message);
        }
    }
}
