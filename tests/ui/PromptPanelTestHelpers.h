#pragma once

// JUCE unit tests or plain C++ tests surface for UI logic helpers
#ifdef JUCE_UNIT_TESTS
#include <juce_core/juce_core.h>

enum class StemChoice { Full = 1, Drums = 2, Bass = 3, Vocals = 4, Other = 5 };
enum class ModelChoice { Turbo = 1, Basic = 2 };

struct UIState {
    juce::String prompt;
    double duration;
    StemChoice stem;
    ModelChoice model;
    juce::String trackId;
};

struct TestGenRequest {
    juce::String prompt;
    double duration;
    int bpm;
    juce::String stemClass;
    juce::String model;
    juce::String trackId;
    juce::String clipId;
};

static inline TestGenRequest mapUIStateToTestRequest(const UIState& s){
    TestGenRequest r{ s.prompt, s.duration, 120, juce::String(), juce::String(), s.trackId, juce::String() };
    switch (s.stem){
        case StemChoice::Drums: r.stemClass = "drums"; break;
        case StemChoice::Bass: r.stemClass = "bass"; break;
        case StemChoice::Vocals: r.stemClass = "vocals"; break;
        case StemChoice::Other: r.stemClass = "other"; break;
        default: r.stemClass = "full"; break;
    }
    r.model = (s.model == ModelChoice::Turbo) ? "acestep-v15-turbo" : "acestep-v15";
    r.trackId = s.trackId;
    return r;
}

// Simple prompt validation utility for unit tests
static inline bool isPromptValid(const juce::String& prompt){
    return prompt.isNotEmpty();
}

#else
// Minimal placeholder types to allow compilation without JUCE
struct UIState { };
struct TestGenRequest { };
static inline TestGenRequest mapUIStateToTestRequest(const UIState&){ return TestGenRequest{}; }
#endif
