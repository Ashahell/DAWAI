#pragma once

#include <juce_core/juce_core.h>
#include <atomic>
#include "../app/DawLogger.h"

class AudioWatchdog : private juce::Timer
{
public:
    AudioWatchdog();
    ~AudioWatchdog() override;

    void startMonitoring();
    void stopMonitoring();

    void heartbeat();

    std::function<void(double stallDurationMs)> onStallDetected;
    std::function<void()> onAudioThreadDead;

    bool isMonitoring() const { return monitoring.load(); }
    int64_t getHeartbeatCount() const { return heartbeatCounter.load(); }

private:
    void timerCallback() override;

    std::atomic<bool> monitoring{false};
    std::atomic<int64_t> heartbeatCounter{0};
    int64_t lastSeenCounter = 0;
    int stallCount = 0;

    static constexpr int checkIntervalMs = 500;
    static constexpr int stallThreshold = 2;
};

inline AudioWatchdog::AudioWatchdog()
{
}

inline AudioWatchdog::~AudioWatchdog()
{
    stopMonitoring();
}

inline void AudioWatchdog::startMonitoring()
{
    if (monitoring.exchange(true)) {
        return;
    }

    heartbeatCounter.store(0);
    lastSeenCounter = 0;
    stallCount = 0;

    startTimer(checkIntervalMs);
    LOG_INFO("AudioWatchdog: Started monitoring");
}

inline void AudioWatchdog::stopMonitoring()
{
    if (!monitoring.exchange(false)) {
        return;
    }

    stopTimer();
    LOG_INFO("AudioWatchdog: Stopped monitoring");
}

inline void AudioWatchdog::heartbeat()
{
    heartbeatCounter.fetch_add(1, std::memory_order_relaxed);
}

inline void AudioWatchdog::timerCallback()
{
    if (!monitoring.load()) {
        return;
    }

    int64_t currentCounter = heartbeatCounter.load(std::memory_order_acquire);

    if (currentCounter == lastSeenCounter) {
        stallCount++;

        if (stallCount >= stallThreshold) {
            double stallDurationMs = stallCount * checkIntervalMs;

            LOG_WARN("AudioWatchdog: Stall detected! Count: " + 
                juce::String(stallCount) + ", Duration: " + 
                juce::String(stallDurationMs) + "ms");

            if (onStallDetected) {
                onStallDetected(stallDurationMs);
            }

            if (stallCount >= stallThreshold * 3) {
                LOG_ERROR("AudioWatchdog: Audio thread appears dead!");
                if (onAudioThreadDead) {
                    onAudioThreadDead();
                }
                stallCount = stallThreshold;
            }
        }
    } else {
        if (stallCount > 0) {
            LOG_INFO("AudioWatchdog: Audio thread recovered");
        }
        stallCount = 0;
    }

    lastSeenCounter = currentCounter;
}
