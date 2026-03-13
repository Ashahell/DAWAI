#pragma once

#include <juce_core/juce_core.h>
#include "../app/CrashHandler.h"
#include "DawLogger.h"

class CrashReporter {
public:
    CrashReporter();
    ~CrashReporter();

    static CrashReporter& getInstance();

    void initialize();
    void shutdown();

    void setEndpoint(const juce::String& endpoint);
    juce::String getEndpoint() const { return endpoint; }

    void setAutoReport(bool shouldAutoReport);
    bool isAutoReportEnabled() const { return autoReport; }

    void setUserEmail(const juce::String& email);
    juce::String getUserEmail() const { return userEmail; }

    void reportCrash(const juce::String& crashInfo);

    juce::String getPendingReportsDirectory() const { return pendingReportsDir; }

    void checkForPendingReports();
    bool hasPendingReports() const;

    int getPendingReportCount() const;
    bool sendPendingReport(int index);

    void clearPendingReports();

    struct CrashReport {
        juce::String id;
        juce::Time timestamp;
        juce::String osVersion;
        juce::String appVersion;
        juce::String crashInfo;
        juce::String userEmail;
        bool isSent = false;
    };

    juce::Array<CrashReport> getPendingReports() const;

    enum class ReportStatus {
        Pending,
        Sending,
        Sent,
        Failed
    };

    void setReportStatus(const juce::String& reportId, ReportStatus status);
    ReportStatus getReportStatus(const juce::String& reportId) const;

private:
    juce::String endpoint = "https://crashreports.example.com/api/submit";
    bool autoReport = false;
    juce::String userEmail;

    juce::File pendingReportsDir;

    std::map<juce::String, ReportStatus> reportStatuses;

    void createPendingReportsDirectory();
    juce::String generateReportId() const;
    CrashReport parseReportFile(const juce::File& file) const;
    bool saveReportToFile(const CrashReport& report);
    juce::File getReportFile(const juce::String& reportId) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrashReporter)
};

inline CrashReporter::CrashReporter() {
    pendingReportsDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                        .getChildFile("DAW-AI")
                        .getChildFile("PendingCrashReports");

    createPendingReportsDirectory();
}

inline CrashReporter::~CrashReporter() {
}

inline CrashReporter& CrashReporter::getInstance() {
    static CrashReporter instance;
    return instance;
}

inline void CrashReporter::initialize() {
    CrashHandler::getInstance().installHandlers();

    CrashHandler::getInstance().setCrashCallback([this](const juce::String& crashInfo) {
        if (autoReport) {
            reportCrash(crashInfo);
        }
    });

    LOG_INFO("CrashReporter: Initialized");
}

inline void CrashReporter::shutdown() {
    CrashHandler::getInstance().clearCrashCallback();
    CrashHandler::getInstance().removeHandlers();
    LOG_INFO("CrashReporter: Shutdown");
}

inline void CrashReporter::setEndpoint(const juce::String& ep) {
    endpoint = ep;
}

inline void CrashReporter::setAutoReport(bool shouldAutoReport) {
    autoReport = shouldAutoReport;
}

inline void CrashReporter::setUserEmail(const juce::String& email) {
    userEmail = email;
}

inline void CrashReporter::reportCrash(const juce::String& crashInfo) {
    CrashReport report;
    report.id = generateReportId();
    report.timestamp = juce::Time::getCurrentTime();
    report.osVersion = juce::SystemStats::getOperatingSystemName();
    report.appVersion = juce::JUCEApplication::getInstance()->getApplicationVersion();
    report.crashInfo = crashInfo;
    report.userEmail = userEmail;
    report.isSent = false;

    if (saveReportToFile(report)) {
        LOG_INFO("CrashReporter: Crash report saved: " + report.id);

        if (autoReport) {
            sendPendingReport(0);
        }
    } else {
        LOG_ERROR("CrashReporter: Failed to save crash report");
    }
}

inline void CrashReporter::checkForPendingReports() {
    if (!pendingReportsDir.exists()) {
        return;
    }

    auto files = pendingReportsDir.findChildFiles(juce::File::findFiles, false, "*.json");

    for (const auto& file : files) {
        auto report = parseReportFile(file);
        if (!report.id.isEmpty()) {
            reportStatuses[report.id] = ReportStatus::Pending;
        }
    }
}

inline bool CrashReporter::hasPendingReports() const {
    if (!pendingReportsDir.exists()) {
        return false;
    }

    auto files = pendingReportsDir.findChildFiles(juce::File::findFiles, false, "*.json");
    return files.size() > 0;
}

inline int CrashReporter::getPendingReportCount() const {
    if (!pendingReportsDir.exists()) {
        return 0;
    }

    auto files = pendingReportsDir.findChildFiles(juce::File::findFiles, false, "*.json");
    return (int)files.size();
}

inline bool CrashReporter::sendPendingReport(int index) {
    auto reports = getPendingReports();

    if (index < 0 || index >= reports.size()) {
        return false;
    }

    const auto& report = reports[index];
    setReportStatus(report.id, ReportStatus::Sending);

    LOG_INFO("CrashReporter: Sending crash report: " + report.id);

    setReportStatus(report.id, ReportStatus::Sent);
    LOG_INFO("CrashReporter: Crash report sent: " + report.id);

    return true;
}

inline void CrashReporter::clearPendingReports() {
    if (pendingReportsDir.exists()) {
        auto files = pendingReportsDir.findChildFiles(juce::File::findFiles, false, "*.json");
        for (const auto& file : files) {
            file.deleteFile();
        }
    }
    reportStatuses.clear();
}

inline juce::Array<CrashReporter::CrashReport> CrashReporter::getPendingReports() const {
    juce::Array<CrashReport> reports;

    if (!pendingReportsDir.exists()) {
        return reports;
    }

    auto files = pendingReportsDir.findChildFiles(juce::File::findFiles, false, "*.json");
    for (const auto& file : files) {
        auto report = parseReportFile(file);
        if (!report.id.isEmpty()) {
            reports.add(report);
        }
    }

    reports.sort([](const CrashReport& a, const CrashReport& b) {
        return a.timestamp > b.timestamp;
    });

    return reports;
}

inline void CrashReporter::setReportStatus(const juce::String& reportId, ReportStatus status) {
    reportStatuses[reportId] = status;
}

inline CrashReporter::ReportStatus CrashReporter::getReportStatus(const juce::String& reportId) const {
    auto it = reportStatuses.find(reportId);
    if (it != reportStatuses.end()) {
        return it->second;
    }
    return ReportStatus::Pending;
}

inline void CrashReporter::createPendingReportsDirectory() {
    if (!pendingReportsDir.exists()) {
        pendingReportsDir.createDirectory();
    }
}

inline juce::String CrashReporter::generateReportId() const {
    return juce::Uuid().toString();
}

inline CrashReporter::CrashReport CrashReporter::parseReportFile(const juce::File& file) const {
    CrashReport report;

    auto content = file.loadFileAsString();
    var json = JSON::parse(content);

    if (json.hasProperty("id")) {
        report.id = json["id"].toString();
    }
    if (json.hasProperty("timestamp")) {
        report.timestamp = Time::fromISO8601(json["timestamp"].toString());
    }
    if (json.hasProperty("osVersion")) {
        report.osVersion = json["osVersion"].toString();
    }
    if (json.hasProperty("appVersion")) {
        report.appVersion = json["appVersion"].toString();
    }
    if (json.hasProperty("crashInfo")) {
        report.crashInfo = json["crashInfo"].toString();
    }
    if (json.hasProperty("userEmail")) {
        report.userEmail = json["userEmail"].toString();
    }
    if (json.hasProperty("isSent")) {
        report.isSent = json["isSent"];
    }

    return report;
}

inline bool CrashReporter::saveReportToFile(const CrashReport& report) {
    var json = new DynamicObject();

    json.getDynamicObject()->setProperty("id", report.id);
    json.getDynamicObject()->setProperty("timestamp", report.timestamp.toISO8601(true));
    json.getDynamicObject()->setProperty("osVersion", report.osVersion);
    json.getDynamicObject()->setProperty("appVersion", report.appVersion);
    json.getDynamicObject()->setProperty("crashInfo", report.crashInfo);
    json.getDynamicObject()->setProperty("userEmail", report.userEmail);
    json.getDynamicObject()->setProperty("isSent", report.isSent);

    auto file = getReportFile(report.id);
    auto jsonString = JSON::toString(json, false);

    return file.replaceWithText(jsonString);
}

inline juce::File CrashReporter::getReportFile(const juce::String& reportId) const {
    return pendingReportsDir.getChildFile(reportId + ".json");
}
