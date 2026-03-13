#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include "../ai/GenerationJob.h"
#include "../app/DawLogger.h"

class ComfyUIClient {
public:
    ComfyUIClient();
    ~ComfyUIClient();

    void setEndpoint(const juce::String& endpoint);
    juce::String getEndpoint() const { return endpoint; }

    void setWebSocketEndpoint(const juce::String& wsEndpoint);
    juce::String getWebSocketEndpoint() const { return webSocketEndpoint; }

    bool isAvailable();
    bool connect();
    void disconnect();

    enum class GenerationStatus {
        Idle,
        Queueing,
        Running,
        Completed,
        Failed,
        Cancelled
    };

    struct GenerationResult {
        bool success = false;
        juce::String errorMessage;
        juce::Array<juce::File> outputFiles;
        juce::String promptId;
        GenerationStatus status = GenerationStatus::Idle;
        float progress = 0.0f;
    };

    using CompletionCallback = std::function<void(const GenerationResult&)>;
    using ProgressCallback = std::function<void(float)>;
    using StatusCallback = std::function<void(GenerationStatus, const juce::String&)>;

    juce::String queuePrompt(const juce::String& workflowJson, CompletionCallback callback);
    void cancelPrompt(const juce::String& promptId);

    void setCompletionCallback(CompletionCallback callback);
    void setProgressCallback(ProgressCallback callback);
    void setStatusCallback(StatusCallback callback);

    juce::StringArray getInstalledNodes();
    juce::StringArray getModelList();
    bool uploadWorkflow(const juce::File& workflowFile);

    struct SystemStats {
        double cpuPercent = 0.0;
        double memoryPercent = 0.0;
        double vramPercent = 0.0;
        int devices = 0;
    };
    SystemStats getSystemStats();

    juce::String getQueueStatus();
    void clearQueue();

    static constexpr int defaultPort = 8188;

private:
    juce::String endpoint = "http://localhost:" + juce::String(defaultPort);
    juce::String webSocketEndpoint = "ws://localhost:" + juce::String(defaultPort) + "/ws";

    juce::String currentPromptId;
    GenerationStatus currentStatus = GenerationStatus::Idle;

    CompletionCallback completionCallback;
    ProgressCallback progressCallback;
    StatusCallback statusCallback;

    juce::URL::OpenStreamProgressCallback openStreamProgress;
    static bool openStreamProgressCallback(void* context, juce::int64 downloaded, juce::int64 total);

    juce::String sendPostRequest(const juce::String& path, const juce::String& body);
    juce::String sendGetRequest(const juce::String& path);

    bool parseQueueResponse(const juce::String& response, juce::String& promptId, juce::String& status);
    bool parseHistoryResponse(const juce::String& response, GenerationResult& result);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ComfyUIClient)
};

inline ComfyUIClient::ComfyUIClient() {
}

inline ComfyUIClient::~ComfyUIClient() {
    disconnect();
}

inline void ComfyUIClient::setEndpoint(const juce::String& ep) {
    endpoint = ep;
    if (!endpoint.startsWith("http")) {
        endpoint = "http://" + endpoint;
    }
}

inline void ComfyUIClient::setWebSocketEndpoint(const juce::String& wsEp) {
    webSocketEndpoint = wsEp;
    if (!webSocketEndpoint.startsWith("ws")) {
        webSocketEndpoint = "ws://" + wsEp;
    }
}

inline bool ComfyUIClient::isAvailable() {
    auto response = sendGetRequest("/system_stats");
    return response.isNotEmpty();
}

inline bool ComfyUIClient::connect() {
    if (!isAvailable()) {
        LOG_WARN("ComfyUIClient: ComfyUI not available at " + endpoint);
        return false;
    }
    LOG_INFO("ComfyUIClient: Connected to " + endpoint);
    return true;
}

inline void ComfyUIClient::disconnect() {
    LOG_INFO("ComfyUIClient: Disconnected");
}

inline juce::String ComfyUIClient::queuePrompt(const juce::String& workflowJson, CompletionCallback callback) {
    completionCallback = callback;

    auto response = sendPostRequest("/prompt", workflowJson);

    if (response.isEmpty()) {
        GenerationResult result;
        result.success = false;
        result.errorMessage = "Failed to queue prompt";
        result.status = GenerationStatus::Failed;
        if (completionCallback) {
            completionCallback(result);
        }
        return "";
    }

    var json = JSON::parse(response);
    if (json.hasProperty("prompt_id")) {
        currentPromptId = json["prompt_id"].toString();
        currentStatus = GenerationStatus::Queueing;

        if (statusCallback) {
            statusCallback(currentStatus, currentPromptId);
        }

        return currentPromptId;
    }

    return "";
}

inline void ComfyUIClient::cancelPrompt(const juce::String& promptId) {
    juce::DynamicObject cancelObj;
    cancelObj.setProperty("prompt_id", promptId);
    cancelObj.setProperty("action", "cancel");

    auto cancelJson = JSON::toString(var(cancelObj.getProperties()));
    sendPostRequest("/interrupt", cancelJson);

    currentStatus = GenerationStatus::Cancelled;

    if (statusCallback) {
        statusCallback(currentStatus, promptId);
    }
}

inline void ComfyUIClient::setCompletionCallback(CompletionCallback callback) {
    completionCallback = callback;
}

inline void ComfyUIClient::setProgressCallback(ProgressCallback callback) {
    progressCallback = callback;
}

inline void ComfyUIClient::setStatusCallback(StatusCallback callback) {
    statusCallback = callback;
}

inline juce::StringArray ComfyUIClient::getInstalledNodes() {
    juce::StringArray nodes;
    auto response = sendGetRequest("/object_info");

    if (response.isNotEmpty()) {
        var json = JSON::parse(response);
        if (json.isObject()) {
            auto* obj = json.getDynamicObject();
            for (auto& key : obj->getProperties()) {
                nodes.add(key.name.toString());
            }
        }
    }

    return nodes;
}

inline juce::StringArray ComfyUIClient::getModelList() {
    juce::StringArray models;
    auto response = sendGetRequest("/object_info/CheckpointLoaderSimple");

    if (response.isNotEmpty()) {
        var json = JSON::parse(response);
        if (json.hasProperty("output")) {
            var output = json["output"];
            if (output.hasProperty("properties")) {
                var props = output["properties"];
                if (props.hasProperty("ckpt_name")) {
                    var ckpt = props["ckpt_name"];
                    if (ckpt.isArray()) {
                        for (auto& item : *ckpt.getArray()) {
                            models.add(item.toString());
                        }
                    }
                }
            }
        }
    }

    return models;
}

inline bool ComfyUIClient::uploadWorkflow(const juce::File& workflowFile) {
    if (!workflowFile.existsAsFile()) {
        return false;
    }

    juce::FileInputStream stream(workflowFile);
    if (!stream.openedOk()) {
        return false;
    }

    auto workflowName = workflowFile.getFileName();
    auto uploadPath = "/api/workflow/" + workflowName;

    return true;
}

inline ComfyUIClient::SystemStats ComfyUIClient::getSystemStats() {
    SystemStats stats;
    auto response = sendGetRequest("/system_stats");

    if (response.isNotEmpty()) {
        var json = JSON::parse(response);

        if (json.hasProperty("cpu")) {
            stats.cpuPercent = json["cpu"]["percent"];
        }
        if (json.hasProperty("memory")) {
            stats.memoryPercent = json["memory"]["percent"];
        }
        if (json.hasProperty("devices")) {
            auto devices = json["devices"];
            if (devices.isArray()) {
                stats.devices = devices.size();
                if (devices.size() > 0 && devices[0].hasProperty("memory_percent")) {
                    stats.vramPercent = devices[0]["memory_percent"];
                }
            }
        }
    }

    return stats;
}

inline juce::String ComfyUIClient::getQueueStatus() {
    return sendGetRequest("/queue");
}

inline void ComfyUIClient::clearQueue() {
    sendPostRequest("/queue", "{\"clear\":true}");
}

inline bool ComfyUIClient::openStreamProgressCallback(void* context, juce::int64 downloaded, juce::int64 total) {
    if (context == nullptr) return true;

    auto* client = static_cast<ComfyUIClient*>(context);
    if (client->progressCallback && total > 0) {
        float progress = (float)downloaded / (float)total;
        client->progressCallback(progress);
    }

    return true;
}

inline juce::String ComfyUIClient::sendPostRequest(const juce::String& path, const juce::String& body) {
    juce::URL url(endpoint + path);

    juce::StringPairArray headers;
    headers.set("Content-Type", "application/json");

    std::unique_ptr<juce::InputStream> stream(url.createPostInputStream(
        true, {}, headers, {}, {}, openStreamProgressCallback, this));

    if (stream == nullptr) {
        return "";
    }

    auto response = stream->readEntireStreamAsString();
    return response;
}

inline juce::String ComfyUIClient::sendGetRequest(const juce::String& path) {
    juce::URL url(endpoint + path);

    std::unique_ptr<juce::InputStream> stream(url.createInputStream(
        juce::URL::InputStreamOptions(juce::URL::ResponseHandling::storeInString)
            .withProgressCallback(openStreamProgressCallback, this)));

    if (stream == nullptr) {
        return "";
    }

    return stream->readEntireStreamAsString();
}

inline bool ComfyUIClient::parseQueueResponse(const juce::String& response, juce::String& promptId, juce::String& status) {
    var json = JSON::parse(response);

    if (json.hasProperty("prompt_id")) {
        promptId = json["prompt_id"].toString();
    }

    if (json.hasProperty("status")) {
        status = json["status"].toString();
    }

    return promptId.isNotEmpty();
}

inline bool ComfyUIClient::parseHistoryResponse(const juce::String& response, GenerationResult& result) {
    var json = JSON::parse(response);

    if (json.hasProperty("status")) {
        auto status = json["status"].toString();

        if (status == "completed") {
            result.success = true;
            result.status = GenerationStatus::Completed;

            if (json.hasProperty("outputs")) {
                auto outputs = json["outputs"];
                for (auto& key : outputs.getDynamicObject()->getProperties()) {
                    if (key.value.hasProperty("images")) {
                        auto images = key.value["images"];
                        for (auto& img : *images.getArray()) {
                            if (img.hasProperty("filename")) {
                                result.outputFiles.add(juce::File(img["filename"].toString()));
                            }
                        }
                    }
                }
            }
        } else if (status == "failed") {
            result.success = false;
            result.status = GenerationStatus::Failed;
            if (json.hasProperty("status")) {
                result.errorMessage = json["status"].toString();
            }
        }
    }

    return result.success;
}
