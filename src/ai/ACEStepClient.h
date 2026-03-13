#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <cstdio>
#include "GenerationJob.h"

// Thread-safe logging
static juce::CriticalSection g_logLock;
static FILE* g_logFileACE = nullptr;

inline void aceLogMsg(const juce::String& msg) {
    // Always log to JUCE logger first (thread-safe)
    juce::Logger::writeToLog(msg);
    
    // Thread-safe file logging
    juce::ScopedLock lock(g_logLock);
    if (!g_logFileACE) {
        g_logFileACE = fopen("E:\\projects\\daw\\DAW-AI\\debug_ACEStepClient.log", "a");
    }
    if (g_logFileACE) {
        fprintf(g_logFileACE, "%s\n", msg.toRawUTF8());
        fflush(g_logFileACE);
    }
}

// Only define ACE LOG macros if not already defined (to avoid overriding DawLogger)
#ifndef ACE_LOG_INFO
#define ACE_LOG_INFO(msg) aceLogMsg(msg)
#define ACE_LOG_ERROR(msg) aceLogMsg(msg)
#define ACE_LOG_WARN(msg) aceLogMsg(msg)
#define ACE_LOG_DEBUG(msg) aceLogMsg(msg)
#define ACE_LOG_TRACE(msg) aceLogMsg(msg)
#endif

class ACEStepClient : private juce::Thread, private juce::AsyncUpdater {
public:
    ACEStepClient(const juce::String& endpoint = "http://localhost:9000");
    ~ACEStepClient() override;

    bool isServiceAvailable();
    void checkServiceAvailabilityAsync();

    void submitJob(std::shared_ptr<GenerationJob> job,
                   std::function<void(float progress)> onProgress,
                   std::function<void(std::shared_ptr<GenerationJob>)> onComplete,
                   std::function<void(juce::String error)> onError);

    void cancelJob(const juce::String& jobId);

    void setTimeoutSeconds(int seconds) { timeoutSeconds = seconds; }
    void setMaxRetries(int retries) { maxRetries = retries; }
    void setEndpoint(const juce::String& endpoint) { this->endpoint = endpoint; }

    juce::String getEndpoint() const { return endpoint; }

    std::function<void(bool available)> onServiceAvailabilityChanged;

private:
    void run() override;
    void handleAsyncUpdate() override;
    bool processJob(std::shared_ptr<GenerationJob> job);
    bool pollJobStatus(std::shared_ptr<GenerationJob> job,
                       std::function<void(float progress)> onProgress);
    bool downloadAudio(std::shared_ptr<GenerationJob> job, const juce::String& url);
    bool downloadAudioFromBase64(std::shared_ptr<GenerationJob> job, const juce::String& base64Data);
    bool saveAudioToFile(std::shared_ptr<GenerationJob> job, const juce::MemoryBlock& data, const juce::String& downloadUrl = juce::String());

    juce::String sendRequest(const juce::String& path,
                              const juce::String& method = "GET",
                              const juce::String& body = "");

    struct PendingJob {
        std::shared_ptr<GenerationJob> job;
        std::function<void(float progress)> onProgress;
        std::function<void(std::shared_ptr<GenerationJob>)> onComplete;
        std::function<void(juce::String error)> onError;
    };

    juce::String endpoint;
    int timeoutSeconds = 120;
    int maxRetries = 3;

    std::atomic<bool> shouldExit{false};
    std::atomic<bool> hasNewJob{false};
    juce::CriticalSection jobLock;
    std::map<juce::String, std::shared_ptr<GenerationJob>> activeJobs;
    std::vector<PendingJob> pendingJobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ACEStepClient)
};

inline ACEStepClient::ACEStepClient(const juce::String& ep)
    : juce::Thread("ACEStepClient")
    , endpoint(ep)
{
    ACE_LOG_INFO("*** ACEStepClient constructor called with endpoint: " + endpoint);
    startThread();
}

inline ACEStepClient::~ACEStepClient() {
    shouldExit = true;
    stopThread(5000);
    // Close log file
    juce::ScopedLock lock(g_logLock);
    if (g_logFileACE) {
        fclose(g_logFileACE);
        g_logFileACE = nullptr;
    }
}

inline bool ACEStepClient::isServiceAvailable() {
    juce::String response = sendRequest("/health");
    return response.isNotEmpty();
}

inline void ACEStepClient::checkServiceAvailabilityAsync() {
    triggerAsyncUpdate();
}

inline void ACEStepClient::handleAsyncUpdate() {
    bool available = isServiceAvailable();
    if (onServiceAvailabilityChanged) {
        onServiceAvailabilityChanged(available);
    }
}

inline void ACEStepClient::submitJob(std::shared_ptr<GenerationJob> job,
                                     std::function<void(float progress)> onProgress,
                                     std::function<void(std::shared_ptr<GenerationJob>)> onComplete,
                                     std::function<void(juce::String error)> onError) {
    ACE_LOG_INFO("ACEStepClient: submitJob called with prompt: " + job->getRequest().prompt);
    // Queue the job for background processing to avoid blocking UI
    {
        juce::ScopedLock lock(jobLock);
        PendingJob pending;
        pending.job = job;
        pending.onProgress = onProgress;
        pending.onComplete = onComplete;
        pending.onError = onError;
        pendingJobs.push_back(pending);
        hasNewJob = true;
        ACE_LOG_INFO("ACEStepClient: Job queued, pendingJobs size: " + juce::String(pendingJobs.size()));
    }
}

inline void ACEStepClient::cancelJob(const juce::String& jobId) {
    juce::ScopedLock lock(jobLock);
    auto it = activeJobs.find(jobId);
    if (it != activeJobs.end()) {
        auto job = it->second;
        if (job->canCancel()) {
            job->setState(GenerationJob::State::Cancelled);
            sendRequest("/v1/jobs/" + jobId + "/cancel", "POST");
        }
    }
}

inline void ACEStepClient::run() {
    ACE_LOG_INFO("ACEStepClient: Thread started");
    while (!shouldExit) {
        // Check for pending jobs - wait briefly if none
        if (!hasNewJob) {
            wait(100);
            continue;
        }
        
        hasNewJob = false;
        
        PendingJob pending;
        {
            juce::ScopedLock lock(jobLock);
            if (!pendingJobs.empty()) {
                pending = pendingJobs.front();
                pendingJobs.erase(pendingJobs.begin());
            }
        }
        
        if (pending.job != nullptr) {
            ACE_LOG_INFO("ACEStepClient: Processing job: " + pending.job->getRequest().prompt);
            auto job = pending.job;
            job->setState(GenerationJob::State::Queued);
            
            if (!processJob(job)) {
                ACE_LOG_ERROR("ACEStepClient: processJob failed for: " + pending.job->getRequest().prompt);
                if (pending.onError) {
                    pending.onError("Failed to submit job to ACE-Step service");
                }
                job->setState(GenerationJob::State::Failed);
                job->setStatusMessage("Failed to submit job");
                continue;
            }
            
            // Notify UI that job has started (progress = 0) - dispatch to message thread
            if (pending.onProgress) {
                auto cb = pending.onProgress;
                juce::MessageManager::callAsync([cb]() { cb(0.0f); });
            }
            
            bool success = pollJobStatus(job, pending.onProgress);
            
            if (success) {
                ACE_LOG_INFO("ACEStepClient: Job completed successfully");
                if (pending.onComplete) {
                    ACE_LOG_INFO("ACEStepClient: Calling onComplete callback with job: " + job->getResponse().jobId);
                    pending.onComplete(job);
                    ACE_LOG_INFO("ACEStepClient: onComplete callback returned");
                } else {
                    ACE_LOG_INFO("ACEStepClient: onComplete callback is null!");
                }
            } else {
                if (pending.onError) {
                    if (job->getState() == GenerationJob::State::Cancelled) {
                        pending.onError("Job was cancelled");
                    } else {
                        pending.onError("Job processing failed");
                    }
                }
            }
        }
        
        // Check service availability briefly
        checkServiceAvailabilityAsync();
        wait(100);  // Short wait before checking for more jobs
    }
    ACE_LOG_INFO("ACEStepClient: Thread exiting");
}

inline bool ACEStepClient::processJob(std::shared_ptr<GenerationJob> job) {
    const auto& req = job->getRequest();
    
    ACE_LOG_INFO("===========================================");
    ACE_LOG_INFO("ACEStepClient::processJob START");
    ACE_LOG_INFO("Endpoint: " + endpoint);
    ACE_LOG_INFO("Request prompt: " + req.prompt);
    ACE_LOG_INFO("Request duration: " + juce::String(req.duration));
    ACE_LOG_INFO("Request bpm: " + juce::String(req.bpm));
    ACE_LOG_INFO("Request task: " + req.task);
    ACE_LOG_INFO("Request stemClass: " + req.stemClass);
    ACE_LOG_INFO("Request model: " + req.model);
    ACE_LOG_INFO("===========================================");

    juce::DynamicObject::Ptr json = new juce::DynamicObject();
    json->setProperty("prompt", req.prompt);
    json->setProperty("duration", req.duration);
    
    if (req.bpm > 0) {
        json->setProperty("bpm", req.bpm);
    }
    
    if (req.task.isNotEmpty()) {
        json->setProperty("task", req.task);
    }
    
    if (req.stemClass.isNotEmpty()) {
        json->setProperty("stem_class", req.stemClass);
    }
    
    if (req.model.isNotEmpty()) {
        json->setProperty("model", req.model);
    }

    juce::String body = juce::JSON::toString(juce::var(json.get()));
    ACE_LOG_INFO("Sending request to: " + endpoint + "/release_task");
    ACE_LOG_INFO("Request body: " + body);
    
    juce::String response = sendRequest("/release_task", "POST", body);
    
    ACE_LOG_INFO("Response received, length: " + juce::String(response.length()) + " chars");
    
    if (response.isEmpty()) {
        ACE_LOG_ERROR("ERROR: Empty response from server!");
        return false;
    }

    ACE_LOG_INFO("Response: " + response.substring(0, 500));
    
    juce::var parsed;
    auto parseResult = juce::JSON::parse(response, parsed);
    if (parseResult.failed()) {
        ACE_LOG_ERROR("ERROR: Failed to parse JSON: " + parseResult.getErrorMessage());
        return false;
    }

    ACE_LOG_INFO("JSON parsed successfully");
    ACE_LOG_INFO("Checking for 'data' property...");
    
    if (parsed.hasProperty("data")) {
        ACE_LOG_INFO("Found 'data' property");
        juce::var data = parsed["data"];
        ACE_LOG_INFO("data is of type: " + juce::String(data.isObject() ? "object" : "other"));
        
        if (data.hasProperty("task_id")) {
            juce::String taskId = data["task_id"].toString();
            ACE_LOG_INFO("SUCCESS: Got task_id: " + taskId);
            GenerationJob::Response resp;
            resp.success = true;
            resp.jobId = data["task_id"].toString();
            job->setResponse(resp);
            job->setState(GenerationJob::State::Processing);
            ACE_LOG_INFO("Job state set to Processing, returning true");
            return true;
        } else {
            ACE_LOG_ERROR("ERROR: No 'task_id' in data! Full data: " + juce::JSON::toString(data).substring(0, 300));
        }
    } else if (parsed.hasProperty("error")) {
        ACE_LOG_ERROR("ERROR: API returned error: " + parsed["error"].toString());
        GenerationJob::Response resp;
        resp.success = false;
        resp.errorMessage = parsed["error"].toString();
        job->setResponse(resp);
        return false;
    } else {
        ACE_LOG_ERROR("ERROR: No 'data' or 'error' in response! Full response: " + response.substring(0, 500));
    }

    ACE_LOG_ERROR("processJob returning false - no valid response");
    return false;
}

inline bool ACEStepClient::pollJobStatus(std::shared_ptr<GenerationJob> job,
                                         std::function<void(float progress)> onProgress) {
    const auto& jobId = job->getResponse().jobId;
    if (jobId.isEmpty()) return false;
    
    ACE_LOG_INFO("ACEStepClient: Starting poll for job_id: " + jobId);
    
    int maxAttempts = 600;
    ACE_LOG_INFO("===========================================");
    ACE_LOG_INFO("pollJobStatus START");
    ACE_LOG_INFO("Job ID: " + jobId);
    ACE_LOG_INFO("Max attempts: " + juce::String(maxAttempts));
    ACE_LOG_INFO("===========================================");
    
    int attempt = 0;

    while (attempt < maxAttempts && !shouldExit) {
        // Use task_id_list as per ACE-Step API
        juce::DynamicObject::Ptr json = new juce::DynamicObject();
        json->setProperty("task_id_list", juce::Array<juce::var>{ juce::var(jobId) });
        juce::String body = juce::JSON::toString(juce::var(json.get()));
        
        ACE_LOG_INFO("--- Polling attempt " + juce::String(attempt + 1) + " ---");
        ACE_LOG_INFO("Request body: " + body);
        
        juce::String response = sendRequest("/query_result", "POST", body);
        
        ACE_LOG_INFO("Response length: " + juce::String(response.length()) + " chars");
        
        if (response.isEmpty()) {
            ACE_LOG_WARN("Empty response, waiting 2s...");
            wait(2000);
            attempt++;
            continue;
        }

        ACE_LOG_INFO("Response: " + response.substring(0, 400));
        
        juce::var parsed;
        if (juce::JSON::parse(response, parsed).failed()) {
            ACE_LOG_WARN("JSON parse failed, waiting 2s...");
            wait(2000);
            attempt++;
            continue;
        }

        // Check if data array exists and has entries
        if (parsed.hasProperty("data")) {
            juce::var data = parsed["data"];
            ACE_LOG_INFO("data found, isArray=" + juce::String(data.isArray() ? "true" : "false") + ", size=" + juce::String(data.size()));
            
            if (data.isArray() && data.size() > 0) {
                // Process results
                for (int i = 0; i < data.size(); i++) {
                    juce::var result = data[i];
                    ACE_LOG_INFO("Result[" + juce::String(i) + "]: " + juce::JSON::toString(result).substring(0, 300));
                    
                    // Check status: 1 = succeeded, 2 = failed, 0 = processing
                    int status = 0;
                    if (result.hasProperty("status")) {
                        status = (int)result["status"];
                    }
                    
                    // Get progress
                    float progress = 0.0f;
                    if (result.hasProperty("progress")) {
                        progress = (float)(double)result["progress"];
                    }

                    ACE_LOG_INFO("ACEStepClient: Parsed status=" + juce::String(status) + ", progress=" + juce::String(progress));
                    
                    if (status == 1) {
                        // Job succeeded
                        job->setProgress(1.0f);
                        job->setState(GenerationJob::State::Completed);
                        job->setStatusMessage("Generation complete");
                        
                        // Parse result JSON string to get file path
                        if (result.hasProperty("result")) {
                            juce::String resultStr = result["result"].toString();
                            juce::var resultParsed;
                            if (juce::JSON::parse(resultStr, resultParsed).wasOk() && 
                                resultParsed.isArray() && resultParsed.size() > 0) {
                                juce::var firstResult = resultParsed[0];
                                if (firstResult.hasProperty("file")) {
                                    juce::String fileUrl = firstResult["file"].toString();
                                    ACE_LOG_INFO("Raw fileUrl from server: " + fileUrl);
                                    
                                    // Always try to extract and decode the path
                                    juce::String actualPath = fileUrl;
                                    
                                    if (fileUrl.contains("path=")) {
                                        auto pathIdx = fileUrl.indexOfIgnoreCase("path=");
                                        actualPath = fileUrl.substring(pathIdx + 5);
                                        // Remove any & or other query params after the path
                                        auto ampIdx = actualPath.indexOfChar('&');
                                        if (ampIdx >= 0) {
                                            actualPath = actualPath.substring(0, ampIdx);
                                        }
                                    }
                                    
                                    // URL decode the path (e.g., %3A -> :, %5C -> \)
                                    actualPath = juce::URL(actualPath).getLocalFile().getFullPathName();
                                    if (actualPath.isEmpty()) {
                                        // URL decoding failed, try manual decode
                                        if (fileUrl.contains("path=")) {
                                            auto pathIdx = fileUrl.indexOfIgnoreCase("path=");
                                            actualPath = fileUrl.substring(pathIdx + 5);
                                            auto ampIdx = actualPath.indexOfChar('&');
                                            if (ampIdx >= 0) {
                                                actualPath = actualPath.substring(0, ampIdx);
                                            }
                                        }
                                        // Manual URL decode
                                        actualPath = actualPath.replace("%3A", ":");
                                        actualPath = actualPath.replace("%5C", "\\");
                                        actualPath = actualPath.replace("%2F", "/");
                                        actualPath = actualPath.replace("%20", " ");
                                    }
                                    ACE_LOG_INFO("Decoded file path: " + actualPath);
                                    
                                    // Check if it's already a local file path (Ace-Step saves to E:\projects\daw\api_audio\)
                                    juce::File checkFile(actualPath);
                                    if (checkFile.exists()) {
                                        ACE_LOG_INFO("SUCCESS: File exists at: " + actualPath);
                                        GenerationJob::Response resp = job->getResponse();
                                        resp.audioFilePath = actualPath;
                                        resp.success = true;
                                        job->setResponse(resp);
                                        return true;
                                    } else {
                                        ACE_LOG_WARN("File not found at: " + actualPath + ", falling back to download");
                                    }
                                    
                                    // Construct proper download URL if direct path didn't work
                                    juce::String downloadUrl;
                                    if (fileUrl.startsWith("http")) {
                                        // Already a full URL
                                        downloadUrl = fileUrl;
                                    } else if (fileUrl.startsWith("/v1/audio")) {
                                        // Server-relative path
                                        downloadUrl = endpoint + fileUrl;
                                    } else if (fileUrl.startsWith("?") || fileUrl.contains("path=")) {
                                        // Just query params
                                        downloadUrl = endpoint + "/v1/audio" + fileUrl;
                                    } else {
                                        // Raw Windows path - extract from path= parameter
                                        // Try to find path= in the string
                                        auto pathStart = fileUrl.indexOfIgnoreCase("path=");
                                        if (pathStart >= 0) {
                                            auto pathValue = fileUrl.substring(pathStart + 5);
                                            downloadUrl = endpoint + "/v1/audio?path=" + pathValue;
                                        } else {
                                            // Last resort - assume it's a file path, try to use it directly
                                            downloadUrl = endpoint + "/v1/audio?path=" + fileUrl;
                                        }
                                    }
                                    
                                    ACE_LOG_INFO("Downloading audio from: " + downloadUrl);
                                        
                                        // Download the audio file
                                    if (downloadAudio(job, downloadUrl)) {
                                        ACE_LOG_INFO("Audio download successful");
                                        return true;
                                    } else {
                                        ACE_LOG_ERROR("Audio download FAILED!");
                                        job->setState(GenerationJob::State::Failed);
                                        job->setStatusMessage("Failed to download audio");
                                        return false;
                                    }
                                } else {
                                    ACE_LOG_ERROR("firstResult has no 'file' property");
                                }
                            } else {
                                ACE_LOG_ERROR("ACEStepClient: Failed to parse result JSON");
                            }
                        } else {
                            ACE_LOG_ERROR("ACEStepClient: result has no 'result' property");
                        }
                        return true;
                    }
                    else if (status == 2) {
                        // Job failed
                        job->setState(GenerationJob::State::Failed);
                        job->setStatusMessage("Generation failed");
                        return false;
                    }
                    else {
                        // Status 0 = still processing
                        job->setProgress(progress);
                        job->setStatusMessage("Processing...");
                        
                        if (onProgress) {
                            auto cb = onProgress;
                            juce::MessageManager::callAsync([cb, progress]() { cb(progress); });
                        }
                    }
                }
            }
        } else {
            ACE_LOG_WARN("ACEStepClient: No 'data' property in response");
        }

        wait(2000);
        attempt++;
    }

    return false;
}

inline bool ACEStepClient::downloadAudio(std::shared_ptr<GenerationJob> job, const juce::String& url) {
    ACE_LOG_INFO("===========================================");
    ACE_LOG_INFO("downloadAudio START");
    ACE_LOG_INFO("URL: " + url);
    ACE_LOG_INFO("===========================================");
    
    juce::URL audioUrl(url);
    ACE_LOG_INFO("Created URL object, attempting to create input stream...");
    
    auto stream = audioUrl.createInputStream(true);
    
    if (stream == nullptr) {
        ACE_LOG_ERROR("ERROR: Failed to create input stream for URL: " + url);
        return false;
    }

    ACE_LOG_INFO("Input stream created successfully, reading data...");
    juce::MemoryBlock data;
    stream->readIntoMemoryBlock(data);
    ACE_LOG_INFO("Read " + juce::String(data.getSize()) + " bytes");
    
    return saveAudioToFile(job, data, url);
}

inline bool ACEStepClient::downloadAudioFromBase64(std::shared_ptr<GenerationJob> job, const juce::String& base64Data) {
    juce::MemoryOutputStream output;
    
    if (!juce::Base64::convertFromBase64(output, base64Data)) {
        return false;
    }
    
    return saveAudioToFile(job, output.getMemoryBlock(), juce::String());
}

inline bool ACEStepClient::saveAudioToFile(std::shared_ptr<GenerationJob> job, const juce::MemoryBlock& data, const juce::String& downloadUrl) {
    ACE_LOG_INFO("===========================================");
    ACE_LOG_INFO("saveAudioToFile START");
    ACE_LOG_INFO("Data size: " + juce::String(data.getSize()) + " bytes");
    ACE_LOG_INFO("Job ID: " + job->getResponse().jobId);
    
    // Use api_audio directory - same location as Ace-Step server
    juce::String outputDir = "E:\\projects\\daw\\api_audio";
    ACE_LOG_INFO("Output directory: " + outputDir);
    
    // Ensure directory exists
    juce::File dir(outputDir);
    if (!dir.exists()) {
        dir.createDirectory();
    }
    
    // Extract extension from download URL if provided, otherwise default to mp3
    juce::String extension = ".mp3";
    if (downloadUrl.isNotEmpty()) {
        int extPos = downloadUrl.lastIndexOfChar('.');
        if (extPos > 0) {
            juce::String possibleExt = downloadUrl.substring(extPos).toLowerCase();
            if (possibleExt.contains("mp3") || possibleExt.contains("wav") || possibleExt.contains("flac")) {
                extension = possibleExt;
            }
        }
    }
    
    // Use user's requested filename if provided, otherwise fall back to job ID
    juce::String filename = job->getRequest().filename;
    if (filename.isEmpty()) {
        filename = job->getResponse().jobId;
        ACE_LOG_INFO("No user filename provided, using job ID: " + filename);
    } else {
        ACE_LOG_INFO("Using user-requested filename: " + filename);
    }
    
    juce::File outputFile(outputDir + "\\" + filename + extension);
    ACE_LOG_INFO("Output file path: " + outputFile.getFullPathName());
    
    ACE_LOG_INFO("Checking if file can be created...");
    if (!outputFile.create().failed()) {
        ACE_LOG_INFO("File created, attempting to write data...");
        bool written = outputFile.replaceWithData(data.getData(), data.getSize());
        if (written) {
            ACE_LOG_INFO("SUCCESS: Data written to file!");
            GenerationJob::Response resp = job->getResponse();
            resp.audioFilePath = outputFile.getFullPathName();
            resp.success = true;
            job->setResponse(resp);
            ACE_LOG_INFO("Returning true - success!");
            return true;
        } else {
            ACE_LOG_ERROR("ERROR: Failed to write data to file!");
        }
    } else {
        ACE_LOG_ERROR("ERROR: Failed to create output file!");
    }
    
    ACE_LOG_ERROR("Returning false - failure!");
    return false;
}

inline juce::String ACEStepClient::sendRequest(const juce::String& path,
                                                const juce::String& method,
                                                const juce::String& body) {
    juce::URL url(endpoint + path);
    ACE_LOG_INFO("ACEStepClient: Sending request to: " + url.toString(true));
    ACE_LOG_INFO("ACEStepClient: Method: " + method + ", Body: " + body);
    
    std::unique_ptr<juce::InputStream> stream;
    
    if (method == "POST" && body.isNotEmpty()) {
        // Use URL.withPOSTData for POST requests
        juce::URL postUrl = url.withPOSTData(body);
        
        // Add Content-Type header for JSON
        juce::String headers = "Content-Type: application/json";
        
        stream = postUrl.createInputStream(true, nullptr, nullptr, headers, 30000, nullptr, nullptr, 0, juce::String());
    } else {
        stream = url.createInputStream(true);
    }
    
    if (stream == nullptr) {
        ACE_LOG_ERROR("ACEStepClient: Failed to create input stream for: " + url.toString(true));
        return juce::String();
    }
    
    juce::String response = stream->readEntireStreamAsString();
    ACE_LOG_INFO("ACEStepClient: Response received, length: " + juce::String(response.length()));
    return response;
}
