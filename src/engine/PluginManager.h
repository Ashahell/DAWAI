#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include "../app/DawLogger.h"

class PluginManager
{
public:
    PluginManager() = default;
    ~PluginManager() = default;

    void scanForPlugins() {
        LOG_DEBUG("PluginManager: Scanning for plugins...");
    }

    juce::Array<juce::PluginDescription> getAvailablePlugins() const {
        return availablePlugins;
    }

    juce::StringArray getPluginCategories() const {
        return {"VST3", "VST2"};
    }

    std::unique_ptr<juce::AudioPluginInstance> createPluginInstance(
        const juce::PluginDescription& desc,
        double sampleRate,
        int blockSize,
        juce::String& errorMessage) {
        return nullptr;
    }

    std::unique_ptr<juce::AudioPluginInstance> createPluginInstance(
        const juce::String& pluginId,
        double sampleRate,
        int blockSize,
        juce::String& errorMessage) {
        return nullptr;
    }

    bool isVST3Supported() const { return true; }
    bool isVST2Supported() const { return true; }

    void addChangeListener(juce::ChangeListener* listener) {
        if (listener != nullptr) {
            changeListeners.add(listener);
        }
    }
    
    void removeChangeListener(juce::ChangeListener* listener) {
        changeListeners.remove(listener);
    }

    void setSearchPaths(const juce::StringArray& paths) { searchPaths = paths; }
    juce::StringArray getSearchPaths() const { return searchPaths; }

    void scanForPluginsAsync() {
        if (scanning.load()) {
            return;
        }
        scanning.store(true);
        LOG_DEBUG("PluginManager: Starting async plugin scan...");
        scanForPlugins();
        scanning.store(false);
    }

    bool isScanning() const { return scanning.load(); }

    static juce::File getDefaultVST3SearchPath() {
#if JUCE_WINDOWS
        return juce::File("C:/Program Files/Common Files/VST3");
#elif JUCE_MAC
        return juce::File("/Library/Audio/Plug-Ins/VST3");
#else
        return juce::File("/usr/lib/vst3");
#endif
    }

    static juce::File getDefaultVST2SearchPath() {
#if JUCE_WINDOWS
        return juce::File("C:/Program Files/Common Files/VST2");
#elif JUCE_MAC
        return juce::File("/Library/Audio/Plug-Ins/VST");
#else
        return juce::File("/usr/lib/vst");
#endif
    }

private:
    juce::Array<juce::PluginDescription> availablePlugins;
    juce::StringArray searchPaths;
    std::atomic<bool> scanning{false};
    juce::ListenerList<juce::ChangeListener> changeListeners;
};
