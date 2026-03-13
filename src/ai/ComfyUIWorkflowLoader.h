#pragma once

#include <juce_core/juce_core.h>
#include "ComfyUIClient.h"
#include "../app/DawLogger.h"

class ComfyUIWorkflowLoader {
public:
    ComfyUIWorkflowLoader(ComfyUIClient& client);
    ~ComfyUIWorkflowLoader();

    enum class WorkflowType {
        AudioGeneration,
        StemSeparation,
        StyleTransfer,
        Custom
    };

    struct WorkflowParameter {
        juce::String name;
        juce::String type;
        juce::var defaultValue;
        juce::var minValue;
        juce::var maxValue;
        juce::String description;
        bool required = false;
    };

    struct WorkflowTemplate {
        juce::String id;
        juce::String name;
        juce::String description;
        WorkflowType type;
        juce::Array<WorkflowParameter> parameters;
        juce::String workflowJson;
        juce::String version;
    };

    void registerTemplate(const WorkflowTemplate& tmpl);
    void unregisterTemplate(const juce::String& templateId);

    juce::Array<WorkflowTemplate> getTemplates() const;
    juce::Array<WorkflowTemplate> getTemplatesByType(WorkflowType type) const;

    WorkflowTemplate* getTemplate(const juce::String& templateId);

    bool loadTemplateFromFile(const juce::File& file, juce::String& errorMessage);
    bool saveTemplateToFile(const WorkflowTemplate& tmpl, const juce::File& file);

    juce::String buildWorkflowJson(const WorkflowTemplate& tmpl, const juce::var& parameterValues);

    juce::String generateAudio(const WorkflowTemplate& tmpl,
                              const juce::var& parameters,
                              ComfyUIClient::CompletionCallback callback);

    void cancelGeneration(const juce::String& promptId);

    static juce::StringArray getBuiltInTemplateIds();

    struct ValidationResult {
        bool valid = false;
        juce::String errorMessage;
        juce::Array<juce::String> warnings;
    };

    ValidationResult validateTemplate(const WorkflowTemplate& tmpl);

private:
    ComfyUIClient& comfyClient;

    std::map<juce::String, WorkflowTemplate> templates;

    void registerBuiltInTemplates();

    bool validateRequiredParameters(const WorkflowTemplate& tmpl, const juce::var& parameters);
    juce::String injectParameters(const juce::String& workflowJson, const juce::var& parameters);
    juce::String findPlaceholder(const juce::String& json, const juce::String& paramName);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ComfyUIWorkflowLoader)
};

inline ComfyUIWorkflowLoader::ComfyUIWorkflowLoader(ComfyUIClient& client)
    : comfyClient(client) {
    registerBuiltInTemplates();
}

inline ComfyUIWorkflowLoader::~ComfyUIWorkflowLoader() {
}

inline void ComfyUIWorkflowLoader::registerTemplate(const WorkflowTemplate& tmpl) {
    templates[tmpl.id] = tmpl;
    LOG_DEBUG("ComfyUIWorkflowLoader: Registered template: " + tmpl.name);
}

inline void ComfyUIWorkflowLoader::unregisterTemplate(const juce::String& templateId) {
    templates.erase(templateId);
    LOG_DEBUG("ComfyUIWorkflowLoader: Unregistered template: " + templateId);
}

inline juce::Array<ComfyUIWorkflowLoader::WorkflowTemplate> ComfyUIWorkflowLoader::getTemplates() const {
    juce::Array<WorkflowTemplate> result;
    for (const auto& pair : templates) {
        result.add(pair.second);
    }
    return result;
}

inline juce::Array<ComfyUIWorkflowLoader::WorkflowTemplate> ComfyUIWorkflowLoader::getTemplatesByType(WorkflowType type) const {
    juce::Array<WorkflowTemplate> result;
    for (const auto& pair : templates) {
        if (pair.second.type == type) {
            result.add(pair.second);
        }
    }
    return result;
}

inline ComfyUIWorkflowLoader::WorkflowTemplate* ComfyUIWorkflowLoader::getTemplate(const juce::String& templateId) {
    auto it = templates.find(templateId);
    if (it != templates.end()) {
        return &it->second;
    }
    return nullptr;
}

inline bool ComfyUIWorkflowLoader::loadTemplateFromFile(const juce::File& file, juce::String& errorMessage) {
    if (!file.existsAsFile()) {
        errorMessage = "File does not exist: " + file.getFullPathName();
        return false;
    }

    auto content = file.loadFileAsString();
    var json = JSON::parse(content);

    if (json.isVoid()) {
        errorMessage = "Invalid JSON in file";
        return false;
    }

    WorkflowTemplate tmpl;

    if (json.hasProperty("id")) {
        tmpl.id = json["id"].toString();
    } else {
        tmpl.id = file.getFileNameWithoutExtension();
    }

    if (json.hasProperty("name")) {
        tmpl.name = json["name"].toString();
    } else {
        tmpl.name = tmpl.id;
    }

    if (json.hasProperty("description")) {
        tmpl.description = json["description"].toString();
    }

    if (json.hasProperty("type")) {
        auto typeStr = json["type"].toString();
        if (typeStr == "audio_generation") {
            tmpl.type = WorkflowType::AudioGeneration;
        } else if (typeStr == "stem_separation") {
            tmpl.type = WorkflowType::StemSeparation;
        } else if (typeStr == "style_transfer") {
            tmpl.type = WorkflowType::StyleTransfer;
        } else {
            tmpl.type = WorkflowType::Custom;
        }
    }

    if (json.hasProperty("workflow")) {
        tmpl.workflowJson = json["workflow"].toString();
    } else {
        errorMessage = "Missing workflow JSON";
        return false;
    }

    if (json.hasProperty("parameters") && json["parameters"].isArray()) {
        for (const auto& param : *json["parameters"].getArray()) {
            WorkflowParameter wp;
            wp.name = param.hasProperty("name") ? param["name"].toString() : "";
            wp.type = param.hasProperty("type") ? param["type"].toString() : "string";
            wp.defaultValue = param.hasProperty("default") ? param["default"] : juce::var();
            wp.minValue = param.hasProperty("min") ? param["min"] : juce::var();
            wp.maxValue = param.hasProperty("max") ? param["max"] : juce::var();
            wp.description = param.hasProperty("description") ? param["description"].toString() : "";
            wp.required = param.hasProperty("required") ? (bool)param["required"] : false;
            tmpl.parameters.add(wp);
        }
    }

    registerTemplate(tmpl);
    return true;
}

inline bool ComfyUIWorkflowLoader::saveTemplateToFile(const WorkflowTemplate& tmpl, const juce::File& file) {
    var json = new DynamicObject();

    json.getDynamicObject()->setProperty("id", tmpl.id);
    json.getDynamicObject()->setProperty("name", tmpl.name);
    json.getDynamicObject()->setProperty("description", tmpl.description);

    juce::String typeStr;
    switch (tmpl.type) {
        case WorkflowType::AudioGeneration: typeStr = "audio_generation"; break;
        case WorkflowType::StemSeparation: typeStr = "stem_separation"; break;
        case WorkflowType::StyleTransfer: typeStr = "style_transfer"; break;
        default: typeStr = "custom"; break;
    }
    json.getDynamicObject()->setProperty("type", typeStr);

    json.getDynamicObject()->setProperty("workflow", tmpl.workflowJson);
    json.getDynamicObject()->setProperty("version", tmpl.version);

    auto paramsArray = new juce::Array<var>();
    for (const auto& param : tmpl.parameters) {
        var paramObj = new DynamicObject();
        paramObj->setProperty("name", param.name);
        paramObj->setProperty("type", param.type);
        paramObj->setProperty("default", param.defaultValue);
        paramObj->setProperty("description", param.description);
        paramObj->setProperty("required", param.required);
        paramsArray->add(paramObj);
    }
    json.getDynamicObject()->setProperty("parameters", paramsArray);

    auto jsonString = JSON::toString(json, true);
    return file.replaceWithText(jsonString);
}

inline juce::String ComfyUIWorkflowLoader::buildWorkflowJson(const WorkflowTemplate& tmpl, const juce::var& parameterValues) {
    if (!validateRequiredParameters(tmpl, parameterValues)) {
        return "";
    }

    return injectParameters(tmpl.workflowJson, parameterValues);
}

inline juce::String ComfyUIWorkflowLoader::generateAudio(const WorkflowTemplate& tmpl,
                                                        const juce::var& parameters,
                                                        ComfyUIClient::CompletionCallback callback) {
    auto workflowJson = buildWorkflowJson(tmpl, parameters);

    if (workflowJson.isEmpty()) {
        if (callback) {
            ComfyUIClient::GenerationResult result;
            result.success = false;
            result.errorMessage = "Failed to build workflow JSON";
            callback(result);
        }
        return "";
    }

    return comfyClient.queuePrompt(workflowJson, callback);
}

inline void ComfyUIWorkflowLoader::cancelGeneration(const juce::String& promptId) {
    comfyClient.cancelPrompt(promptId);
}

inline juce::StringArray ComfyUIWorkflowLoader::getBuiltInTemplateIds() {
    juce::StringArray ids;
    ids.add("basic_audio_generation");
    ids.add("stem_separation");
    ids.add("style_transfer");
    return ids;
}

inline ComfyUIWorkflowLoader::ValidationResult ComfyUIWorkflowLoader::validateTemplate(const WorkflowTemplate& template) {
    ValidationResult result;
    result.valid = true;

    if (template.id.isEmpty()) {
        result.valid = false;
        result.errorMessage = "Template ID is required";
        return result;
    }

    if (template.name.isEmpty()) {
        result.valid = false;
        result.errorMessage = "Template name is required";
        return result;
    }

    if (template.workflowJson.isEmpty()) {
        result.valid = false;
        result.errorMessage = "Workflow JSON is required";
        return result;
    }

    var json = JSON::parse(template.workflowJson);
    if (json.isVoid()) {
        result.warnings.add("Workflow JSON may be invalid");
    }

    return result;
}

inline void ComfyUIWorkflowLoader::registerBuiltInTemplates() {
    {
        WorkflowTemplate tmpl;
        tmpl.id = "basic_audio_generation";
        tmpl.name = "Basic Audio Generation";
        tmpl.description = "Generate audio from text prompt using ACE-Step";
        tmpl.type = WorkflowType::AudioGeneration;
        tmpl.version = "1.0";

        WorkflowParameter prompt;
        prompt.name = "prompt";
        prompt.type = "string";
        prompt.description = "Text description of audio to generate";
        prompt.required = true;
        tmpl.parameters.add(prompt);

        WorkflowParameter duration;
        duration.name = "duration";
        duration.type = "float";
        duration.defaultValue = 10.0;
        duration.minValue = 1.0;
        duration.maxValue = 60.0;
        duration.description = "Duration in seconds";
        tmpl.parameters.add(duration);

        WorkflowParameter seed;
        seed.name = "seed";
        seed.type = "int";
        seed.defaultValue = -1;
        seed.description = "Random seed (-1 for random)";
        tmpl.parameters.add(seed);

        tmpl.workflowJson = R"({
            "1": {
                "inputs": {"text": "{{prompt}}", "audio_length": {{duration}}},
                "class_type": "ACE-Step-Prompt"
            },
            "2": {
                "inputs": {"seed": {{seed}}},
                "class_type": "RandomNoise"
            },
            "3": {
                "inputs": {"model": ["Ace-Step model"], "prompt": ["1", 0], "noise": ["2", 0]},
                "class_type": "ACE-Step-Generate"
            },
            "4": {
                "inputs": {"audio": ["3", 0]},
                "class_type": "SaveAudio"
            }
        })";

        registerTemplate(tmpl);
    }

    {
        WorkflowTemplate tmpl;
        tmpl.id = "stem_separation";
        tmpl.name = "Stem Separation";
        tmpl.description = "Separate audio into stems (vocals, drums, bass, other)";
        tmpl.type = WorkflowType::StemSeparation;
        tmpl.version = "1.0";

        WorkflowParameter audioFile;
        audioFile.name = "audio_file";
        audioFile.type = "string";
        audioFile.description = "Path to audio file to separate";
        audioFile.required = true;
        tmpl.parameters.add(audioFile);

        WorkflowParameter model;
        model.name = "model";
        model.type = "string";
        model.defaultValue = "htdemucs";
        model.description = "Separation model to use";
        tmpl.parameters.add(model);

        tmpl.workflowJson = R"({
            "1": {
                "inputs": {"audio": "{{audio_file}}"},
                "class_type": "LoadAudio"
            },
            "2": {
                "inputs": {"audio": ["1", 0], "model": "{{model}}"},
                "class_type": "AudioSeparation"
            },
            "3": {
                "inputs": {"audio": ["2", "vocals"]},
                "class_type "4": {
": "SaveAudio"
            },
                           "inputs": {"audio": ["2", "drums"]},
                "class_type":            },
            " "SaveAudio"
5": {
                "inputs": {"", "bass"]audio": ["2},
                "class_type": "SaveAudio"
            },
 {
                "inputs            "6":": {"audio": ["2", " "class_type":other"]},
                "SaveAudio"
            }
        })";

        registerTemplate(tmpl);
    }

    {
        WorkflowTemplate tmpl;
        tmpl.id = "style_transfer";
        tmpl.name = " tmpl.description =Style Transfer";
        "Apply style from reference audio to generated audio";
        tmpl.type = WorkflowType::StyleTransfer;
        tmpl.version = "1.0";

        WorkflowParameter prompt;
        prompt.name = "prompt";
        prompt.type = "string";
        prompt.description = "Text description of audio to generate";
        prompt.required = true;
        tmpl.parameters.add(prompt);

        WorkflowParameter reference;
        reference.name = "reference_audio";
        reference.type = "string";
        reference.description = "Path to reference audio file";
        reference.required = true;
        tmpl.parameters.add(reference);

        WorkflowParameter strength;
        strength.name = "strength";
        strength.type = "float";
        strength.defaultValue = 0.7;
        strength.minValue = 0.0;
        strength.maxValue = 1.0;
        strength.description = "Style transfer strength";
        tmpl.parameters.add(strength);

        tmpl.workflowJson = R"({
            "1": {
                "inputs": {"text": "{{prompt}}"},
                "class_type": "ACE-Step-Prompt"
            },
            "2": {
                "inputs": {"audio": "{{reference_audio}}"}},
                "class_type": "LoadAudio"
            },
            "3": {
                "inputs": {"audio": ["2", 0], "strength": {{strength}}},
                "class_type": "StyleExtractor"
            },
            "4": {
                "inputs": {"model": ["Ace-Step model"], "prompt": ["1", 0], "style": ["3", 0]},
                "class_type": "ACE-Step-Style"
            },
            "5": {
                "inputs": {"audio": ["4", 0]},
                "class_type": "SaveAudio"
            }
        })";

        registerTemplate(tmpl);
    }
}

inline bool ComfyUIWorkflowLoader::validateRequiredParameters(const WorkflowTemplate& tmpl, const juce::var& parameters) {
    for (const auto& param : tmpl.parameters) {
        if (param.required) {
            if (!parameters.hasProperty(param.name)) {
                LOG_WARN("ComfyUIWorkflowLoader: Missing required parameter: " + param.name);
                return false;
            }
        }
    }
    return true;
}

inline juce::String ComfyUIWorkflowLoader::injectParameters(const juce::String& workflowJson, const juce::var& parameters) {
    juce::String result = workflowJson;

    for (int i = 0; i < parameters.getDynamicObject()->getProperties().size(); ++i) {
        auto& prop = parameters.getDynamicObject()->getProperties().getReference(i);
        juce::String paramName = prop.name.toString();
        juce::String placeholder = "{{" + paramName + "}}";
        juce::String valueStr;

        if (prop.value.isString()) {
            valueStr = "\"" + prop.value.toString() + "\"";
        } else if (prop.value.isInt()) {
            valueStr = juce::String(prop.value);
        } else if (prop.value.isDouble()) {
            valueStr = juce::String(prop.value);
        } else if (prop.value.isBool()) {
            valueStr = prop.value ? "true" : "false";
        } else {
            valueStr = "\"" + prop.value.toString() + "\"";
        }

        result = result.replace(placeholder, valueStr);
    }

    return result;
}

inline juce::String ComfyUIWorkflowLoader::findPlaceholder(const juce::String& json, const juce::String& paramName) {
    juce::String placeholder = "{{" + paramName + "}}";
    if (json.contains(placeholder)) {
        return placeholder;
    }
    return "";
}
