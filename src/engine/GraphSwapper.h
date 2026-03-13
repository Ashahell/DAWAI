#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <memory>
#include "AudioSettings.h"

class GraphSwapper {
public:
    GraphSwapper();
    ~GraphSwapper();

    juce::AudioProcessorGraph* getActiveGraph() const {
        return activeGraph.load(std::memory_order_acquire);
    }

    bool prepareNewGraph(std::unique_ptr<juce::AudioProcessorGraph> newGraph,
                        double sampleRate, int blockSize);
    void commitSwap();
    void finalizeOldGraph();

    void setGracePeriodMultiplier(int buffers) { graceBuffers = buffers; }

    bool isSwapPending() const { return pendingGraph != nullptr; }
    int64_t getCallbackCount() const { return callbackCounter.load(std::memory_order_relaxed); }

private:
    juce::AudioProcessorGraph graphA;
    juce::AudioProcessorGraph graphB;
    std::atomic<juce::AudioProcessorGraph*> activeGraph{nullptr};

    std::unique_ptr<juce::AudioProcessorGraph> pendingGraph;
    juce::AudioProcessorGraph* oldGraphToDelete = nullptr;

    std::atomic<int64_t> callbackCounter{0};
    int64_t swapCommitCounter = 0;
    int graceBuffers = 4;

    double currentSampleRate = AudioSettings::getInstance().getDefaultSampleRate();
    int currentBlockSize = AudioSettings::getInstance().getDefaultBufferSize();
};

inline GraphSwapper::GraphSwapper() {
    graphA.prepareToPlay(currentSampleRate, currentBlockSize);
    graphB.prepareToPlay(currentSampleRate, currentBlockSize);
    activeGraph.store(&graphA, std::memory_order_release);
}

inline GraphSwapper::~GraphSwapper() {
    graphA.releaseResources();
    graphB.releaseResources();
    if (oldGraphToDelete != nullptr) {
        oldGraphToDelete->releaseResources();
    }
}

inline bool GraphSwapper::prepareNewGraph(std::unique_ptr<juce::AudioProcessorGraph> newGraph,
                                        double sampleRate, int blockSize) {
    if (newGraph == nullptr) return false;

    currentSampleRate = sampleRate;
    currentBlockSize = blockSize;

    newGraph->prepareToPlay(sampleRate, blockSize);

    pendingGraph = std::move(newGraph);
    swapCommitCounter = callbackCounter.load(std::memory_order_relaxed) + graceBuffers;

    return true;
}

inline void GraphSwapper::commitSwap() {
    if (pendingGraph == nullptr) return;

    auto* current = activeGraph.load(std::memory_order_acquire);
    juce::AudioProcessorGraph* target = (current == &graphA) ? &graphB : &graphA;

    target->releaseResources();
    *target = std::move(*pendingGraph);
    pendingGraph.reset();

    oldGraphToDelete = current;
    activeGraph.store(target, std::memory_order_release);
    swapCommitCounter = callbackCounter.load(std::memory_order_acquire);
}

inline void GraphSwapper::finalizeOldGraph() {
    if (oldGraphToDelete != nullptr) {
        oldGraphToDelete->releaseResources();
        oldGraphToDelete = nullptr;
    }
}
