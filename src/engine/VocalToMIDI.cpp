#include "VocalToMIDI.h"
#include "../app/DawLogger.h"
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <thread>
#include <fstream>

BasicPitchRunner::BasicPitchRunner() = default;

void BasicPitchRunner::run(const juce::String& audioPath,
                           std::function<void(PitchExtractionResult)> onComplete,
                           std::function<void(const juce::String&)> onError) {
    LOG_INFO("Running Basic Pitch on: " + audioPath);
    
    std::thread([this, audioPath, onComplete, onError]() {
        juce::String tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
            .getFullPathName() + "/basic_pitch_" + juce::Uuid().toString();
        
        juce::File tempDirFile(tempDir);
        if (!tempDirFile.exists()) {
            tempDirFile.createDirectory();
        }
        
        juce::String outputMidi = tempDir + "/output.mid";
        
        juce::StringArray args;
        args.add("python");
        args.add("-m");
        args.add("basic_pitch");
        args.add("--save-midi");
        args.add("--output-directory");
        args.add(tempDir);
        args.add(audioPath);
        
        LOG_DEBUG("Basic Pitch command: " + args.joinIntoString(" "));
        
        juce::ChildProcess process;
        bool started = process.start(args);
        
        if (!started) {
            LOG_ERROR("Failed to start Basic Pitch process");
            if (onError) {
                onError("Failed to start Basic Pitch. Please ensure Python and basic-pitch are installed:\npip install basic-pitch");
            }
            return;
        }
        
        while (process.isRunning()) {
            if (isCancelled.load()) {
                process.kill();
                LOG_INFO("Basic Pitch cancelled");
                return;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        
        int exitCode = process.getExitCode();
        juce::String output = process.readAllProcessOutput();
        
        LOG_DEBUG("Basic Pitch output: " + output);
        
        if (exitCode == 0) {
            auto result = parseMidiOutput(outputMidi);
            LOG_INFO("Basic Pitch complete! Got " + juce::String(result.notes.size()) + " notes");
            if (onComplete) {
                onComplete(result);
            }
        } else {
            LOG_ERROR("Basic Pitch failed with exit code: " + juce::String(exitCode));
            if (onError) {
                onError("Basic Pitch failed with exit code: " + juce::String(exitCode) + "\n\nOutput: " + output);
            }
        }
        
        tempDirFile.deleteRecursively();
    }).detach();
}

void BasicPitchRunner::cancel() {
    isCancelled = true;
}

PitchExtractionResult BasicPitchRunner::parseMidiOutput(const juce::String& midiPath) {
    PitchExtractionResult result;
    
    juce::File midiFile(midiPath);
    if (!midiFile.existsAsFile()) {
        LOG_WARN("MIDI file not found: " + midiPath);
        return result;
    }
    
    std::unique_ptr<juce::FileInputStream> stream(midiFile.createInputStream());
    if (stream == nullptr) {
        LOG_WARN("Could not open MIDI file: " + midiPath);
        return result;
    }
    
    juce::MidiFile midiFileObj;
    if (!midiFileObj.readFrom(*stream, true)) {
        LOG_WARN("Could not parse MIDI file: " + midiPath);
        return result;
    }
    
    double timeScale = 0.0;
    if (midiFileObj.getTimeFormat() > 0) {
        timeScale = 60000.0 / midiFileObj.getTimeFormat();
    }
    
    for (int trackIdx = 0; trackIdx < midiFileObj.getNumTracks(); ++trackIdx) {
        const juce::MidiMessageSequence* track = midiFileObj.getTrack(trackIdx);
        if (track == nullptr) continue;
        
        double currentTime = 0.0;
        for (int i = 0; i < track->getNumEvents(); ++i) {
            const juce::MidiMessage& msg = track->getEventPointer(i)->message;
            currentTime = msg.getTimeStamp();
            
            if (msg.isNoteOn()) {
                PitchExtractionResult::NoteEvent note;
                note.startSec = currentTime * timeScale / 1000.0;
                note.midiPitch = msg.getNoteNumber();
                note.confidence = 1.0f;
                
                note.endSec = note.startSec + 0.5;
                
                result.notes.push_back(note);
            }
        }
    }
    
    std::sort(result.notes.begin(), result.notes.end(),
        [](const PitchExtractionResult::NoteEvent& a, const PitchExtractionResult::NoteEvent& b) {
            return a.startSec < b.startSec;
        });
    
    return result;
}

WhisperRunner::WhisperRunner() : context(nullptr), currentSize(WhisperModelSize::Tiny) {}

WhisperRunner::~WhisperRunner() {
    shutdown();
}

bool WhisperRunner::init(WhisperModelSize size) {
    LOG_INFO("WhisperRunner init - requires whisper.cpp for full implementation");
    currentSize = size;
    return false;
}

void WhisperRunner::shutdown() {
    context = nullptr;
}

TranscriptionResult WhisperRunner::transcribe(const juce::String& audioPath,
                                               const juce::String& languageCode) {
    LOG_INFO("Running Whisper transcription on: " + audioPath);
    
    TranscriptionResult result;
    result.language = languageCode;
    
    std::thread([this, audioPath, languageCode, result]() mutable {
        juce::String tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
            .getFullPathName() + "/whisper_" + juce::Uuid().toString();
        
        juce::File tempDirFile(tempDir);
        if (!tempDirFile.exists()) {
            tempDirFile.createDirectory();
        }
        
        juce::StringArray args;
        args.add("python");
        args.add("-c");
        
        juce::String pythonScript = R"(
import sys
import json
import whisper

model = whisper.load_model("tiny")
result = model.transcribe(sys.argv[1], language=sys.argv[2] if len(sys.argv) > 2 else "en")

words = []
for segment in result["segments"]:
    for word in segment.get("words", []):
        words.append({
            "word": word.get("word", "").strip(),
            "start": word.get("start", 0.0),
            "end": word.get("end", 0.0)
        })

print(json.dumps(words))
)";
        args.add(pythonScript);
        args.add(audioPath);
        args.add(languageCode);
        
        LOG_DEBUG("Whisper command: python -c \"...\" " + audioPath + " " + languageCode);
        
        juce::ChildProcess process;
        bool started = process.start(args);
        
        if (!started) {
            LOG_ERROR("Failed to start Whisper process");
            return;
        }
        
        while (process.isRunning()) {
            if (isCancelled.load()) {
                process.kill();
                LOG_INFO("Whisper transcription cancelled");
                return;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        
        int exitCode = process.getExitCode();
        juce::String output = process.readAllProcessOutput();
        
        if (exitCode == 0 && output.isNotEmpty()) {
            LOG_DEBUG("Whisper output: " + output);
        } else {
            LOG_ERROR("Whisper failed with exit code: " + juce::String(exitCode));
        }
        
        tempDirFile.deleteRecursively();
    }).detach();
    
    return result;
}

void WhisperRunner::cancel() {
    isCancelled = true;
}

TranscriptionResult WhisperRunner::parseWhisperOutput() {
    return TranscriptionResult();
}

std::vector<float> WhisperRunner::loadAudioAs16kMono(const juce::String& audioPath) {
    return std::vector<float>();
}

static double secondsToBeatsFunc(double sec, double bpm) {
    return sec * bpm / 60.0;
}

MidiClipData VocalToMIDIConverter::convert(const PitchExtractionResult& pitchResult,
                                           const TranscriptionResult& transcription,
                                           double bpm) {
    MidiClipData clip;
    
    for (const auto& note : pitchResult.notes) {
        MidiClipData::Note n;
        n.id = juce::Uuid().toString().hashCode();
        n.pitch = note.midiPitch;
        n.startBeat = secondsToBeatsFunc(note.startSec, bpm);
        n.durationBeats = secondsToBeatsFunc(note.endSec, bpm) - n.startBeat;
        clip.notes.push_back(n);
    }
    
    for (const auto& word : transcription.words) {
        double wordBeat = secondsToBeatsFunc(word.startSec, bpm);
        MidiClipData::Note* nearest = nullptr;
        double minDist = 999999.0;
        
        for (auto& note : clip.notes) {
            double dist = std::abs(note.startBeat - wordBeat);
            if (dist < minDist) {
                minDist = dist;
                nearest = &note;
            }
        }
        
        if (nearest && nearest->lyric.isEmpty()) {
            nearest->lyric = word.word;
        }
    }
    
    for (size_t i = 1; i < clip.notes.size(); ++i) {
        if (clip.notes[i].lyric.isEmpty()) {
            clip.notes[i].lyric = "-";
        }
    }
    
    return clip;
}

MidiClipData VocalToMIDIConverter::convertPitchOnly(const PitchExtractionResult& pitchResult,
                                                     double bpm) {
    MidiClipData clip;
    
    for (const auto& note : pitchResult.notes) {
        MidiClipData::Note n;
        n.id = juce::Uuid().toString().hashCode();
        n.pitch = note.midiPitch;
        n.startBeat = secondsToBeatsFunc(note.startSec, bpm);
        n.durationBeats = secondsToBeatsFunc(note.endSec, bpm) - n.startBeat;
        n.lyric = "-";
        clip.notes.push_back(n);
    }
    
    return clip;
}

MidiClipData::Note VocalToMIDIConverter::createNoteFromPitch(const PitchExtractionResult::NoteEvent& event,
                                                             double bpm) {
    MidiClipData::Note note;
    note.id = juce::Uuid().toString().hashCode();
    note.pitch = event.midiPitch;
    note.startBeat = secondsToBeatsFunc(event.startSec, bpm);
    note.durationBeats = secondsToBeatsFunc(event.endSec, bpm) - note.startBeat;
    return note;
}

void VocalToMIDIConverter::alignLyricsToNotes(MidiClipData& clip,
                                             const TranscriptionResult& transcription,
                                             double bpm) {
    for (const auto& word : transcription.words) {
        double wordBeat = secondsToBeatsFunc(word.startSec, bpm);
        
        MidiClipData::Note* nearest = nullptr;
        double minDist = 999999.0;
        
        for (auto& note : clip.notes) {
            double dist = std::abs(note.startBeat - wordBeat);
            if (dist < minDist) {
                minDist = dist;
                nearest = &note;
            }
        }
        
        if (nearest && nearest->lyric.isEmpty()) {
            nearest->lyric = word.word;
        }
    }
}
