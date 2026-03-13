#pragma once

#include <atomic>
#include <cstdint>
#include <chrono>
#include "AudioSettings.h"

class AudioThreadState {
public:
    AudioThreadState() = default;

    void start() {
        running.store(true, std::memory_order_release);
        callbackCount.store(0, std::memory_order_release);
        xrunCount.store(0, std::memory_order_release);
        lastCallbackTime = std::chrono::high_resolution_clock::now();
    }

    void stop() {
        running.store(false, std::memory_order_release);
    }

    bool isRunning() const {
        return running.load(std::memory_order_acquire);
    }

    void heartbeat() {
        callbackCount.fetch_add(1, std::memory_order_relaxed);
        lastCallbackTime = std::chrono::high_resolution_clock::now();
    }

    uint32_t getCallbackCount() const {
        return callbackCount.load(std::memory_order_relaxed);
    }

    uint32_t getXrunCount() const {
        return xrunCount.load(std::memory_order_relaxed);
    }

    void incrementXrun() {
        xrunCount.fetch_add(1, std::memory_order_relaxed);
    }

    int64_t getSamplePosition() const {
        return samplePosition.load(std::memory_order_acquire);
    }

    void setSamplePosition(int64_t position) {
        samplePosition.store(position, std::memory_order_release);
    }

    void advanceSamplePosition(int64_t samples) {
        samplePosition.fetch_add(samples, std::memory_order_release);
    }

    double getSampleRate() const {
        return sampleRate.load(std::memory_order_acquire);
    }

    void setSampleRate(double rate) {
        sampleRate.store(rate, std::memory_order_release);
    }

    bool checkTimeout(std::chrono::milliseconds timeout) const {
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastCallbackTime);
        return elapsed > timeout;
    }

    void setPlaying(bool value) {
        playing.store(value, std::memory_order_release);
    }

    bool isPlaying() const {
        return playing.load(std::memory_order_acquire);
    }

    void setRecording(bool value) {
        recording.store(value, std::memory_order_release);
    }

    bool isRecording() const {
        return recording.load(std::memory_order_acquire);
    }

private:
    std::atomic<bool> running{false};
    std::atomic<bool> playing{false};
    std::atomic<bool> recording{false};
    std::atomic<int64_t> samplePosition{0};
    std::atomic<uint32_t> callbackCount{0};
    std::atomic<uint32_t> xrunCount{0};
    std::atomic<double> sampleRate{AudioSettings::getInstance().getDefaultSampleRate()};

    std::chrono::high_resolution_clock::time_point lastCallbackTime;
};
