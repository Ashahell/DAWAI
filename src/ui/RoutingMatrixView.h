#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../app/RoutingMatrix.h"

class RoutingMatrixView : public juce::Component,
                         private juce::Button::Listener {
public:
    RoutingMatrixView(RoutingMatrix& routingMatrix);
    ~RoutingMatrixView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void updateFromMatrix();

private:
    void buttonClicked(juce::Button* button) override;
    void drawNodeLabels(juce::Graphics& g);
    void drawConnection(juce::Graphics& g, int sourceId, int destId, bool active);
    juce::Point<int> getNodePosition(int nodeId, bool isSource);

    RoutingMatrix& routingMatrix;

    static constexpr int cellSize = 24;
    static constexpr int labelWidth = 100;
    static constexpr int labelHeight = 40;

    juce::TextButton closeButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoutingMatrixView)
};

inline RoutingMatrixView::RoutingMatrixView(RoutingMatrix& matrix)
    : routingMatrix(matrix)
{
    closeButton.setButtonText("X");
    closeButton.addListener(this);
    addAndMakeVisible(closeButton);

    setOpaque(true);
    updateFromMatrix();
}

inline RoutingMatrixView::~RoutingMatrixView() {
}

inline void RoutingMatrixView::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(12.0f));
    g.drawText("Routing Matrix", labelWidth / 2, 5, labelWidth, 20, juce::Justification::centred);

    drawNodeLabels(g);

    auto nodes = routingMatrix.getNumNodes();
    auto connections = routingMatrix.getNumConnections();

    for (int i = 0; i < connections; ++i) {
        auto* conn = routingMatrix.getConnection(i);
        if (conn != nullptr) {
            drawConnection(g, conn->sourceNodeId, conn->destNodeId, !conn->isMuted);
        }
    }
}

inline void RoutingMatrixView::resized() {
    closeButton.setBounds(getWidth() - 30, 5, 25, 25);
}

inline void RoutingMatrixView::updateFromMatrix() {
    resized();
    repaint();
}

inline void RoutingMatrixView::buttonClicked(juce::Button* button) {
    if (button == &closeButton) {
        setVisible(false);
    }
}

inline void RoutingMatrixView::drawNodeLabels(juce::Graphics& g) {
    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::Font(10.0f));

    for (int i = 0; i < routingMatrix.getNumNodes(); ++i) {
        auto* node = routingMatrix.getNode(i + 1);
        if (node != nullptr) {
            int y = labelHeight + (i * cellSize);
            g.drawText(node->getName(), 5, y, labelWidth - 10, cellSize, 
                juce::Justification::centredLeft);
        }
    }

    for (int i = 0; i < routingMatrix.getNumNodes(); ++i) {
        auto* node = routingMatrix.getNode(i + 1);
        if (node != nullptr) {
            int x = labelWidth + (i * cellSize);
            g.drawText(node->getName(), x, labelHeight - 15, cellSize, 20, 
                juce::Justification::centred);
        }
    }
}

inline void RoutingMatrixView::drawConnection(juce::Graphics& g, int sourceId, int destId, bool active) {
    auto srcPos = getNodePosition(sourceId, true);
    auto dstPos = getNodePosition(destId, false);

    if (srcPos != juce::Point<int>() && dstPos != juce::Point<int>()) {
        g.setColour(active ? juce::Colours::green : juce::Colours::red);
        g.drawLine(srcPos.x, srcPos.y, dstPos.x, dstPos.y, 2.0f);
    }
}

inline juce::Point<int> RoutingMatrixView::getNodePosition(int nodeId, bool isSource) {
    auto* node = routingMatrix.getNode(nodeId);
    if (node == nullptr) return juce::Point<int>();

    int index = nodeId - 1;
    if (isSource) {
        return juce::Point<int>(labelWidth + (index * cellSize) + cellSize / 2, 
                                 labelHeight + (index * cellSize) + cellSize / 2);
    } else {
        return juce::Point<int>(labelWidth + (index * cellSize) + cellSize / 2, 
                                 labelHeight + (index * cellSize) + cellSize / 2);
    }
}
