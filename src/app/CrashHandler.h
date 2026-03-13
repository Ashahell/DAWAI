#pragma once

#include <juce_core/juce_core.h>
#include <csignal>
#include <csetjmp>
#include "DawLogger.h"

class CrashHandler
{
public:
    CrashHandler();
    ~CrashHandler();

    static CrashHandler& getInstance();

    void installHandlers();
    void removeHandlers();

    void setDumpDirectory(const juce::File& directory);
    juce::File getDumpDirectory() const { return dumpDirectory; }

    void setCrashCallback(std::function<void(const juce::String& crashInfo)> callback);
    void clearCrashCallback();

    juce::String getLastCrashInfo() const { return lastCrashInfo; }
    bool hasCrashed() const { return crashed.load(); }

    void generateMinidump();

    enum class SignalType {
        SigSegv,
        SigFpe,
        SigAbrt,
        SigIll,
        SigBus,
        SigTerm,
        Unknown
    };

    static juce::String signalToString(SignalType signal);

private:
    static void signalHandler(int signal);
    static void fatalExceptionHandler();

    static CrashHandler* instance;

    juce::File dumpDirectory;
    std::function<void(const juce::String& crashInfo)> crashCallback;
    std::atomic<bool> crashed{false};
    juce::String lastCrashInfo;

    juce::uint32 crashTimestamp = 0;

    static constexpr int maxCrashHistory = 5;
};

inline CrashHandler::CrashHandler()
{
    dumpDirectory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("DAW-AI")
        .getChildFile("CrashDumps");

    if (!dumpDirectory.exists()) {
        dumpDirectory.createDirectory();
    }
}

inline CrashHandler::~CrashHandler()
{
    removeHandlers();
}

inline CrashHandler& CrashHandler::getInstance()
{
    static CrashHandler handler;
    return handler;
}

inline void CrashHandler::installHandlers()
{
#if JUCE_WINDOWS
    SetUnhandledExceptionFilter(CrashHandler::fatalExceptionHandler);
#else
    std::signal(SIGSEGV, CrashHandler::signalHandler);
    std::signal(SIGFPE, CrashHandler::signalHandler);
    std::signal(SIGABRT, CrashHandler::signalHandler);
    std::signal(SIGILL, CrashHandler::signalHandler);
    std::signal(SIGBUS, CrashHandler::signalHandler);
    std::signal(SIGTERM, CrashHandler::signalHandler);
#endif

    LOG_INFO("CrashHandler: Installed crash handlers");
}

inline void CrashHandler::removeHandlers()
{
#if JUCE_WINDOWS
    SetUnhandledExceptionFilter(nullptr);
#else
    std::signal(SIGSEGV, nullptr);
    std::signal(SIGFPE, nullptr);
    std::signal(SIGABRT, nullptr);
    std::signal(SIGILL, nullptr);
    std::signal(SIGBUS, nullptr);
    std::signal(SIGTERM, nullptr);
#endif

    LOG_INFO("CrashHandler: Removed crash handlers");
}

inline void CrashHandler::setDumpDirectory(const juce::File& directory)
{
    dumpDirectory = directory;
    if (!dumpDirectory.exists()) {
        dumpDirectory.createDirectory();
    }
}

inline void CrashHandler::setCrashCallback(std::function<void(const juce::String& crashInfo)> callback)
{
    crashCallback = callback;
}

inline void CrashHandler::clearCrashCallback()
{
    crashCallback = nullptr;
}

inline void CrashHandler::signalHandler(int signal)
{
    SignalType type = SignalType::Unknown;
    
    switch (signal) {
        case SIGSEGV: type = SignalType::SigSegv; break;
        case SIGFPE: type = SignalType::SigFpe; break;
        case SIGABRT: type = SignalType::SigAbrt; break;
        case SIGILL: type = SignalType::SigIll; break;
        case SIGBUS: type = SignalType::SigBus; break;
        case SIGTERM: type = SignalType::SigTerm; break;
    }

    CrashHandler& handler = CrashHandler::getInstance();
    handler.crashed.store(true);
    handler.crashTimestamp = juce::Time::currentTimeMillis();

    juce::String info = "Crash at " + juce::String(handler.crashTimestamp) + 
        "\nSignal: " + signalToString(type) +
        "\nThread: " + juce::String(juce::Thread::getCurrentThreadId());

    handler.lastCrashInfo = info;
    LOG_ERROR("CrashHandler: " + info);

    if (handler.crashCallback) {
        handler.crashCallback(info);
    }

    std::_Exit(EXIT_FAILURE);
}

inline void CrashHandler::fatalExceptionHandler()
{
    CrashHandler& handler = CrashHandler::getInstance();
    handler.crashed.store(true);
    handler.crashTimestamp = juce::Time::currentTimeMillis();

    juce::String info = "Crash at " + juce::String(handler.crashTimestamp) + 
        "\nType: Unhandled Exception";

    handler.lastCrashInfo = info;
    LOG_ERROR("CrashHandler: " + info);

    if (handler.crashCallback) {
        handler.crashCallback(info);
    }

    handler.generateMinidump();
}

inline void CrashHandler::generateMinidump()
{
    juce::String fileName = "Crash_" + juce::String(crashTimestamp) + ".dmp";
    juce::File dumpFile = dumpDirectory.getChildFile(fileName);

    LOG_DEBUG("CrashHandler: Would generate minidump at " + dumpFile.getFullPathName());
}

inline juce::String CrashHandler::signalToString(SignalType signal)
{
    switch (signal) {
        case SignalType::SigSegv: return "SIGSEGV (Segmentation Fault)";
        case SignalType::SigFpe: return "SIGFPE (Floating Point Exception)";
        case SignalType::SigAbrt: return "SIGABRT (Abort)";
        case SignalType::SigIll: return "SIGILL (Illegal Instruction)";
        case SignalType::SigBus: return "SIGBUS (Bus Error)";
        case SignalType::SigTerm: return "SIGTERM (Termination)";
        default: return "Unknown Signal";
    }
}
