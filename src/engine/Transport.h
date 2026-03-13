#pragma once

#include <juce_core/juce_core.h>
#include <atomic>
#include <cstdint>
#include "AudioSettings.h"
#include "../app/DawLogger.h"

class TempoMap;

class Transport {
public:
    struct AudioState {
        int64_t samplePosition;
        bool playing;
        bool recording;
        double tempo;
        double sampleRate;
    };

    Transport();

    AudioState getAudioState() const;
    void advance(int numSamples);

    void setPlaying(bool shouldPlay);
    void setRecording(bool shouldRecord);
    void setPosition(double timeSeconds);
    void setPositionSamples(int64_t samples);
    void setTempo(double bpm);
    void setSampleRate(double rate);

    double getDisplayTimeSeconds() const;
    int64_t getSamplePosition() const;
    bool isPlaying() const;
    bool isRecording() const;
    double getTempo() const;
    double getSampleRate() const;

    void setTempoMap(TempoMap* tempoMap);
    TempoMap* getTempoMap() const { return tempoMap; }

    int getNumerator() const;
    int getDenominator() const;

    double getBeatPosition() const;
    double beatsToSeconds(double beats) const;
    double secondsToBeats(double seconds) const;

    void start();
    void stop();
    void rewind();
    void fastForward();

    void setLoopEnabled(bool enabled);
    bool isLoopEnabled() const;
    void setLoopPoints(double startSeconds, double endSeconds);
    double getLoopStart() const;
    double getLoopEnd() const;

    void setMetronomeEnabled(bool enabled);
    bool isMetronomeEnabled() const;

    void setPunchEnabled(bool enabled);
    bool isPunchEnabled() const;
    void setPunchInPoint(double timeSeconds);
    void setPunchOutPoint(double timeSeconds);
    double getPunchInPoint() const;
    double getPunchOutPoint() const;

private:
    std::atomic<int64_t> samplePosition{0};
    std::atomic<bool> playing{false};
    std::atomic<bool> recording{false};
    std::atomic<double> currentTempo{AudioSettings::defaultTempo};
    std::atomic<double> sampleRate{AudioSettings::defaultSampleRate};

    std::atomic<bool> loopEnabled{false};
    std::atomic<int64_t> loopStartSample{0};
    std::atomic<int64_t> loopEndSample{0};

    std::atomic<bool> metronomeEnabled{true};

    std::atomic<bool> punchEnabled{false};
    std::atomic<int64_t> punchInSample{0};
    std::atomic<int64_t> punchOutSample{0};

    std::atomic<int> timeSigNumerator{4};
    std::atomic<int> timeSigDenominator{4};

    TempoMap* tempoMap = nullptr;
};

inline Transport::Transport() = default;

inline Transport::AudioState Transport::getAudioState() const {
    return {
        samplePosition.load(std::memory_order_acquire),
        playing.load(std::memory_order_acquire),
        recording.load(std::memory_order_acquire),
        currentTempo.load(std::memory_order_acquire),
        sampleRate.load(std::memory_order_acquire)
    };
}

inline void Transport::advance(int numSamples) {
    int64_t currentPos = samplePosition.load(std::memory_order_relaxed);
    double rate = sampleRate.load(std::memory_order_relaxed);
    int64_t loopEnd = loopEndSample.load(std::memory_order_relaxed);
    bool loopOn = loopEnabled.load(std::memory_order_relaxed);
    bool punchOn = punchEnabled.load(std::memory_order_relaxed);

    if (punchOn) {
        int64_t punchIn = punchInSample.load(std::memory_order_relaxed);
        int64_t punchOut = punchOutSample.load(std::memory_order_relaxed);
        
        if (recording.load(std::memory_order_relaxed)) {
            if (currentPos < punchIn) {
                currentPos = punchIn;
            }
            if (punchOut > punchIn && currentPos >= punchOut) {
                recording.store(false, std::memory_order_release);
                playing.store(false, std::memory_order_release);
                return;
            }
        }
    }

    if (loopOn && loopEnd > 0) {
        int64_t loopStart = loopStartSample.load(std::memory_order_relaxed);
        int64_t newPos = currentPos + numSamples;
        
        if (newPos >= loopEnd) {
            newPos = loopStart + (newPos - loopEnd) % (loopEnd - loopStart);
        }
        
        samplePosition.store(newPos, std::memory_order_release);
    } else {
        samplePosition.store(currentPos + numSamples, std::memory_order_release);
    }
}

inline void Transport::setPlaying(bool shouldPlay) {
    LOG_INFO("Transport: setPlaying(" + juce::String(shouldPlay ? "true" : "false") + ")");
    playing.store(shouldPlay, std::memory_order_release);
}

inline void Transport::setRecording(bool shouldRecord) {
    recording.store(shouldRecord, std::memory_order_release);
}

inline void Transport::setPosition(double timeSeconds) {
    auto samples = static_cast<int64_t>(timeSeconds * sampleRate.load(std::memory_order_acquire));
    samplePosition.store(samples, std::memory_order_release);
}

inline void Transport::setPositionSamples(int64_t samples) {
    samplePosition.store(samples, std::memory_order_release);
}

inline void Transport::setTempo(double bpm) {
    currentTempo.store(bpm, std::memory_order_release);
}

inline void Transport::setSampleRate(double rate) {
    sampleRate.store(rate, std::memory_order_release);
}

inline double Transport::getDisplayTimeSeconds() const {
    return static_cast<double>(samplePosition.load(std::memory_order_acquire)) / 
           sampleRate.load(std::memory_order_acquire);
}

inline int64_t Transport::getSamplePosition() const {
    return samplePosition.load(std::memory_order_acquire);
}

inline bool Transport::isPlaying() const {
    return playing.load(std::memory_order_acquire);
}

inline bool Transport::isRecording() const {
    return recording.load(std::memory_order_acquire);
}

inline double Transport::getTempo() const {
    if (tempoMap != nullptr) {
        double timeSeconds = getDisplayTimeSeconds();
        return tempoMap->getTempoAtTime(timeSeconds);
    }
    return currentTempo.load(std::memory_order_acquire);
}

inline double Transport::getSampleRate() const {
    return sampleRate.load(std::memory_order_acquire);
}

inline void Transport::start() {
    setPlaying(true);
}

inline void Transport::stop() {
    setPlaying(false);
}

inline void Transport::rewind() {
    setPosition(0.0);
}

inline void Transport::fastForward() {
    setPosition(getDisplayTimeSeconds() + 10.0);
}

inline void Transport::setLoopEnabled(bool enabled) {
    loopEnabled.store(enabled, std::memory_order_release);
}

inline bool Transport::isLoopEnabled() const {
    return loopEnabled.load(std::memory_order_acquire);
}

inline void Transport::setMetronomeEnabled(bool enabled) {
    metronomeEnabled.store(enabled, std::memory_order_release);
}

inline bool Transport::isMetronomeEnabled() const {
    return metronomeEnabled.load(std::memory_order_acquire);
}

inline void Transport::setLoopPoints(double startSeconds, double endSeconds) {
    double rate = sampleRate.load(std::memory_order_acquire);
    loopStartSample.store(static_cast<int64_t>(startSeconds * rate), std::memory_order_release);
    loopEndSample.store(static_cast<int64_t>(endSeconds * rate), std::memory_order_release);
}

inline double Transport::getLoopStart() const {
    return static_cast<double>(loopStartSample.load(std::memory_order_acquire)) / 
           sampleRate.load(std::memory_order_acquire);
}

inline double Transport::getLoopEnd() const {
    return static_cast<double>(loopEndSample.load(std::memory_order_acquire)) / 
           sampleRate.load(std::memory_order_acquire);
}

inline void Transport::setPunchEnabled(bool enabled) {
    punchEnabled.store(enabled, std::memory_order_release);
}

inline bool Transport::isPunchEnabled() const {
    return punchEnabled.load(std::memory_order_acquire);
}

inline void Transport::setPunchInPoint(double timeSeconds) {
    auto samples = static_cast<int64_t>(timeSeconds * sampleRate.load(std::memory_order_acquire));
    punchInSample.store(samples, std::memory_order_release);
}

inline void Transport::setPunchOutPoint(double timeSeconds) {
    auto samples = static_cast<int64_t>(timeSeconds * sampleRate.load(std::memory_order_acquire));
    punchOutSample.store(samples, std::memory_order_release);
}

inline double Transport::getPunchInPoint() const {
    return static_cast<double>(punchInSample.load(std::memory_order_acquire)) / 
           sampleRate.load(std::memory_order_acquire);
}

inline double Transport::getPunchOutPoint() const {
    return static_cast<double>(punchOutSample.load(std::memory_order_acquire)) / 
           sampleRate.load(std::memory_order_acquire);
}

inline void Transport::setTempoMap(TempoMap* map) {
    tempoMap = map;
    if (map != nullptr) {
        double initialTempo = map->getTempoAtTime(0.0);
        currentTempo.store(initialTempo, std::memory_order_release);
        timeSigNumerator.store(map->getNumeratorAtTime(0.0), std::memory_order_release);
        timeSigDenominator.store(map->getDenominatorAtTime(0.0), std::memory_order_release);
    }
}

inline int Transport::getNumerator() const {
    if (tempoMap != nullptr) {
        double timeSeconds = getDisplayTimeSeconds();
        return tempoMap->getNumeratorAtTime(timeSeconds);
    }
    return timeSigNumerator.load(std::memory_order_acquire);
}

inline int Transport::getDenominator() const {
    if (tempoMap != nullptr) {
        double timeSeconds = getDisplayTimeSeconds();
        return tempoMap->getDenominatorAtTime(timeSeconds);
    }
    return timeSigDenominator.load(std::memory_order_acquire);
}

inline double Transport::getBeatPosition() const {
    if (tempoMap != nullptr) {
        double timeSeconds = getDisplayTimeSeconds();
        return tempoMap->getBeatAtTime(timeSeconds);
    }
    double rate = sampleRate.load(std::memory_order_acquire);
    double bpm = currentTempo.load(std::memory_order_acquire);
    return (samplePosition.load(std::memory_order_acquire) / rate) * (bpm / 60.0);
}

inline double Transport::beatsToSeconds(double beats) const {
    if (tempoMap != nullptr) {
        return tempoMap->getTimeInSeconds(beats);
    }
    double bpm = currentTempo.load(std::memory_order_acquire);
    return beats * 60.0 / bpm;
}

inline double Transport::secondsToBeats(double seconds) const {
    if (tempoMap != nullptr) {
        return tempoMap->getBeatAtTime(seconds);
    }
    double bpm = currentTempo.load(std::memory_order_acquire);
    return seconds * bpm / 60.0;
}
