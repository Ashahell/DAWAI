#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_core/juce_core.h>

class Clip {
public:
    enum class Type {
        Audio,
        Midi,
        Automation
    };

    static juce::ValueTree create(const juce::String& name, Type type);
    static Clip createFromValueTree(const juce::ValueTree& vt);

    explicit Clip(const juce::ValueTree& vt);
    Clip();

    juce::ValueTree& getState() { return state; }
    const juce::ValueTree& getState() const { return state; }

    juce::String getId() const;
    void setId(const juce::String& id);

    juce::String getName() const;
    void setName(const juce::String& name);

    Type getType() const;
    void setType(Type type);

    double getStart() const;
    void setStart(double start);

    double getDuration() const;
    void setDuration(double duration);

    double getOffset() const;
    void setOffset(double offset);

    double getEnd() const;

    bool isMuted() const;
    void setMuted(bool muted);

    bool isLooped() const;
    void setLooped(bool looped);

    int getColor() const;
    void setColor(int color);

    juce::String getFileReference() const;
    void setFileReference(const juce::String& file);

    float getGainDb() const;
    void setGainDb(float gainDb);

    static juce::String typeToString(Type type);
    static Type stringToType(const juce::String& str);

private:
    juce::ValueTree state;
};

inline juce::ValueTree Clip::create(const juce::String& name, Type type) {
    juce::ValueTree vt("Clip");
    vt.setProperty("id", juce::Uuid().toString(), nullptr);
    vt.setProperty("name", name, nullptr);
    vt.setProperty("type", typeToString(type), nullptr);
    vt.setProperty("start", 0.0, nullptr);
    vt.setProperty("duration", 0.0, nullptr);
    vt.setProperty("offset", 0.0, nullptr);
    vt.setProperty("muted", false, nullptr);
    vt.setProperty("looped", false, nullptr);
    vt.setProperty("color", static_cast<int>(0xFF0000FF), nullptr);
    vt.setProperty("fileRef", "", nullptr);
    return vt;
}

inline Clip Clip::createFromValueTree(const juce::ValueTree& vt) {
    return Clip(vt);
}

inline Clip::Clip() : state(create("Untitled", Type::Audio)) {}

inline Clip::Clip(const juce::ValueTree& vt) : state(vt) {}

inline juce::String Clip::getId() const {
    return state.getProperty("id", "");
}

inline void Clip::setId(const juce::String& id) {
    state.setProperty("id", id, nullptr);
}

inline juce::String Clip::getName() const {
    return state.getProperty("name", "Untitled");
}

inline void Clip::setName(const juce::String& name) {
    state.setProperty("name", name, nullptr);
}

inline Clip::Type Clip::getType() const {
    return stringToType(state.getProperty("type", "Audio"));
}

inline void Clip::setType(Type type) {
    state.setProperty("type", typeToString(type), nullptr);
}

inline double Clip::getStart() const {
    return state.getProperty("start", 0.0);
}

inline void Clip::setStart(double start) {
    state.setProperty("start", juce::jmax(0.0, start), nullptr);
}

inline double Clip::getDuration() const {
    return state.getProperty("duration", 0.0);
}

inline void Clip::setDuration(double duration) {
    state.setProperty("duration", juce::jmax(0.0, duration), nullptr);
}

inline double Clip::getOffset() const {
    return state.getProperty("offset", 0.0);
}

inline void Clip::setOffset(double offset) {
    state.setProperty("offset", juce::jmax(0.0, offset), nullptr);
}

inline double Clip::getEnd() const {
    return getStart() + getDuration();
}

inline bool Clip::isMuted() const {
    return state.getProperty("muted", false);
}

inline void Clip::setMuted(bool muted) {
    state.setProperty("muted", muted, nullptr);
}

inline bool Clip::isLooped() const {
    return state.getProperty("looped", false);
}

inline void Clip::setLooped(bool looped) {
    state.setProperty("looped", looped, nullptr);
}

inline int Clip::getColor() const {
    return state.getProperty("color", static_cast<int>(0xFF0000FF));
}

inline void Clip::setColor(int color) {
    state.setProperty("color", color, nullptr);
}

inline juce::String Clip::getFileReference() const {
    return state.getProperty("fileRef", "");
}

inline void Clip::setFileReference(const juce::String& file) {
    state.setProperty("fileRef", file, nullptr);
}

inline float Clip::getGainDb() const {
    return state.getProperty("gainDb", 0.0f);
}

inline void Clip::setGainDb(float gainDb) {
    state.setProperty("gainDb", gainDb, nullptr);
}

inline juce::String Clip::typeToString(Type type) {
    switch (type) {
        case Type::Audio: return "Audio";
        case Type::Midi: return "Midi";
        case Type::Automation: return "Automation";
    }
    return "Audio";
}

inline Clip::Type Clip::stringToType(const juce::String& str) {
    if (str == "Midi") return Type::Midi;
    if (str == "Automation") return Type::Automation;
    return Type::Audio;
}
