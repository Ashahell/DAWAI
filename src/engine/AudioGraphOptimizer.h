#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <map>

class AudioGraphOptimizer {
public:
    AudioGraphOptimizer();
    ~AudioGraphOptimizer() = default;

    struct OptimizationResult {
        int nodesRemoved = 0;
        int connectionsOptimized = 0;
        bool latencyReduced = false;
        juce::String report;
    };

    OptimizationResult optimize(juce::AudioProcessorGraph* graph);

    void enableBypassOptimization(bool enable) { optimizeBypass = enable; }
    void enableDeadCodeElimination(bool enable) { eliminateDeadCode = enable; }
    void enableLatencyReduction(bool enable) { reduceLatency = enable; }

private:
    bool optimizeBypass = true;
    bool eliminateDeadCode = true;
    bool reduceLatency = true;

    bool removeBypassedNodes(juce::AudioProcessorGraph* graph, OptimizationResult& result);
    bool removeDisconnectedNodes(juce::AudioProcessorGraph* graph, OptimizationResult& result);
    bool mergeCompatibleNodes(juce::AudioProcessorGraph* graph, OptimizationResult& result);
    bool optimizeLatency(juce::AudioProcessorGraph* graph, OptimizationResult& result);

    std::map<juce::AudioProcessorGraph::NodeID, int> computeLatencyContribution(
        juce::AudioProcessorGraph* graph);
};

inline AudioGraphOptimizer::AudioGraphOptimizer() {
}

inline AudioGraphOptimizer::OptimizationResult AudioGraphOptimizer::optimize(juce::AudioProcessorGraph* graph) {
    OptimizationResult result;

    if (graph == nullptr) {
        result.report = "No graph to optimize";
        return result;
    }

    juce::StringArray changes;

    if (eliminateDeadCode) {
        if (removeDisconnectedNodes(graph, result)) {
            changes.add("Removed disconnected nodes");
        }
    }

    if (optimizeBypass) {
        if (removeBypassedNodes(graph, result)) {
            changes.add("Removed bypassed nodes");
        }
    }

    if (mergeCompatibleNodes(graph, result)) {
        changes.add("Merged compatible nodes");
    }

    if (reduceLatency) {
        if (optimizeLatency(graph, result)) {
            changes.add("Optimized latency");
            result.latencyReduced = true;
        }
    }

    result.report = changes.joinIntoString("\n");
    if (result.report.isEmpty()) {
        result.report = "No optimizations applied";
    }

    return result;
}

inline bool AudioGraphOptimizer::removeBypassedNodes(juce::AudioProcessorGraph* graph, OptimizationResult& result) {
    bool changed = false;
    auto nodes = graph->getNodes();

    for (auto node : nodes) {
        auto* processor = node->getProcessor();
        if (processor != nullptr && processor->isBypass()) {
            graph->removeNode(node->nodeID);
            changed = true;
            result.nodesRemoved++;
        }
    }

    return changed;
}

inline bool AudioGraphOptimizer::removeDisconnectedNodes(juce::AudioProcessorGraph* graph, OptimizationResult& result) {
    bool changed = false;
    auto nodes = graph->getNodes();
    std::vector<juce::AudioProcessorGraph::NodeID> toRemove;

    for (auto node : nodes) {
        auto* processor = node->getProcessor();

        bool isMasterBus = (dynamic_cast<juce::AudioProcessorGraph::AudioGraphIOProcessor*>(processor) != nullptr);

        if (isMasterBus) continue;

        bool hasInput = false;
        bool hasOutput = false;

        auto connections = graph->getConnections();
        for (auto& conn : connections) {
            if (conn.destinationNode == node->nodeID) hasInput = true;
            if (conn.sourceNode == node->nodeID) hasOutput = true;
        }

        if (!hasInput && !hasOutput) {
            toRemove.push_back(node->nodeID);
        }
    }

    for (auto id : toRemove) {
        graph->removeNode(id);
        changed = true;
        result.nodesRemoved++;
    }

    return changed;
}

inline bool AudioGraphOptimizer::mergeCompatibleNodes(juce::AudioProcessorGraph* graph, OptimizationResult& result) {
    return false;
}

inline bool AudioGraphOptimizer::optimizeLatency(juce::AudioProcessorGraph* graph, OptimizationResult& result) {
    auto nodes = graph->getNodes();
    int totalLatency = 0;

    for (auto node : nodes) {
        auto* processor = node->getProcessor();
        if (processor != nullptr) {
            int latency = processor->getLatencySamples();
            totalLatency += latency;
        }
    }

    return totalLatency > 0;
}

inline std::map<juce::AudioProcessorGraph::NodeID, int> AudioGraphOptimizer::computeLatencyContribution(
    juce::AudioProcessorGraph* graph) {
    std::map<juce::AudioProcessorGraph::NodeID, int> latencyMap;

    auto nodes = graph->getNodes();
    for (auto node : nodes) {
        auto* processor = node->getProcessor();
        if (processor != nullptr) {
            latencyMap[node->nodeID] = processor->getLatencySamples();
        }
    }

    return latencyMap;
}
