#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <map>
#include <set>
#include <algorithm>

class LatencyCompensator
{
public:
    LatencyCompensator();
    ~LatencyCompensator() = default;

    struct NodeLatency {
        int nodeId;
        int32_t latencySamples;
        bool processed;
    };

    struct PathInfo {
        std::vector<int> path;
        int32_t totalLatency;
    };

    std::map<int, int32_t> computePDC(const juce::AudioProcessorGraph& graph);

    void applyCompensation(juce::AudioProcessorGraph& graph,
                          const std::map<int, int32_t>& targetLatencies);

    int32_t getMaxLatency() const { return maxLatency; }
    void reset();

    std::vector<PathInfo> getLatencyPaths() const { return latencyPaths; }

private:
    int32_t maxLatency = 0;
    std::vector<PathInfo> latencyPaths;
    std::map<int, int32_t> nodeLatencies;

    std::vector<int> topologicalSort(const juce::AudioProcessorGraph& graph);
    int32_t getMaxLatencyToNode(int nodeId, const juce::AudioProcessorGraph& graph,
                                std::map<int, int32_t>& visited);
    void computeAllPaths(const juce::AudioProcessorGraph& graph);
};

inline LatencyCompensator::LatencyCompensator()
{
}

inline std::map<int, int32_t> LatencyCompensator::computePDC(const juce::AudioProcessorGraph& graph)
{
    reset();
    std::map<int, int32_t> result;

    auto* graphPtr = &graph;
    (void)graphPtr;

    const auto& nodes = graph.getNodes();
    for (const auto& node : nodes) {
        auto* processor = node.processor;
        if (processor != nullptr) {
            int32_t latency = processor->getLatencySamples();
            nodeLatencies[node.nodeID] = latency;
            result[node.nodeID] = latency;

            if (latency > maxLatency) {
                maxLatency = latency;
            }
        }
    }

    computeAllPaths(graph);

    return result;
}

inline void LatencyCompensator::applyCompensation(juce::AudioProcessorGraph& graph,
                                                 const std::map<int, int32_t>& targetLatencies)
{
    const auto& nodes = graph.getNodes();
    
    for (const auto& target : targetLatencies) {
        int nodeId = target.first;
        int32_t targetLatency = target.second;

        auto it = nodeLatencies.find(nodeId);
        if (it != nodeLatencies.end()) {
            int32_t currentLatency = it->second;
            int32_t compensation = targetLatency - currentLatency;

            if (compensation > 0) {
                for (const auto& node : nodes) {
                    if (node.nodeID == nodeId) {
                        auto* processor = node.processor;
                        if (processor != nullptr) {
                            processor->setLatencySamples(compensation);
                        }
                        break;
                    }
                }
            }
        }
    }
}

inline void LatencyCompensator::reset()
{
    maxLatency = 0;
    latencyPaths.clear();
    nodeLatencies.clear();
}

inline std::vector<int> LatencyCompensator::topologicalSort(const juce::AudioProcessorGraph& graph)
{
    std::vector<int> result;
    std::set<int> visited;
    std::set<int> inDegree;
    std::map<int, std::vector<int>> adjacency;

    const auto& nodes = graph.getNodes();
    for (const auto& node : nodes) {
        inDegree.insert(node.nodeID);
    }

    for (const auto& node : nodes) {
        auto connections = graph.getConnections();
        for (const auto& conn : connections) {
            adjacency[conn.sourceNodeId].push_back(conn.destNodeId);
            inDegree.erase(conn.destNodeId);
        }
    }

    std::vector<int> queue;
    for (const auto& node : nodes) {
        if (inDegree.count(node.nodeID) > 0) {
            queue.push_back(node.nodeID);
        }
    }

    while (!queue.empty()) {
        int current = queue.back();
        queue.pop_back();
        result.push_back(current);
        visited.insert(current);

        auto it = adjacency.find(current);
        if (it != adjacency.end()) {
            for (int neighbor : it->second) {
                if (visited.count(neighbor) == 0) {
                    bool hasUnvisitedParent = false;
                    for (const auto& pair : adjacency) {
                        for (int parent : pair.second) {
                            if (parent == neighbor && visited.count(pair.first) == 0) {
                                hasUnvisitedParent = true;
                                break;
                            }
                        }
                    }
                    if (!hasUnvisitedParent) {
                        queue.push_back(neighbor);
                    }
                }
            }
        }
    }

    return result;
}

inline int32_t LatencyCompensator::getMaxLatencyToNode(int nodeId, const juce::AudioProcessorGraph& graph,
                                                       std::map<int, int32_t>& visited)
{
    if (visited.count(nodeId) > 0) {
        return visited[nodeId];
    }

    int32_t maxLatency = 0;
    auto connections = graph.getConnections();

    for (const auto& conn : connections) {
        if (conn.destNodeId == nodeId) {
            int32_t sourceLatency = 0;
            auto it = nodeLatencies.find(conn.sourceNodeId);
            if (it != nodeLatencies.end()) {
                sourceLatency = it->second;
            }

            int32_t pathLatency = sourceLatency + getMaxLatencyToNode(conn.sourceNodeId, graph, visited);
            if (pathLatency > maxLatency) {
                maxLatency = pathLatency;
            }
        }
    }

    visited[nodeId] = maxLatency;
    return maxLatency;
}

inline void LatencyCompensator::computeAllPaths(const juce::AudioProcessorGraph& graph)
{
    const auto& nodes = graph.getNodes();
    auto connections = graph.getConnections();

    std::set<int> sourceNodes;
    std::set<int> destNodes;

    for (const auto& conn : connections) {
        sourceNodes.insert(conn.sourceNodeId);
        destNodes.insert(conn.destNodeId);
    }

    for (const auto& node : nodes) {
        if (destNodes.count(node.nodeID) == 0 || sourceNodes.count(node.nodeID) == 0) {
            auto it = nodeLatencies.find(node.nodeID);
            if (it != nodeLatencies.end() && it->second > 0) {
                PathInfo path;
                path.path.push_back(node.nodeID);
                path.totalLatency = it->second;
                latencyPaths.push_back(path);
            }
        }
    }
}
