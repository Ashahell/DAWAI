#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_core/juce_core.h>
#include "Track.h"
#include "Clip.h"
#include "Region.h"
#include "TempoMap.h"
#include "UndoableActions.h"
#include "../engine/AudioSettings.h"
#include "../app/DawLogger.h"

class Project : private juce::ValueTree::Listener {
public:
    Project();
    explicit Project(const juce::File& file);
    ~Project() override;

    juce::ValueTree& getState() { return state; }
    const juce::ValueTree& getState() const { return state; }

    bool save(const juce::File& file, bool binaryAutomation = true);
    bool load(const juce::File& file);

    bool saveToJSON(const juce::File& file);
    bool loadFromJSON(const juce::File& file);

    static constexpr int currentFormatVersion = 1;
    int getFormatVersion() const;

    juce::UndoManager& getUndoManager() { return undoManager; }
    const juce::UndoManager& getUndoManager() const { return undoManager; }

    juce::ValueTree getTracks() const { return state.getChildWithName("Tracks"); }
    juce::ValueTree getTempoMap() const { return state.getChildWithName("TempoMap"); }
    juce::ValueTree getRegions() const { return state.getChildWithName("Regions"); }

    juce::ValueTree addTrack(const juce::String& name, Track::Type type);
    void removeTrack(int index);
    int getNumTracks() const;
    juce::ValueTree getTrack(int index) const;

    void setName(const juce::String& name);
    juce::String getName() const;

    void setSampleRate(double rate);
    double getSampleRate() const;

    void setAuthor(const juce::String& author);
    juce::String getAuthor() const;

    bool isDirty() const { return dirty; }
    void setDirty(bool isDirty) { dirty = isDirty; }

    juce::File getFile() const { return currentFile; }
    void setFile(const juce::File& file) { currentFile = file; }

    juce::String getVersion() const { return version; }
    void setVersion(const juce::String& ver) { version = ver; }

private:
    void valueTreeChildAdded(juce::ValueTree& parentTree, juce::ValueTree& childWhichWasAdded) override;
    void valueTreeChildRemoved(juce::ValueTree& parentTree, juce::ValueTree& childWhichWasRemoved, int indexOfChildWhichWasRemoved) override;
    void valueTreePropertyChanged(juce::ValueTree& treeWhosePropertyHasChanged, const juce::Identifier& property) override;

    void initializeEmptyProject();
    bool migrateFromVersion(int oldVersion);

    juce::ValueTree state;
    juce::UndoManager undoManager;
    juce::File currentFile;
    bool dirty = false;
    juce::String version = "1.0.0";
};

inline Project::Project() {
    initializeEmptyProject();
}

inline Project::Project(const juce::File& file) : currentFile(file) {
    initializeEmptyProject();
    load(file);
}

inline Project::~Project() {
    state.removeListener(this);
}

inline void Project::initializeEmptyProject() {
    state = juce::ValueTree("DAWAIProject");
    state.setProperty("version", currentFormatVersion, nullptr);
    state.setProperty("name", "Untitled Project", nullptr);
    state.setProperty("author", "", nullptr);
    state.setProperty("sampleRate", AudioSettings::getInstance().getDefaultSampleRate(), nullptr);
    state.setProperty("created", juce::Time::currentTimeMillis(), nullptr);
    state.setProperty("modified", juce::Time::currentTimeMillis(), nullptr);

    juce::ValueTree tracks("Tracks");
    state.addChild(tracks, -1, nullptr);

    juce::ValueTree tempoMap("TempoMap");
    state.addChild(tempoMap, -1, nullptr);

    juce::ValueTree regions("Regions");
    state.addChild(regions, -1, nullptr);

    state.addListener(this);
}

inline void Project::valueTreeChildAdded(juce::ValueTree& parentTree, juce::ValueTree& childWhichWasAdded) {
    dirty = true;
}

inline void Project::valueTreeChildRemoved(juce::ValueTree& parentTree, juce::ValueTree& childWhichWasRemoved, int indexOfChildWhichWasRemoved) {
    dirty = true;
}

inline void Project::valueTreePropertyChanged(juce::ValueTree& treeWhosePropertyHasChanged, const juce::Identifier& property) {
    if (property != juce::Identifier("modified")) {
        dirty = true;
        state.setProperty("modified", juce::Time::currentTimeMillis(), nullptr);
    }
}

inline bool Project::save(const juce::File& file, bool binaryAutomation) {
    state.setProperty("modified", juce::Time::currentTimeMillis(), nullptr);
    currentFile = file;

    if (binaryAutomation) {
        std::unique_ptr<juce::FileOutputStream> stream(file.createOutputStream());
        if (stream != nullptr) {
            state.writeToStream(*stream);
            return true;
        }
        return false;
    }

    return saveToJSON(file);
}

inline bool Project::load(const juce::File& file) {
    if (!file.existsAsFile()) return false;

    std::unique_ptr<juce::FileInputStream> stream(file.createInputStream());
    if (stream == nullptr) return false;

    juce::ValueTree newState = juce::ValueTree::readFromStream(*stream);
    if (!newState.isValid()) {
        if (loadFromJSON(file)) return true;
        return false;
    }

    int loadedVersion = newState.getProperty("version", 0);
    if (loadedVersion > currentFormatVersion) {
        if (!migrateFromVersion(loadedVersion)) {
            return false;
        }
    }

    state = newState;
    state.addListener(this);
    currentFile = file;
    dirty = false;
    return true;
}

inline bool Project::saveToJSON(const juce::File& file) {
    juce::String xmlString = state.toXmlString();
    return file.replaceWithText(xmlString);
}

inline bool Project::loadFromJSON(const juce::File& file) {
    juce::String xmlString = file.loadFileAsString();
    juce::XmlDocument doc(xmlString);
    std::unique_ptr<juce::XmlElement> xml(doc.getDocumentElement());
    if (xml == nullptr) return false;
    
    juce::ValueTree newState = juce::ValueTree::fromXml(*xml);
    if (!newState.isValid()) return false;

    state = newState;
    state.addListener(this);
    dirty = false;
    return true;
}

inline int Project::getFormatVersion() const {
    return state.getProperty("version", 0);
}

inline bool Project::migrateFromVersion(int oldVersion) {
    LOG_INFO("Project: Migrating from version " + juce::String(oldVersion));
    
    if (oldVersion < 1) {
        LOG_INFO("Project: Migration v0 -> v1 complete");
    }
    
    state.setProperty("version", currentFormatVersion, nullptr);
    LOG_INFO("Project: Migration complete, now at version " + juce::String(currentFormatVersion));
    return true;
}

inline juce::ValueTree Project::addTrack(const juce::String& name, Track::Type type) {
    auto tracks = getTracks();
    auto track = Track::create(name, type);
    track.setProperty("index", tracks.getNumChildren(), nullptr);
    
    undoManager.beginNewTransaction("Add Track");
    undoManager.perform(new AddTrackAction(tracks, track));
    
    return track;
}

inline void Project::removeTrack(int index) {
    auto tracks = getTracks();
    if (index >= 0 && index < tracks.getNumChildren()) {
        undoManager.beginNewTransaction("Remove Track");
        undoManager.perform(new RemoveTrackAction(tracks, index));
    }
}

inline int Project::getNumTracks() const {
    return getTracks().getNumChildren();
}

inline juce::ValueTree Project::getTrack(int index) const {
    auto tracks = getTracks();
    if (index >= 0 && index < tracks.getNumChildren()) {
        return tracks.getChild(index);
    }
    return juce::ValueTree();
}

inline void Project::setName(const juce::String& name) {
    state.setProperty("name", name, nullptr);
}

inline juce::String Project::getName() const {
    return state.getProperty("name", "Untitled Project");
}

inline void Project::setSampleRate(double rate) {
    state.setProperty("sampleRate", rate, nullptr);
}

inline double Project::getSampleRate() const {
    return state.getProperty("sampleRate", AudioSettings::getInstance().getDefaultSampleRate());
}

inline void Project::setAuthor(const juce::String& author) {
    state.setProperty("author", author, nullptr);
}

inline juce::String Project::getAuthor() const {
    return state.getProperty("author", "");
}
