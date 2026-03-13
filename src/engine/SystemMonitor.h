#pragma once

#include <juce_core/juce_core.h>
#include <atomic>
#include "AudioSettings.h"

#if JUCE_WINDOWS
#include <windows.h>
#include <psapi.h>
#endif

class CpuMonitor
{
public:
    CpuMonitor();
    ~CpuMonitor() = default;

    void beginMeasurement();
    void endMeasurement();

    float getCpuUsage() const { return cpuUsage.load(); }
    float getPeakCpuUsage() const { return peakCpuUsage.load(); }

    int getBufferUnderruns() const { return bufferUnderruns.load(); }
    void resetBufferUnderruns() { bufferUnderruns.store(0); }

    void incrementBufferUnderrun() { bufferUnderruns.fetch_add(1); }

    void resetPeak() { peakCpuUsage.store(0.0f); }

    std::function<void(float cpuPercent)> onCpuUsageChanged;

private:
    void updateCpuUsage();

    std::atomic<float> cpuUsage{0.0f};
    std::atomic<float> peakCpuUsage{0.0f};
    std::atomic<int> bufferUnderruns{0};

    juce::uint32 measurementStartTime = 0;
    int measurementCount = 0;
    float accumulatedUsage = 0.0f;

    static constexpr float smoothingFactor = 0.3f;
    static constexpr int updateIntervalMs = 500;
};

inline CpuMonitor::CpuMonitor()
{
}

inline void CpuMonitor::beginMeasurement()
{
    measurementStartTime = juce::Time::getHighResolutionTicks();
}

inline void CpuMonitor::endMeasurement()
{
    juce::uint32 elapsed = juce::Time::getHighResolutionTicks() - measurementStartTime;
    double elapsedMs = juce::Time::highResolutionTicksToSeconds(elapsed) * 1000.0;

    if (elapsedMs > 0.0) {
        float instantUsage = static_cast<float>((elapsedMs / updateIntervalMs) * 100.0);
        instantUsage = juce::jlimit(0.0f, 100.0f, instantUsage);

        accumulatedUsage += instantUsage;
        measurementCount++;

        if (measurementCount >= 5) {
            float avgUsage = accumulatedUsage / measurementCount;
            updateCpuUsage();
            accumulatedUsage = 0.0f;
            measurementCount = 0;
        }
    }
}

inline void CpuMonitor::updateCpuUsage()
{
    float newUsage = accumulatedUsage / static_cast<float>(measurementCount);
    if (measurementCount == 0) newUsage = 0.0f;

    float smoothedUsage = cpuUsage.load() * (1.0f - smoothingFactor) + newUsage * smoothingFactor;
    smoothedUsage = juce::jlimit(0.0f, 100.0f, smoothedUsage);

    cpuUsage.store(smoothedUsage);

    float currentPeak = peakCpuUsage.load();
    if (smoothedUsage > currentPeak) {
        peakCpuUsage.store(smoothedUsage);
    }

    if (onCpuUsageChanged) {
        onCpuUsageChanged(smoothedUsage);
    }
}

class MemoryMonitor
{
public:
    MemoryMonitor();
    ~MemoryMonitor() = default;

    size_t getCurrentUsageBytes() const;
    size_t getPeakUsageBytes() const;
    size_t getTotalPhysicalMemory() const;

    float getUsagePercentage() const;
    float getPeakUsagePercentage() const;

    void recordCurrentUsage();

    void resetPeak();

    std::function<void(float usagePercent)> onMemoryUsageChanged;

private:
    size_t currentUsageBytes = 0;
    std::atomic<size_t> peakUsageBytes{0};
    size_t totalMemory = 0;
};

inline MemoryMonitor::MemoryMonitor()
{
    totalMemory = getTotalPhysicalMemory();
}

inline size_t MemoryMonitor::getCurrentUsageBytes() const
{
    return currentUsageBytes;
}

inline size_t MemoryMonitor::getPeakUsageBytes() const
{
    return peakUsageBytes.load();
}

inline size_t MemoryMonitor::getTotalPhysicalMemory() const
{
#if JUCE_WINDOWS
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    if (GlobalMemoryStatusEx(&memInfo)) {
        return static_cast<size_t>(memInfo.ullTotalPhys);
    }
#elif JUCE_MAC
    int mib[2];
    mib[0] = CTL_HW;
    mib[1] = HW_MEMSIZE;
    uint64_t size;
    size_t len = sizeof(size);
    sysctl(mib, 2, &size, &len, NULL, 0);
    return static_cast<size_t>(size);
#else
    return 0;
#endif
    return 0;
}

inline float MemoryMonitor::getUsagePercentage() const
{
    if (totalMemory == 0) return 0.0f;
    return (static_cast<float>(currentUsageBytes) / static_cast<float>(totalMemory)) * 100.0f;
}

inline float MemoryMonitor::getPeakUsagePercentage() const
{
    if (totalMemory == 0) return 0.0f;
    return (static_cast<float>(peakUsageBytes.load()) / static_cast<float>(totalMemory)) * 100.0f;
}

inline void MemoryMonitor::recordCurrentUsage()
{
#if JUCE_WINDOWS
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        currentUsageBytes = pmc.WorkingSetSize;
    }
#else
    currentUsageBytes = 0;
#endif

    if (currentUsageBytes > peakUsageBytes.load()) {
        peakUsageBytes.store(currentUsageBytes);
    }

    if (onMemoryUsageChanged) {
        onMemoryUsageChanged(getUsagePercentage());
    }
}

inline void MemoryMonitor::resetPeak()
{
    peakUsageBytes.store(currentUsageBytes);
}

class SystemMonitor
{
public:
    SystemMonitor();
    ~SystemMonitor() = default;

    CpuMonitor& getCpuMonitor() { return cpuMonitor; }
    const CpuMonitor& getCpuMonitor() const { return cpuMonitor; }

    MemoryMonitor& getMemoryMonitor() { return memoryMonitor; }
    const MemoryMonitor& getMemoryMonitor() const { return memoryMonitor; }

    void update();

    double getSampleRate() const { return AudioSettings::getInstance().getSampleRate(); }
    int getBufferSize() const { return AudioSettings::getInstance().getBufferSize(); }

    void setAudioSettings(int sampleRate, int bufferSize) {
        AudioSettings::getInstance().setSampleRate(static_cast<double>(sampleRate));
        AudioSettings::getInstance().setBufferSize(bufferSize);
    }

    juce::String getDiagnosticsInfo() const;

private:
    CpuMonitor cpuMonitor;
    MemoryMonitor memoryMonitor;
};

inline SystemMonitor::SystemMonitor()
{
}

inline void SystemMonitor::update()
{
    memoryMonitor.recordCurrentUsage();
}

inline juce::String SystemMonitor::getDiagnosticsInfo() const
{
    juce::String info;
    info += "=== System Diagnostics ===\n";
    info += "CPU Usage: " + juce::String(cpuMonitor.getCpuUsage(), 1) + "%\n";
    info += "Peak CPU: " + juce::String(cpuMonitor.getPeakCpuUsage(), 1) + "%\n";
    info += "Buffer Underruns: " + juce::String(cpuMonitor.getBufferUnderruns()) + "\n";
    info += "Memory: " + juce::String(memoryMonitor.getUsagePercentage(), 1) + "%\n";
    info += "Peak Memory: " + juce::String(memoryMonitor.getPeakUsagePercentage(), 1) + "%\n";
    info += "Sample Rate: " + juce::String(static_cast<int>(AudioSettings::getInstance().getSampleRate())) + " Hz\n";
    info += "Buffer Size: " + juce::String(AudioSettings::getInstance().getBufferSize()) + " samples\n";
    return info;
}
