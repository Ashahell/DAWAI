#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include "ACEStepClient.h"
#include "GenerationJob.h"

#ifndef LOG_INFO
#define LOG_INFO(msg)
#endif

#ifndef LOG_ERROR
#define LOG_ERROR(msg)
#endif

#ifndef LOG_WARN
#define LOG_WARN(msg)
#endif

#ifndef LOG_DEBUG
#define LOG_DEBUG(msg)
#endif

#ifndef LOG_TRACE
#define LOG_TRACE(msg)
#endif

class PromptManager : private juce::Thread {
public:
    PromptManager();
    ~PromptManager() override;

    void setACEStepEndpoint(const juce::String& endpoint);
    void setMaxConcurrentJobs(int max) { maxConcurrent = max; }
    void setStoragePath(const juce::String& path);

    juce::String submitJob(const GenerationJob::Request& request,
                          const juce::String& trackId,
                          const juce::String& clipId = "");

    void cancelJob(const juce::String& jobId);
    void retryJob(const juce::String& jobId);

    std::shared_ptr<GenerationJob> getJob(const juce::String& jobId) const;
    bool isServiceAvailable() const;

    int getNumPendingJobs() const;
    int getNumActiveJobs() const;
    int getNumCompletedJobs() const;

    void clearCompletedJobs();

    std::function<void(std::shared_ptr<GenerationJob>)> onJobQueued;
    std::function<void(std::shared_ptr<GenerationJob>)> onJobStarted;
    std::function<void(std::shared_ptr<GenerationJob>)> onJobProgress;
    std::function<void(std::shared_ptr<GenerationJob>)> onJobCompleted;
    std::function<void(std::shared_ptr<GenerationJob>)> onJobFailed;
    std::function<void(std::shared_ptr<GenerationJob>)> onJobCancelled;
    std::function<void(bool)> onServiceAvailabilityChanged;

private:
    void run() override;
    void processQueue();
    void processJob(std::shared_ptr<GenerationJob> job);
    void cleanupJob(std::shared_ptr<GenerationJob> job);

    ACEStepClient client;
    juce::CriticalSection jobLock;
    
    std::map<juce::String, std::shared_ptr<GenerationJob>> jobs;
    std::vector<std::shared_ptr<GenerationJob>> pendingQueue;
    std::vector<std::shared_ptr<GenerationJob>> activeJobs;
    
    int maxConcurrent = 2;
    std::atomic<bool> shouldExit{false};
    std::atomic<bool> serviceAvailable{false};

    juce::String storagePath;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PromptManager)
};

inline PromptManager::PromptManager() {
    juce::File appData(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory));
    storagePath = appData.getChildFile("DAW-AI/GeneratedAudio").getFullPathName();
    
    juce::File storageDir(storagePath);
    if (!storageDir.exists()) {
        storageDir.createDirectory();
    }

    startThread();
}

inline PromptManager::~PromptManager() {
    shouldExit = true;
    stopThread(10000);
}

inline void PromptManager::setACEStepEndpoint(const juce::String& endpoint) {
    client.setEndpoint(endpoint);
}

inline void PromptManager::setStoragePath(const juce::String& path) {
    storagePath = path;
    juce::File storageDir(storagePath);
    if (!storageDir.exists()) {
        storageDir.createDirectory();
    }
}

inline juce::String PromptManager::submitJob(GenerationJob::Request request,
                                            const juce::String& trackId,
                                            const juce::String& clipId) {
    request.trackId = trackId;
    request.clipId = clipId;
    auto job = std::make_shared<GenerationJob>(request);

    {
        juce::ScopedLock lock(jobLock);
        jobs[job->getId()] = job;
        pendingQueue.push_back(job);
    }

    job->setState(GenerationJob::State::Pending);

    if (onJobQueued) {
        onJobQueued(job);
    }

    // Thread will pick up new job on next poll
    return job->getId();
}

inline void PromptManager::cancelJob(const juce::String& jobId) {
    juce::ScopedLock lock(jobLock);
    
    auto it = jobs.find(jobId);
    if (it != jobs.end()) {
        auto job = it->second;
        
        if (job->canCancel()) {
            job->setState(GenerationJob::State::Cancelled);
            
            for (auto it = pendingQueue.begin(); it != pendingQueue.end(); ++it) {
                if ((*it)->getId() == jobId) {
                    pendingQueue.erase(it);
                    break;
                }
            }
            
            client.cancelJob(jobId);
            
            if (onJobCancelled) {
                onJobCancelled(job);
            }
        }
    }
}

inline void PromptManager::retryJob(const juce::String& jobId) {
    juce::ScopedLock lock(jobLock);
    
    auto it = jobs.find(jobId);
    if (it != jobs.end()) {
        auto job = it->second;
        
        if (job->getState() == GenerationJob::State::Failed ||
            job->getState() == GenerationJob::State::Cancelled) {
            
            job->setState(GenerationJob::State::Pending);
            job->setProgress(0.0f);
            pendingQueue.push_back(job);
            
            // Thread will pick up new job on next poll
            
            if (onJobQueued) {
                onJobQueued(job);
            }
        }
    }
}

inline std::shared_ptr<GenerationJob> PromptManager::getJob(const juce::String& jobId) const {
    juce::ScopedLock lock(jobLock);
    auto it = jobs.find(jobId);
    if (it != jobs.end()) {
        return it->second;
    }
    return nullptr;
}

inline bool PromptManager::isServiceAvailable() const {
    return serviceAvailable.load(std::memory_order_acquire);
}

inline int PromptManager::getNumPendingJobs() const {
    juce::ScopedLock lock(jobLock);
    return static_cast<int>(pendingQueue.size());
}

inline int PromptManager::getNumActiveJobs() const {
    juce::ScopedLock lock(jobLock);
    return static_cast<int>(activeJobs.size());
}

inline int PromptManager::getNumCompletedJobs() const {
    juce::ScopedLock lock(jobLock);
    int count = 0;
    for (const auto& pair : jobs) {
        if (pair.second->isFinished()) {
            count++;
        }
    }
    return count;
}

inline void PromptManager::clearCompletedJobs() {
    juce::ScopedLock lock(jobLock);
    
    for (auto it = jobs.begin(); it != jobs.end(); ) {
        if (it->second->isFinished()) {
            it = jobs.erase(it);
        } else {
            ++it;
        }
    }
}

inline void PromptManager::run() {
    while (!shouldExit) {
        serviceAvailable = client.isServiceAvailable();
        
        if (onServiceAvailabilityChanged) {
            onServiceAvailabilityChanged(serviceAvailable);
        }
        
        if (serviceAvailable) {
            processQueue();
        }
        
        wait(1000);
    }
}

inline void PromptManager::processQueue() {
    juce::ScopedLock lock(jobLock);
    
    while (activeJobs.size() < maxConcurrent && !pendingQueue.empty()) {
        auto job = pendingQueue.front();
        pendingQueue.erase(pendingQueue.begin());
        
        job->setState(GenerationJob::State::Queued);
        activeJobs.push_back(job);
        
        if (onJobStarted) {
            onJobStarted(job);
        }
        
        processJob(job);
    }
}

inline void PromptManager::processJob(std::shared_ptr<GenerationJob> job) {
    client.submitJob(job,
        [this, job](float progress) {
            job->setProgress(progress);
            if (onJobProgress) {
                onJobProgress(job);
            }
        },
        [this, job](std::shared_ptr<GenerationJob> completedJob) {
            job->setState(GenerationJob::State::Completed);
            job->setStatusMessage("Generation complete");
            
            cleanupJob(job);
            
            if (onJobCompleted) {
                onJobCompleted(job);
            }
        },
        [this, job](juce::String error) {
            job->setState(GenerationJob::State::Failed);
            job->setStatusMessage(error);
            
            cleanupJob(job);
            
            if (onJobFailed) {
                onJobFailed(job);
            }
        });
}

inline void PromptManager::cleanupJob(std::shared_ptr<GenerationJob> job) {
    juce::ScopedLock lock(jobLock);
    
    for (auto it = activeJobs.begin(); it != activeJobs.end(); ++it) {
        if ((*it)->getId() == job->getId()) {
            activeJobs.erase(it);
            break;
        }
    }
}
