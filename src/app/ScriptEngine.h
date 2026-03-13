#pragma once

#include <juce_core/juce_core.h>
#include "../project/Project.h"
#include "../engine/Transport.h"
#include "DawLogger.h"

class ScriptEngine {
public:
    ScriptEngine(Project& project, Transport& transport);
    ~ScriptEngine();

    juce::var execute(const juce::String& script);
    juce::var executeFile(const juce::File& file);

    void registerFunction(const juce::String& name,
                         std::function<juce::var(juce::Array<juce::var>)> func);

    juce::StringArray getAvailableActions() const;
    bool executeAction(const juce::String& actionId);

    void setVariable(const juce::String& name, const juce::var& value);
    juce::var getVariable(const juce::String& name) const;

private:
    Project& project;
    Transport& transport;

    struct RegisteredFunction {
        juce::String name;
        std::function<juce::var(juce::Array<juce::var>)> func;
    };
    std::vector<RegisteredFunction> registeredFunctions;

    std::map<juce::String, juce::var> variables;

    void setupBindings();
    juce::var callRegisteredFunction(const juce::String& name, const juce::Array<juce::var>& args);

    juce::var luaProjectGetTrack(juce::Array<juce::var> args);
    juce::var luaTransportPlay(juce::Array<juce::var> args);
    juce::var luaTransportStop(juce::Array<juce::var> args);
    juce::var luaTransportSetPosition(juce::Array<juce::var> args);
    juce::var luaGetTransportPosition(juce::Array<juce::var> args);
    juce::var luaSetTempo(juce::Array<juce::var> args);
    juce::var luaGetTempo(juce::Array<juce::var> args);
    juce::var luaAddTrack(juce::Array<juce::var> args);
    juce::var luaDeleteTrack(juce::Array<juce::var> args);
    juce::var luaAddClip(juce::Array<juce::var> args);
    juce::var luaGetTrackVolume(juce::Array<juce::var> args);
    juce::var luaSetTrackVolume(juce::Array<juce::var> args);
    juce::var luaGetTrackPan(juce::Array<juce::var> args);
    juce::var luaSetTrackPan(juce::Array<juce::var> args);
    juce::var luaMuteTrack(juce::Array<juce::var> args);
    juce::var luaSoloTrack(juce::Array<juce::var> args);
    juce::var luaPrint(juce::Array<juce::var> args);
    juce::var luaSleep(juce::Array<juce::var> args);
    juce::var luaLoop(juce::Array<juce::var> args);
    juce::var luaIf(juce::Array<juce::var> args);
};

inline ScriptEngine::ScriptEngine(Project& proj, Transport& trans)
    : project(proj), transport(trans) {
    setupBindings();
}

inline ScriptEngine::~ScriptEngine() {
}

inline void ScriptEngine::setupBindings() {
    registerFunction("transport.play", [this](juce::Array<juce::var> args) {
        return luaTransportPlay(args);
    });

    registerFunction("transport.stop", [this](juce::Array<juce::var> args) {
        return luaTransportStop(args);
    });

    registerFunction("transport.setPosition", [this](juce::Array<juce::var> args) {
        return luaTransportSetPosition(args);
    });

    registerFunction("transport.getPosition", [this](juce::Array<juce::var> args) {
        return luaGetTransportPosition(args);
    });

    registerFunction("transport.setTempo", [this](juce::Array<juce::var> args) {
        return luaSetTempo(args);
    });

    registerFunction("transport.getTempo", [this](juce::Array<juce::var> args) {
        return luaGetTempo(args);
    });

    registerFunction("track.add", [this](juce::Array<juce::var> args) {
        return luaAddTrack(args);
    });

    registerFunction("track.delete", [this](juce::Array<juce::var> args) {
        return luaDeleteTrack(args);
    });

    registerFunction("track.getVolume", [this](juce::Array<juce::var> args) {
        return luaGetTrackVolume(args);
    });

    registerFunction("track.setVolume", [this](juce::Array<juce::var> args) {
        return luaSetTrackVolume(args);
    });

    registerFunction("track.getPan", [this](juce::Array<juce::var> args) {
        return luaGetTrackPan(args);
    });

    registerFunction("track.setPan", [this](juce::Array<juce::var> args) {
        return luaSetTrackPan(args);
    });

    registerFunction("track.mute", [this](juce::Array<juce::var> args) {
        return luaMuteTrack(args);
    });

    registerFunction("track.solo", [this](juce::Array<juce::var> args) {
        return luaSoloTrack(args);
    });

    registerFunction("print", [this](juce::Array<juce::var> args) {
        return luaPrint(args);
    });

    registerFunction("sleep", [this](juce::Array<juce::var> args) {
        return luaSleep(args);
    });
}

inline juce::var ScriptEngine::execute(const juce::String& script) {
    return executeAction(script);
}

inline juce::var ScriptEngine::executeFile(const juce::File& file) {
    if (!file.existsAsFile()) {
        return juce::var("Error: File not found: " + file.getFullPathName());
    }

    auto content = file.loadFileAsString();
    return execute(content);
}

inline void ScriptEngine::registerFunction(const juce::String& name,
                                          std::function<juce::var(juce::Array<juce::var>)> func) {
    RegisteredFunction rf;
    rf.name = name;
    rf.func = func;
    registeredFunctions.push_back(rf);
}

inline juce::var ScriptEngine::callRegisteredFunction(const juce::String& name,
                                                       const juce::Array<juce::var>& args) {
    for (const auto& rf : registeredFunctions) {
        if (rf.name == name) {
            return rf.func(args);
        }
    }
    return juce::var("Error: Function not found: " + name);
}

inline juce::StringArray ScriptEngine::getAvailableActions() const {
    juce::StringArray actions;

    actions.add("transport.play - Start playback");
    actions.add("transport.stop - Stop playback");
    actions.add("transport.setPosition(seconds) - Set playhead position");
    actions.add("transport.getPosition() - Get current position");
    actions.add("transport.setTempo(bpm) - Set tempo");
    actions.add("transport.getTempo() - Get current tempo");
    actions.add("track.add(name) - Add new track");
    actions.add("track.delete(trackId) - Delete track");
    actions.add("track.getVolume(trackId) - Get track volume");
    actions.add("track.setVolume(trackId, volumeDb) - Set track volume");
    actions.add("track.getPan(trackId) - Get track pan");
    actions.add("track.setPan(trackId, pan) - Set track pan (-1 to 1)");
    actions.add("track.mute(trackId, mute) - Mute/unmute track");
    actions.add("track.solo(trackId, solo) - Solo/unsolo track");
    actions.add("print(message) - Print to console");

    for (const auto& rf : registeredFunctions) {
        bool found = false;
        for (int i = 0; i < actions.size(); ++i) {
            if (actions[i].startsWith(rf.name)) {
                found = true;
                break;
            }
        }
        if (!found) {
            actions.add(rf.name);
        }
    }

    return actions;
}

inline bool ScriptEngine::executeAction(const juce::String& actionId) {
    auto trimmed = actionId.trimStart();

    if (trimmed.isEmpty()) {
        return false;
    }

    if (trimmed.startsWith("transport.play")) {
        transport.setPlaying(true);
        return true;
    }

    if (trimmed.startsWith("transport.stop")) {
        transport.setPlaying(false);
        return true;
    }

    if (trimmed.startsWith("transport.setPosition(")) {
        auto content = trimmed.fromFirstOccurrenceOf("(", false, false)
                           .upToLastOccurrenceOf(")", false, false);
        auto seconds = content.getDoubleValue();
        transport.setPosition(seconds);
        return true;
    }

    if (trimmed.startsWith("transport.getPosition()")) {
        return juce::var(transport.getPosition());
    }

    if (trimmed.startsWith("transport.setTempo(")) {
        auto content = trimmed.fromFirstOccurrenceOf("(", false, false)
                           .upToLastOccurrenceOf(")", false, false);
        auto bpm = content.getDoubleValue();
        transport.setTempo(bpm);
        return true;
    }

    if (trimmed.startsWith("transport.getTempo()")) {
        return juce::var(transport.getTempo());
    }

    if (trimmed.startsWith("track.add(")) {
        return luaAddTrack(juce::Array<juce::var>());
    }

    if (trimmed.startsWith("track.delete(")) {
        return luaDeleteTrack(juce::Array<juce::var>());
    }

    if (trimmed.startsWith("track.setVolume(")) {
        return luaSetTrackVolume(juce::Array<juce::var>());
    }

    if (trimmed.startsWith("track.getVolume(")) {
        return luaGetTrackVolume(juce::Array<juce::var>());
    }

    if (trimmed.startsWith("track.setPan(")) {
        return luaSetTrackPan(juce::Array<juce::var>());
    }

    if (trimmed.startsWith("track.getPan(")) {
        return luaGetTrackPan(juce::Array<juce::var>());
    }

    if (trimmed.startsWith("track.mute(")) {
        return luaMuteTrack(juce::Array<juce::var>());
    }

    if (trimmed.startsWith("track.solo(")) {
        return luaSoloTrack(juce::Array<juce::var>());
    }

    if (trimmed.startsWith("print(")) {
        return luaPrint(juce::Array<juce::var>());
    }

    for (const auto& rf : registeredFunctions) {
        if (trimmed.startsWith(rf.name + "(")) {
            auto content = trimmed.fromFirstOccurrenceOf("(", false, false)
                               .upToLastOccurrenceOf(")", false, false);
            
            juce::Array<juce::var> args;
            auto parts = juce::StringArray::fromTokens(content, ",", "");
            for (const auto& part : parts) {
                auto p = part.trim();
                if (p.isDouble()) {
                    args.add(p.getDoubleValue());
                } else if (p.isInt()) {
                    args.add(p.getIntValue());
                } else if (p == "true") {
                    args.add(true);
                } else if (p == "false") {
                    args.add(false);
                } else if (p.isNotEmpty()) {
                    args.add(p);
                }
            }
            
            rf.func(args);
            return true;
        }
    }

    return false;
}

inline void ScriptEngine::setVariable(const juce::String& name, const juce::var& value) {
    variables[name] = value;
}

inline juce::var ScriptEngine::getVariable(const juce::String& name) const {
    auto it = variables.find(name);
    if (it != variables.end()) {
        return it->second;
    }
    return juce::var();
}

inline juce::var ScriptEngine::luaProjectGetTrack(juce::Array<juce::var> args) {
    if (args.size() < 1) {
        return juce::var("Error: track.getVolume requires trackId");
    }
    return juce::var();
}

inline juce::var ScriptEngine::luaTransportPlay(juce::Array<juce::var> args) {
    transport.setPlaying(true);
    return juce::var(true);
}

inline juce::var ScriptEngine::luaTransportStop(juce::Array<juce::var> args) {
    transport.setPlaying(false);
    return juce::var(true);
}

inline juce::var ScriptEngine::luaTransportSetPosition(juce::Array<juce::var> args) {
    if (args.size() < 1) {
        return juce::var("Error: transport.setPosition requires seconds argument");
    }
    transport.setPosition(args[0]);
    return juce::var(true);
}

inline juce::var ScriptEngine::luaGetTransportPosition(juce::Array<juce::var> args) {
    return juce::var(transport.getPosition());
}

inline juce::var ScriptEngine::luaSetTempo(juce::Array<juce::var> args) {
    if (args.size() < 1) {
        return juce::var("Error: transport.setTempo requires bpm argument");
    }
    transport.setTempo(args[0]);
    return juce::var(true);
}

inline juce::var ScriptEngine::luaGetTempo(juce::Array<juce::var> args) {
    return juce::var(transport.getTempo());
}

inline juce::var ScriptEngine::luaAddTrack(juce::Array<juce::var> args) {
    juce::String name = "New Track";
    if (args.size() >= 1) {
        name = args[0].toString();
    }

    auto tracks = project.getTracks();
    juce::ValueTree track("Track");
    track.setProperty("id", juce::Uuid().toString(), nullptr);
    track.setProperty("name", name, nullptr);
    track.setProperty("type", "audio", nullptr);
    track.setProperty("volume", 0.0f, nullptr);
    track.setProperty("pan", 0.0f, nullptr);
    track.setProperty("mute", false, nullptr);
    track.setProperty("solo", false, nullptr);

    tracks.addChild(track, -1, nullptr);

    return juce::var(track.getProperty("id").toString());
}

inline juce::var ScriptEngine::luaDeleteTrack(juce::Array<juce::var> args) {
    if (args.size() < 1) {
        return juce::var("Error: track.delete requires trackId argument");
    }

    juce::String trackId = args[0].toString();
    auto tracks = project.getTracks();

    for (int i = 0; i < tracks.getNumChildren(); ++i) {
        auto track = tracks.getChild(i);
        if (track.getProperty("id").toString() == trackId) {
            tracks.removeChild(i, nullptr);
            return juce::var(true);
        }
    }

    return juce::var("Error: Track not found: " + trackId);
}

inline juce::var ScriptEngine::luaAddClip(juce::Array<juce::var> args) {
    return juce::var();
}

inline juce::var ScriptEngine::luaGetTrackVolume(juce::Array<juce::var> args) {
    if (args.size() < 1) {
        return juce::var("Error: track.getVolume requires trackId argument");
    }

    juce::String trackId = args[0].toString();
    auto tracks = project.getTracks();

    for (int i = 0; i < tracks.getNumChildren(); ++i) {
        auto track = tracks.getChild(i);
        if (track.getProperty("id").toString() == trackId) {
            return juce::var((double)track.getProperty("volume", 0.0f));
        }
    }

    return juce::var("Error: Track not found");
}

inline juce::var ScriptEngine::luaSetTrackVolume(juce::Array<juce::var> args) {
    if (args.size() < 2) {
        return juce::var("Error: track.setVolume requires trackId and volume arguments");
    }

    juce::String trackId = args[0].toString();
    float volume = (float)args[1];
    auto tracks = project.getTracks();

    for (int i = 0; i < tracks.getNumChildren(); ++i) {
        auto track = tracks.getChild(i);
        if (track.getProperty("id").toString() == trackId) {
            track.setProperty("volume", volume, nullptr);
            return juce::var(true);
        }
    }

    return juce::var("Error: Track not found");
}

inline juce::var ScriptEngine::luaGetTrackPan(juce::Array<juce::var> args) {
    if (args.size() < 1) {
        return juce::var("Error: track.getPan requires trackId argument");
    }

    juce::String trackId = args[0].toString();
    auto tracks = project.getTracks();

    for (int i = 0; i < tracks.getNumChildren(); ++i) {
        auto track = tracks.getChild(i);
        if (track.getProperty("id").toString() == trackId) {
            return juce::var((double)track.getProperty("pan", 0.0f));
        }
    }

    return juce::var("Error: Track not found");
}

inline juce::var ScriptEngine::luaSetTrackPan(juce::Array<juce::var> args) {
    if (args.size() < 2) {
        return juce::var("Error: track.setPan requires trackId and pan arguments");
    }

    juce::String trackId = args[0].toString();
    float pan = (float)args[1];
    pan = juce::jlimit(-1.0f, 1.0f, pan);

    auto tracks = project.getTracks();

    for (int i = 0; i < tracks.getNumChildren(); ++i) {
        auto track = tracks.getChild(i);
        if (track.getProperty("id").toString() == trackId) {
            track.setProperty("pan", pan, nullptr);
            return juce::var(true);
        }
    }

    return juce::var("Error: Track not found");
}

inline juce::var ScriptEngine::luaMuteTrack(juce::Array<juce::var> args) {
    if (args.size() < 2) {
        return juce::var("Error: track.mute requires trackId and mute arguments");
    }

    juce::String trackId = args[0].toString();
    bool mute = args[1];
    auto tracks = project.getTracks();

    for (int i = 0; i < tracks.getNumChildren(); ++i) {
        auto track = tracks.getChild(i);
        if (track.getProperty("id").toString() == trackId) {
            track.setProperty("mute", mute, nullptr);
            return juce::var(true);
        }
    }

    return juce::var("Error: Track not found");
}

inline juce::var ScriptEngine::luaSoloTrack(juce::Array<juce::var> args) {
    if (args.size() < 2) {
        return juce::var("Error: track.solo requires trackId and solo arguments");
    }

    juce::String trackId = args[0].toString();
    bool solo = args[1];
    auto tracks = project.getTracks();

    for (int i = 0; i < tracks.getNumChildren(); ++i) {
        auto track = tracks.getChild(i);
        if (track.getProperty("id").toString() == trackId) {
            track.setProperty("solo", solo, nullptr);
            return juce::var(true);
        }
    }

    return juce::var("Error: Track not found");
}

inline juce::var ScriptEngine::luaPrint(juce::Array<juce::var> args) {
    juce::String message;
    for (int i = 0; i < args.size(); ++i) {
        if (i > 0) message += " ";
        message += args[i].toString();
    }
    LOG_INFO("[Script] " + message);
    return juce::var(message);
}

inline juce::var ScriptEngine::luaSleep(juce::Array<juce::var> args) {
    if (args.size() < 1) {
        return juce::var("Error: sleep requires milliseconds argument");
    }
    int ms = args[0];
    juce::Thread::sleep(ms);
    return juce::var(true);
}

inline juce::var ScriptEngine::luaLoop(juce::Array<juce::var> args) {
    return juce::var();
}

inline juce::var ScriptEngine::luaIf(juce::Array<juce::var> args) {
    return juce::var();
}
