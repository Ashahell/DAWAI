#pragma once
#ifdef JUCE_UNIT_TESTS
#include <functional>
#include <memory>
#include <vector>
#include <juce_core/juce_core.h>

class MockAcesStepClient {
public:
    using ProgressCb = std::function<void(float)>;
    using CompleteCb = std::function<void(std::shared_ptr<void>)>;
    using ErrorCb = std::function<void(const juce::String&)>;

    struct CallbackLog {
        std::vector<float> progress;
        bool completed = false;
        bool errored = false;
        juce::String errorMessage;
    } log;

    void submitJob(std::shared_ptr<void> job, ProgressCb onProgress, CompleteCb onComplete, ErrorCb onError) {
        onProgress_cb = [this, &log, onProgress](float p){ log.progress.push_back(p); if (onProgress) onProgress(p); };
        onComplete_cb = [this, &log, onComplete](std::shared_ptr<void> j){ log.completed = true; if (onComplete) onComplete(j); };
        onError_cb = [this, &log, onError](const juce::String& e){ log.errored = true; log.errorMessage = e; if (onError) onError(e); };
    }

    void triggerProgress(float p) { if (onProgress_cb) onProgress_cb(p); }
    void triggerComplete(std::shared_ptr<void> j) { if (onComplete_cb) onComplete_cb(j); }
    void triggerError(const juce::String& err) { if (onError_cb) onError_cb(err); }
    const CallbackLog& getLog() const { return log; }
    void cancelJob() { if (onError_cb) onError_cb("cancelled"); if (onComplete_cb) onComplete_cb(nullptr); }

private:
    ProgressCb onProgress_cb;
    CompleteCb onComplete_cb;
    ErrorCb onError_cb;
};

#else
class MockAcesStepClient {
public:
    void submitJob(void* /*job*/, void* /*onProgress*/, void* /*onComplete*/, void* /*onError*/) {}
};
#endif
