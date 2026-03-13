#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "../app/DawLogger.h"

class PresetManager
{
public:
    PresetManager();
    ~PresetManager() = default;

    struct Preset {
        juce::String name;
        juce::String category;
        juce::File file;
        bool isFactory;
        bool isUser;
    };

    void setPlugin(juce::AudioPluginInstance* plugin);
    juce::AudioPluginInstance* getPlugin() const { return plugin; }

    bool savePreset(const juce::String& name, const juce::String& category = "User");
    bool loadPreset(const juce::File& file);
    bool loadPresetByName(const juce::String& name);

    juce::Array<Preset> getPresets() const;
    juce::Array<Preset> getFactoryPresets() const;
    juce::Array<Preset> getUserPresets() const;

    juce::String getCurrentPresetName() const { return currentPresetName; }
    bool isPresetDirty() const { return presetDirty; }
    void setPresetClean() { presetDirty = false; }

    void setPresetDirectory(const juce::File& directory);
    juce::File getPresetDirectory() const { return presetDirectory; }

    bool deletePreset(const juce::String& name);

    static juce::String getDefaultPresetExtension() { return ".preset"; }

private:
    void scanForPresets();
    juce::File getPresetFile(const juce::String& name, const juce::String& category) const;

    juce::AudioPluginInstance* plugin = nullptr;
    juce::String currentPresetName;
    bool presetDirty = false;
    juce::File presetDirectory;
    std::map<juce::String, Preset> presets;
};

inline PresetManager::PresetManager()
{
    presetDirectory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("DAW-AI")
        .getChildFile("Presets");

    if (!presetDirectory.exists()) {
        presetDirectory.createDirectory();
    }
}

inline void PresetManager::setPlugin(juce::AudioPluginInstance* newPlugin)
{
    plugin = newPlugin;
    currentPresetName = "";
    presetDirty = false;
    scanForPresets();
}

inline void PresetManager::scanForPresets()
{
    presets.clear();

    auto files = presetDirectory.findChildFiles(juce::File::findFiles, true, "*" + getDefaultPresetExtension());
    for (const auto& file : files) {
        Preset preset;
        preset.name = file.getFileNameWithoutExtension();
        preset.category = "User";
        preset.file = file;
        preset.isFactory = false;
        preset.isUser = true;
        presets[preset.name] = preset;
    }
}

inline bool PresetManager::savePreset(const juce::String& name, const juce::String& category)
{
    if (plugin == nullptr) return false;

    auto file = getPresetFile(name, category);

    plugin->suspendProcessing(true);

    if (plugin->getStateInformation().isEmpty()) {
        plugin->suspendProcessing(false);
        return false;
    }

    if (!plugin->getStateInformation().writeTo(file)) {
        plugin->suspendProcessing(false);
        return false;
    }

    plugin->suspendProcessing(false);

    Preset preset;
    preset.name = name;
    preset.category = category;
    preset.file = file;
    preset.isFactory = false;
    preset.isUser = true;
    presets[name] = preset;

    currentPresetName = name;
    presetDirty = false;

    LOG_INFO("PresetManager: Saved preset '" + name + "' to " + file.getFullPathName());
    return true;
}

inline bool PresetManager::loadPreset(const juce::File& file)
{
    if (plugin == nullptr) return false;

    if (!file.exists()) {
        LOG_WARN("PresetManager: Preset file not found: " + file.getFullPathName());
        return false;
    }

    plugin->suspendProcessing(true);

    juce::MemoryBlock state;
    if (!file.loadFileAsData(state)) {
        plugin->suspendProcessing(false);
        return false;
    }

    plugin->setStateInformation(state.getData(), state.getSize());
    plugin->suspendProcessing(false);

    currentPresetName = file.getFileNameWithoutExtension();
    presetDirty = false;

    LOG_INFO("PresetManager: Loaded preset '" + currentPresetName + "'");
    return true;
}

inline bool PresetManager::loadPresetByName(const juce::String& name)
{
    auto it = presets.find(name);
    if (it != presets.end()) {
        return loadPreset(it->second.file);
    }
    return false;
}

inline juce::Array<PresetManager::Preset> PresetManager::getPresets() const
{
    juce::Array<Preset> result;
    for (const auto& pair : presets) {
        result.add(pair.second);
    }
    return result;
}

inline juce::Array<PresetManager::Preset> PresetManager::getFactoryPresets() const
{
    juce::Array<Preset> result;
    for (const auto& pair : presets) {
        if (pair.second.isFactory) {
            result.add(pair.second);
        }
    }
    return result;
}

inline juce::Array<PresetManager::Preset> PresetManager::getUserPresets() const
{
    juce::Array<Preset> result;
    for (const auto& pair : presets) {
        if (pair.second.isUser) {
            result.add(pair.second);
        }
    }
    return result;
}

inline void PresetManager::setPresetDirectory(const juce::File& directory)
{
    presetDirectory = directory;
    if (!presetDirectory.exists()) {
        presetDirectory.createDirectory();
    }
    scanForPresets();
}

inline bool PresetManager::deletePreset(const juce::String& name)
{
    auto it = presets.find(name);
    if (it == presets.end()) return false;

    if (!it->second.file.deleteFile()) {
        return false;
    }

    presets.erase(it);

    if (currentPresetName == name) {
        currentPresetName = "";
    }

    LOG_INFO("PresetManager: Deleted preset '" + name + "'");
    return true;
}

inline juce::File PresetManager::getPresetFile(const juce::String& name, const juce::String& category) const
{
    juce::String fileName = name + getDefaultPresetExtension();
    
    if (category.isNotEmpty() && category != "User") {
        fileName = category + "/" + fileName;
    }

    return presetDirectory.getChildFile(fileName);
}
