#pragma once

#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <functional>

struct PitchExtractionResult {
    struct NoteEvent {
        double startSec;
        double endSec;
        int midiPitch;
        float confidence;
    };
    std::vector<NoteEvent> notes;
};

struct TranscriptionResult {
    struct WordTimestamp {
        juce::String word;
        double startSec;
        double endSec;
    };
    std::vector<WordTimestamp> words;
    juce::String language;
};

struct MidiClipData {
    struct Note {
        int id;
        int pitch;
        double startBeat;
        double durationBeats;
        juce::String lyric;
        juce::String language;
    };
    std::vector<Note> notes;
};

class BasicPitchRunner {
public:
    BasicPitchRunner();
    
    void run(const juce::String& audioPath,
             std::function<void(PitchExtractionResult)> onComplete,
             std::function<void(const juce::String&)> onError);
    
    void cancel();
    
private:
    std::atomic<bool> isCancelled{false};
    
    PitchExtractionResult parseMidiOutput(const juce::String& midiPath);
};

enum class WhisperModelSize {
    Tiny,
    Base,
    Small
};

class WhisperRunner {
public:
    WhisperRunner();
    ~WhisperRunner();
    
    bool init(WhisperModelSize size);
    void shutdown();
    
    bool isInitialized() const { return context != nullptr; }
    
    TranscriptionResult transcribe(const juce::String& audioPath,
                                 const juce::String& languageCode);
    
    void cancel();
    
private:
    void* context;
    WhisperModelSize currentSize;
    std::atomic<bool> isCancelled{false};
    
    TranscriptionResult parseWhisperOutput();
    
    std::vector<float> loadAudioAs16kMono(const juce::String& audioPath);
};

class VocalToMIDIConverter {
public:
    static MidiClipData convert(const PitchExtractionResult& pitchResult,
                              const TranscriptionResult& transcription,
                              double bpm);
    
    static MidiClipData convertPitchOnly(const PitchExtractionResult& pitchResult,
                                        double bpm);
    
private:
    static MidiClipData::Note createNoteFromPitch(const PitchExtractionResult::NoteEvent& event,
                                                  double bpm);
    
    static void alignLyricsToNotes(MidiClipData& clip,
                                   const TranscriptionResult& transcription,
                                   double bpm);
    
    static double secondsToBeats(double seconds, double bpm) {
        return seconds * bpm / 60.0;
    }
};

class VocalToMIDIDialog : public juce::Component {
public:
    VocalToMIDIDialog();
    
    void setAudioPath(const juce::String& path);
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    
    std::function<void(const MidiClipData&)> onConvert;
    std::function<void()> onCancel;

private:
    void startConversion();
    
    juce::String audioPath;
    bool isConverting = false;
    
    juce::Label titleLabel;
    juce::ComboBox languageSelector;
    juce::ToggleButton useOriginalPitchToggle;
    juce::TextButton convertButton;
    juce::TextButton cancelButton;
    juce::ProgressBar progressBar;
    juce::Label statusLabel;
};
