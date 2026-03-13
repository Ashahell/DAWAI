#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <unordered_map>
#include <mutex>

enum class RoutingNodeType {
    Input,
    Output,
    Bus,
    Processor,
    Aux
};

class RoutingNode {
public:
    RoutingNode() : nodeId(0), type(RoutingNodeType::Input), channelCount(2), 
        isActive(true), latencySamples(0) {}
    RoutingNode(int id, const juce::String& name, RoutingNodeType nodeType, int channels)
        : nodeId(id), nodeName(name), type(nodeType), channelCount(channels),
        isActive(true), latencySamples(0) {}
    ~RoutingNode() = default;

    int getNodeId() const { return nodeId; }
    const juce::String& getName() const { return nodeName; }
    RoutingNodeType getType() const { return type; }
    int getChannelCount() const { return channelCount; }
    bool getIsActive() const { return isActive; }
    int getLatencySamples() const { return latencySamples; }

    void setName(const juce::String& name) { nodeName = name; }
    void setChannelCount(int channels) { channelCount = juce::jmax(1, channels); }
    void setIsActive(bool active) { isActive = active; }
    void setLatencySamples(int latency) { latencySamples = juce::jmax(0, latency); }

private:
    int nodeId;
    juce::String nodeName;
    RoutingNodeType type;
    int channelCount;
    bool isActive;
    int latencySamples;
};

struct RoutingConnection {
    RoutingConnection() : sourceNodeId(-1), destNodeId(-1), sourceChannel(0), 
        destChannel(0), gain(1.0f), isMuted(false), isSolo(false) {}
    RoutingConnection(int src, int dst, int srcCh, int dstCh, float g)
        : sourceNodeId(src), destNodeId(dst), sourceChannel(srcCh),
        destChannel(dstCh), gain(g), isMuted(false), isSolo(false) {}

    int sourceNodeId;
    int destNodeId;
    int sourceChannel;
    int destChannel;
    float gain;
    bool isMuted;
    bool isSolo;
};

class RoutingMatrix {
public:
    RoutingMatrix();
    ~RoutingMatrix() = default;

    int addNode(const juce::String& name, RoutingNodeType type, int channelCount);
    void removeNode(int nodeId);
    RoutingNode* getNode(int nodeId);
    const RoutingNode* getNode(int nodeId) const;
    int getNumNodes() const { return (int)nodes.size(); }

    int addConnection(int sourceNodeId, int destNodeId, int sourceChannel, 
        int destChannel, float gain = 1.0f);
    void removeConnection(int connectionId);
    RoutingConnection* getConnection(int connectionId);
    const RoutingConnection* getConnection(int connectionId) const;
    int getNumConnections() const { return (int)connections.size(); }

    std::vector<int> getConnectionsFromNode(int nodeId) const;
    std::vector<int> getConnectionsToNode(int nodeId) const;

    void setConnectionGain(int connectionId, float gain);
    void setConnectionMute(int connectionId, bool muted);
    void setConnectionSolo(int connectionId, bool solo);

    void clearAllConnections();
    void clearNodeConnections(int nodeId);

    void prepareToPlay(double sampleRate, int samplesPerBlock);
    void processBlock(juce::AudioBuffer<float>& buffer);

    juce::String getNodeTypeString(RoutingNodeType type) const;
    juce::ValueTree serialize() const;
    void deserialize(const juce::ValueTree& state);

private:
    struct NodeEntry {
        RoutingNode node;
    };
    struct ConnectionEntry {
        RoutingConnection connection;
    };

    std::unordered_map<int, NodeEntry> nodes;
    std::unordered_map<int, ConnectionEntry> connections;
    int nextNodeId;
    int nextConnectionId;
    double currentSampleRate;
    int currentBlockSize;
    std::mutex mutex;

    int getOrCreateNodeIndex(int nodeId) const;
    juce::AudioBuffer<float> tempBuffer;
};

inline RoutingMatrix::RoutingMatrix() : nextNodeId(1), nextConnectionId(1),
    currentSampleRate(44100.0), currentBlockSize(512) {}

inline int RoutingMatrix::addNode(const juce::String& name, RoutingNodeType type, int channelCount) {
    std::lock_guard<std::mutex> lock(mutex);
    int id = nextNodeId++;
    nodes[id] = NodeEntry{RoutingNode(id, name, type, channelCount)};
    return id;
}

inline void RoutingMatrix::removeNode(int nodeId) {
    std::lock_guard<std::mutex> lock(mutex);
    clearNodeConnections(nodeId);
    nodes.erase(nodeId);
}

inline RoutingNode* RoutingMatrix::getNode(int nodeId) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = nodes.find(nodeId);
    if (it != nodes.end()) return &it->second.node;
    return nullptr;
}

inline const RoutingNode* RoutingMatrix::getNode(int nodeId) const {
    auto it = nodes.find(nodeId);
    if (it != nodes.end()) return &it->second.node;
    return nullptr;
}

inline int RoutingMatrix::addConnection(int sourceNodeId, int destNodeId, 
    int sourceChannel, int destChannel, float gain) {
    std::lock_guard<std::mutex> lock(mutex);
    if (nodes.find(sourceNodeId) == nodes.end() || nodes.find(destNodeId) == nodes.end())
        return -1;

    int id = nextConnectionId++;
    connections[id] = ConnectionEntry{RoutingConnection(sourceNodeId, destNodeId, 
        sourceChannel, destChannel, gain)};
    return id;
}

inline void RoutingMatrix::removeConnection(int connectionId) {
    std::lock_guard<std::mutex> lock(mutex);
    connections.erase(connectionId);
}

inline RoutingConnection* RoutingMatrix::getConnection(int connectionId) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = connections.find(connectionId);
    if (it != connections.end()) return &it->second.connection;
    return nullptr;
}

inline const RoutingConnection* RoutingMatrix::getConnection(int connectionId) const {
    auto it = connections.find(connectionId);
    if (it != connections.end()) return &it->second.connection;
    return nullptr;
}

inline std::vector<int> RoutingMatrix::getConnectionsFromNode(int nodeId) const {
    std::vector<int> result;
    for (const auto& pair : connections) {
        if (pair.second.connection.sourceNodeId == nodeId)
            result.push_back(pair.first);
    }
    return result;
}

inline std::vector<int> RoutingMatrix::getConnectionsToNode(int nodeId) const {
    std::vector<int> result;
    for (const auto& pair : connections) {
        if (pair.second.connection.destNodeId == nodeId)
            result.push_back(pair.first);
    }
    return result;
}

inline void RoutingMatrix::setConnectionGain(int connectionId, float gain) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = connections.find(connectionId);
    if (it != connections.end())
        it->second.connection.gain = juce::jlimit(0.0f, 2.0f, gain);
}

inline void RoutingMatrix::setConnectionMute(int connectionId, bool muted) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = connections.find(connectionId);
    if (it != connections.end())
        it->second.connection.isMuted = muted;
}

inline void RoutingMatrix::setConnectionSolo(int connectionId, bool solo) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = connections.find(connectionId);
    if (it != connections.end())
        it->second.connection.isSolo = solo;
}

inline void RoutingMatrix::clearAllConnections() {
    std::lock_guard<std::mutex> lock(mutex);
    connections.clear();
}

inline void RoutingMatrix::clearNodeConnections(int nodeId) {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto it = connections.begin(); it != connections.end(); ) {
        if (it->second.connection.sourceNodeId == nodeId || 
            it->second.connection.destNodeId == nodeId)
            it = connections.erase(it);
        else
            ++it;
    }
}

inline void RoutingMatrix::prepareToPlay(double sampleRate, int samplesPerBlock) {
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;
    tempBuffer.setSize(2, samplesPerBlock);
}

inline void RoutingMatrix::processBlock(juce::AudioBuffer<float>& buffer) {
    if (connections.empty()) return;

    tempBuffer.setSize(buffer.getNumChannels(), buffer.getNumSamples(), false, false);
    tempBuffer.clear();

    for (const auto& pair : connections) {
        const auto& conn = pair.second.connection;
        if (!conn.isMuted) {
            auto* srcNode = getNode(conn.sourceNodeId);
            auto* dstNode = getNode(conn.destNodeId);
            if (srcNode && dstNode && srcNode->getIsActive() && dstNode->getIsActive()) {
                int srcCh = juce::jmin(conn.sourceChannel, buffer.getNumChannels() - 1);
                int dstCh = juce::jmin(conn.destChannel, tempBuffer.getNumChannels() - 1);
                tempBuffer.addFromWithGain(dstCh, 0, buffer, srcCh, 0, buffer.getNumSamples(), conn.gain);
            }
        }
    }

    buffer.copyFrom(0, 0, tempBuffer, 0, 0, buffer.getNumSamples());
    if (buffer.getNumChannels() > 1 && tempBuffer.getNumChannels() > 1)
        buffer.copyFrom(1, 0, tempBuffer, 1, 0, buffer.getNumSamples());
}

inline int RoutingMatrix::getOrCreateNodeIndex(int nodeId) const {
    auto it = nodes.find(nodeId);
    if (it != nodes.end()) return (int)std::distance(nodes.begin(), it);
    return -1;
}

inline juce::String RoutingMatrix::getNodeTypeString(RoutingNodeType type) const {
    switch (type) {
        case RoutingNodeType::Input: return "Input";
        case RoutingNodeType::Output: return "Output";
        case RoutingNodeType::Bus: return "Bus";
        case RoutingNodeType::Processor: return "Processor";
        case RoutingNodeType::Aux: return "Aux";
        default: return "Unknown";
    }
}

inline juce::ValueTree RoutingMatrix::serialize() const {
    juce::ValueTree state("ROUTING_MATRIX");
    
    for (const auto& pair : nodes) {
        juce::ValueTree nodeTree("NODE");
        nodeTree.setProperty("id", pair.first, nullptr);
        nodeTree.setProperty("name", pair.second.node.getName(), nullptr);
        nodeTree.setProperty("type", (int)pair.second.node.getType(), nullptr);
        nodeTree.setProperty("channels", pair.second.node.getChannelCount(), nullptr);
        nodeTree.setProperty("active", pair.second.node.getIsActive(), nullptr);
        nodeTree.setProperty("latency", pair.second.node.getLatencySamples(), nullptr);
        state.addChild(nodeTree, -1, nullptr);
    }

    for (const auto& pair : connections) {
        juce::ValueTree connTree("CONNECTION");
        connTree.setProperty("id", pair.first, nullptr);
        connTree.setProperty("source", pair.second.connection.sourceNodeId, nullptr);
        connTree.setProperty("dest", pair.second.connection.destNodeId, nullptr);
        connTree.setProperty("srcChannel", pair.second.connection.sourceChannel, nullptr);
        connTree.setProperty("dstChannel", pair.second.connection.destChannel, nullptr);
        connTree.setProperty("gain", pair.second.connection.gain, nullptr);
        connTree.setProperty("mute", pair.second.connection.isMuted, nullptr);
        connTree.setProperty("solo", pair.second.connection.isSolo, nullptr);
        state.addChild(connTree, -1, nullptr);
    }

    return state;
}

inline void RoutingMatrix::deserialize(const juce::ValueTree& state) {
    if (state.getType() != juce::Identifier("ROUTING_MATRIX")) return;

    nodes.clear();
    connections.clear();

    for (int i = 0; i < state.getNumChildren(); ++i) {
        auto child = state.getChild(i);
        if (child.getType() == juce::Identifier("NODE")) {
            int id = child.getProperty("id", 0);
            juce::String name = child.getProperty("name", "Node");
            RoutingNodeType type = (RoutingNodeType)child.getProperty("type", 0);
            int channels = child.getProperty("channels", 2);
            nodes[id] = NodeEntry{RoutingNode(id, name, type, channels)};
            nodes[id].node.setIsActive(child.getProperty("active", true));
            nodes[id].node.setLatencySamples(child.getProperty("latency", 0));
            nextNodeId = juce::jmax(nextNodeId, id + 1);
        }
        else if (child.getType() == juce::Identifier("CONNECTION")) {
            int id = child.getProperty("id", 0);
            int src = child.getProperty("source", -1);
            int dst = child.getProperty("dest", -1);
            int srcCh = child.getProperty("srcChannel", 0);
            int dstCh = child.getProperty("dstChannel", 0);
            float gain = child.getProperty("gain", 1.0f);
            connections[id] = ConnectionEntry{RoutingConnection(src, dst, srcCh, dstCh, gain)};
            connections[id].connection.isMuted = child.getProperty("mute", false);
            connections[id].connection.isSolo = child.getProperty("solo", false);
            nextConnectionId = juce::jmax(nextConnectionId, id + 1);
        }
    }
}
