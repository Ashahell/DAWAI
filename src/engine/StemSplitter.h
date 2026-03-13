#pragma once

#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <atomic>

enum class StemModel {
    HTDEMUCS_4,
    HTDEMUCS_6
};

struct StemResult {
    juce::String stemName;
    juce::String audioFilePath;
};

struct StemSplitJob {
    juce::String jobId;
    juce::String sourceTrackId;
    juce::String sourceClipId;
    juce::String inputAudioPath;
    StemModel model;
    bool useGpu = false;
    
    std::function<void(const std::vector<StemResult>&)> onComplete;
    std::function<void(float)> onProgress;
    std::function<void(const juce::String&)> onError;
    std::atomic<bool> cancelled{false};
    
    StemSplitJob() = default;
    StemSplitJob(const StemSplitJob&) = delete;
    StemSplitJob& operator=(const StemSplitJob&) = delete;
    StemSplitJob(StemSplitJob&& other) noexcept
        : jobId(std::move(other.jobId))
        , sourceTrackId(std::move(other.sourceTrackId))
        , sourceClipId(std::move(other.sourceClipId))
        , inputAudioPath(std::move(other.inputAudioPath))
        , model(other.model)
        , useGpu(other.useGpu)
        , onComplete(std::move(other.onComplete))
        , onProgress(std::move(other.onProgress))
        , onError(std::move(other.onError))
        , cancelled(false)
    {}
    StemSplitJob& operator=(StemSplitJob&& other) noexcept {
        if (this != &other) {
            jobId = std::move(other.jobId);
            sourceTrackId = std::move(other.sourceTrackId);
            sourceClipId = std::move(other.sourceClipId);
            inputAudioPath = std::move(other.inputAudioPath);
            model = other.model;
            useGpu = other.useGpu;
            onComplete = std::move(other.onComplete);
            onProgress = std::move(other.onProgress);
            onError = std::move(other.onError);
            cancelled = false;
        }
        return *this;
    }
};

class StemSplitter {
public:
    StemSplitter();
    ~StemSplitter();
    
    void submitJob(const StemSplitJob& job);
    void cancelJob(const juce::String& jobId);
    
    bool isModelAvailable(StemModel model) const;
    void downloadModel(StemModel model, 
                      std::function<void()> onReady,
                      std::function<void(float)> onProgress);
    
    juce::String getModelCachePath(StemModel model) const;
    juce::String getStemOutputPath(const juce::String& jobId) const;

private:
    void runDemucs(const StemSplitJob& job);
    float parseDemucsProgress(const juce::String& output) const;
    std::vector<StemResult> collectOutputStems(const juce::String& outputDir, StemModel model) const;
    
    juce::String demucsPath;
    juce::String modelCacheDir;
    juce::OwnedArray<StemSplitJob> activeJobs;
};

class StemSplitterRunner {
public:
    static juce::String modelToString(StemModel model) {
        switch (model) {
            case StemModel::HTDEMUCS_4: return "htdemucs";
            case StemModel::HTDEMUCS_6: return "htdemucs_6s";
        }
        return "htdemucs";
    }
    
    static juce::StringArray buildDemucsCommand(const StemSplitJob& job, const juce::String& outputDir) {
        juce::StringArray args;
        
        args.add("python");
        args.add("-m");
        args.add("demucs");
        args.add("-n");
        args.add(modelToString(job.model));
        args.add("--out");
        args.add(outputDir);
        
        if (!job.useGpu) {
            args.add("--cpu");
        }
        
        args.add(job.inputAudioPath);
        
        return args;
    }
    
    static std::map<juce::String, juce::Colour> getStemColours() {
        return {
            {"vocals", juce::Colour(0xFFFF6B9D)},
            {"drums", juce::Colour(0xFFFF4444)},
            {"bass", juce::Colour(0xFF4444FF)},
            {"other", juce::Colour(0xFF888888)},
            {"guitar", juce::Colour(0xFF44AA44)},
            {"piano", juce::Colour(0xFFAAAA44)}
        };
    }
    
    static juce::Colour getStemColour(const juce::String& stemName) {
        auto colours = getStemColours();
        auto it = colours.find(stemName.toLowerCase());
        if (it != colours.end()) {
            return it->second;
        }
        return juce::Colours::grey;
    }
};
