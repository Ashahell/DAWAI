#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Project.h"
#include "../engine/Transport.h"
#include "PianoRoll.h"
#include "AudioClipEditor.h"

class ClipEditorContainer : public juce::Component {
public:
    enum class EditorType {
        None,
        PianoRoll,
        AudioEditor
    };

    ClipEditorContainer(Project& project, Transport& transport)
        : project(project), transport(transport),
          pianoRollComponent(project, transport),
          audioClipEditor(project, transport)
    {
        addChildComponent(pianoRollButton);
        addChildComponent(audioEditorButton);
        addChildComponent(closeButton);
        addChildComponent(pianoRollComponent);
        addChildComponent(audioClipEditor);

        pianoRollButton.setButtonText("Piano Roll");
        pianoRollButton.setClickingTogglesState(true);
        pianoRollButton.setToggleState(true, juce::dontSendNotification);
        pianoRollButton.onClick = [this]() { showEditor(EditorType::PianoRoll); };

        audioEditorButton.setButtonText("Audio Editor");
        audioEditorButton.setClickingTogglesState(true);
        audioEditorButton.onClick = [this]() { showEditor(EditorType::AudioEditor); };

        closeButton.setButtonText("×");
        closeButton.setTooltip("Close Clip Editor");
        closeButton.onClick = [this]() { showEditor(EditorType::None); };

        showEditor(EditorType::None);
    }

    void showEditor(EditorType type) {
        currentType = type;
        
        pianoRollButton.setToggleState(type == EditorType::PianoRoll, juce::dontSendNotification);
        audioEditorButton.setToggleState(type == EditorType::AudioEditor, juce::dontSendNotification);

        pianoRollComponent.setVisible(type == EditorType::PianoRoll);
        audioClipEditor.setVisible(type == EditorType::AudioEditor);

        setVisible(type != EditorType::None);
        resized();
    }

    void setTrackIndex(int index) {
        pianoRollComponent.setTrackIndex(index);
    }

    void setSelectedClip(Clip* clip) {
        if (currentType == EditorType::AudioEditor) {
            audioClipEditor.setClip(clip);
        }
    }

    bool isVisible() const { return currentType != EditorType::None; }

    EditorType getCurrentType() const { return currentType; }

    void toggle() {
        if (isVisible()) {
            showEditor(EditorType::None);
        } else {
            showEditor(EditorType::PianoRoll);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds();
        
        int toolbarHeight = 32;
        auto toolbarArea = area.removeFromTop(toolbarHeight);
        
        int buttonX = toolbarArea.getX() + 10;
        pianoRollButton.setBounds(buttonX, toolbarArea.getY() + 4, 100, 24);
        audioEditorButton.setBounds(pianoRollButton.getRight() + 10, toolbarArea.getY() + 4, 100, 24);
        closeButton.setBounds(toolbarArea.getRight() - 30, toolbarArea.getY() + 4, 26, 24);

        pianoRollComponent.setBounds(area);
        audioClipEditor.setBounds(area);
    }

private:
    Project& project;
    Transport& transport;
    EditorType currentType = EditorType::None;

    juce::ToggleButton pianoRollButton;
    juce::ToggleButton audioEditorButton;
    juce::TextButton closeButton;

    PianoRoll pianoRollComponent;
    AudioClipEditor audioClipEditor;
};
