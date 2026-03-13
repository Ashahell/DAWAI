#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class CrossfadeEditor : public juce::Component,
                       public juce::ChangeListener
{
public:
    CrossfadeEditor();
    ~CrossfadeEditor() override;

    void setCrossfadePoints(float inPoint, float outPoint);
    float getInPoint() const { return inPoint; }
    float getOutPoint() const { return outPoint; }

    void setClipLength(float seconds);
    float getClipLength() const { return clipLength; }

    void setOverlapEnabled(bool enabled);
    bool isOverlapEnabled() const { return overlapEnabled; }

    std::function<void(float inPoint, float outPoint)> onCrossfadeChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;

    enum class CrossfadeShape {
        Linear,
        EqualPower,
        S_Curve
    };

    void setCrossfadeShape(CrossfadeShape shape);
    CrossfadeShape getCrossfadeShape() const { return shape; }

private:
    void handleDrag(const juce::Point<float>& position);
    bool hitTestInHandle(const juce::Point<float>& position) const;
    bool hitTestOutHandle(const juce::Point<float>& position) const;

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    float inPoint = 0.0f;
    float outPoint = 1.0f;
    float clipLength = 1.0f;
    bool overlapEnabled = false;
    CrossfadeShape shape = CrossfadeShape::EqualPower;

    static constexpr float handleRadius = 8.0f;
    static constexpr float handleTolerance = 15.0f;

    int draggingHandle = 0;
    float dragStartPoint = 0.0f;
    float dragStartValue = 0.0f;
};

inline CrossfadeEditor::CrossfadeEditor()
{
    setSize(200, 60);
    setOpaque(false);
}

inline CrossfadeEditor::~CrossfadeEditor()
{
}

inline void CrossfadeEditor::setCrossfadePoints(float in, float out)
{
    inPoint = juce::jlimit(0.0f, 1.0f, in);
    outPoint = juce::jlimit(0.0f, 1.0f, out);

    if (inPoint > outPoint && !overlapEnabled) {
        inPoint = outPoint;
    }

    repaint();

    if (onCrossfadeChanged) {
        onCrossfadeChanged(inPoint, outPoint);
    }
}

inline void CrossfadeEditor::setClipLength(float seconds)
{
    clipLength = seconds;
    repaint();
}

inline void CrossfadeEditor::setOverlapEnabled(bool enabled)
{
    overlapEnabled = enabled;
    if (!overlapEnabled && inPoint > outPoint) {
        inPoint = outPoint;
    }
    repaint();
}

inline void CrossfadeEditor::setCrossfadeShape(CrossfadeShape s)
{
    shape = s;
    repaint();
}

inline void CrossfadeEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour(juce::Colours::darkgrey.withAlpha(0.3f));
    g.fillRect(bounds);

    float centerY = bounds.getHeight() / 2.0f;

    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.drawLine(bounds.getX(), centerY, bounds.getRight(), centerY, 1.0f);

    float inX = bounds.getX() + inPoint * bounds.getWidth();
    float outX = bounds.getX() + outPoint * bounds.getWidth();

    juce::Path inFade;
    inFade.startNewSubPath(bounds.getX(), centerY);

    for (float x = bounds.getX(); x <= inX; x += 1.0f) {
        float t = (x - bounds.getX()) / (inX - bounds.getX());
        float y = centerY;

        if (shape == CrossfadeShape::EqualPower) {
            y = centerY - (centerY * std::sin(t * 1.570796));
        } else if (shape == CrossfadeShape::S_Curve) {
            y = centerY - (centerY * (3.0 * t * t - 2.0 * t * t * t));
        } else {
            y = centerY - (centerY * t);
        }

        inFade.lineTo(x, y);
    }

    g.setColour(juce::Colours::green.withAlpha(0.8f));
    g.strokePath(inFade, juce::PathStrokeType(2.0f));

    juce::Path outFade;
    outFade.startNewSubPath(outX, centerY);

    for (float x = outX; x <= bounds.getRight(); x += 1.0f) {
        float t = (x - outX) / (bounds.getRight() - outX);
        float y = centerY;

        if (shape == CrossfadeShape::EqualPower) {
            y = centerY + (centerY * std::sin(t * 1.570796));
        } else if (shape == CrossfadeShape::S_Curve) {
            y = centerY + (centerY * (3.0 * t * t - 2.0 * t * t * t));
        } else {
            y = centerY + (centerY * t);
        }

        outFade.lineTo(x, y);
    }

    g.setColour(juce::Colours::cyan.withAlpha(0.8f));
    g.strokePath(outFade, juce::PathStrokeType(2.0f));

    g.setColour(juce::Colours::orange);
    g.fillEllipse(inX - handleRadius, centerY - handleRadius, handleRadius * 2, handleRadius * 2);

    g.setColour(juce::Colours::magenta);
    g.fillEllipse(outX - handleRadius, centerY - handleRadius, handleRadius * 2, handleRadius * 2);

    g.setColour(juce::Colours::white);
    g.setFont(10.0f);
    g.drawText("In: " + juce::String(inPoint * 100, 0) + "%", bounds.getX() + 5, bounds.getBottom() - 15, 60, 12, juce::Justification::left);
    g.drawText("Out: " + juce::String(outPoint * 100, 0) + "%", bounds.getRight() - 65, bounds.getBottom() - 15, 60, 12, juce::Justification::right);
}

inline void CrossfadeEditor::resized()
{
}

inline void CrossfadeEditor::handleDrag(const juce::Point<float>& position)
{
    float t = (position.getX() - getX()) / getWidth();
    t = juce::jlimit(0.0f, 1.0f, t);

    if (draggingHandle == 1) {
        inPoint = t;
        if (!overlapEnabled && inPoint > outPoint) {
            inPoint = outPoint;
        }
    } else if (draggingHandle == 2) {
        outPoint = t;
        if (!overlapEnabled && outPoint < inPoint) {
            outPoint = inPoint;
        }
    }

    repaint();

    if (onCrossfadeChanged) {
        onCrossfadeChanged(inPoint, outPoint);
    }
}

inline bool CrossfadeEditor::hitTestInHandle(const juce::Point<float>& position) const
{
    float inX = inPoint * getWidth();
    return std::abs(position.getX() - inX) < handleTolerance;
}

inline bool CrossfadeEditor::hitTestOutHandle(const juce::Point<float>& position) const
{
    float outX = outPoint * getWidth();
    return std::abs(position.getX() - outX) < handleTolerance;
}

inline void CrossfadeEditor::changeListenerCallback(juce::ChangeBroadcaster* source)
{
}
