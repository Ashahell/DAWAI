#pragma once

#include <juce_core/juce_core.h>
#include "project/Project.h"
#include "../app/DawLogger.h"

class AutoSaveManager : private juce::Timer
{
public:
    explicit AutoSaveManager(Project& project);
    ~AutoSaveManager() override;

    void start();
    void stop();

    void setIntervalSeconds(int seconds);
    int getIntervalSeconds() const { return intervalSeconds; }

    void setAutoSaveDirectory(const juce::File& directory);
    juce::File getAutoSaveDirectory() const { return autoSaveDir; }

    juce::File getLastAutoSave() const;
    juce::Array<juce::File> getAutoSaveHistory() const;

    void saveNow();

    static bool hasRecoverableProject(const juce::File& projectDir);
    static juce::File getRecoveryFile(const juce::File& projectDir);

private:
    void timerCallback() override;
    void performAutoSave();
    juce::String generateAutoSaveName();
    void cleanupOldAutoSaves();

    Project& project;
    int intervalSeconds = 300;
    juce::File autoSaveDir;
    bool isSaving = false;
    int autoSaveCounter = 0;

    static constexpr int maxAutoSaves = 10;
};

inline AutoSaveManager::AutoSaveManager(Project& p)
    : project(p)
{
    autoSaveDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("DAW-AI")
        .getChildFile("AutoSave");

    if (!autoSaveDir.exists()) {
        autoSaveDir.createDirectory();
    }
}

inline AutoSaveManager::~AutoSaveManager()
{
    stop();
}

inline void AutoSaveManager::start()
{
    if (intervalSeconds > 0) {
        startTimer(intervalSeconds * 1000);
        LOG_INFO("AutoSaveManager: Started with interval " + 
            juce::String(intervalSeconds) + " seconds");
    }
}

inline void AutoSaveManager::stop()
{
    stopTimer();
    LOG_INFO("AutoSaveManager: Stopped");
}

inline void AutoSaveManager::setIntervalSeconds(int seconds)
{
    intervalSeconds = juce::jmax(30, seconds);
    if (isTimerRunning()) {
        stopTimer();
        startTimer(intervalSeconds * 1000);
    }
}

inline void AutoSaveManager::setAutoSaveDirectory(const juce::File& directory)
{
    autoSaveDir = directory;
    if (!autoSaveDir.exists()) {
        autoSaveDir.createDirectory();
    }
}

inline void AutoSaveManager::timerCallback()
{
    performAutoSave();
}

inline void AutoSaveManager::performAutoSave()
{
    if (isSaving) return;
    if (!project.isDirty()) return;

    isSaving = true;
    autoSaveCounter++;

    auto fileName = generateAutoSaveName();
    auto file = autoSaveDir.getChildFile(fileName);

    bool success = project.save(file);

    if (success) {
        LOG_INFO("AutoSaveManager: Saved to " + file.getFullPathName());

        if (onAutoSaved) {
            onAutoSaved(file);
        }

        cleanupOldAutoSaves();
    } else {
        LOG_ERROR("AutoSaveManager: Save failed");

        if (onAutoSaveError) {
            onAutoSaveError("Failed to auto-save project");
        }
    }

    isSaving = false;
}

inline void AutoSaveManager::saveNow()
{
    performAutoSave();
}

inline juce::String AutoSaveManager::generateAutoSaveName()
{
    auto now = juce::Time::getCurrentTime();
    juce::String name = "AutoSave_";
    name += now.formatted("%Y%m%d_%H%M%S");
    name += "_" + juce::String(autoSaveCounter);
    name += ".daw-ai";
    return name;
}

inline void AutoSaveManager::cleanupOldAutoSaves()
{
    auto files = autoSaveDir.findChildFiles(juce::File::findFiles, false, "AutoSave_*.daw-ai");
    
    while ((int)files.size() > maxAutoSaves) {
        files.getReference(0).deleteFile();
        files.remove(0);
    }
}

inline juce::File AutoSaveManager::getLastAutoSave() const
{
    auto files = autoSaveDir.findChildFiles(juce::File::findFiles, false, "AutoSave_*.daw-ai");
    
    if (files.isEmpty()) return juce::File();
    
    files.sort();
    return files.getLast();
}

inline juce::Array<juce::File> AutoSaveManager::getAutoSaveHistory() const
{
    auto files = autoSaveDir.findChildFiles(juce::File::findFiles, false, "AutoSave_*.daw-ai");
    files.sort();
    return files;
}

inline bool AutoSaveManager::hasRecoverableProject(const juce::File& projectDir)
{
    if (!projectDir.exists()) return false;
    
    auto files = projectDir.findChildFiles(juce::File::findFiles, false, "AutoSave_*.daw-ai");
    return files.size() > 0;
}

inline juce::File AutoSaveManager::getRecoveryFile(const juce::File& projectDir)
{
    auto files = projectDir.findChildFiles(juce::File::findFiles, false, "AutoSave_*.daw-ai");
    
    if (files.isEmpty()) return juce::File();
    
    files.sort();
    return files.getLast();
}
