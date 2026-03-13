#pragma once

#include <juce_core/juce_core.h>
#include <atomic>

class ACEStepClient;

class OfflineModeManager : private juce::Timer {
public:
    explicit OfflineModeManager(ACEStepClient* aceClient = nullptr);
    ~OfflineModeManager() override;

    void setACEStepClient(ACEStepClient* client);

    void checkConnectivity();
    bool isOffline() const { return offline.load(std::memory_order_acquire); }

    void enableOfflineMode();
    void disableOfflineMode();

    juce::String getStatusMessage() const;
    bool canGenerate() const;

    juce::File findCachedResult(const juce::String& prompt, double duration, int bpm) const;

    std::function<void(bool)> onOfflineStatusChanged;

private:
    void timerCallback() override;

    ACEStepClient* aceClient;
    std::atomic<bool> offline{false};
    juce::Time lastCheckTime;
    int failedAttempts = 0;

    static constexpr int checkIntervalMs = 30000;
    static constexpr int maxFailedAttempts = 3;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OfflineModeManager)
};

inline OfflineModeManager::OfflineModeManager(ACEStepClient* client)
    : aceClient(client)
{
    startTimer(checkIntervalMs);
    checkConnectivity();
}

inline OfflineModeManager::~OfflineModeManager() {
    stopTimer();
}

inline void OfflineModeManager::setACEStepClient(ACEStepClient* client) {
    aceClient = client;
}

inline void OfflineModeManager::checkConnectivity() {
    bool wasOffline = offline.load(std::memory_order_acquire);
    bool currentlyOffline = wasOffline;

    if (aceClient != nullptr) {
        bool serviceAvailable = aceClient->isServiceAvailable();
        
        if (serviceAvailable) {
            currentlyOffline = false;
            failedAttempts = 0;
        } else {
            failedAttempts++;
            if (failedAttempts >= maxFailedAttempts) {
                currentlyOffline = true;
            }
        }
    } else {
        currentlyOffline = true;
        failedAttempts = maxFailedAttempts;
    }

    offline.store(currentlyOffline, std::memory_order_release);
    lastCheckTime = juce::Time::getCurrentTime();

    if (wasOffline != currentlyOffline) {
        if (onOfflineStatusChanged != nullptr) {
            onOfflineStatusChanged(currentlyOffline);
        }
    }
}

inline void OfflineModeManager::enableOfflineMode() {
    bool wasOffline = offline.load(std::memory_order_acquire);
    offline.store(true, std::memory_order_release);
    
    if (!wasOffline && onOfflineStatusChanged != nullptr) {
        onOfflineStatusChanged(true);
    }
}

inline void OfflineModeManager::disableOfflineMode() {
    bool wasOffline = offline.load(std::memory_order_acquire);
    offline.store(false, std::memory_order_release);
    failedAttempts = 0;
    
    if (wasOffline && onOfflineStatusChanged != nullptr) {
        onOfflineStatusChanged(false);
    }
}

inline juce::String OfflineModeManager::getStatusMessage() const {
    if (offline.load(std::memory_order_acquire)) {
        return "Offline Mode - AI generation unavailable";
    }
    
    if (lastCheckTime > juce::Time{}) {
        auto elapsed = juce::Time::getCurrentTime() - lastCheckTime;
        int seconds = elapsed.inSeconds();
        if (seconds < 60) {
            return "Online - Last checked " + juce::String(seconds) + "s ago";
        } else if (seconds < 3600) {
            return "Online - Last checked " + juce::String(seconds / 60) + "m ago";
        } else {
            return "Online - Last checked " + juce::String(seconds / 3600) + "h ago";
        }
    }
    
    return "Online";
}

inline bool OfflineModeManager::canGenerate() const {
    return !offline.load(std::memory_order_acquire) && aceClient != nullptr;
}

inline juce::File OfflineModeManager::findCachedResult(const juce::String& prompt, double duration, int bpm) const {
    return juce::File();
}

inline void OfflineModeManager::timerCallback() {
    checkConnectivity();
}
