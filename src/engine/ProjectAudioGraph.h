#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../project/Project.h"
#include "Transport.h"
#include "AudioClipPlayer.h"
#include "../app/DawLogger.h"

class ProjectAudioGraph {
public:
    ProjectAudioGraph(Project& project, Transport& transport);
    ~ProjectAudioGraph();

    std::unique_ptr<juce::AudioProcessorGraph> buildGraph();
    void refresh();

    juce::AudioProcessorGraph* getGraph() { return graph.get(); }
    
    int getClipNodesSize() const { return (int)clipNodes.size(); }

    // Returns the clip players to process for the given selection state.
    // - selectedTrackIndex == -1 AND selectedClips empty → return ALL players (no filter)
    // - selectedTrackIndex >= 0 AND selectedClips empty  → return only players on that track
    // - selectedClips non-empty                          → return only those specific clips
    std::vector<AudioClipPlayer*> getClipPlayersForSelection(
        int selectedTrackIndex,
        const std::vector<std::pair<int,int>>& selectedClips) const
    {
        std::vector<AudioClipPlayer*> result;
        bool noSelection = (selectedTrackIndex < 0 && selectedClips.empty());

        for (const auto& info : clipNodes)
        {
            if (info.player == nullptr) continue;

            if (noSelection)
            {
                result.push_back(info.player);
            }
            else if (!selectedClips.empty())
            {
                // Clip-level selection: include clip only if it's in the selection list
                for (const auto& sel : selectedClips)
                {
                    if (sel.first == info.trackIndex && sel.second == info.clipIndexWithSource)
                    {
                        result.push_back(info.player);
                        break;
                    }
                }
            }
            else
            {
                // Track-level selection: include all clips on the selected track
                if (info.trackIndex == selectedTrackIndex)
                    result.push_back(info.player);
            }
        }
        return result;
    }

    // Reset all clip players so they re-read from the current transport position.
    void resetAllClipsToStart()
    {
        for (auto& info : clipNodes)
            if (info.player != nullptr)
                info.player->resetToStart();
    }

private:
    Project& project;
    Transport& transport;
    std::unique_ptr<juce::AudioProcessorGraph> graph;

    struct ClipNodeInfo {
        juce::ValueTree clip;
        AudioClipPlayer* player = nullptr; // non-owning — the graph node owns the processor
        juce::AudioProcessorGraph::Node* node = nullptr;
        int trackIndex = -1;           // which track this clip belongs to
        int clipIndexWithSource = -1;  // index among sourced clips on that track
    };

    std::vector<ClipNodeInfo> clipNodes;

    void clearGraph();
    void buildClipNodes();
    void connectNodes();
};

inline ProjectAudioGraph::ProjectAudioGraph(Project& project, Transport& transport)
    : project(project), transport(transport) {
    graph = std::make_unique<juce::AudioProcessorGraph>();
}

inline ProjectAudioGraph::~ProjectAudioGraph() = default;

inline std::unique_ptr<juce::AudioProcessorGraph> ProjectAudioGraph::buildGraph() {
    clearGraph();

    auto tracksState = project.getTracks();
    int numTracks = tracksState.isValid() ? tracksState.getNumChildren() : 0;
    LOG_INFO("ProjectAudioGraph: Building graph with " + juce::String(numTracks) + " tracks");
    
    graph->prepareToPlay(transport.getSampleRate(), 512);

    buildClipNodes();
    connectNodes();
    
    LOG_INFO("ProjectAudioGraph: Built graph with " + juce::String(clipNodes.size()) + " clip nodes");

    return std::move(graph);
}

inline void ProjectAudioGraph::refresh() {
    if (graph != nullptr) {
        auto newGraph = buildGraph();
        graph = std::move(newGraph);
    }
}

inline void ProjectAudioGraph::clearGraph() {
    graph = std::make_unique<juce::AudioProcessorGraph>();
    clipNodes.clear();
}

inline void ProjectAudioGraph::buildClipNodes() {
    auto tracksState = project.getTracks();
    if (!tracksState.isValid()) return;

    for (int t = 0; t < tracksState.getNumChildren(); ++t) {
        auto track = tracksState.getChild(t);
        if (track.getType().toString() != "Track") continue;

        auto clipsState = track.getChildWithName("Clips");
        if (!clipsState.isValid()) continue;

        int clipIndexWithSource = 0; // index among only sourced clips on this track

        for (int c = 0; c < clipsState.getNumChildren(); ++c) {
            auto clip = clipsState.getChild(c);
            if (clip.getType().toString() != "Clip") continue;

            auto sourceFile = clip.getProperty("source").toString();
            if (sourceFile.isEmpty()) {
                LOG_INFO("ProjectAudioGraph: Clip has no source file, skipping");
                continue;
            }

            juce::File audioFile(sourceFile);
            LOG_INFO("ProjectAudioGraph: Processing clip with source: " + sourceFile);
            if (!audioFile.exists()) {
                LOG_WARN("ProjectAudioGraph: Audio file does not exist: " + sourceFile);
                clipIndexWithSource++;
                continue;
            }

            auto player = std::make_unique<AudioClipPlayer>();
            LOG_INFO("ProjectAudioGraph: Loading audio file: " + sourceFile);
            if (!player->loadAudioFile(audioFile)) {
                LOG_ERROR("ProjectAudioGraph: Failed to load audio file: " + sourceFile);
                clipIndexWithSource++;
                continue;
            }
            LOG_INFO("ProjectAudioGraph: Successfully loaded audio file: " + sourceFile);

            double startTime   = clip.getProperty("start");
            double duration    = clip.getProperty("duration");
            double sr          = transport.getSampleRate();

            int64_t startSample    = static_cast<int64_t>(startTime * sr);
            int64_t durationSamples = static_cast<int64_t>(duration * sr);

            player->setClipTiming(startSample, durationSamples, sr);
            player->setTransportPositionProvider([this]() {
                return transport.getSamplePosition();
            });

            // Move player into graph — graph takes ownership.
            // Capture raw pointer BEFORE the move so we can store a non-owning ref.
            AudioClipPlayer* rawPlayer = player.get();
            auto node = graph->addNode(std::move(player));
            if (node != nullptr) {
                ClipNodeInfo info;
                info.clip               = clip;
                info.player             = rawPlayer;      // non-owning: graph owns it
                info.node               = node;
                info.trackIndex         = t;
                info.clipIndexWithSource = clipIndexWithSource;
                clipNodes.push_back(std::move(info));
            }

            clipIndexWithSource++;
        }
    }
}

inline void ProjectAudioGraph::connectNodes() {
    // Connect each clip player to the main output (node ID 0)
    // In JUCE AudioProcessorGraph, node 0 represents the audio I/O
    for (auto& clipInfo : clipNodes) {
        if (clipInfo.node == nullptr) continue;

        for (int ch = 0; ch < 2; ++ch) {
            graph->addConnection(juce::AudioProcessorGraph::Connection(
                { clipInfo.node->nodeID, ch },
                { juce::AudioProcessorGraph::NodeID(0), ch }
            ));
        }
    }
}
