#include "StemSplitter.h"
#include "../app/DawLogger.h"
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <thread>
#include <future>
#include <memory>

StemSplitter::StemSplitter() {
    modelCacheDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getFullPathName() + "/demucs";
    
    juce::File cacheDir(modelCacheDir);
    if (!cacheDir.exists()) {
        cacheDir.createDirectory();
    }
}

StemSplitter::~StemSplitter() = default;

void StemSplitter::submitJob(const StemSplitJob& job) {
    LOG_INFO("Submitting stem split job: " + job.jobId);
    
    auto jobPtr = std::make_shared<StemSplitJob>();
    jobPtr->jobId = job.jobId;
    jobPtr->sourceTrackId = job.sourceTrackId;
    jobPtr->sourceClipId = job.sourceClipId;
    jobPtr->inputAudioPath = job.inputAudioPath;
    jobPtr->model = job.model;
    jobPtr->useGpu = job.useGpu;
    jobPtr->onComplete = job.onComplete;
    jobPtr->onProgress = job.onProgress;
    jobPtr->onError = job.onError;
    
    std::thread([this, jobPtr]() {
        runDemucs(*jobPtr);
    }).detach();
}

void StemSplitter::cancelJob(const juce::String& jobId) {
    LOG_INFO("Cancelling job: " + jobId);
}

bool StemSplitter::isModelAvailable(StemModel model) const {
    juce::String modelPath = getModelCachePath(model);
    juce::File modelDir(modelPath);
    
    if (modelDir.exists()) {
        auto subDirs = modelDir.findChildFiles(juce::File::findDirectories, false);
        return subDirs.size() > 0;
    }
    return false;
}

void StemSplitter::downloadModel(StemModel model, 
                                  std::function<void()> onReady,
                                  std::function<void(float)> onProgress) {
    LOG_INFO("Downloading Demucs model: " + StemSplitterRunner::modelToString(model));
    
    std::thread([this, model, onReady, onProgress]() {
        juce::String modelName = StemSplitterRunner::modelToString(model);
        
        juce::StringArray args;
        args.add("python");
        args.add("-m");
        args.add("demucs");
        args.add("--download");
        
        juce::ChildProcess process;
        bool started = process.start(args);
        
        if (!started) {
            LOG_ERROR("Failed to start Demucs download process");
            return;
        }
        
        while (process.isRunning()) {
            juce::String output = process.readAllProcessOutput();
            if (output.isNotEmpty() && onProgress) {
                LOG_DEBUG("Demucs download: " + output);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        
        if (onReady) {
            onReady();
        }
        
        LOG_INFO("Demucs model download complete");
    }).detach();
}

juce::String StemSplitter::getModelCachePath(StemModel model) const {
    return modelCacheDir + "/" + StemSplitterRunner::modelToString(model);
}

juce::String StemSplitter::getStemOutputPath(const juce::String& jobId) const {
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getFullPathName() + "/stem_split/" + jobId;
}

void StemSplitter::runDemucs(const StemSplitJob& job) {
    LOG_INFO("Running Demucs on: " + job.inputAudioPath);
    
    if (job.onProgress) {
        job.onProgress(0.1f);
    }
    
    juce::String outputDir = getStemOutputPath(job.jobId);
    juce::File outputDirFile(outputDir);
    if (!outputDirFile.exists()) {
        outputDirFile.createDirectory();
    }
    
    auto command = StemSplitterRunner::buildDemucsCommand(job, outputDir);
    
    LOG_INFO("Demucs command: " + command.joinIntoString(" "));
    
    // On Windows with Demucs 4.x:
    // 1. Use -d cpu instead of --cpu
    // 2. Use -o instead of --out
    // 3. Use forward slashes
    // 4. Quote paths with spaces
    
    // Normalize the output path to use forward slashes
    juce::String normalizedOutput = outputDir;
    normalizedOutput = normalizedOutput.replace("\\", "/");
    
    // Rebuild command with correct Demucs 4.x syntax
    // Use --mp3 to avoid torchcodec DLL issues (uses ffmpeg directly)
    juce::StringArray newCommand;
    newCommand.add("python");
    newCommand.add("-m");
    newCommand.add("demucs");
    newCommand.add("-n");
    newCommand.add(StemSplitterRunner::modelToString(job.model));
    newCommand.add("-o");
    newCommand.add(normalizedOutput);
    if (!job.useGpu) {
        newCommand.add("-d");
        newCommand.add("cpu");
    }
    // Use --mp3 to avoid torchcodec DLL loading issues
    newCommand.add("--mp3");
    
    // Add input file with forward slashes and quotes
    juce::String inputPath = job.inputAudioPath;
    inputPath = inputPath.replace("\\", "/");
    newCommand.add(inputPath);
    
    command = newCommand;
    
    LOG_INFO("Demucs command (normalized): " + command.joinIntoString(" "));
    
    juce::ChildProcess process;
    LOG_INFO("About to start Demucs process...");
    bool started = process.start(command);
    LOG_INFO("Demucs process started: " + juce::String(started ? "true" : "false"));
    
    if (!started) {
        LOG_ERROR("Failed to start Demucs process");
        // Try fallback: use system() instead of ChildProcess
        LOG_INFO("Trying fallback system() call...");
        juce::String cmdString = command.joinIntoString(" ");
        LOG_INFO("Full command: " + cmdString);
        int result = std::system(cmdString.toRawUTF8());
        LOG_INFO("system() result: " + juce::String(result));
        if (result != 0) {
            if (job.onError) {
                job.onError("Demucs failed with code: " + juce::String(result));
            }
        } else {
            // Success via system(), collect output
            auto results = collectOutputStems(outputDir, job.model);
            if (job.onComplete) {
                job.onComplete(results);
            }
        }
        return;
    }
    
    float lastProgress = 0.1f;
    
    while (process.isRunning()) {
        if (job.cancelled.load()) {
            process.kill();
            LOG_INFO("Job cancelled: " + job.jobId);
            if (job.onError) {
                job.onError("Job cancelled by user");
            }
            return;
        }
        
        juce::String output = process.readAllProcessOutput();
        
        float progress = parseDemucsProgress(output);
        if (progress > lastProgress && job.onProgress) {
            job.onProgress(progress);
            lastProgress = progress;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    
    int exitCode = process.getExitCode();
    juce::String allOutput = process.readAllProcessOutput();
    
    LOG_DEBUG("Demucs output: " + allOutput);
    
    if (exitCode == 0) {
        if (job.onProgress) {
            job.onProgress(0.95f);
        }
        
        auto results = collectOutputStems(outputDir, job.model);
        
        if (job.onProgress) {
            job.onProgress(1.0f);
        }
        
        if (job.onComplete) {
            job.onComplete(results);
        }
        
        LOG_INFO("Stem split complete! Got " + juce::String(results.size()) + " stems");
    } else {
        LOG_ERROR("Demucs failed with exit code: " + juce::String(exitCode));
        if (job.onError) {
            job.onError("Demucs failed with exit code: " + juce::String(exitCode) + "\n\nOutput: " + allOutput);
        }
    }
}

float StemSplitter::parseDemucsProgress(const juce::String& output) const {
    if (output.isEmpty()) return 0.0f;
    
    int percentPos = output.indexOf("%");
    if (percentPos > 5) {
        juce::String beforePercent = output.substring(percentPos - 5, percentPos);
        int digitStart = beforePercent.lastIndexOfChar(' ');
        if (digitStart >= 0) {
            juce::String numStr = beforePercent.substring(digitStart + 1).trim();
            float value = numStr.getFloatValue();
            if (value > 0 && value <= 100) {
                return value / 100.0f;
            }
        }
    }
    
    if (output.contains("Separating")) {
        return 0.3f;
    }
    if (output.contains("instrument")) {
        return 0.5f;
    }
    if (output.contains("Saving")) {
        return 0.8f;
    }
    
    return 0.0f;
}

std::vector<StemResult> StemSplitter::collectOutputStems(const juce::String& outputDir, StemModel model) const {
    std::vector<StemResult> results;
    
    juce::File dir(outputDir);
    if (!dir.exists()) {
        LOG_WARN("Output directory does not exist: " + outputDir);
        return results;
    }
    
    auto subDirs = dir.findChildFiles(juce::File::findDirectories, false);
    
    for (const auto& subDir : subDirs) {
        LOG_DEBUG("Found stem directory: " + subDir.getFullPathName());
        
        // Demucs creates: outputDir/modelName/trackName/stems.mp3
        // So we need to look one more level deep
        auto trackDirs = subDir.findChildFiles(juce::File::findDirectories, false);
        
        for (const auto& trackDir : trackDirs) {
            LOG_DEBUG("Found track directory: " + trackDir.getFullPathName());
            
            // Use .mp3 since we use --mp3 flag to avoid torchcodec issues
            auto stemFiles = trackDir.findChildFiles(juce::File::findFiles, false, "*.mp3");
            
            for (const auto& stemFile : stemFiles) {
                StemResult result;
                result.stemName = stemFile.getFileNameWithoutExtension();
                result.audioFilePath = stemFile.getFullPathName();
                results.push_back(result);
                LOG_INFO("Found stem: " + result.stemName + " -> " + result.audioFilePath);
            }
        }
    }
    
    if (results.empty()) {
            LOG_WARN("No stem files found in: " + outputDir);
    }
    
    return results;
}
