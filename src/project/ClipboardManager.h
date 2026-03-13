#pragma once

#include <juce_core/juce_core.h>
#include "project/Project.h"
#include "../app/DawLogger.h"

class ClipboardManager
{
public:
    ClipboardManager();
    ~ClipboardManager() = default;

    struct ClipData {
        juce::String sourceFile;
        double startTime;
        double duration;
        double offset;
        int trackIndex;
        juce::String name;
    };

    bool copyClips(const juce::Array<ClipData>& clips);
    bool cutClips(const juce::Array<ClipData>& clips);

    juce::Array<ClipData> paste(int targetTrackIndex, double pastePosition);

    bool hasClipboardData() const { return !clipboard.isEmpty(); }
    void clearClipboard();

    int getClipboardSize() const { return clipboard.size(); }

    static ClipboardManager& getInstance();

private:
    juce::Array<ClipData> clipboard;
};

inline ClipboardManager::ClipboardManager()
{
}

inline bool ClipboardManager::copyClips(const juce::Array<ClipData>& clips)
{
    clipboard = clips;
    LOG_DEBUG("ClipboardManager: Copied " + juce::String(clips.size()) + " clips to clipboard");
    return true;
}

inline bool ClipboardManager::cutClips(const juce::Array<ClipData>& clips)
{
    clipboard = clips;
    LOG_DEBUG("ClipboardManager: Cut " + juce::String(clips.size()) + " clips to clipboard");
    return true;
}

inline juce::Array<ClipboardManager::ClipData> ClipboardManager::paste(int targetTrackIndex, double pastePosition)
{
    juce::Array<ClipData> pastedClips;

    for (const auto& clip : clipboard) {
        ClipData newClip = clip;
        newClip.trackIndex = targetTrackIndex;
        newClip.startTime = pastePosition + (clip.startTime - clipboard.getFirst().startTime);
        newClip.name = clip.name + " (copy)";
        pastedClips.add(newClip);
    }

    LOG_DEBUG("ClipboardManager: Pasted " + juce::String(pastedClips.size()) + " clips from clipboard");
    return pastedClips;
}

inline void ClipboardManager::clearClipboard()
{
    clipboard.clear();
    LOG_DEBUG("ClipboardManager: Cleared clipboard");
}

inline ClipboardManager& ClipboardManager::getInstance()
{
    static ClipboardManager instance;
    return instance;
}
