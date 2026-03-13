#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <functional>
#include "../project/Project.h"
#include "../engine/Transport.h"
#include "../engine/StemSplitter.h"
#include "../engine/VocalToMIDI.h"
#include "../app/DawLogger.h"
#include "WaveformDisplay.h"

class AudioClipEditor : public juce::Component {
public:
    AudioClipEditor(Project& proj, Transport& trans)
        : project(proj), transport(trans), stemSplitter(std::make_unique<StemSplitter>())
    {
        addAndMakeVisible(toolbar);
        addAndMakeVisible(waveformDisplay);
        addAndMakeVisible(gainSlider);
        addAndMakeVisible(gainLabel);

        gainButton.setButtonText("Gain");
        gainButton.setTooltip("Adjust clip gain");
        gainButton.setClickingTogglesState(true);
        gainButton.onClick = [this]() { 
            bool showGain = gainButton.getToggleState();
            gainSlider.setVisible(showGain);
            gainLabel.setVisible(showGain);
            resized();
        };

        stemSplitButton.setButtonText("Stem Split");
        stemSplitButton.setTooltip("Split audio into stems (vocals, drums, bass, other)");
        stemSplitButton.onClick = [this]() { showStemSplitDialog(); };

        tempoAnalyzeButton.setButtonText("Tempo");
        tempoAnalyzeButton.setTooltip("Analyze tempo from audio");
        tempoAnalyzeButton.onClick = [this]() { analyzeTempo(); };

        vocalToMidiButton.setButtonText("Vocal MIDI");
        vocalToMidiButton.setTooltip("Convert vocal audio to MIDI notes");
        vocalToMidiButton.onClick = [this]() { convertVocalToMidi(); };

        gainSlider.setRange(-24.0, 24.0, 0.1);
        gainSlider.setValue(0.0);
        gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        gainSlider.setVisible(false);
        gainSlider.onValueChange = [this]() { updateClipGain(); };

        gainLabel.setText("0.0 dB", juce::dontSendNotification);
        gainLabel.setFont(10.0f);
        gainLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        gainLabel.setVisible(false);

        waveformDisplay.setWaveformColor(juce::Colours::lightgreen);
        waveformDisplay.setBackgroundColor(juce::Colour(0xFF1E1E1E));
        waveformDisplay.setGridVisible(true);
    }

    void setClip(Clip* clip) {
        currentClip = clip;
        if (clip && clip->getType() == Clip::Type::Audio) {
            gainSlider.setValue(clip->getGainDb());
            waveformDisplay.setVisible(true);
        } else {
            waveformDisplay.setVisible(false);
        }
        resized();
    }

    void resized() override {
        auto area = getLocalBounds();

        int toolbarHeight = 36;
        auto toolbarArea = area.removeFromTop(toolbarHeight);

        int buttonWidth = 85;
        int buttonHeight = 24;
        int buttonY = toolbarArea.getY() + 6;
        int buttonSpacing = 8;
        int x = toolbarArea.getX() + 10;

        gainButton.setBounds(x, buttonY, 60, buttonHeight);
        x += 60 + buttonSpacing;

        gainSlider.setBounds(x, buttonY + 2, 80, buttonHeight - 4);
        gainLabel.setBounds(x, buttonY + 18, 80, 14);
        x += 80 + buttonSpacing;

        stemSplitButton.setBounds(x, buttonY, buttonWidth, buttonHeight);
        x += buttonWidth + buttonSpacing;

        tempoAnalyzeButton.setBounds(x, buttonY, 60, buttonHeight);
        x += 60 + buttonSpacing;

        vocalToMidiButton.setBounds(x, buttonY, buttonWidth, buttonHeight);

        toolbar.setBounds(toolbarArea);
        waveformDisplay.setBounds(area);
    }

private:
    Project& project;
    Transport& transport;
    Clip* currentClip = nullptr;
    std::unique_ptr<StemSplitter> stemSplitter;
    std::unique_ptr<VocalToMIDIDialog> vocalToMidiDialog;

    juce::GroupComponent toolbar{ "toolbar", "" };
    juce::ToggleButton gainButton{ "Gain" };
    juce::TextButton stemSplitButton{ "Stem Split" };
    juce::TextButton tempoAnalyzeButton{ "Tempo" };
    juce::TextButton vocalToMidiButton{ "Vocal MIDI" };
    juce::Slider gainSlider;
    juce::Label gainLabel;

    WaveformDisplay waveformDisplay;

    void updateClipGain() {
        if (currentClip != nullptr) {
            currentClip->setGainDb((float)gainSlider.getValue());
            float db = (float)gainSlider.getValue();
            gainLabel.setText(juce::String::formatted("%.1f dB", db), juce::dontSendNotification);
        }
    }

    void showStemSplitDialog() {
        if (currentClip == nullptr) return;

        bool proceed = juce::NativeMessageBox::showOkCancelBox(
            juce::MessageBoxIconType::QuestionIcon,
            "Stem Splitter",
            "This will split the audio into stems (vocals, drums, bass, other).\n\nModel: 4 stems\n\nProceed?");
        if (proceed) {
            performStemSplit(0);
        }
    }

    void performStemSplit(int model) {
        if (currentClip == nullptr) return;

        juce::String audioPath = currentClip->getFileReference();
        if (audioPath.isEmpty()) {
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::WarningIcon,
                "Stem Splitter",
                "No audio file associated with this clip.");
            return;
        }

        LOG_INFO("Starting stem split for clip: " + currentClip->getName() +
            " using model: " + (model == 0 ? "4-stem" : "6-stem"));

        auto jobId = juce::Uuid().toString();
        auto sourceClipId = currentClip->getId();
        auto inputAudioPath = audioPath;
        auto selectedModel = (model == 0) ? StemModel::HTDEMUCS_4 : StemModel::HTDEMUCS_6;

        std::function<void(const std::vector<StemResult>&)> onComplete = [this](const std::vector<StemResult>& results) {
            LOG_INFO("Stem split complete! Got " + juce::String(results.size()) + " stems");
            
            juce::String message = "Stem splitting complete!\n\nStems created:";
            for (const auto& stem : results) {
                message += "\n- " + stem.stemName + ": " + stem.audioFilePath;
            }
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::InfoIcon,
                "Stem Splitter",
                message);
        };

        std::function<void(float)> onProgress = [](float progress) {
            LOG_DEBUG("Stem split progress: " + juce::String(progress * 100.0f) + "%");
        };

        std::function<void(const juce::String&)> onError = [this](const juce::String& error) {
            LOG_ERROR("Stem split error: " + error);
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::WarningIcon,
                "Stem Splitter Error",
                error);
        };

        if (!stemSplitter->isModelAvailable(selectedModel)) {
            LOG_INFO("Model not available, downloading...");
            stemSplitter->downloadModel(selectedModel,
                [this, jobId, sourceClipId, inputAudioPath, selectedModel, onComplete, onProgress, onError]() {
                    LOG_INFO("Model downloaded, submitting job");
                    StemSplitJob job;
                    job.jobId = jobId;
                    job.sourceClipId = sourceClipId;
                    job.inputAudioPath = inputAudioPath;
                    job.model = selectedModel;
                    job.useGpu = false;
                    job.onComplete = onComplete;
                    job.onProgress = onProgress;
                    job.onError = onError;
                    stemSplitter->submitJob(job);
                },
                [](float progress) {
                    LOG_DEBUG("Model download progress: " + juce::String(progress * 100.0f) + "%");
                });
        } else {
            StemSplitJob job;
            job.jobId = jobId;
            job.sourceClipId = sourceClipId;
            job.inputAudioPath = inputAudioPath;
            job.model = selectedModel;
            job.useGpu = false;
            job.onComplete = onComplete;
            job.onProgress = onProgress;
            job.onError = onError;
            stemSplitter->submitJob(job);
        }
    }

    void analyzeTempo() {
        if (currentClip == nullptr) return;

        juce::String audioPath = currentClip->getFileReference();
        if (audioPath.isEmpty()) {
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::WarningIcon,
                "Tempo Analyzer",
                "No audio file associated with this clip.");
            return;
        }

        LOG_INFO("Starting tempo analysis for clip: " + currentClip->getName());

        juce::File audioFile(audioPath);
        if (!audioFile.existsAsFile()) {
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::WarningIcon,
                "Tempo Analyzer",
                "Audio file not found: " + audioPath);
            return;
        }

        juce::String outputDir = audioFile.getParentDirectory().getFullPathName();
        juce::StringArray args;
        args.add("python");
        args.add("-c");
        
        juce::String pythonScript = R"(
import sys
import librosa
import json

audio_path = sys.argv[1]
y, sr = librosa.load(audio_path, sr=None)
tempo, beats = librosa.beat.beat_track(y=y, sr=sr)
print(json.dumps({"tempo": float(tempo), "beats": len(beats)}))
)";
        args.add(pythonScript);
        args.add(audioPath);

        std::function<void(int)> onComplete = [this](int exitCode) {
            if (exitCode == 0) {
                LOG_INFO("Tempo analysis complete");
            } else {
                LOG_ERROR("Tempo analysis failed with code: " + juce::String(exitCode));
            }
        };

        std::function<void(const juce::String&)> onError = [this](const juce::String& error) {
            LOG_ERROR("Tempo analysis error: " + error);
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::WarningIcon,
                "Tempo Analyzer",
                "Tempo analysis requires librosa.\n\nInstall with: pip install librosa\n\nError: " + error);
        };

        juce::ChildProcess process;
        bool started = process.start(args, 0);
        
        if (!started) {
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::WarningIcon,
                "Tempo Analyzer",
                "Could not start Python process.\n\nPlease ensure Python is installed and librosa is available:\npip install librosa");
            return;
        }

        juce::String output = process.readAllProcessOutput();
        int exitCode = process.getExitCode();
        process.waitForProcessToFinish(30000);

        if (exitCode == 0 && output.isNotEmpty()) {
            output = output.trim();
            if (output.contains("{") && output.contains("tempo")) {
                int startIdx = output.indexOf(":") + 1;
                int endIdx = output.indexOf(",");
                if (endIdx > startIdx) {
                    juce::String tempoStr = output.substring(startIdx, endIdx).trim();
                    double tempo = tempoStr.retainCharacters("0123456789.").getDoubleValue();
                    
                    transport.setTempo(tempo);
                    LOG_INFO("Tempo set to: " + juce::String(tempo) + " BPM");
                    
                    juce::NativeMessageBox::showMessageBox(
                        juce::MessageBoxIconType::InfoIcon,
                        "Tempo Analyzer",
                        "Tempo analysis complete!\n\nDetected tempo: " + juce::String::formatted("%.1f", tempo) + " BPM\n\nTempo has been applied to the project.");
                }
            } else {
                juce::NativeMessageBox::showMessageBox(
                    juce::MessageBoxIconType::WarningIcon,
                    "Tempo Analyzer",
                    "Could not parse tempo from output.\n\nOutput: " + output);
            }
        } else {
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::WarningIcon,
                "Tempo Analyzer",
                "Tempo analysis requires librosa.\n\nInstall with: pip install librosa");
        }
    }

    void convertVocalToMidi() {
        if (currentClip == nullptr) return;

        bool proceed = juce::NativeMessageBox::showOkCancelBox(
            juce::MessageBoxIconType::QuestionIcon,
            "Vocal to MIDI",
            "This will convert vocal audio to MIDI notes.\n\nLanguage: English\n\nProceed?");
        if (proceed) {
            performVocalToMidi(0, false);
        }
    }

    void performVocalToMidi(int language, bool useOriginalPitch) {
        if (currentClip == nullptr) return;

        juce::String audioPath = currentClip->getFileReference();
        if (audioPath.isEmpty()) {
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::WarningIcon,
                "Vocal to MIDI",
                "No audio file associated with this clip.");
            return;
        }

        static const char* langs[] = { "en", "es", "zh", "ja", "note_only" };

        LOG_INFO("Starting Vocal to MIDI conversion: lang=" + juce::String(langs[language]) +
            " usePitch=" + (useOriginalPitch ? "true" : "false") +
            " for clip: " + currentClip->getName());

        juce::File audioFile(audioPath);
        if (!audioFile.existsAsFile()) {
            juce::NativeMessageBox::showMessageBox(
                juce::MessageBoxIconType::WarningIcon,
                "Vocal to MIDI",
                "Audio file not found: " + audioPath);
            return;
        }

        double bpm = transport.getTempo();
        
        BasicPitchRunner basicPitch;
        
        basicPitch.run(audioPath,
            [this, audioPath, bpm, language, useOriginalPitch](PitchExtractionResult pitchResult) {
                LOG_INFO("Basic Pitch extraction complete, got " + juce::String(pitchResult.notes.size()) + " notes");
                
                if (language == 4) {
                    MidiClipData midiData = VocalToMIDIConverter::convertPitchOnly(pitchResult, bpm);
                    handleMidiConversionComplete(midiData);
                } else {
                    WhisperRunner whisper;
                    if (whisper.init(WhisperModelSize::Tiny)) {
                        TranscriptionResult transcription = whisper.transcribe(audioPath, juce::String(langs[language]));
                        LOG_INFO("Whisper transcription complete, got " + juce::String(transcription.words.size()) + " words");
                        
                        MidiClipData midiData = VocalToMIDIConverter::convert(pitchResult, transcription, bpm);
                        handleMidiConversionComplete(midiData);
                    } else {
                        LOG_ERROR("Failed to initialize Whisper");
                        MidiClipData midiData = VocalToMIDIConverter::convertPitchOnly(pitchResult, bpm);
                        handleMidiConversionComplete(midiData);
                    }
                }
            },
            [this](const juce::String& error) {
                LOG_ERROR("Basic Pitch error: " + error);
                juce::NativeMessageBox::showMessageBox(
                    juce::MessageBoxIconType::WarningIcon,
                    "Vocal to MIDI Error",
                    "Pitch extraction failed: " + error + "\n\nPlease ensure basic-pitch is installed:\npip install basic-pitch");
            });
    }

    void handleMidiConversionComplete(const MidiClipData& midiData) {
        LOG_INFO("MIDI conversion complete! Got " + juce::String(midiData.notes.size()) + " notes");
        
        juce::String noteList;
        int maxNotes = std::min(20, (int)midiData.notes.size());
        for (int i = 0; i < maxNotes; i++) {
            const auto& note = midiData.notes[i];
            juce::String noteName = juce::MidiMessage::getMidiNoteName(note.pitch, true, true, 3);
            noteList += "\n- " + juce::String(note.pitch) + " (" + noteName + ")";
        }
        if (midiData.notes.size() > maxNotes) {
            noteList += "\n... and " + juce::String(midiData.notes.size() - maxNotes) + " more";
        }

        juce::String message = "Vocal to MIDI conversion complete!\n\nNotes extracted: " + 
            juce::String(midiData.notes.size()) + noteList;
        
        juce::NativeMessageBox::showMessageBox(
            juce::MessageBoxIconType::InfoIcon,
            "Vocal to MIDI",
            message);
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioClipEditor)
};
