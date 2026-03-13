#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_core/juce_core.h>

namespace ProjectConstants {
    static constexpr int currentFormatVersion = 1;
    static constexpr const char* projectFileExtension = ".daw";
    static constexpr const char* projectMimeType = "application/x-dawai-project";
}

enum class TrackType {
    MidiNoSource,
    Vocal,
    VocalChoir,
    Instrument,
    InstrumentEnsemble,
    Audio,
    ChordGlobal,
    TempoGlobal,
    TimeSigGlobal
};

struct VocalSource {
    juce::String voiceModelId;
    juce::String voiceName;
    juce::String synthModelVersion;
    juce::Image thumbnail;
    juce::StringArray supportedLanguages;
    bool choirModeEnabled = false;
    
    struct ChoirMember {
        juce::String voiceModelId;
        float offsetMs;
        float spread;
        float gain;
    };
    std::vector<ChoirMember> choirMembers;
    
    struct BlendVoice {
        juce::String voiceModelId;
        float blendWeight;
    };
    std::vector<BlendVoice> blendVoices;
};

struct InstrumentSource {
    juce::String instrumentId;
    juce::String instrumentName;
    juce::String category;
    juce::Image thumbnail;
    bool ensemblesEnabled = false;
    
    struct EnsembleMember {
        juce::String instrumentId;
        float offsetMs;
        float gain;
    };
    std::vector<EnsembleMember> ensembleMembers;
};

class Track {
public:
    enum class Type {
        Audio,
        Midi,
        Bus,
        Master
    };

    static juce::ValueTree create(const juce::String& name, Type type);
    static Track createFromValueTree(const juce::ValueTree& vt);

    explicit Track(const juce::ValueTree& vt);
    Track();

    juce::ValueTree& getState() { return state; }
    const juce::ValueTree& getState() const { return state; }

    juce::String getName() const;
    void setName(const juce::String& name);

    Type getType() const;
    void setType(Type type);

    bool isMuted() const;
    void setMuted(bool muted);

    bool isSolo() const;
    void setSolo(bool solo);

    bool isArmed() const;
    void setArmed(bool armed);

    float getVolume() const;
    void setVolume(float volume);

    float getPan() const;
    void setPan(float pan);

    juce::Colour getColour() const;
    void setColour(const juce::Colour& colour);

    juce::String getIcon() const;
    void setIcon(const juce::String& icon);

    int getIndex() const;
    void setIndex(int index);

    juce::ValueTree getClips() const;
    juce::ValueTree addClip(const juce::String& clipId);
    void removeClip(const juce::String& clipId);
    
    // Helper methods for iterating clips with audio sources
    // These avoid the duplicate code pattern found in TimelineView and ProjectAudioGraph
    int getNumClipsWithSources() const;
    juce::ValueTree getClipWithSourceAtIndex(int index) const;
    int getClipIndexWithSource(const juce::ValueTree& clip) const;

    static juce::String typeToString(Type type);
    static Type stringToType(const juce::String& str);
    
    TrackType getTrackType() const;
    void setTrackType(TrackType type);
    
    bool hasSource() const;
    void clearSource();
    
    bool hasVocalSource() const;
    void setVocalSource(const VocalSource& source);
    VocalSource getVocalSource() const;
    
    bool hasInstrumentSource() const;
    void setInstrumentSource(const InstrumentSource& source);
    InstrumentSource getInstrumentSource() const;
    
    bool isFrozen() const;
    void setFrozen(bool frozen);
    juce::String getFreezeAudioPath() const;
    void setFreezeAudioPath(const juce::String& path);

private:
    juce::ValueTree state;

    static const juce::Identifier& getTypeIdentifier();
    static const juce::Identifier& getClipsIdentifier();
};

inline juce::ValueTree Track::create(const juce::String& name, Type type) {
    juce::ValueTree vt("Track");
    vt.setProperty("name", name, nullptr);
    vt.setProperty("type", typeToString(type), nullptr);
    vt.setProperty("muted", false, nullptr);
    vt.setProperty("solo", false, nullptr);
    vt.setProperty("armed", false, nullptr);
    vt.setProperty("volume", 1.0f, nullptr);
    vt.setProperty("pan", 0.0f, nullptr);
    vt.setProperty("index", 0, nullptr);

    juce::ValueTree clips("Clips");
    vt.addChild(clips, -1, nullptr);

    return vt;
}

inline Track Track::createFromValueTree(const juce::ValueTree& vt) {
    return Track(vt);
}

inline Track::Track() : state(create("Untitled", Type::Audio)) {}

inline Track::Track(const juce::ValueTree& vt) : state(vt) {}

inline const juce::Identifier& Track::getTypeIdentifier() {
    static const juce::Identifier id("Track");
    return id;
}

inline const juce::Identifier& Track::getClipsIdentifier() {
    static const juce::Identifier id("Clips");
    return id;
}

inline juce::String Track::getName() const {
    return state.getProperty("name", "Untitled");
}

inline void Track::setName(const juce::String& name) {
    state.setProperty("name", name, nullptr);
}

inline Track::Type Track::getType() const {
    return stringToType(state.getProperty("type", "Audio"));
}

inline void Track::setType(Type type) {
    state.setProperty("type", typeToString(type), nullptr);
}

inline bool Track::isMuted() const {
    return state.getProperty("muted", false);
}

inline void Track::setMuted(bool muted) {
    state.setProperty("muted", muted, nullptr);
}

inline bool Track::isSolo() const {
    return state.getProperty("solo", false);
}

inline void Track::setSolo(bool solo) {
    state.setProperty("solo", solo, nullptr);
}

inline bool Track::isArmed() const {
    return state.getProperty("armed", false);
}

inline void Track::setArmed(bool armed) {
    state.setProperty("armed", armed, nullptr);
}

inline float Track::getVolume() const {
    return state.getProperty("volume", 1.0f);
}

inline void Track::setVolume(float volume) {
    state.setProperty("volume", juce::jlimit(0.0f, 2.0f, volume), nullptr);
}

inline float Track::getPan() const {
    return state.getProperty("pan", 0.0f);
}

inline void Track::setPan(float pan) {
    state.setProperty("pan", juce::jlimit(-1.0f, 1.0f, pan), nullptr);
}

inline juce::Colour Track::getColour() const {
    juce::String colourStr = state.getProperty("colour", "FF3498DB").toString();
    return juce::Colour::fromString(colourStr);
}

inline void Track::setColour(const juce::Colour& colour) {
    state.setProperty("colour", colour.toString(), nullptr);
}

inline juce::String Track::getIcon() const {
    return state.getProperty("icon", "").toString();
}

inline void Track::setIcon(const juce::String& icon) {
    state.setProperty("icon", icon, nullptr);
}

inline int Track::getIndex() const {
    return state.getProperty("index", 0);
}

inline void Track::setIndex(int index) {
    state.setProperty("index", index, nullptr);
}

inline juce::ValueTree Track::getClips() const {
    return state.getChildWithName("Clips");
}

inline juce::ValueTree Track::addClip(const juce::String& clipId) {
    juce::ValueTree clips = getClips();
    juce::ValueTree clip("Clip");
    clip.setProperty("id", clipId, nullptr);
    clip.setProperty("start", 0.0, nullptr);
    clip.setProperty("duration", 0.0, nullptr);
    clip.setProperty("offset", 0.0, nullptr);
    clips.addChild(clip, -1, nullptr);
    return clip;
}

inline void Track::removeClip(const juce::String& clipId) {
    juce::ValueTree clips = getClips();
    for (int i = clips.getNumChildren() - 1; i >= 0; --i) {
        if (clips.getChild(i).getProperty("id") == clipId) {
            clips.removeChild(i, nullptr);
            break;
        }
    }
}

// =============================================================================
// Clip iteration helpers - avoids duplicate code patterns throughout the codebase
// =============================================================================

// Returns the number of clips that have an audio source file (non-empty)
inline int Track::getNumClipsWithSources() const {
    juce::ValueTree clips = getClips();
    int count = 0;
    for (int i = 0; i < clips.getNumChildren(); ++i) {
        auto clip = clips.getChild(i);
        auto source = clip.getProperty("source", "").toString();
        if (!source.isEmpty()) {
            ++count;
        }
    }
    return count;
}

// Returns the clip at the given index among clips that have sources
// Returns invalid ValueTree if index is out of bounds
inline juce::ValueTree Track::getClipWithSourceAtIndex(int index) const {
    juce::ValueTree clips = getClips();
    int clipIndexWithSource = 0;
    for (int i = 0; i < clips.getNumChildren(); ++i) {
        auto clip = clips.getChild(i);
        auto source = clip.getProperty("source", "").toString();
        if (!source.isEmpty()) {
            if (clipIndexWithSource == index) {
                return clip;
            }
            ++clipIndexWithSource;
        }
    }
    return juce::ValueTree();  // Invalid - not found
}

// Returns the index among clips-with-sources for a given clip
// Returns -1 if clip is not found or has no source
inline int Track::getClipIndexWithSource(const juce::ValueTree& clip) const {
    juce::ValueTree clips = getClips();
    int clipIndexWithSource = 0;
    for (int i = 0; i < clips.getNumChildren(); ++i) {
        auto currentClip = clips.getChild(i);
        auto source = currentClip.getProperty("source", "").toString();
        if (!source.isEmpty()) {
            if (currentClip == clip) {
                return clipIndexWithSource;
            }
            ++clipIndexWithSource;
        }
    }
    return -1;  // Not found or no source
}

inline juce::String Track::typeToString(Type type) {
    switch (type) {
        case Type::Audio: return "Audio";
        case Type::Midi: return "Midi";
        case Type::Bus: return "Bus";
        case Type::Master: return "Master";
    }
    return "Audio";
}

inline Track::Type Track::stringToType(const juce::String& str) {
    if (str == "Midi") return Type::Midi;
    if (str == "Bus") return Type::Bus;
    if (str == "Master") return Type::Master;
    return Type::Audio;
}
