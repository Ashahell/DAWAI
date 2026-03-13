#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../engine/Transport.h"

class Playhead : public juce::Component {
public:
    Playhead(Transport& transport);
    ~Playhead() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setTimelineBounds(double startTime, double endTime, double pixelsPerSecond);
    void setHeight(int height);

    void setVisible(bool visible) override;

private:
    Transport& transport;
    double viewStartTime = 0.0;
    double viewEndTime = 60.0;
    double pixelsPerSecond = 10.0;
    int componentHeight = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Playhead)
};

inline Playhead::Playhead(Transport& t) : transport(t) {
    setOpaque(false);
    setInterceptsMouseClicks(false, false);
}

inline Playhead::~Playhead() {
}

inline void Playhead::paint(juce::Graphics& g) {
    double currentTime = transport.getDisplayTimeSeconds();
    
    if (currentTime < viewStartTime || currentTime > viewEndTime) {
        return;
    }

    double x = (currentTime - viewStartTime) * pixelsPerSecond;

    g.setColour(juce::Colours::red);
    g.fillRect(x - 1, 0, 3, componentHeight);

    juce::Path triangle;
    triangle.addTriangle(x - 6, 0, x + 6, 0, x, 8);
    g.fillPath(triangle);
}

inline void Playhead::resized() {
    componentHeight = getHeight();
}

inline void Playhead::setTimelineBounds(double startTime, double endTime, double pps) {
    viewStartTime = startTime;
    viewEndTime = endTime;
    pixelsPerSecond = pps;
    repaint();
}

inline void Playhead::setHeight(int height) {
    componentHeight = height;
    setSize(getWidth(), height);
}
