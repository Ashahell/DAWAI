#pragma once

#include <juce_core/juce_core.h>
#include "project/Project.h"
#include "../app/DawLogger.h"

class ProjectBackupManager
{
public:
    ProjectBackupManager();
    ~ProjectBackupManager() = default;

    struct BackupInfo {
        juce::File backupFile;
        juce::Time backupTime;
        int64 fileSize;
        juce::String checksum;
    };

    void setBackupDirectory(const juce::File& directory);
    juce::File getBackupDirectory() const { return backupDirectory; }

    void setMaxBackups(int max);
    int getMaxBackups() const { return maxBackups; }

    bool createBackup(const Project& project);
    bool restoreFromBackup(const BackupInfo& backup, Project& project);

    juce::Array<BackupInfo> getBackupHistory() const;
    BackupInfo* getLatestBackup();

    bool deleteBackup(const BackupInfo& backup);
    void clearAllBackups();

    void setAutoBackupEnabled(bool enabled);
    bool isAutoBackupEnabled() const { return autoBackupEnabled; }

    void setAutoBackupIntervalMinutes(int minutes);
    int getAutoBackupIntervalMinutes() const { return autoBackupIntervalMinutes; }

    std::function<void(const BackupInfo& backup)> onBackupCreated;
    std::function<void(const juce::String& error)> onBackupError;

private:
    bool performBackup(const Project& project);
    juce::String calculateChecksum(const juce::File& file) const;
    void cleanupOldBackups();

    juce::File backupDirectory;
    int maxBackups = 10;
    bool autoBackupEnabled = true;
    int autoBackupIntervalMinutes = 10;

    static constexpr const char* backupExtension = ".daw-ai-backup";
};

inline ProjectBackupManager::ProjectBackupManager()
{
    backupDirectory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("DAW-AI")
        .getChildFile("Backups");

    if (!backupDirectory.exists()) {
        backupDirectory.createDirectory();
    }
}

inline void ProjectBackupManager::setBackupDirectory(const juce::File& directory)
{
    backupDirectory = directory;
    if (!backupDirectory.exists()) {
        backupDirectory.createDirectory();
    }
}

inline void ProjectBackupManager::setMaxBackups(int max)
{
    maxBackups = juce::jmax(1, max);
    cleanupOldBackups();
}

inline bool ProjectBackupManager::createBackup(const Project& project)
{
    if (!autoBackupEnabled) return false;
    return performBackup(project);
}

inline bool ProjectBackupManager::performBackup(const Project& project)
{
    if (!project.isSaved() || project.getFile().isEmpty()) {
        return false;
    }

    juce::String baseName = project.getFile().getFileNameWithoutExtension();
    juce::String timestamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");
    juce::String backupName = baseName + "_" + timestamp + backupExtension;
    
    juce::File backupFile = backupDirectory.getChildFile(backupName);

    if (!project.save(backupFile)) {
        if (onBackupError) {
            onBackupError("Failed to create backup: " + backupFile.getFullPathName());
        }
        return false;
    }

    BackupInfo info;
    info.backupFile = backupFile;
    info.backupTime = juce::Time::getCurrentTime();
    info.fileSize = backupFile.getSize();
    info.checksum = calculateChecksum(backupFile);

    cleanupOldBackups();

    if (onBackupCreated) {
        onBackupCreated(info);
    }

    LOG_INFO("ProjectBackupManager: Created backup " + backupFile.getFullPathName());
    return true;
}

inline bool ProjectBackupManager::restoreFromBackup(const BackupInfo& backup, Project& project)
{
    if (!backup.backupFile.exists()) {
        if (onBackupError) {
            onBackupError("Backup file not found: " + backup.backupFile.getFullPathName());
        }
        return false;
    }

    if (!project.load(backup.backupFile)) {
        if (onBackupError) {
            onBackupError("Failed to load backup: " + backup.backupFile.getFullPathName());
        }
        return false;
    }

    LOG_INFO("ProjectBackupManager: Restored from backup " + backup.backupFile.getFullPathName());
    return true;
}

inline juce::Array<ProjectBackupManager::BackupInfo> ProjectBackupManager::getBackupHistory() const
{
    juce::Array<BackupInfo> backups;
    auto files = backupDirectory.findChildFiles(juce::File::findFiles, false, "*" + backupExtension);

    for (const auto& file : files) {
        BackupInfo info;
        info.backupFile = file;
        info.backupTime = file.getCreationTime();
        info.fileSize = file.getSize();
        info.checksum = "";
        backups.add(info);
    }

    backups.sort([](const BackupInfo& a, const BackupInfo& b) {
        return a.backupTime > b.backupTime;
    });

    return backups;
}

inline ProjectBackupManager::BackupInfo* ProjectBackupManager::getLatestBackup()
{
    auto backups = getBackupHistory();
    if (backups.isEmpty()) return nullptr;

    static BackupInfo latest;
    latest = backups.getFirst();
    return &latest;
}

inline bool ProjectBackupManager::deleteBackup(const BackupInfo& backup)
{
    bool success = backup.backupFile.deleteFile();
    if (success) {
        LOG_INFO("ProjectBackupManager: Deleted backup " + backup.backupFile.getFullPathName());
    }
    return success;
}

inline void ProjectBackupManager::clearAllBackups()
{
    auto files = backupDirectory.findChildFiles(juce::File::findFiles, false, "*" + backupExtension);
    for (const auto& file : files) {
        file.deleteFile();
    }
    LOG_INFO("ProjectBackupManager: Cleared all backups");
}

inline void ProjectBackupManager::setAutoBackupEnabled(bool enabled)
{
    autoBackupEnabled = enabled;
}

inline void ProjectBackupManager::setAutoBackupIntervalMinutes(int minutes)
{
    autoBackupIntervalMinutes = juce::jmax(1, minutes);
}

inline juce::String ProjectBackupManager::calculateChecksum(const juce::File& file) const
{
    return "";
}

inline void ProjectBackupManager::cleanupOldBackups()
{
    auto backups = getBackupHistory();
    while ((int)backups.size() > maxBackups && !backups.isEmpty()) {
        backups.getLast().backupFile.deleteFile();
        backups.removeLast();
    }
}
