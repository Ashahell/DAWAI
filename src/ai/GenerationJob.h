#pragma once

#include <juce_core/juce_core.h>
#include <atomic>
#include <memory>

class GenerationJob : public std::enable_shared_from_this<GenerationJob> {
public:
    enum class State {
        Pending,
        Queued,
        Processing,
        Completed,
        Failed,
        Cancelled
    };

    enum class Priority {
        Low = 0,
        Normal = 1,
        High = 2,
        Critical = 3
    };

    struct Request {
        juce::String prompt;
        double duration = 30.0;
        int bpm = 120;
        juce::String task = "text2music";
        juce::String stemClass = "full";
        juce::String model = "acestep-v15-turbo";
        juce::String trackId;
        juce::String clipId;
        juce::String filename;  // User-requested filename (without extension)
    };

    struct Response {
        bool success = false;
        juce::String jobId;
        juce::String audioFilePath;
        juce::String errorMessage;
        int httpStatusCode = 0;
    };

    explicit GenerationJob(const Request& request);
    ~GenerationJob();

    const juce::String& getId() const { return jobId; }
    const Request& getRequest() const { return request; }
    
    State getState() const { return state.load(std::memory_order_acquire); }
    Priority getPriority() const { return priority.load(); }
    
    float getProgress() const { return progress.load(std::memory_order_acquire); }
    const juce::String& getStatusMessage() const { return statusMessage; }
    
    const Response& getResponse() const { return response; }
    
    juce::Time getCreatedTime() const { return createdTime; }
    juce::Time getStartedTime() const { return startedTime; }
    juce::Time getCompletedTime() const { return completedTime; }

    void setState(State newState);
    void setProgress(float progressValue);
    void setStatusMessage(const juce::String& message);
    void setResponse(const Response& resp);
    
    void setPriority(Priority p) { priority = p; }

    bool isActive() const;
    bool isFinished() const;
    bool canCancel() const;

    juce::String stateToString() const;
    static juce::String stateToString(State state);

private:
    juce::String jobId;
    Request request;
    std::atomic<State> state;
    std::atomic<float> progress;
    std::atomic<Priority> priority;
    
    juce::String statusMessage;
    Response response;
    
    juce::Time createdTime;
    juce::Time startedTime;
    juce::Time completedTime;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GenerationJob)
};

inline GenerationJob::GenerationJob(const Request& req)
    : jobId(juce::Uuid().toString())
    , request(req)
    , state(State::Pending)
    , progress(0.0f)
    , priority(Priority::Normal)
    , createdTime(juce::Time::getCurrentTime())
{
}

inline GenerationJob::~GenerationJob() {
}

inline void GenerationJob::setState(State newState) {
    State oldState = state.exchange(newState, std::memory_order_release);
    
    if (newState == State::Processing && oldState != State::Processing) {
        startedTime = juce::Time::getCurrentTime();
    }
    
    if (newState == State::Completed || newState == State::Failed || newState == State::Cancelled) {
        completedTime = juce::Time::getCurrentTime();
    }
}

inline void GenerationJob::setProgress(float progressValue) {
    progress.store(juce::jlimit(0.0f, 1.0f, progressValue), std::memory_order_release);
}

inline void GenerationJob::setStatusMessage(const juce::String& message) {
    statusMessage = message;
}

inline void GenerationJob::setResponse(const Response& resp) {
    response = resp;
}

inline bool GenerationJob::isActive() const {
    State s = state.load(std::memory_order_acquire);
    return s == State::Pending || s == State::Queued || s == State::Processing;
}

inline bool GenerationJob::isFinished() const {
    State s = state.load(std::memory_order_acquire);
    return s == State::Completed || s == State::Failed || s == State::Cancelled;
}

inline bool GenerationJob::canCancel() const {
    State s = state.load(std::memory_order_acquire);
    return s == State::Pending || s == State::Queued;
}

inline juce::String GenerationJob::stateToString() const {
    return stateToString(state.load(std::memory_order_acquire));
}

inline juce::String GenerationJob::stateToString(State state) {
    switch (state) {
        case State::Pending:    return "Pending";
        case State::Queued:     return "Queued";
        case State::Processing: return "Processing";
        case State::Completed:  return "Completed";
        case State::Failed:     return "Failed";
        case State::Cancelled:  return "Cancelled";
    }
    return "Unknown";
}
