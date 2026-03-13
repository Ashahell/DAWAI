#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_core/juce_core.h>

class TempoMap {
public:
    struct TempoEvent {
        double timeSeconds;
        double bpm;
        int numerator;
        int denominator;
        bool locked;

        TempoEvent(double time = 0.0, double tempo = 120.0, int num = 4, int den = 4)
            : timeSeconds(time), bpm(tempo), numerator(num), denominator(den), locked(false) {}
    };

    explicit TempoMap(const juce::ValueTree& vt);
    TempoMap();

    juce::ValueTree& getState() { return state; }
    const juce::ValueTree& getState() const { return state; }

    double getTempoAtTime(double timeSeconds) const;
    int getNumeratorAtTime(double timeSeconds) const;
    int getDenominatorAtTime(double timeSeconds) const;

    double getTimeInSeconds(double beats) const;
    double getBeatAtTime(double timeSeconds) const;

    void setTempo(double timeSeconds, double bpm);
    void setTimeSignature(double timeSeconds, int numerator, int denominator);

    void addTempoEvent(const TempoEvent& event);
    void removeTempoEvent(double timeSeconds);

    juce::Array<TempoEvent> getAllEvents() const;
    void clear();

    double getLastEventTime() const;

private:
    juce::ValueTree state;
    mutable std::map<double, TempoEvent> cachedEvents;

    void rebuildCache() const;
    TempoEvent findEventAtOrBefore(double timeSeconds) const;
};

inline TempoMap::TempoMap() : state("TempoMap") {
    state.setProperty("version", 1, nullptr);
    addTempoEvent(TempoEvent(0.0, 120.0, 4, 4));
}

inline TempoMap::TempoMap(const juce::ValueTree& vt) : state(vt) {
    rebuildCache();
}

inline void TempoMap::rebuildCache() const {
    cachedEvents.clear();
    auto events = state.getChildWithName("Events");
    if (!events.isValid()) return;

    for (auto child : events) {
        TempoEvent event;
        event.timeSeconds = child.getProperty("time", 0.0);
        event.bpm = child.getProperty("bpm", 120.0);
        event.numerator = child.getProperty("numerator", 4);
        event.denominator = child.getProperty("denominator", 4);
        event.locked = child.getProperty("locked", false);
        cachedEvents[event.timeSeconds] = event;
    }
}

inline TempoMap::TempoEvent TempoMap::findEventAtOrBefore(double timeSeconds) const {
    if (cachedEvents.empty()) {
        return TempoEvent();
    }

    auto it = cachedEvents.upper_bound(timeSeconds);
    if (it == cachedEvents.begin()) {
        return cachedEvents.begin()->second;
    }

    --it;
    return it->second;
}

inline double TempoMap::getTempoAtTime(double timeSeconds) const {
    return findEventAtOrBefore(timeSeconds).bpm;
}

inline int TempoMap::getNumeratorAtTime(double timeSeconds) const {
    return findEventAtOrBefore(timeSeconds).numerator;
}

inline int TempoMap::getDenominatorAtTime(double timeSeconds) const {
    return findEventAtOrBefore(timeSeconds).denominator;
}

inline double TempoMap::getTimeInSeconds(double beats) const {
    if (cachedEvents.empty() || beats <= 0) return 0.0;

    double currentTime = 0.0;
    double currentBeat = 0.0;
    double currentBPM = 120.0;
    int currentDenom = 4;

    for (const auto& pair : cachedEvents) {
        const auto& event = pair.second;
        double beatsPerSecond = currentBPM / 60.0;
        double eventBeat = (event.timeSeconds - currentTime) * beatsPerSecond + currentBeat;

        if (eventBeat >= beats) {
            double beatsInSegment = beats - currentBeat;
            return currentTime + beatsInSegment / beatsPerSecond;
        }

        currentTime = event.timeSeconds;
        currentBeat = eventBeat;
        currentBPM = event.bpm;
        currentDenom = event.denominator;
    }

    double beatsPerSecond = currentBPM / 60.0;
    return currentTime + (beats - currentBeat) / beatsPerSecond;
}

inline double TempoMap::getBeatAtTime(double timeSeconds) const {
    if (cachedEvents.empty() || timeSeconds <= 0) return 0.0;

    double currentTime = 0.0;
    double currentBeat = 0.0;
    double currentBPM = 120.0;

    for (const auto& pair : cachedEvents) {
        const auto& event = pair.second;

        if (event.timeSeconds >= timeSeconds) {
            double beatsPerSecond = currentBPM / 60.0;
            return currentBeat + (timeSeconds - currentTime) * beatsPerSecond;
        }

        double beatsPerSecond = currentBPM / 60.0;
        currentBeat += (event.timeSeconds - currentTime) * beatsPerSecond;
        currentTime = event.timeSeconds;
        currentBPM = event.bpm;
    }

    double beatsPerSecond = currentBPM / 60.0;
    return currentBeat + (timeSeconds - currentTime) * beatsPerSecond;
}

inline void TempoMap::setTempo(double timeSeconds, double bpm) {
    auto events = state.getChildWithName("Events");
    if (!events.isValid()) {
        events = juce::ValueTree("Events");
        state.addChild(events, -1, nullptr);
    }

    for (auto child : events) {
        double childTime = child.getProperty("time", 0.0);
        if (std::abs(childTime - timeSeconds) < 0.001) {
            child.setProperty("bpm", juce::jlimit(20.0, 999.0, bpm), nullptr);
            rebuildCache();
            return;
        }
    }

    TempoEvent event(timeSeconds, bpm, getNumeratorAtTime(timeSeconds), getDenominatorAtTime(timeSeconds));
    addTempoEvent(event);
}

inline void TempoMap::setTimeSignature(double timeSeconds, int numerator, int denominator) {
    auto events = state.getChildWithName("Events");
    if (!events.isValid()) {
        events = juce::ValueTree("Events");
        state.addChild(events, -1, nullptr);
    }

    for (auto child : events) {
        double childTime = child.getProperty("time", 0.0);
        if (std::abs(childTime - timeSeconds) < 0.001) {
            child.setProperty("numerator", juce::jlimit(1, 32, numerator), nullptr);
            child.setProperty("denominator", juce::jlimit(1, 32, denominator), nullptr);
            rebuildCache();
            return;
        }
    }

    TempoEvent event(timeSeconds, getTempoAtTime(timeSeconds), numerator, denominator);
    addTempoEvent(event);
}

inline void TempoMap::addTempoEvent(const TempoEvent& event) {
    auto events = state.getChildWithName("Events");
    if (!events.isValid()) {
        events = juce::ValueTree("Events");
        state.addChild(events, -1, nullptr);
    }

    juce::ValueTree child("Event");
    child.setProperty("time", event.timeSeconds, nullptr);
    child.setProperty("bpm", event.bpm, nullptr);
    child.setProperty("numerator", event.numerator, nullptr);
    child.setProperty("denominator", event.denominator, nullptr);
    child.setProperty("locked", event.locked, nullptr);

    events.addChild(child, -1, nullptr);
    rebuildCache();
}

inline void TempoMap::removeTempoEvent(double timeSeconds) {
    auto events = state.getChildWithName("Events");
    if (!events.isValid()) return;

    for (int i = events.getNumChildren() - 1; i >= 0; --i) {
        double childTime = events.getChild(i).getProperty("time", 0.0);
        if (std::abs(childTime - timeSeconds) < 0.001) {
            events.removeChild(i, nullptr);
            break;
        }
    }
    rebuildCache();
}

inline juce::Array<TempoMap::TempoEvent> TempoMap::getAllEvents() const {
    juce::Array<TempoEvent> result;
    for (const auto& pair : cachedEvents) {
        result.add(pair.second);
    }
    return result;
}

inline void TempoMap::clear() {
    auto events = state.getChildWithName("Events");
    if (events.isValid()) {
        state.removeChild(events, nullptr);
    }
    rebuildCache();
}

inline double TempoMap::getLastEventTime() const {
    if (cachedEvents.empty()) return 0.0;
    return cachedEvents.rbegin()->first;
}
