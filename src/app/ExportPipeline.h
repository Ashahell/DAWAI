#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>
#include <atomic>
#include <functional>
#include "../engine/AudioFormatManagerService.h"
#include "../engine/AudioSettings.h"

enum class ExportFormat {
    WAV,
    FLAC,
    AIFF,
    MP3,
    OGG,
    Stem
};

enum class ExportQuality {
    Draft,
    Normal,
    High,
    Maximum
};

struct ExportSettings {
    ExportSettings() : format(ExportFormat::WAV), quality(ExportQuality::High),
        sampleRate(AudioSettings::getInstance().getSampleRate()), bitDepth(24), useCompression(false),
        realTimeExport(false), normalize(false), includeStems(false),
        stemTracks({}) {}

    ExportFormat format;
    ExportQuality quality;
    double sampleRate;
    int bitDepth;
    bool useCompression;
    bool realTimeExport;
    bool normalize;
    bool includeStems;
    std::vector<int> stemTracks;
    juce::File outputFile;
    juce::String projectName;
};

class ExportProgress {
public:
    virtual ~ExportProgress() = default;
    virtual void setProgress(float progress) = 0;
    virtual void setStatus(const juce::String& status) = 0;
    virtual bool shouldCancel() = 0;
};

class ExportPipeline {
public:
    ExportPipeline();
    ~ExportPipeline() = default;

    void setExportSettings(const ExportSettings& settings);
    const ExportSettings& getExportSettings() const { return settings; }

    void setProgressCallback(ExportProgress* callback);

    bool prepareForExport(double sampleRate, int numChannels, int64 numSamples);
    void processBlock(const juce::AudioBuffer<float>& buffer, int64 samplePosition);
    bool finishExport();

    bool exportToFile(const juce::File& file, const juce::AudioBuffer<float>& buffer,
        double sampleRate, int numChannels);

    bool exportStems(const std::vector<juce::File>& stemFiles,
        const std::vector<juce::AudioBuffer<float>>& stemBuffers,
        double sampleRate);

    void cancelExport();

    bool isExporting() const { return isExporting.load(); }
    float getProgress() const { return progress.load(); }

    static juce::String getFormatExtension(ExportFormat format);
    static juce::String getFormatName(ExportFormat format);
    static std::vector<ExportFormat> getSupportedFormats();

    static int getBitDepthForQuality(ExportQuality quality);
    static float getCompressionLevel(ExportQuality quality);

private:
    ExportSettings settings;
    ExportProgress* progressCallback;
    std::atomic<bool> isExporting;
    std::atomic<bool> cancelRequested;
    std::atomic<float> progress;

    std::unique_ptr<juce::AudioFormatWriter> currentWriter;
    std::unique_ptr<juce::FileOutputStream> outputStream;
    std::vector<std::unique_ptr<juce::AudioFormatWriter>> stemWriters;
    std::vector<std::unique_ptr<juce::FileOutputStream>> stemStreams;

    juce::AudioFormatManager* formatManager;
    double currentSampleRate;
    int currentNumChannels;
    int64 currentSamplePosition;
    int64 totalSamples;

    bool openOutputStream(const juce::File& file);
    bool createWriter();
    bool openStemStreams(const std::vector<juce::File>& stemFiles);
    void closeStreams();
    void updateProgress(float value);
    void updateStatus(const juce::String& status);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ExportPipeline)
};

inline ExportPipeline::ExportPipeline() : progressCallback(nullptr),
    currentSampleRate(AudioSettings::getInstance().getSampleRate()), 
    currentNumChannels(AudioSettings::getInstance().getDefaultOutputChannels()), 
    currentSamplePosition(0), totalSamples(0) {
    isExporting.store(false);
    cancelRequested.store(false);
    progress.store(0.0f);

    formatManager = AudioFormatManagerService::getInstance().getFormatManager();
}

inline void ExportPipeline::setExportSettings(const ExportSettings& newSettings) {
    settings = newSettings;
}

inline void ExportPipeline::setProgressCallback(ExportProgress* callback) {
    progressCallback = callback;
}

inline bool ExportPipeline::prepareForExport(double sampleRate, int numChannels, int64 numSamples) {
    if (isExporting.load()) return false;

    cancelRequested.store(false);
    progress.store(0.0f);
    currentSampleRate = sampleRate;
    currentNumChannels = numChannels;
    currentSamplePosition = 0;
    totalSamples = numSamples;

    if (!settings.outputFile.exists()) {
        if (!settings.outputFile.create().wasOk())
            return false;
    }

    if (!openOutputStream(settings.outputFile))
        return false;

    if (!createWriter())
        return false;

    if (settings.includeStems && !settings.stemTracks.empty()) {
        return false;
    }

    isExporting.store(true);
    updateStatus("Exporting...");
    return true;
}

inline void ExportPipeline::processBlock(const juce::AudioBuffer<float>& buffer, int64 samplePosition) {
    if (!isExporting.load() || cancelRequested.load()) return;

    if (currentWriter != nullptr && buffer.getNumSamples() > 0) {
        currentWriter->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());

        for (auto& writer : stemWriters) {
            if (writer != nullptr) {
                writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
            }
        }
    }

    currentSamplePosition += buffer.getNumSamples();
    float prog = totalSamples > 0 ? (float)((double)currentSamplePosition / (double)totalSamples) : 0.0f;
    updateProgress(prog);
}

inline bool ExportPipeline::finishExport() {
    if (!isExporting.load()) return false;

    closeStreams();

    isExporting.store(false);
    updateProgress(1.0f);
    updateStatus("Export complete");

    return !cancelRequested.load();
}

inline bool ExportPipeline::exportToFile(const juce::File& file,
    const juce::AudioBuffer<float>& buffer, double sampleRate, int numChannels) {

    if (!openOutputStream(file)) return false;

    settings.sampleRate = sampleRate;
    settings.bitDepth = getBitDepthForQuality(settings.quality);

    if (!createWriter()) return false;

    if (currentWriter != nullptr) {
        currentWriter->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
        currentWriter.reset();
    }

    if (outputStream != nullptr) {
        outputStream->flush();
        outputStream.reset();
    }

    return true;
}

inline bool ExportPipeline::exportStems(const std::vector<juce::File>& stemFiles,
    const std::vector<juce::AudioBuffer<float>>& stemBuffers, double sampleRate) {

    if (stemFiles.size() != stemBuffers.size()) return false;

    if (!openStemStreams(stemFiles)) return false;

    settings.sampleRate = sampleRate;
    settings.bitDepth = getBitDepthForQuality(settings.quality);

    for (size_t i = 0; i < stemBuffers.size(); ++i) {
        if (stemWriters.size() > i && stemWriters[i] != nullptr) {
            stemWriters[i]->writeFromAudioSampleBuffer(stemBuffers[i], 0, stemBuffers[i].getNumSamples());
        }
    }

    closeStreams();
    return true;
}

inline void ExportPipeline::cancelExport() {
    cancelRequested.store(true);
}

inline bool ExportPipeline::openOutputStream(const juce::File& file) {
    juce::FileOutputStream* stream = file.createOutputStream(65536);
    if (stream == nullptr) return false;
    outputStream.reset(stream);
    return true;
}

inline bool ExportPipeline::createWriter() {
    juce::AudioFormat* format = nullptr;

    switch (settings.format) {
        case ExportFormat::WAV:
            format = formatManager->findFormatByExtension("wav");
            break;
        case ExportFormat::FLAC:
            format = formatManager->findFormatByExtension("flac");
            break;
        case ExportFormat::AIFF:
            format = formatManager->findFormatByExtension("aiff");
            break;
        case ExportFormat::MP3:
            format = formatManager->findFormatByExtension("mp3");
            break;
        case ExportFormat::OGG:
            format = formatManager->findFormatByExtension("ogg");
            break;
        default:
            format = formatManager->findFormatByExtension("wav");
            break;
    }

    if (format == nullptr || outputStream == nullptr) return false;

    juce::AudioFormatWriter::ThreadedWriting* threadedWriter = 
        format->createWriterFor(outputStream.get(), settings.sampleRate, 
            currentNumChannels, settings.bitDepth, {}, 0);

    if (threadedWriter != nullptr) {
        outputStream.release();
        currentWriter.reset(threadedWriter);
        return true;
    }

    juce::AudioFormatWriter* writer = format->createWriterFor(outputStream.get(),
        settings.sampleRate, currentNumChannels, settings.bitDepth, {}, 0);

    if (writer != nullptr) {
        outputStream.release();
        currentWriter.reset(writer);
        return true;
    }

    return false;
}

inline bool ExportPipeline::openStemStreams(const std::vector<juce::File>& stemFiles) {
    stemStreams.clear();
    stemWriters.clear();

    for (const auto& file : stemFiles) {
        juce::FileOutputStream* stream = file.createOutputStream(65536);
        if (stream == nullptr) return false;
        stemStreams.emplace_back(stream);

        juce::WavAudioFormat wavFormat;
        juce::AudioFormatWriter* writer = wavFormat.createWriterFor(stream,
            settings.sampleRate, currentNumChannels, settings.bitDepth, {}, 0);

        if (writer == nullptr) return false;
        stemWriters.emplace_back(writer);
    }

    return true;
}

inline void ExportPipeline::closeStreams() {
    stemWriters.clear();
    stemStreams.clear();
    currentWriter.reset();
    outputStream.reset();
}

inline void ExportPipeline::updateProgress(float value) {
    progress.store(value);
    if (progressCallback != nullptr) {
        progressCallback->setProgress(value);
    }
}

inline void ExportPipeline::updateStatus(const juce::String& status) {
    if (progressCallback != nullptr) {
        progressCallback->setStatus(status);
    }
}

inline juce::String ExportPipeline::getFormatExtension(ExportFormat format) {
    switch (format) {
        case ExportFormat::WAV: return "wav";
        case ExportFormat::FLAC: return "flac";
        case ExportFormat::AIFF: return "aiff";
        case ExportFormat::MP3: return "mp3";
        case ExportFormat::OGG: return "ogg";
        case ExportFormat::Stem: return "stem";
        default: return "wav";
    }
}

inline juce::String ExportPipeline::getFormatName(ExportFormat format) {
    switch (format) {
        case ExportFormat::WAV: return "WAV";
        case ExportFormat::FLAC: return "FLAC";
        case ExportFormat::AIFF: return "AIFF";
        case ExportFormat::MP3: return "MP3";
        case ExportFormat::OGG: return "Ogg Vorbis";
        case ExportFormat::Stem: return "Stems";
        default: return "WAV";
    }
}

inline std::vector<ExportFormat> ExportPipeline::getSupportedFormats() {
    return { ExportFormat::WAV, ExportFormat::FLAC, ExportFormat::AIFF, ExportFormat::OGG };
}

inline int ExportPipeline::getBitDepthForQuality(ExportQuality quality) {
    switch (quality) {
        case ExportQuality::Draft: return 16;
        case ExportQuality::Normal: return 16;
        case ExportQuality::High: return 24;
        case ExportQuality::Maximum: return 32;
        default: return 24;
    }
}

inline float ExportPipeline::getCompressionLevel(ExportQuality quality) {
    switch (quality) {
        case ExportQuality::Draft: return 0.9f;
        case ExportQuality::Normal: return 0.7f;
        case ExportQuality::High: return 0.5f;
        case ExportQuality::Maximum: return 0.0f;
        default: return 0.5f;
    }
}
