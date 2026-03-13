#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_core/juce_core.h>

class Region {
public:
    static juce::ValueTree create(const juce::String& name);
    static Region createFromValueTree(const juce::ValueTree& vt);

    explicit Region(const juce::ValueTree& vt);
    Region();

    juce::ValueTree& getState() { return state; }
    const juce::ValueTree& getState() const { return state; }

    juce::String getId() const;
    void setId(const juce::String& id);

    juce::String getName() const;
    void setName(const juce::String& name);

    double getStart() const;
    void setStart(double start);

    double getDuration() const;
    void setDuration(double duration);

    double getEnd() const;

    double getValue(double time) const;
    void setValue(double time, double value);
    void addPoint(double time, double value);
    void removePoint(double time);

    juce::ValueTree getPoints() const;
    void clearPoints();

private:
    juce::ValueTree state;
};

inline juce::ValueTree Region::create(const juce::String& name) {
    juce::ValueTree vt("Region");
    vt.setProperty("id", juce::Uuid().toString(), nullptr);
    vt.setProperty("name", name, nullptr);
    vt.setProperty("start", 0.0, nullptr);
    vt.setProperty("duration", 10.0, nullptr);

    juce::ValueTree points("Points");
    vt.addChild(points, -1, nullptr);

    return vt;
}

inline Region Region::createFromValueTree(const juce::ValueTree& vt) {
    return Region(vt);
}

inline Region::Region() : state(create("Untitled")) {}

inline Region::Region(const juce::ValueTree& vt) : state(vt) {}

inline juce::String Region::getId() const {
    return state.getProperty("id", "");
}

inline void Region::setId(const juce::String& id) {
    state.setProperty("id", id, nullptr);
}

inline juce::String Region::getName() const {
    return state.getProperty("name", "Untitled");
}

inline void Region::setName(const juce::String& name) {
    state.setProperty("name", name, nullptr);
}

inline double Region::getStart() const {
    return state.getProperty("start", 0.0);
}

inline void Region::setStart(double start) {
    state.setProperty("start", juce::jmax(0.0, start), nullptr);
}

inline double Region::getDuration() const {
    return state.getProperty("duration", 10.0);
}

inline void Region::setDuration(double duration) {
    state.setProperty("duration", juce::jmax(0.0, duration), nullptr);
}

inline double Region::getEnd() const {
    return getStart() + getDuration();
}

inline double Region::getValue(double time) const {
    auto points = getPoints();
    if (points.getNumChildren() == 0) return 0.0;

    double prevTime = -1.0, prevValue = 0.0;
    for (auto child : points) {
        double t = child.getProperty("time", 0.0);
        if (t > time) {
            if (prevTime < 0) return prevValue;
            double ratio = (time - prevTime) / (t - prevTime);
            double childValue = child.getProperty("value", 0.0);
            return prevValue + ratio * (childValue - prevValue);
        }
        prevTime = t;
        prevValue = child.getProperty("value", 0.0);
    }
    return prevValue;
}

inline void Region::setValue(double time, double value) {
    auto points = getPoints();
    for (auto child : points) {
        double childTime = child.getProperty("time", 0.0);
        if (std::abs(childTime - time) < 0.001) {
            child.setProperty("value", value, nullptr);
            return;
        }
    }
    addPoint(time, value);
}

inline void Region::addPoint(double time, double value) {
    auto points = getPoints();
    juce::ValueTree point("Point");
    point.setProperty("time", time, nullptr);
    point.setProperty("value", value, nullptr);
    points.addChild(point, -1, nullptr);
}

inline void Region::removePoint(double time) {
    auto points = getPoints();
    for (int i = points.getNumChildren() - 1; i >= 0; --i) {
        double pointTime = points.getChild(i).getProperty("time", 0.0);
        if (std::abs(pointTime - time) < 0.001) {
            points.removeChild(i, nullptr);
            break;
        }
    }
}

inline juce::ValueTree Region::getPoints() const {
    return state.getChildWithName("Points");
}

inline void Region::clearPoints() {
    auto points = getPoints();
    while (points.getNumChildren() > 0) {
        points.removeChild(0, nullptr);
    }
}
