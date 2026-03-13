#pragma once

#include <juce_core/juce_core.h>

class PreferencesManager {
public:
    PreferencesManager();
    ~PreferencesManager() = default;

    static PreferencesManager& getInstance();

    juce::var getValue(const juce::String& key) const;
    void setValue(const juce::String& key, const juce::var& value);

    bool getBool(const juce::String& key, bool defaultValue = false) const;
    int getInt(const juce::String& key, int defaultValue = 0) const;
    double getDouble(const juce::String& key, double defaultValue = 0.0) const;
    juce::String getString(const juce::String& key, const juce::String& defaultValue = "") const;

    void setBool(const juce::String& key, bool value);
    void setInt(const juce::String& key, int value);
    void setDouble(const juce::String& key, double value);
    void setString(const juce::String& key, const juce::String& value);

    void save();
    void load();

    juce::File getPreferencesFile() const;

    struct AudioSettings {
        int sampleRate = 44100;
        int bufferSize = 512;
        int inputChannels = 2;
        int outputChannels = 2;
        juce::String audioDevice;
    } audioSettings;

    struct AiSettings {
        juce::String endpoint = "http://localhost:9000";
        int timeoutSeconds = 120;
        int maxConcurrentJobs = 2;
        bool autoSaveGenerated = true;
    } aiSettings;

    struct UiSettings {
        bool showMeterValues = true;
        bool showPeakMeters = true;
        int meterUpdateRate = 30;
        juce::String theme = "Dark";
        bool useNativeTitleBar = true;
    } uiSettings;

    struct TransportSettings {
        int defaultTempo = 120;
        int defaultTimeSigNumerator = 4;
        int defaultTimeSigDenominator = 4;
        bool clickOnRecord = true;
        bool autoRewindOnStop = true;
    } transportSettings;

    struct ProjectSettings {
        int autoSaveIntervalMinutes = 5;
        int maxUndoLevels = 100;
        juce::String defaultProjectFolder;
        int maxRecentFiles = 10;
    } projectSettings;

private:
    juce::ApplicationProperties appProperties;
    
    static PreferencesManager* instance;
};

inline PreferencesManager* PreferencesManager::instance = nullptr;

inline PreferencesManager::PreferencesManager() {
    appProperties.setStorageParameters(
        juce::PropertiesFile::Options()
            .setFilename("DAW-AI_Preferences")
            .setApplicationId("com.dawai.app")
    );
    
    load();
}

inline PreferencesManager& PreferencesManager::getInstance() {
    if (instance == nullptr) {
        instance = new PreferencesManager();
    }
    return *instance;
}

inline juce::File PreferencesManager::getPreferencesFile() const {
    return appProperties.getFile();
}

inline juce::var PreferencesManager::getValue(const juce::String& key) const {
    return appProperties.getValue(key);
}

inline void PreferencesManager::setValue(const juce::String& key, const juce::var& value) {
    appProperties.setValue(key, value);
}

inline bool PreferencesManager::getBool(const juce::String& key, bool defaultValue) const {
    return appProperties.getBoolValue(key, defaultValue);
}

inline int PreferencesManager::getInt(const juce::String& key, int defaultValue) const {
    return appProperties.getIntValue(key, defaultValue);
}

inline double PreferencesManager::getDouble(const juce::String& key, double defaultValue) const {
    return appProperties.getDoubleValue(key, defaultValue);
}

inline juce::String PreferencesManager::getString(const juce::String& key, const juce::String& defaultValue) const {
    return appProperties.getValue(key, defaultValue);
}

inline void PreferencesManager::setBool(const juce::String& key, bool value) {
    appProperties.setValue(key, value);
}

inline void PreferencesManager::setInt(const juce::String& key, int value) {
    appProperties.setValue(key, value);
}

inline void PreferencesManager::setDouble(const juce::String& key, double value) {
    appProperties.setValue(key, value);
}

inline void PreferencesManager::setString(const juce::String& key, const juce::String& value) {
    appProperties.setValue(key, value);
}

inline void PreferencesManager::save() {
    audioSettings.sampleRate = getInt("audio.sampleRate", 44100);
    audioSettings.bufferSize = getInt("audio.bufferSize", 512);
    audioSettings.inputChannels = getInt("audio.inputChannels", 2);
    audioSettings.outputChannels = getInt("audio.outputChannels", 2);
    audioSettings.audioDevice = getString("audio.device", "");

    aiSettings.endpoint = getString("ai.endpoint", "http://localhost:9000");
    aiSettings.timeoutSeconds = getInt("ai.timeout", 120);
    aiSettings.maxConcurrentJobs = getInt("ai.maxJobs", 2);
    aiSettings.autoSaveGenerated = getBool("ai.autoSaveGenerated", true);

    uiSettings.showMeterValues = getBool("ui.showMeterValues", true);
    uiSettings.showPeakMeters = getBool("ui.showPeakMeters", true);
    uiSettings.meterUpdateRate = getInt("ui.meterUpdateRate", 30);
    uiSettings.theme = getString("ui.theme", "Dark");
    uiSettings.useNativeTitleBar = getBool("ui.nativeTitleBar", true);

    transportSettings.defaultTempo = getInt("transport.defaultTempo", 120);
    transportSettings.defaultTimeSigNumerator = getInt("transport.timeSigNum", 4);
    transportSettings.defaultTimeSigDenominator = getInt("transport.timeSigDen", 4);
    transportSettings.clickOnRecord = getBool("transport.clickOnRecord", true);
    transportSettings.autoRewindOnStop = getBool("transport.autoRewind", true);

    projectSettings.autoSaveIntervalMinutes = getInt("project.autoSaveInterval", 5);
    projectSettings.maxUndoLevels = getInt("project.maxUndo", 100);
    projectSettings.defaultProjectFolder = getString("project.defaultFolder", "");
    projectSettings.maxRecentFiles = getInt("project.maxRecent", 10);

    appProperties.saveIfNeeded();
}

inline void PreferencesManager::load() {
    audioSettings.sampleRate = getInt("audio.sampleRate", 44100);
    audioSettings.bufferSize = getInt("audio.bufferSize", 512);
    audioSettings.inputChannels = getInt("audio.inputChannels", 2);
    audioSettings.outputChannels = getInt("audio.outputChannels", 2);
    audioSettings.audioDevice = getString("audio.device", "");

    aiSettings.endpoint = getString("ai.endpoint", "http://localhost:9000");
    aiSettings.timeoutSeconds = getInt("ai.timeout", 120);
    aiSettings.maxConcurrentJobs = getInt("ai.maxJobs", 2);
    aiSettings.autoSaveGenerated = getBool("ai.autoSaveGenerated", true);

    uiSettings.showMeterValues = getBool("ui.showMeterValues", true);
    uiSettings.showPeakMeters = getBool("ui.showPeakMeters", true);
    uiSettings.meterUpdateRate = getInt("ui.meterUpdateRate", 30);
    uiSettings.theme = getString("ui.theme", "Dark");
    uiSettings.useNativeTitleBar = getBool("ui.nativeTitleBar", true);

    transportSettings.defaultTempo = getInt("transport.defaultTempo", 120);
    transportSettings.defaultTimeSigNumerator = getInt("transport.timeSigNum", 4);
    transportSettings.defaultTimeSigDenominator = getInt("transport.timeSigDen", 4);
    transportSettings.clickOnRecord = getBool("transport.clickOnRecord", true);
    transportSettings.autoRewindOnStop = getBool("transport.autoRewind", true);

    projectSettings.autoSaveIntervalMinutes = getInt("project.autoSaveInterval", 5);
    projectSettings.maxUndoLevels = getInt("project.maxUndo", 100);
    projectSettings.defaultProjectFolder = getString("project.defaultFolder", "");
    projectSettings.maxRecentFiles = getInt("project.maxRecent", 10);
}
