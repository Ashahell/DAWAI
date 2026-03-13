#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <unordered_map>
#include <memory>
#include <mutex>

enum class BusDirection {
    Input,
    Output
};

class AudioBus {
public:
    AudioBus() : busId(0), busName(""), direction(BusDirection::Output), 
        channelCount(2), isMainBus(false), isActive(true), isHidden(false),
        color(0xFF808080) {}
    AudioBus(int id, const juce::String& name, BusDirection dir, int channels, bool main = false)
        : busId(id), busName(name), direction(dir), channelCount(channels),
        isMainBus(main), isActive(true), isHidden(false), color(0xFF808080) {}
    ~AudioBus() = default;

    int getBusId() const { return busId; }
    const juce::String& getName() const { return busName; }
    BusDirection getDirection() const { return direction; }
    int getChannelCount() const { return channelCount; }
    bool isMain() const { return isMainBus; }
    bool getIsActive() const { return isActive; }
    bool getIsHidden() const { return isHidden; }
    juce::uint32 getColor() const { return color; }

    void setName(const juce::String& name) { busName = name; }
    void setChannelCount(int channels) { channelCount = juce::jmax(1, channels); }
    void setIsActive(bool active) { isActive = active; }
    void setIsHidden(bool hidden) { isHidden = hidden; }
    void setColor(juce::uint32 newColor) { color = newColor; }

    bool isInput() const { return direction == BusDirection::Input; }
    bool isOutput() const { return direction == BusDirection::Output; }

private:
    int busId;
    juce::String busName;
    BusDirection direction;
    int channelCount;
    bool isMainBus;
    bool isActive;
    bool isHidden;
    juce::uint32 color;
};

class BusManager {
public:
    BusManager();
    ~BusManager() = default;

    int addBus(const juce::String& name, BusDirection direction, int channelCount, bool isMain = false);
    void removeBus(int busId);
    AudioBus* getBus(int busId);
    const AudioBus* getBus(int busId) const;
    int getNumBuses() const { return (int)buses.size(); }

    int getNumInputBuses() const;
    int getNumOutputBuses() const;
    int getNumChannels(BusDirection direction) const;

    AudioBus* getMainInputBus();
    AudioBus* getMainOutputBus();
    const AudioBus* getMainInputBus() const;
    const AudioBus* getMainOutputBus() const;

    std::vector<AudioBus*> getBuses(BusDirection direction);
    std::vector<const AudioBus*> getBuses(BusDirection direction) const;

    void setBusName(int busId, const juce::String& name);
    void setBusChannelCount(int busId, int channels);
    void setBusActive(int busId, bool active);

    bool canAddBus(BusDirection direction) const;
    bool canRemoveBus(int busId) const;

    void prepareToPlay(double sampleRate, int samplesPerBlock);
    void processBuses(juce::AudioBuffer<float>& mainBuffer);

    juce::ValueTree serialize() const;
    void deserialize(const juce::ValueTree& state);

    class Listener {
    public:
        virtual ~Listener() = default;
        virtual void busAdded(const AudioBus& bus) = 0;
        virtual void busRemoved(int busId) = 0;
        virtual void busChanged(const AudioBus& bus) = 0;
    };

    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    struct BusEntry {
        AudioBus bus;
    };

    std::unordered_map<int, BusEntry> buses;
    int nextBusId;
    double currentSampleRate;
    int currentBlockSize;
    std::mutex mutex;
    std::vector<Listener*> listeners;

    void notifyBusAdded(const AudioBus& bus);
    void notifyBusRemoved(int busId);
    void notifyBusChanged(const AudioBus& bus);
};

inline BusManager::BusManager() : nextBusId(1), currentSampleRate(44100.0), currentBlockSize(512) {
    addBus("Main Input", BusDirection::Input, 2, true);
    addBus("Main Output", BusDirection::Output, 2, true);
}

inline int BusManager::addBus(const juce::String& name, BusDirection direction, 
    int channelCount, bool isMain) {
    std::lock_guard<std::mutex> lock(mutex);
    int id = nextBusId++;
    buses[id] = BusEntry{AudioBus(id, name, direction, channelCount, isMain)};
    notifyBusAdded(buses[id].bus);
    return id;
}

inline void BusManager::removeBus(int busId) {
    std::lock_guard<std::mutex> lock(mutex);
    if (canRemoveBus(busId)) {
        buses.erase(busId);
        notifyBusRemoved(busId);
    }
}

inline AudioBus* BusManager::getBus(int busId) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = buses.find(busId);
    if (it != buses.end()) return &it->second.bus;
    return nullptr;
}

inline const AudioBus* BusManager::getBus(int busId) const {
    auto it = buses.find(busId);
    if (it != buses.end()) return &it->second.bus;
    return nullptr;
}

inline int BusManager::getNumInputBuses() const {
    int count = 0;
    for (const auto& pair : buses) {
        if (pair.second.bus.isInput()) ++count;
    }
    return count;
}

inline int BusManager::getNumOutputBuses() const {
    int count = 0;
    for (const auto& pair : buses) {
        if (pair.second.bus.isOutput()) ++count;
    }
    return count;
}

inline int BusManager::getNumChannels(BusDirection direction) const {
    int channels = 0;
    for (const auto& pair : buses) {
        if (pair.second.bus.getDirection() == direction && pair.second.bus.getIsActive())
            channels += pair.second.bus.getChannelCount();
    }
    return channels;
}

inline AudioBus* BusManager::getMainInputBus() {
    for (auto& pair : buses) {
        if (pair.second.bus.isInput() && pair.second.bus.isMain())
            return &pair.second.bus;
    }
    return nullptr;
}

inline AudioBus* BusManager::getMainOutputBus() {
    for (auto& pair : buses) {
        if (pair.second.bus.isOutput() && pair.second.bus.isMain())
            return &pair.second.bus;
    }
    return nullptr;
}

inline const AudioBus* BusManager::getMainInputBus() const {
    for (const auto& pair : buses) {
        if (pair.second.bus.isInput() && pair.second.bus.isMain())
            return &pair.second.bus;
    }
    return nullptr;
}

inline const AudioBus* BusManager::getMainOutputBus() const {
    for (const auto& pair : buses) {
        if (pair.second.bus.isOutput() && pair.second.bus.isMain())
            return &pair.second.bus;
    }
    return nullptr;
}

inline std::vector<AudioBus*> BusManager::getBuses(BusDirection direction) {
    std::vector<AudioBus*> result;
    for (auto& pair : buses) {
        if (pair.second.bus.getDirection() == direction)
            result.push_back(&pair.second.bus);
    }
    return result;
}

inline std::vector<const AudioBus*> BusManager::getBuses(BusDirection direction) const {
    std::vector<const AudioBus*> result;
    for (const auto& pair : buses) {
        if (pair.second.bus.getDirection() == direction)
            result.push_back(&pair.second.bus);
    }
    return result;
}

inline void BusManager::setBusName(int busId, const juce::String& name) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = buses.find(busId);
    if (it != buses.end()) {
        it->second.bus.setName(name);
        notifyBusChanged(it->second.bus);
    }
}

inline void BusManager::setBusChannelCount(int busId, int channels) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = buses.find(busId);
    if (it != buses.end()) {
        it->second.bus.setChannelCount(channels);
        notifyBusChanged(it->second.bus);
    }
}

inline void BusManager::setBusActive(int busId, bool active) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = buses.find(busId);
    if (it != buses.end()) {
        it->second.bus.setIsActive(active);
        notifyBusChanged(it->second.bus);
    }
}

inline bool BusManager::canAddBus(BusDirection direction) const {
    if (direction == BusDirection::Input) return true;
    return getNumOutputBuses() < 16;
}

inline bool BusManager::canRemoveBus(int busId) const {
    auto it = buses.find(busId);
    if (it == buses.end()) return false;
    if (it->second.bus.isMain()) return false;
    return true;
}

inline void BusManager::prepareToPlay(double sampleRate, int samplesPerBlock) {
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;
}

inline void BusManager::processBuses(juce::AudioBuffer<float>& mainBuffer) {
}

inline void BusManager::addListener(Listener* listener) {
    std::lock_guard<std::mutex> lock(mutex);
    if (listener != nullptr) {
        listeners.push_back(listener);
    }
}

inline void BusManager::removeListener(Listener* listener) {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto it = listeners.begin(); it != listeners.end(); ++it) {
        if (*it == listener) {
            listeners.erase(it);
            break;
        }
    }
}

inline void BusManager::notifyBusAdded(const AudioBus& bus) {
    for (auto* listener : listeners) {
        listener->busAdded(bus);
    }
}

inline void BusManager::notifyBusRemoved(int busId) {
    for (auto* listener : listeners) {
        listener->busRemoved(busId);
    }
}

inline void BusManager::notifyBusChanged(const AudioBus& bus) {
    for (auto* listener : listeners) {
        listener->busChanged(bus);
    }
}

inline juce::ValueTree BusManager::serialize() const {
    juce::ValueTree state("BUS_MANAGER");

    for (const auto& pair : buses) {
        juce::ValueTree busTree("BUS");
        busTree.setProperty("id", pair.first, nullptr);
        busTree.setProperty("name", pair.second.bus.getName(), nullptr);
        busTree.setProperty("direction", (int)pair.second.bus.getDirection(), nullptr);
        busTree.setProperty("channels", pair.second.bus.getChannelCount(), nullptr);
        busTree.setProperty("main", pair.second.bus.isMain(), nullptr);
        busTree.setProperty("active", pair.second.bus.getIsActive(), nullptr);
        busTree.setProperty("hidden", pair.second.bus.getIsHidden(), nullptr);
        busTree.setProperty("color", pair.second.bus.getColor(), nullptr);
        state.addChild(busTree, -1, nullptr);
    }

    return state;
}

inline void BusManager::deserialize(const juce::ValueTree& state) {
    if (state.getType() != juce::Identifier("BUS_MANAGER")) return;

    std::lock_guard<std::mutex> lock(mutex);
    buses.clear();

    for (int i = 0; i < state.getNumChildren(); ++i) {
        auto child = state.getChild(i);
        if (child.getType() == juce::Identifier("BUS")) {
            int id = child.getProperty("id", 0);
            juce::String name = child.getProperty("name", "Bus");
            BusDirection dir = (BusDirection)child.getProperty("direction", 1);
            int channels = child.getProperty("channels", 2);
            bool main = child.getProperty("main", false);

            buses[id] = BusEntry{AudioBus(id, name, dir, channels, main)};
            buses[id].bus.setIsActive(child.getProperty("active", true));
            buses[id].bus.setIsHidden(child.getProperty("hidden", false));
            buses[id].bus.setColor(child.getProperty("color", 0xFF808080));

            nextBusId = juce::jmax(nextBusId, id + 1);
        }
    }
}
