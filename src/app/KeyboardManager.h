#pragma once

#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

class KeyboardManager
{
public:
    KeyboardManager();
    ~KeyboardManager() = default;

    struct KeyBinding {
        int keyCode;
        int modifiers;
        juce::String commandId;
        juce::String description;
        bool enabled;
    };

    void addBinding(const KeyBinding& binding);
    void removeBinding(const juce::String& commandId);
    void clearAllBindings();

    KeyBinding* getBindingForKey(int keyCode, int modifiers);
    juce::Array<KeyBinding> getBindingsForCommand(const juce::String& commandId) const;

    bool processKeyPress(int keyCode, int modifiers);

    std::function<void(const juce::String& commandId)> onCommandExecuted;

    void loadDefaultBindings();
    void saveBindings(const juce::File& file);
    bool loadBindings(const juce::File& file);

    static KeyboardManager& getInstance();

private:
    std::map<juce::String, KeyBinding> bindings;
    std::map<std::pair<int, int>, juce::String> keyMap;

    void rebuildKeyMap();
};

inline KeyboardManager::KeyboardManager()
{
    loadDefaultBindings();
}

inline void KeyboardManager::addBinding(const KeyBinding& binding)
{
    bindings[binding.commandId] = binding;
    rebuildKeyMap();
}

inline void KeyboardManager::removeBinding(const juce::String& commandId)
{
    bindings.erase(commandId);
    rebuildKeyMap();
}

inline void KeyboardManager::clearAllBindings()
{
    bindings.clear();
    rebuildKeyMap();
}

inline KeyboardManager::KeyBinding* KeyboardManager::getBindingForKey(int keyCode, int modifiers)
{
    auto it = keyMap.find({keyCode, modifiers});
    if (it != keyMap.end()) {
        auto bindingIt = bindings.find(it->second);
        if (bindingIt != bindings.end() && bindingIt->second.enabled) {
            return &bindingIt->second;
        }
    }
    return nullptr;
}

inline juce::Array<KeyboardManager::KeyBinding> KeyboardManager::getBindingsForCommand(const juce::String& commandId) const
{
    juce::Array<KeyBinding> result;
    auto it = bindings.find(commandId);
    if (it != bindings.end()) {
        result.add(it->second);
    }
    return result;
}

inline bool KeyboardManager::processKeyPress(int keyCode, int modifiers)
{
    auto* binding = getBindingForKey(keyCode, modifiers);
    if (binding != nullptr && onCommandExecuted) {
        onCommandExecuted(binding->commandId);
        return true;
    }
    return false;
}

inline void KeyboardManager::loadDefaultBindings()
{
    addBinding({'z', juce::ModifierKeys::commandModifier, "undo", "Undo", true});
    addBinding({'z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, "redo", "Redo", true});
    addBinding({'a', juce::ModifierKeys::commandModifier, "selectAll", "Select All", true});
    addBinding({'c', juce::ModifierKeys::commandModifier, "copy", "Copy", true});
    addBinding({'v', juce::ModifierKeys::commandModifier, "paste", "Paste", true});
    addBinding({'x', juce::ModifierKeys::commandModifier, "cut", "Cut", true});
    addBinding({'s', juce::ModifierKeys::commandModifier, "save", "Save", true});
    addBinding({'o', juce::ModifierKeys::commandModifier, "open", "Open", true});
    addBinding({'n', juce::ModifierKeys::commandModifier, "new", "New Project", true});
    addBinding({juce::KeyPress::spaceKey, 0, "playPause", "Play/Pause", true});
    addBinding({juce::KeyPress::returnKey, 0, "goToStart", "Go to Start", true});
    addBinding({juce::KeyPress::escapeKey, 0, "deselect", "Deselect All", true});
    addBinding({juce::KeyPress::deleteKey, 0, "delete", "Delete", true});
    addBinding({juce::KeyPress::backspaceKey, 0, "delete", "Delete", true});
    addBinding({'l', 0, "loop", "Toggle Loop", true});
    addBinding({'r', 0, "record", "Toggle Record", true});
    addBinding({juce::KeyPress::homeKey, 0, "goToStart", "Go to Start", true});
    addBinding({juce::KeyPress::endKey, 0, "goToEnd", "Go to End", true});
    addBinding({'1', juce::ModifierKeys::commandModifier, "zoomIn", "Zoom In", true});
    addBinding({'0', juce::ModifierKeys::commandModifier, "zoomOut", "Zoom Out", true});
    addBinding({'f', juce::ModifierKeys::commandModifier, "zoomFit", "Zoom to Fit", true});
}

inline void KeyboardManager::saveBindings(const juce::File& file)
{
    juce::StringArray lines;
    for (const auto& pair : bindings) {
        const auto& b = pair.second;
        lines.add(juce::String(b.keyCode) + "|" + 
                  juce::String(b.modifiers) + "|" + 
                  b.commandId + "|" + 
                  b.description + "|" + 
                  (b.enabled ? "1" : "0"));
    }
    file.deleteFile();
    lines.joinIntoString("\n").writeToFile(file);
}

inline bool KeyboardManager::loadBindings(const juce::File& file)
{
    if (!file.exists()) return false;

    juce::StringArray lines;
    file.readLines(lines);

    clearAllBindings();

    for (const auto& line : lines) {
        if (line.isNotEmpty()) {
            auto parts = juce::StringArray::fromTokens(line, "|", "");
            if (parts.size() >= 5) {
                KeyBinding b;
                b.keyCode = parts[0].getIntValue();
                b.modifiers = parts[1].getIntValue();
                b.commandId = parts[2];
                b.description = parts[3];
                b.enabled = parts[4] == "1";
                addBinding(b);
            }
        }
    }

    return true;
}

inline void KeyboardManager::rebuildKeyMap()
{
    keyMap.clear();
    for (const auto& pair : bindings) {
        keyMap[{pair.second.keyCode, pair.second.modifiers}] = pair.first;
    }
}

inline KeyboardManager& KeyboardManager::getInstance()
{
    static KeyboardManager instance;
    return instance;
}
