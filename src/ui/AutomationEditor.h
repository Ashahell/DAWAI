#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Region.h"

class AutomationEditor : public juce::Component,
                       private juce::MouseListener {
public:
    AutomationEditor();
    ~AutomationEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setRegion(Region* region);
    Region* getRegion() const { return region; }

    void setTimeRange(double startTime, double endTime);
    void setValueRange(double minValue, double maxValue);

    void setReadOnly(bool readOnly) { readOnlyMode = readOnly; }
    bool isReadOnlyMode() const { return readOnlyMode; }

private:
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    double timeToX(double time) const;
    double xToTime(int x) const;
    double valueToY(double value) const;
    double yToValue(int y) const;

    void drawGrid(juce::Graphics& g);
    void drawCurve(juce::Graphics& g);
    void drawPoints(juce::Graphics& g);

    Region* region = nullptr;

    double viewStartTime = 0.0;
    double viewEndTime = 10.0;
    double minValue = 0.0;
    double maxValue = 1.0;

    bool readOnlyMode = false;
    CurveType curveType = CurveType::Linear;

    int selectedPointIndex = -1;
    bool isDragging = false;

    static constexpr int pointRadius = 6;
    static constexpr int handleRadius = 4;
};

inline AutomationEditor::AutomationEditor() {
    setOpaque(true);
    addMouseListener(this, true);
}

inline AutomationEditor::~AutomationEditor() {
}

inline void AutomationEditor::setRegion(Region* r) {
    region = r;
    repaint();
}

inline void AutomationEditor::setTimeRange(double start, double end) {
    viewStartTime = start;
    viewEndTime = end;
    repaint();
}

inline void AutomationEditor::setValueRange(double min, double max) {
    minValue = min;
    maxValue = max;
    repaint();
}

inline void AutomationEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::black);

    drawGrid(g);

    if (region != nullptr) {
        drawCurve(g);
        drawPoints(g);
    }
}

inline void AutomationEditor::resized() {
    repaint();
}

inline double AutomationEditor::timeToX(double time) const {
    double t = (time - viewStartTime) / (viewEndTime - viewStartTime);
    return t * getWidth();
}

inline double AutomationEditor::xToTime(int x) const {
    double t = static_cast<double>(x) / getWidth();
    return viewStartTime + t * (viewEndTime - viewStartTime);
}

inline double AutomationEditor::valueToY(double value) const {
    double normalized = (value - minValue) / (maxValue - minValue);
    return getHeight() - (normalized * getHeight());
}

inline double AutomationEditor::yToValue(int y) const {
    double normalized = static_cast<double>(getHeight() - y) / getHeight();
    return minValue + normalized * (maxValue - minValue);
}

inline void AutomationEditor::drawGrid(juce::Graphics& g) {
    g.setColour(juce::Colours::darkgrey);

    int numHLines = 5;
    for (int i = 0; i <= numHLines; ++i) {
        int y = (getHeight() * i) / numHLines;
        g.drawLine(0, y, getWidth(), y, 1.0f);
    }

    int numVLines = 10;
    for (int i = 0; i <= numVLines; ++i) {
        int x = (getWidth() * i) / numVLines;
        g.drawLine(x, 0, x, getHeight(), 1.0f);
    }
}

inline void AutomationEditor::drawCurve(juce::Graphics& g) {
    if (region == nullptr) return;

    g.setColour(juce::Colours::green);
    g.setStrokeThickness(2.0f);

    auto points = region->getPoints();
    if (points.getNumChildren() < 2) return;

    juce::Path path;
    bool first = true;

    for (auto child : points) {
        double t = child.getProperty("time", 0.0);
        double v = child.getProperty("value", 0.0);

        int x = timeToX(t);
        int y = valueToY(v);

        if (first) {
            path.startNewSubPath(x, y);
            first = false;
        } else {
            path.lineTo(x, y);
        }
    }

    g.strokePath(path, juce::PathStrokeType(2.0f));
}

inline void AutomationEditor::drawPoints(juce::Graphics& g) {
    if (region == nullptr) return;

    auto points = region->getPoints();
    int index = 0;

    for (auto child : points) {
        double t = child.getProperty("time", 0.0);
        double v = child.getProperty("value", 0.0);

        int x = timeToX(t);
        int y = valueToY(v);

        bool isSelected = (index == selectedPointIndex);

        g.setColour(isSelected ? juce::Colours::yellow : juce::Colours::cyan);
        g.fillEllipse(x - pointRadius, y - pointRadius, pointRadius * 2, pointRadius * 2);

        g.setColour(juce::Colours::white);
        g.drawEllipse(x - handleRadius, y - handleRadius, handleRadius * 2, handleRadius * 2, 1.0f);

        index++;
    }
}

inline void AutomationEditor::mouseDown(const juce::MouseEvent& e) {
    if (readOnlyMode) return;

    double clickTime = xToTime(e.x);
    double clickValue = yToValue(e.y);

    auto points = region != nullptr ? region->getPoints() : juce::ValueTree();

    selectedPointIndex = -1;
    int index = 0;

    for (auto child : points) {
        double t = child.getProperty("time", 0.0);
        double v = child.getProperty("value", 0.0);

        int x = timeToX(t);
        int y = valueToY(v);

        int dist = (e.x - x) * (e.x - x) + (e.y - y) * (e.y - y);
        if (dist < pointRadius * pointRadius * 4) {
            selectedPointIndex = index;
            isDragging = true;
            return;
        }
        index++;
    }

    if (region != nullptr && e.mods.isLeftButtonDown() && e.mods.isShiftDown()) {
        region->addPoint(clickTime, clickValue);
        repaint();
    }
}

inline void AutomationEditor::mouseDrag(const juce::MouseEvent& e) {
    if (!isDragging || readOnlyMode || region == nullptr) return;

    double newTime = xToTime(e.x);
    double newValue = yToValue(e.y);

    newTime = juce::jmax(viewStartTime, juce::jmin(viewEndTime, newTime));
    newValue = juce::jmax(minValue, juce::jmin(maxValue, newValue));

    auto points = region->getPoints();
    if (selectedPointIndex >= 0 && selectedPointIndex < points.getNumChildren()) {
        auto child = points.getChild(selectedPointIndex);
        child.setProperty("time", newTime, nullptr);
        child.setProperty("value", newValue, nullptr);
        repaint();
    }
}

inline void AutomationEditor::mouseUp(const juce::MouseEvent& e) {
    isDragging = false;
}
