#pragma once

#include <juce_core/juce_core.h>
#include <atomic>
#include <chrono>
#include <ctime>

enum class LogLevel {
    Trace,
    Debug,
    Info,
    Warn,
    Error
};

class DawLogger {
public:
    static DawLogger& getInstance();

    void setMinimumLevel(LogLevel level);
    LogLevel getMinimumLevel() const;

    void trace(const juce::String& message);
    void debug(const juce::String& message);
    void info(const juce::String& message);
    void warn(const juce::String& message);
    void error(const juce::String& message);

    void log(LogLevel level, const juce::String& message);

    using LogCallback = std::function<void(LogLevel, const juce::String&)>;
    void addCallback(LogCallback callback);
    void removeCallback(LogCallback callback);

private:
    DawLogger();
    ~DawLogger() = default;

    std::atomic<LogLevel> minimumLevel{LogLevel::Info};
    juce::Array<LogCallback> callbacks;
    juce::CriticalSection callbackLock;

    juce::String levelToString(LogLevel level) const;
};

inline DawLogger& DawLogger::getInstance() {
    static DawLogger instance;
    return instance;
}

inline DawLogger::DawLogger() = default;

inline void DawLogger::setMinimumLevel(LogLevel level) {
    minimumLevel.store(level, std::memory_order_release);
}

inline LogLevel DawLogger::getMinimumLevel() const {
    return minimumLevel.load(std::memory_order_acquire);
}

inline void DawLogger::log(LogLevel level, const juce::String& message) {
    if (level < minimumLevel.load(std::memory_order_acquire)) {
        return;
    }

    // Add timestamp
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    
    std::tm tm_buf;
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&tm_buf, &time_t);
#else
    localtime_r(&time_t, &tm_buf);
#endif
    
    char timestamp[32];
    snprintf(timestamp, sizeof(timestamp), "%02d:%02d:%02d.%03d", 
             tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec, (int)ms.count());
    
    juce::String fullMessage = juce::String(timestamp) + " [" + levelToString(level) + "] " + message;
    juce::Logger::writeToLog(fullMessage);
    
    // Also write to fixed debug.log in project directory
    static juce::File debugLog("E:\\projects\\daw\\DAW-AI\\debug.log");
    static bool debugLogInitialized = []() {
        // Clear the debug log on first write to start fresh
        debugLog.deleteFile();
        return true;
    }();
    (void)debugLogInitialized;
    debugLog.appendText(fullMessage + "\n");

    // Also write to log file in Documents/DAWAI/
    static bool initialized = []() { 
        juce::File logDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("DAWAI");
        if (!logDir.exists()) {
            logDir.createDirectory();
        }
        return true;
    }();
    (void)initialized;
    
    juce::File logFile = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("DAWAI").getChildFile("dawai.log");
    logFile.appendText(fullMessage + "\n");

    juce::ScopedLock lock(callbackLock);
    for (const auto& callback : callbacks) {
        try {
            callback(level, message);
        } catch (...) {
        }
    }
}

inline void DawLogger::trace(const juce::String& message) {
    log(LogLevel::Trace, message);
}

inline void DawLogger::debug(const juce::String& message) {
    log(LogLevel::Debug, message);
}

inline void DawLogger::info(const juce::String& message) {
    log(LogLevel::Info, message);
}

inline void DawLogger::warn(const juce::String& message) {
    log(LogLevel::Warn, message);
}

inline void DawLogger::error(const juce::String& message) {
    log(LogLevel::Error, message);
}

inline void DawLogger::addCallback(LogCallback callback) {
    juce::ScopedLock lock(callbackLock);
    callbacks.add(callback);
}

inline void DawLogger::removeCallback(LogCallback callback) {
    juce::ScopedLock lock(callbackLock);
    (void)callback;
}

inline juce::String DawLogger::levelToString(LogLevel level) const {
    switch (level) {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO ";
        case LogLevel::Warn:  return "WARN ";
        case LogLevel::Error: return "ERROR";
    }
    return "UNKNOWN";
}

#define LOG_TRACE(msg) DawLogger::getInstance().trace(msg)
#define LOG_DEBUG(msg) DawLogger::getInstance().debug(msg)
#define LOG_INFO(msg)  DawLogger::getInstance().info(msg)
#define LOG_WARN(msg)  DawLogger::getInstance().warn(msg)
#define LOG_ERROR(msg) DawLogger::getInstance().error(msg)
