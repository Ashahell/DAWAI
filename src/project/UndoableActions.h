#pragma once

#include <juce_data_structures/juce_data_structures.h>

class AddTrackAction : public juce::UndoableAction {
public:
    AddTrackAction(juce::ValueTree parent, juce::ValueTree track)
        : parentTree(parent), trackState(track) {}

    bool perform() override {
        parentTree.addChild(trackState, -1, nullptr);
        return true;
    }

    bool undo() override {
        for (int i = 0; i < parentTree.getNumChildren(); ++i) {
            if (parentTree.getChild(i) == trackState) {
                parentTree.removeChild(i, nullptr);
                return true;
            }
        }
        return false;
    }

    int getSizeInUnits() override { return 1; }

    juce::String getActionName() const { return "Add Track"; }

private:
    juce::ValueTree parentTree;
    juce::ValueTree trackState;
};

class RemoveTrackAction : public juce::UndoableAction {
public:
    RemoveTrackAction(juce::ValueTree parent, int index)
        : parentTree(parent), trackIndex(index) {
        if (index >= 0 && index < parent.getNumChildren()) {
            removedTrack = parent.getChild(index).createCopy();
        }
    }

    bool perform() override {
        if (trackIndex >= 0 && trackIndex < parentTree.getNumChildren()) {
            parentTree.removeChild(trackIndex, nullptr);
            return true;
        }
        return false;
    }

    bool undo() override {
        if (removedTrack.isValid()) {
            parentTree.addChild(removedTrack, trackIndex, nullptr);
            return true;
        }
        return false;
    }

    int getSizeInUnits() override { return 1; }

    juce::String getActionName() const { return "Remove Track"; }

private:
    juce::ValueTree parentTree;
    int trackIndex;
    juce::ValueTree removedTrack;
};

class MoveClipAction : public juce::UndoableAction {
public:
    MoveClipAction(juce::ValueTree clipState, double newStart, double newDuration)
        : clip(clipState), oldStart(0.0), oldDuration(0.0), newStart(newStart), newDuration(newDuration) {
        oldStart = clip.getProperty("start", 0.0);
        oldDuration = clip.getProperty("duration", 0.0);
    }

    bool perform() override {
        clip.setProperty("start", newStart, nullptr);
        if (newDuration > 0) {
            clip.setProperty("duration", newDuration, nullptr);
        }
        return true;
    }

    bool undo() override {
        clip.setProperty("start", oldStart, nullptr);
        clip.setProperty("duration", oldDuration, nullptr);
        return true;
    }

    int getSizeInUnits() override { return 1; }

    juce::String getActionName() const { return "Move Clip"; }

private:
    juce::ValueTree clip;
    double oldStart, oldDuration;
    double newStart, newDuration;
};

class SetPropertyAction : public juce::UndoableAction {
public:
    SetPropertyAction(juce::ValueTree target, const juce::Identifier& property, const juce::var& newValue)
        : targetTree(target), prop(property), newValue(newValue), oldValue(target.getProperty(property)) {}

    bool perform() override {
        targetTree.setProperty(prop, newValue, nullptr);
        return true;
    }

    bool undo() override {
        targetTree.setProperty(prop, oldValue, nullptr);
        return true;
    }

    int getSizeInUnits() override { return 1; }

    juce::String getActionName() const { return "Set Property"; }

private:
    juce::ValueTree targetTree;
    juce::Identifier prop;
    juce::var newValue;
    juce::var oldValue;
};

class AddClipAction : public juce::UndoableAction {
public:
    AddClipAction(juce::ValueTree clipsContainer, juce::ValueTree clip)
        : clipsContainer(clipsContainer), clipState(clip) {}

    bool perform() override {
        clipsContainer.addChild(clipState, -1, nullptr);
        return true;
    }

    bool undo() override {
        for (int i = 0; i < clipsContainer.getNumChildren(); ++i) {
            if (clipsContainer.getChild(i) == clipState) {
                clipsContainer.removeChild(i, nullptr);
                return true;
            }
        }
        return false;
    }

    int getSizeInUnits() override { return 1; }

    juce::String getActionName() const { return "Add Clip"; }

private:
    juce::ValueTree clipsContainer;
    juce::ValueTree clipState;
};

class DeleteClipAction : public juce::UndoableAction {
public:
    DeleteClipAction(juce::ValueTree clipsContainer, int clipIndex)
        : clipsContainer(clipsContainer), clipIndex(clipIndex) {
        if (clipIndex >= 0 && clipIndex < clipsContainer.getNumChildren()) {
            deletedClip = clipsContainer.getChild(clipIndex).createCopy();
        }
    }

    bool perform() override {
        if (clipIndex >= 0 && clipIndex < clipsContainer.getNumChildren()) {
            clipsContainer.removeChild(clipIndex, nullptr);
            return true;
        }
        return false;
    }

    bool undo() override {
        if (deletedClip.isValid()) {
            clipsContainer.addChild(deletedClip, clipIndex, nullptr);
            return true;
        }
        return false;
    }

    int getSizeInUnits() override { return 1; }

    juce::String getActionName() const { return "Delete Clip"; }

private:
    juce::ValueTree clipsContainer;
    int clipIndex;
    juce::ValueTree deletedClip;
};
