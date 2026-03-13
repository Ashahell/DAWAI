#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "ClipComponent.h"

class SelectionManager : public juce::ChangeBroadcaster {
public:
    SelectionManager();
    ~SelectionManager() override;

    void select(ClipComponent* clip, bool addToSelection = false);
    void deselect(ClipComponent* clip);
    void toggleSelection(ClipComponent* clip);
    void selectAll(const std::vector<ClipComponent*>& clips);
    void clearSelection();

    bool isSelected(ClipComponent* clip) const;
    int getNumSelected() const { return static_cast<int>(selectedClips.size()); }

    std::vector<ClipComponent*> getSelected() const;

    void addChangeListener(juce::ChangeListener* listener) override;
    void removeChangeListener(juce::ChangeListener* listener) override;

private:
    std::vector<ClipComponent*> selectedClips;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SelectionManager)
};

inline SelectionManager::SelectionManager() {
}

inline SelectionManager::~SelectionManager() {
}

inline void SelectionManager::select(ClipComponent* clip, bool addToSelection) {
    if (!addToSelection) {
        for (auto c : selectedClips) {
            c->setSelected(false);
        }
        selectedClips.clear();
    }

    if (clip != nullptr && !isSelected(clip)) {
        selectedClips.push_back(clip);
        clip->setSelected(true);
        sendChangeMessage();
    }
}

inline void SelectionManager::deselect(ClipComponent* clip) {
    for (auto it = selectedClips.begin(); it != selectedClips.end(); ++it) {
        if (*it == clip) {
            (*it)->setSelected(false);
            selectedClips.erase(it);
            sendChangeMessage();
            return;
        }
    }
}

inline void SelectionManager::toggleSelection(ClipComponent* clip) {
    if (isSelected(clip)) {
        deselect(clip);
    } else {
        select(clip, true);
    }
}

inline void SelectionManager::selectAll(const std::vector<ClipComponent*>& clips) {
    clearSelection();
    for (auto clip : clips) {
        if (clip != nullptr) {
            selectedClips.push_back(clip);
            clip->setSelected(true);
        }
    }
    sendChangeMessage();
}

inline void SelectionManager::clearSelection() {
    for (auto clip : selectedClips) {
        if (clip != nullptr) {
            clip->setSelected(false);
        }
    }
    selectedClips.clear();
    sendChangeMessage();
}

inline bool SelectionManager::isSelected(ClipComponent* clip) const {
    for (auto c : selectedClips) {
        if (c == clip) return true;
    }
    return false;
}

inline std::vector<ClipComponent*> SelectionManager::getSelected() const {
    return selectedClips;
}
