#pragma once

#include <juce_core/juce_core.h>
#include "DawLogger.h"

class TelemetryManager {
public:
    TelemetryManager();
    ~TelemetryManager();

    static TelemetryManager& getInstance();

    void initialize();
    void shutdown();

    void setEnabled(bool enabled);
    bool isEnabled() const { return enabled; }

    void setEndpoint(const juce::String& endpoint);
    juce::String getEndpoint() const { return endpoint; }

    enum class EventCategory {
        Session,
        UI,
        Audio,
        AI,
        Performance,
        Error
    };

    struct Event {
        juce::String name;
        EventCategory category;
        juce::var properties;
        juce::Time timestamp;
    };

    void trackEvent(const juce::String& eventName, EventCategory category, const juce::var& properties = var());

    void trackSessionStart();
    void trackSessionEnd();
    void trackSessionDuration(double seconds);

    void trackUIAction(const juce::String& action, const juce::String& target);
    void trackAIGeneration(const juce::String& prompt, double duration, bool success);
    void trackAudioEngineStart();
    void trackAudioEngineStop();
    void trackPluginLoad(const juce::String& pluginName, const juce::String& format);
    void trackProjectSave(const juce::String& projectPath, double fileSizeMB);
    void trackProjectLoad(const juce::String& projectPath, double fileSizeMB);
    void trackError(const juce::String& errorType, const juce::String& message);

    void trackPerformanceMetric(const juce::String& metricName, double value);

    void flush();

    struct SessionStats {
        int totalSessions = 0;
        double totalSessionTime = 0.0;
        int totalGenerations = 0;
        int totalProjects = 0;
        int totalPlugins = 0;
    };

    SessionStats getSessionStats() const;
    void resetSessionStats();

    juce::String getAnalyticsId() const;
    void regenerateAnalyticsId();

private:
    bool enabled = false;
    juce::String endpoint = "https://telemetry.example.com/api/events";
    juce::String analyticsId;

    juce::Time sessionStartTime;
    int sessionCount = 0;
    double totalSessionTime = 0.0;

    int totalGenerations = 0;
    int totalProjects = 0;
    int totalPlugins = 0;

    juce::CriticalSection eventQueueLock;
    juce::Array<Event> eventQueue;

    static constexpr int maxQueueSize = 100;
    static constexpr int flushIntervalMs = 30000;

    void startSession();
    void endSession();
    void sendEvent(const Event& event);
    void saveToDisk();
    void loadFromDisk();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TelemetryManager)
};

inline TelemetryManager::TelemetryManager() {
    loadFromDisk();
}

inline TelemetryManager::~TelemetryManager() {
    shutdown();
}

inline TelemetryManager& TelemetryManager::getInstance() {
    static TelemetryManager instance;
    return instance;
}

inline void TelemetryManager::initialize() {
    if (enabled) {
        startSession();
        LOG_INFO("TelemetryManager: Initialized");
    }
}

inline void TelemetryManager::shutdown() {
    if (enabled) {
        endSession();
        flush();
        saveToDisk();
        LOG_INFO("TelemetryManager: Shutdown");
    }
}

inline void TelemetryManager::setEnabled(bool shouldEnable) {
    enabled = shouldEnable;
    if (enabled) {
        initialize();
    } else {
        shutdown();
    }
}

inline void TelemetryManager::setEndpoint(const juce::String& ep) {
    endpoint = ep;
}

inline void TelemetryManager::trackEvent(const juce::String& eventName, EventCategory category, const juce::var& properties) {
    if (!enabled) return;

    Event event;
    event.name = eventName;
    event.category = category;
    event.properties = properties;
    event.timestamp = juce::Time::getCurrentTime();

    {
        const juce::ScopedLock lock(eventQueueLock);
        eventQueue.add(event);

        if (eventQueue.size() > maxQueueSize) {
            eventQueue.remove(0);
        }
    }
}

inline void TelemetryManager::trackSessionStart() {
    sessionStartTime = juce::Time::getCurrentTime();
    sessionCount++;

    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("analyticsId", analyticsId);
    properties.getDynamicObject()->setProperty("sessionNumber", sessionCount);

    trackEvent("session_start", EventCategory::Session, properties);
}

inline void TelemetryManager::trackSessionEnd() {
    if (sessionStartTime > juce::Time()) {
        auto duration = (juce::Time::getCurrentTime() - sessionStartTime).inSeconds();
        totalSessionTime += duration;
    }

    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("duration", totalSessionTime);

    trackEvent("session_end", EventCategory::Session, properties);
}

inline void TelemetryManager::trackSessionDuration(double seconds) {
    totalSessionTime += seconds;

    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("duration", seconds);

    trackEvent("session_duration", EventCategory::Session, properties);
}

inline void TelemetryManager::trackUIAction(const juce::String& action, const juce::String& target) {
    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("action", action);
    properties.getDynamicObject()->setProperty("target", target);

    trackEvent("ui_action", EventCategory::UI, properties);
}

inline void TelemetryManager::trackAIGeneration(const juce::String& prompt, double duration, bool success) {
    totalGenerations++;

    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("promptLength", prompt.length());
    properties.getDynamicObject()->setProperty("duration", duration);
    properties.getDynamicObject()->setProperty("success", success);

    trackEvent("ai_generation", EventCategory::AI, properties);
}

inline void TelemetryManager::trackAudioEngineStart() {
    trackEvent("audio_engine_start", EventCategory::Audio);
}

inline void TelemetryManager::trackAudioEngineStop() {
    trackEvent("audio_engine_stop", EventCategory::Audio);
}

inline void TelemetryManager::trackPluginLoad(const juce::String& pluginName, const juce::String& format) {
    totalPlugins++;

    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("pluginName", pluginName);
    properties.getDynamicObject()->setProperty("format", format);

    trackEvent("plugin_load", EventCategory::Audio, properties);
}

inline void TelemetryManager::trackProjectSave(const juce::String& projectPath, double fileSizeMB) {
    totalProjects++;

    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("projectPath", projectPath);
    properties.getDynamicObject()->setProperty("fileSizeMB", fileSizeMB);

    trackEvent("project_save", EventCategory::Session, properties);
}

inline void TelemetryManager::trackProjectLoad(const juce::String& projectPath, double fileSizeMB) {
    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("projectPath", projectPath);
    properties.getDynamicObject()->setProperty("fileSizeMB", fileSizeMB);

    trackEvent("project_load", EventCategory::Session, properties);
}

inline void TelemetryManager::trackError(const juce::String& errorType, const juce::String& message) {
    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("errorType", errorType);
    properties.getDynamicObject()->setProperty("message", message);

    trackEvent("error", EventCategory::Error, properties);
}

inline void TelemetryManager::trackPerformanceMetric(const juce::String& metricName, double value) {
    var properties = new DynamicObject();
    properties.getDynamicObject()->setProperty("metricName", metricName);
    properties.getDynamicObject()->setProperty("value", value);

    trackEvent("performance_metric", EventCategory::Performance, properties);
}

inline void TelemetryManager::flush() {
    if (!enabled) return;

    juce::Array<Event> eventsToSend;

    {
        const juce::ScopedLock lock(eventQueueLock);
        eventsToSend = eventQueue;
    }

    for (const auto& event : eventsToSend) {
        sendEvent(event);
    }

    {
        const juce::ScopedLock lock(eventQueueLock);
        eventQueue.clear();
    }

    LOG_DEBUG("TelemetryManager: Flushed " + juce::String(eventsToSend.size()) + " events");
}

inline TelemetryManager::SessionStats TelemetryManager::getSessionStats() const {
    SessionStats stats;
    stats.totalSessions = sessionCount;
    stats.totalSessionTime = totalSessionTime;
    stats.totalGenerations = totalGenerations;
    stats.totalProjects = totalProjects;
    stats.totalPlugins = totalPlugins;
    return stats;
}

inline void TelemetryManager::resetSessionStats() {
    sessionCount = 0;
    totalSessionTime = 0.0;
    totalGenerations = 0;
    totalProjects = 0;
    totalPlugins = 0;
}

inline juce::String TelemetryManager::getAnalyticsId() const {
    return analyticsId;
}

inline void TelemetryManager::regenerateAnalyticsId() {
    analyticsId = juce::Uuid().toString();
    saveToDisk();
}

inline void TelemetryManager::startSession() {
    trackSessionStart();
}

inline void TelemetryManager::endSession() {
    trackSessionEnd();
}

inline void TelemetryManager::sendEvent(const Event& event) {
    var json = new DynamicObject();
    json.getDynamicObject()->setProperty("analyticsId", analyticsId);
    json.getDynamicObject()->setProperty("eventName", event.name);
    json.getDynamicObject()->setProperty("category", (int)event.category);
    json.getDynamicObject()->setProperty("properties", event.properties);
    json.getDynamicObject()->setProperty("timestamp", event.timestamp.toISO8601(true));

    auto jsonString = JSON::toString(json);
    LOG_TRACE("Telemetry: " + jsonString);
}

inline void TelemetryManager::saveToDisk() {
    auto configDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                    .getChildFile("DAW-AI");

    if (!configDir.exists()) {
        configDir.createDirectory();
    }

    var json = new DynamicObject();
    json.getDynamicObject()->setProperty("analyticsId", analyticsId);
    json.getDynamicObject()->setProperty("sessionCount", sessionCount);
    json.getDynamicObject()->setProperty("totalSessionTime", totalSessionTime);
    json.getDynamicObject()->setProperty("totalGenerations", totalGenerations);
    json.getDynamicObject()->setProperty("totalProjects", totalProjects);
    json.getDynamicObject()->setProperty("totalPlugins", totalPlugins);
    json.getDynamicObject()->setProperty("enabled", enabled);

    auto file = configDir.getChildFile("telemetry_config.json");
    file.replaceWithText(JSON::toString(json, false));
}

inline void TelemetryManager::loadFromDisk() {
    auto configDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                    .getChildFile("DAW-AI");

    auto file = configDir.getChildFile("telemetry_config.json");

    if (!file.existsAsFile()) {
        analyticsId = juce::Uuid().toString();
        return;
    }

    auto jsonString = file.loadFileAsString();
    var json = JSON::parse(jsonString);

    if (json.hasProperty("analyticsId")) {
        analyticsId = json["analyticsId"].toString();
    } else {
        analyticsId = juce::Uuid().toString();
    }

    if (json.hasProperty("sessionCount")) {
        sessionCount = json["sessionCount"];
    }
    if (json.hasProperty("totalSessionTime")) {
        totalSessionTime = json["totalSessionTime"];
    }
    if (json.hasProperty("totalGenerations")) {
        totalGenerations = json["totalGenerations"];
    }
    if (json.hasProperty("totalProjects")) {
        totalProjects = json["totalProjects"];
    }
    if (json.hasProperty("totalPlugins")) {
        totalPlugins = json["totalPlugins"];
    }
    if (json.hasProperty("enabled")) {
        enabled = json["enabled"];
    }
}
