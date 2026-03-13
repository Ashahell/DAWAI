#pragma once

#include <juce_core/juce_core.h>

class RecentFilesManager
{
public:
    RecentFilesManager();
    ~RecentFilesManager() = default;

    void addFile(const juce::File& file);
    void removeFile(const juce::File& file);
    void clearHistory();

    juce::Array<juce::File> getRecentFiles() const;
    int getNumRecentFiles() const { return recentFiles.size(); }

    void setMaxFiles(int max);
    int getMaxFiles() const { return maxFiles; }

    static RecentFilesManager& getInstance();

private:
    juce::Array<juce::File> recentFiles;
    int maxFiles = 10;
    juce::File historyFile;

    void loadFromDisk();
    void saveToDisk();
};

inline RecentFilesManager::RecentFilesManager()
{
    historyFile = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("DAW-AI")
        .getChildFile("RecentFiles.txt");

    if (!historyFile.exists()) {
        auto dir = historyFile.getParentDirectory();
        if (!dir.exists()) {
            dir.createDirectory();
        }
    }

    loadFromDisk();
}

inline void RecentFilesManager::addFile(const juce::File& file)
{
    if (!file.exists()) return;

    recentFiles.removeAllInstancesOf(file);
    recentFiles.insert(0, file);

    while ((int)recentFiles.size() > maxFiles) {
        recentFiles.removeLast();
    }

    saveToDisk();
}

inline void RecentFilesManager::removeFile(const juce::File& file)
{
    recentFiles.removeAllInstancesOf(file);
    saveToDisk();
}

inline void RecentFilesManager::clearHistory()
{
    recentFiles.clear();
    saveToDisk();
}

inline juce::Array<juce::File> RecentFilesManager::getRecentFiles() const
{
    juce::Array<juce::File> validFiles;
    for (const auto& file : recentFiles) {
        if (file.exists()) {
            validFiles.add(file);
        }
    }
    return validFiles;
}

inline void RecentFilesManager::setMaxFiles(int max)
{
    maxFiles = juce::jmax(1, max);
    while ((int)recentFiles.size() > maxFiles) {
        recentFiles.removeLast();
    }
    saveToDisk();
}

inline RecentFilesManager& RecentFilesManager::getInstance()
{
    static RecentFilesManager instance;
    return instance;
}

inline void RecentFilesManager::loadFromDisk()
{
    if (!historyFile.exists()) return;

    recentFiles.clear();

    juce::StringArray lines;
    historyFile.readLines(lines);

    for (const auto& line : lines) {
        if (line.isNotEmpty()) {
            juce::File file(line);
            if (file.exists()) {
                recentFiles.add(file);
            }
        }
    }
}

inline void RecentFilesManager::saveToDisk()
{
    juce::StringArray lines;
    for (const auto& file : recentFiles) {
        lines.add(file.getFullPathName());
    }

    historyFile.deleteFile();
    lines.joinIntoString("\n").writeToFile(historyFile);
}
