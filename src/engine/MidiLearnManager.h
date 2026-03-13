#pragma once

#include <juce_core/juce_core.h>
#include <map>
#include "../app/DawLogger.h"

class MidiLearnManager
{
public:
    MidiLearnManager();
    ~MidiLearnManager() = default;

    struct MidiMapping {
        int channel;
        int controllerNumber;
        float minValue;
        float maxValue;
        juce::String parameterName;
        bool isActive;
    };

    void startLearning(const juce::String& parameterName);
    void stopLearning();
    bool isLearning() const { return learningMode.load(); }

    void handleMidiMessage(int channel, int controllerNumber, float value);

    void addMapping(const MidiMapping& mapping);
    void removeMapping(const juce::String& parameterName);
    void clearAllMappings();

    MidiMapping* getMapping(const juce::String& parameterName);
    std::vector<MidiMapping> getAllMappings() const;

    void setMappingActive(const juce::String& parameterName, bool active);

    std::function<void(const juce::String& parameter, float value)> onMidiControlChanged;

private:
    std::map<juce::String, MidiMapping> mappings;
    std::atomic<bool> learningMode{false};
    juce::String currentLearningParameter;
    std::mutex mappingLock;
};

inline MidiLearnManager::MidiLearnManager()
{
}

inline void MidiLearnManager::startLearning(const juce::String& parameterName)
{
    std::lock_guard<std::mutex> lock(mappingLock);
    learningMode.store(true);
    currentLearningParameter = parameterName;
    LOG_DEBUG("MidiLearnManager: Started learning for " + parameterName);
}

inline void MidiLearnManager::stopLearning()
{
    std::lock_guard<std::mutex> lock(mappingLock);
    learningMode.store(false);
    currentLearningParameter = "";
    LOG_DEBUG("MidiLearnManager: Stopped learning");
}

inline void MidiLearnManager::handleMidiMessage(int channel, int controllerNumber, float value)
{
    std::lock_guard<std::mutex> lock(mappingLock);

    if (learningMode.load() && currentLearningParameter.isNotEmpty()) {
        MidiMapping mapping;
        mapping.channel = channel;
        mapping.controllerNumber = controllerNumber;
        mapping.minValue = 0.0f;
        mapping.maxValue = 1.0f;
        mapping.parameterName = currentLearningParameter;
        mapping.isActive = true;

        mappings[currentLearningParameter] = mapping;
        
        learningMode.store(false);
        currentLearningParameter = "";
        
        LOG_DEBUG("MidiLearnManager: Mapped CC" + 
            juce::String(controllerNumber) + " on channel " + 
            juce::String(channel) + " to " + mapping.parameterName);
        
        return;
    }

    for (auto& pair : mappings) {
        if (pair.second.channel == channel && 
            pair.second.controllerNumber == controllerNumber &&
            pair.second.isActive) {
            
            float scaledValue = pair.second.minValue + 
                value * (pair.second.maxValue - pair.second.minValue);
            
            if (onMidiControlChanged) {
                onMidiControlChanged(pair.first, scaledValue);
            }
        }
    }
}

inline void MidiLearnManager::addMapping(const MidiMapping& mapping)
{
    std::lock_guard<std::mutex> lock(mappingLock);
    mappings[mapping.parameterName] = mapping;
}

inline void MidiLearnManager::removeMapping(const juce::String& parameterName)
{
    std::lock_guard<std::mutex> lock(mappingLock);
    mappings.erase(parameterName);
}

inline void MidiLearnManager::clearAllMappings()
{
    std::lock_guard<std::mutex> lock(mappingLock);
    mappings.clear();
}

inline MidiLearnManager::MidiMapping* MidiLearnManager::getMapping(const juce::String& parameterName)
{
    std::lock_guard<std::mutex> lock(mappingLock);
    auto it = mappings.find(parameterName);
    if (it != mappings.end()) {
        return &it->second;
    }
    return nullptr;
}

inline std::vector<MidiLearnManager::MidiMapping> MidiLearnManager::getAllMappings() const
{
    std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(mappingLock));
    std::vector<MidiMapping> result;
    for (const auto& pair : mappings) {
        result.push_back(pair.second);
    }
    return result;
}

inline void MidiLearnManager::setMappingActive(const juce::String& parameterName, bool active)
{
    std::lock_guard<std::mutex> lock(mappingLock);
    auto it = mappings.find(parameterName);
    if (it != mappings.end()) {
        it->second.isActive = active;
    }
}
