#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Project.h"
#include "../app/DawLogger.h"

class AddLayerHandler {
public:
    AddLayerHandler(Project& proj) : project(proj) {}

    struct Selection {
        double startBeat;
        double endBeat;
        int trackIndex;
    };

    void setSelection(const Selection& sel) {
        currentSelection = sel;
    }

    bool hasSelection() const {
        return currentSelection && 
               currentSelection->endBeat > currentSelection->startBeat;
    }

    void submitGeneration(const juce::String& prompt, const juce::String& stemType) {
        if (!hasSelection()) return;

        auto& sel = *currentSelection;
        double duration = sel.endBeat - sel.startBeat;

        LOG_DEBUG("Add Layer: prompt='" + prompt + 
            "' stemType='" + stemType + "' range=" + 
            juce::String(sel.startBeat) + "-" + juce::String(sel.endBeat) +
            " duration=" + juce::String(duration) + " beats");

        renderContextMixdown(sel.startBeat, sel.endBeat);
    }

private:
    Project& project;
    std::optional<Selection> currentSelection;

    juce::File renderContextMixdown(double startBeat, double endBeat) {
        juce::String tempPath = juce::File::getSpecialLocation(juce::File::tempDirectory)
            .getChildFile("daw_layer_context_" + juce::Uuid().toString() + ".wav")
            .getFullPathName();

        LOG_DEBUG("Rendering context mixdown to: " + tempPath);
        LOG_DEBUG("  Start: " + juce::String(startBeat) + " beats");
        LOG_DEBUG("  End: " + juce::String(endBeat) + " beats");

        return juce::File(tempPath);
    }

    void submitContextAwareJob(const juce::String& prompt,
                               double startBeat,
                               double durationBeats,
                               const juce::File& contextMixdown)
    {
        LOG_DEBUG("Submitting context-aware generation job:");
        LOG_DEBUG("  Prompt: " + prompt);
        LOG_DEBUG("  Start: " + juce::String(startBeat) + " beats");
        LOG_DEBUG("  Duration: " + juce::String(durationBeats) + " beats");
        LOG_DEBUG("  Context: " + contextMixdown.getFullPathName());
    }
};

class AddLayerSelectionComponent : public juce::Component {
public:
    AddLayerSelectionComponent() {
        setOpaque(false);
    }

    void setSelection(double x1, double y1, double x2, double y2) {
        selectionX1 = x1;
        selectionY1 = y1;
        selectionX2 = x2;
        selectionY2 = y2;
        setBounds((int)std::min(x1, x2), (int)std::min(y1, y2),
                  (int)std::abs(x2 - x1), (int)std::abs(y2 - y1));
        setVisible(true);
        repaint();
    }

    void clearSelection() {
        selectionX1 = selectionY1 = selectionX2 = selectionY2 = 0;
        setVisible(false);
    }

    void paint(juce::Graphics& g) override {
        if (!isVisible()) return;

        juce::Rectangle<float> bounds = getLocalBounds().toFloat();
        
        g.setColour(juce::Colours::blue.withAlpha(0.1f));
        g.fillRect(bounds);

        g.setColour(juce::Colours::blue.withAlpha(0.5f));
        g.drawRect(bounds, 1.0f);
    }

private:
    double selectionX1 = 0, selectionY1 = 0, selectionX2 = 0, selectionY2 = 0;
};

class AddLayerPromptPopup : public juce::Component {
public:
    AddLayerPromptPopup() {
        addAndMakeVisible(promptLabel);
        addAndMakeVisible(promptEditor);
        addAndMakeVisible(stemTypeLabel);
        addAndMakeVisible(stemTypeCombo);
        addAndMakeVisible(generateButton);
        addAndMakeVisible(cancelButton);

        promptLabel.setText("Prompt:", juce::dontSendNotification);
        promptLabel.setFont(12.0f);
        promptLabel.setColour(juce::Label::textColourId, juce::Colours::white);

        promptEditor.setText("", juce::dontSendNotification);
        promptEditor.setFont(12.0f);

        stemTypeLabel.setText("Stem:", juce::dontSendNotification);
        stemTypeLabel.setFont(12.0f);
        stemTypeLabel.setColour(juce::Label::textColourId, juce::Colours::white);

        stemTypeCombo.addItem("Vocals", 1);
        stemTypeCombo.addItem("Drums", 2);
        stemTypeCombo.addItem("Bass", 3);
        stemTypeCombo.addItem("Other", 4);
        stemTypeCombo.addItem("Custom", 5);
        stemTypeCombo.setSelectedItemIndex(0);

        generateButton.setButtonText("Generate");
        generateButton.onClick = [this]() { 
            if (onSubmit) {
                onSubmit(promptEditor.getText(), stemTypeCombo.getText());
            }
        };

        cancelButton.setButtonText("Cancel");
        cancelButton.onClick = [this]() {
            if (onCancel) onCancel();
        };

        setSize(300, 160);
    }

    std::function<void(const juce::String& prompt, const juce::String& stemType)> onSubmit;
    std::function<void()> onCancel;

    void resized() override {
        auto area = getLocalBounds();
        area.reduce(10, 10);

        int rowHeight = 24;
        int labelW = 50;

        promptLabel.setBounds(area.getX(), area.getY(), labelW, rowHeight);
        promptEditor.setBounds(area.getX() + labelW, area.getY(), area.getWidth() - labelW, rowHeight);

        stemTypeLabel.setBounds(area.getX(), area.getY() + rowHeight + 8, labelW, rowHeight);
        stemTypeCombo.setBounds(area.getX() + labelW, area.getY() + rowHeight + 8, 100, rowHeight);

        int buttonW = 80;
        int buttonH = 28;
        int buttonY = area.getBottom() - buttonH;
        generateButton.setBounds(area.getRight() - buttonW * 2 - 8, buttonY, buttonW, buttonH);
        cancelButton.setBounds(area.getRight() - buttonW, buttonY, buttonW, buttonH);
    }

private:
    juce::Label promptLabel;
    juce::TextEditor promptEditor;
    juce::Label stemTypeLabel;
    juce::ComboBox stemTypeCombo;
    juce::TextButton generateButton;
    juce::TextButton cancelButton;
};
