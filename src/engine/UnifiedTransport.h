#pragma once

#include <juce_core/juce_core.h>
#include "Transport.h"

class UnifiedTransport {
public:
    enum class Mode {
        Arrangement,
        Session
    };

    explicit UnifiedTransport(Transport& transport);
    ~UnifiedTransport();

    void setMode(Mode mode);
    Mode getMode() const;
    juce::String getModeName() const;

    void play();
    void stop();
    void pause();
    void setPosition(double timeSeconds);
    double getPosition() const;

    void playScene(int sceneIndex);
    void stopScene(int sceneIndex);
    void stopAllScenes();

    void scheduleSceneLaunch(int sceneIndex, double quantizationBeats);
    void cancelScheduledLaunch(int sceneIndex);
    bool hasScheduledLaunch(int sceneIndex) const;

    void returnToArrangement();
    double getArrangementReturnPosition() const;
    void setArrangementReturnPosition(double position);

    bool isInSessionMode() const { return currentMode == Mode::Session; }
    int getCurrentScene() const { return currentScene; }

    void setLaunchQuantization(double beats);
    double getLaunchQuantization() const { return launchQuantization; }

    void processQueuedLaunches(double currentBeat);

    Transport& getTransport() { return transport; }

private:
    Transport& transport;
    Mode currentMode = Mode::Arrangement;

    int currentScene = -1;
    double sceneStartBeat = 0.0;
    double arrangementReturnPosition = 0.0;

    double launchQuantization = 1.0;

    struct ScheduledLaunch {
        int sceneIndex;
        double targetBeat;
        bool isQueued = false;
    };
    std::map<int, ScheduledLaunch> scheduledLaunches;

    double getCurrentBeat() const;
    double beatsToSeconds(double beats) const;
    double secondsToBeats(double seconds) const;
};

inline UnifiedTransport::UnifiedTransport(Transport& trans)
    : transport(trans) {
}

inline UnifiedTransport::~UnifiedTransport() {
}

inline void UnifiedTransport::setMode(Mode mode) {
    if (currentMode == Mode::Session && mode == Mode::Arrangement) {
        returnToArrangement();
    }
    currentMode = mode;
}

inline UnifiedTransport::Mode UnifiedTransport::getMode() const {
    return currentMode;
}

inline juce::String UnifiedTransport::getModeName() const {
    return currentMode == Mode::Arrangement ? "Arrangement" : "Session";
}

inline void UnifiedTransport::play() {
    if (currentMode == Mode::Session && currentScene >= 0) {
        return;
    }
    transport.setPlaying(true);
}

inline void UnifiedTransport::stop() {
    if (currentMode == Mode::Session) {
        stopAllScenes();
    }
    transport.setPlaying(false);
}

inline void UnifiedTransport::pause() {
    transport.setPlaying(false);
}

inline void UnifiedTransport::setPosition(double timeSeconds) {
    transport.setPosition(timeSeconds);
}

inline double UnifiedTransport::getPosition() const {
    return transport.getDisplayTimeSeconds();
}

inline void UnifiedTransport::playScene(int sceneIndex) {
    if (currentMode != Mode::Session) {
        setMode(Mode::Session);
    }

    if (currentScene >= 0 && currentScene != sceneIndex) {
        stopScene(currentScene);
    }

    currentScene = sceneIndex;
    sceneStartBeat = getCurrentBeat();
    transport.setPlaying(true);
}

inline void UnifiedTransport::stopScene(int sceneIndex) {
    if (currentScene == sceneIndex) {
        currentScene = -1;
        sceneStartBeat = 0.0;
    }

    scheduledLaunches.erase(sceneIndex);
}

inline void UnifiedTransport::stopAllScenes() {
    currentScene = -1;
    sceneStartBeat = 0.0;
    scheduledLaunches.clear();
}

inline void UnifiedTransport::scheduleSceneLaunch(int sceneIndex, double quantizationBeats) {
    if (quantizationBeats <= 0.0) {
        playScene(sceneIndex);
        return;
    }

    double currentBeat = getCurrentBeat();
    double quantizeFactor = quantizationBeats;
    double nextBeat = std::ceil(currentBeat / quantizeFactor) * quantizeFactor;

    ScheduledLaunch launch;
    launch.sceneIndex = sceneIndex;
    launch.targetBeat = nextBeat;
    launch.isQueued = true;

    scheduledLaunches[sceneIndex] = launch;
}

inline void UnifiedTransport::cancelScheduledLaunch(int sceneIndex) {
    scheduledLaunches.erase(sceneIndex);
}

inline bool UnifiedTransport::hasScheduledLaunch(int sceneIndex) const {
    return scheduledLaunches.find(sceneIndex) != scheduledLaunches.end();
}

inline void UnifiedTransport::returnToArrangement() {
    currentMode = Mode::Arrangement;
    currentScene = -1;
    sceneStartBeat = 0.0;
    scheduledLaunches.clear();
    transport.setPosition(arrangementReturnPosition);
}

inline double UnifiedTransport::getArrangementReturnPosition() const {
    return arrangementReturnPosition;
}

inline void UnifiedTransport::setArrangementReturnPosition(double position) {
    arrangementReturnPosition = position;
}

inline void UnifiedTransport::setLaunchQuantization(double beats) {
    launchQuantization = beats;
}

inline void UnifiedTransport::processQueuedLaunches(double currentBeat) {
    if (currentMode != Mode::Session) {
        return;
    }

    std::vector<int> toLaunch;

    for (const auto& [sceneIndex, launch] : scheduledLaunches) {
        if (launch.isQueued && currentBeat >= launch.targetBeat) {
            toLaunch.push_back(sceneIndex);
        }
    }

    for (int sceneIndex : toLaunch) {
        playScene(sceneIndex);
        scheduledLaunches.erase(sceneIndex);
    }
}

inline double UnifiedTransport::getCurrentBeat() const {
    double position = transport.getDisplayTimeSeconds();
    return transport.secondsToBeats(position);
}

inline double UnifiedTransport::beatsToSeconds(double beats) const {
    double tempo = transport.getTempo();
    return (beats * 60.0) / tempo;
}

inline double UnifiedTransport::secondsToBeats(double seconds) const {
    double tempo = transport.getTempo();
    return (seconds * tempo) / 60.0;
}
