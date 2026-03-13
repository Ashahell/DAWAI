#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

class AudioEngineOptimizer {
public:
    AudioEngineOptimizer();
    ~AudioEngineOptimizer();

    static bool isSimdEnabled();
    static juce::String getSimdInstructions();

    static void applyGainSimd(float* buffer, int numSamples, float gain);
    static void applyGainDoubleSimd(double* buffer, int numSamples, double gain);

    static void mixBuffersSimd(float* output, const float* input, int numSamples, float gain);
    static void mixBuffersDoubleSimd(double* output, const double* input, int numSamples, double gain);

    static void clearBufferSimd(float* buffer, int numSamples);
    static void clearBufferDoubleSimd(double* buffer, int numSamples);

    static void copyBufferSimd(float* destination, const float* source, int numSamples);
    static void copyBufferDoubleSimd(double* destination, const double* source, int numSamples);

    static void addBuffersSimd(float* output, const float* input, int numSamples);
    static void addBuffersDoubleSimd(double* output, const double* input, int numSamples);

    static float computePeakSimd(const float* buffer, int numSamples);
    static double computePeakDoubleSimd(const double* buffer, int numSamples);

    static float computeRmsSimd(const float* buffer, int numSamples);
    static double computeRmsDoubleSimd(const double* buffer, int numSamples);

    static void applyStereoPanningSimd(float* left, float* right, int numSamples, float pan);

    static void convertToMonoSimd(float* mono, const float* stereo, int numSamples);
    static void convertToStereoSimd(float* stereo, const float* mono, int numSamples);

    static int getSimdVectorSize();
    static int getNumSimdRegisters();

    enum class OptimizationLevel {
        None,
        Basic,
        Aggressive
    };
    static void setOptimizationLevel(OptimizationLevel level);
    static OptimizationLevel getOptimizationLevel();

    struct PerformanceMetrics {
        std::atomic<uint64_t> samplesProcessed{0};
        std::atomic<uint64_t> simdOperations{0};
        std::atomic<uint64_t> fallbackOperations{0};
        std::atomic<double> averageProcessingTimeMs{0.0};

        void reset();
        juce::String getReport() const;
    };

    static PerformanceMetrics& getMetrics();

private:
    static OptimizationLevel currentOptimizationLevel;
    static bool simdAvailable;
    static int simdVectorSize;

    static void detectSimdCapabilities();
};

inline AudioEngineOptimizer::AudioEngineOptimizer() {
    detectSimdCapabilities();
}

inline AudioEngineOptimizer::~AudioEngineOptimizer() {
}

inline bool AudioEngineOptimizer::isSimdEnabled() {
    return simdAvailable;
}

inline juce::String AudioEngineOptimizer::getSimdInstructions() {
    if (!simdAvailable) {
        return "None";
    }

#if defined(__AVX512F__)
    return "AVX-512";
#elif defined(__AVX2__)
    return "AVX2";
#elif defined(__AVX__)
    return "AVX";
#elif defined(__SSE4_1__)
    return "SSE4.1";
#elif defined(__SSE3__)
    return "SSE3";
#elif defined(__SSE2__)
    return "SSE2";
#elif defined(__SSE__)
    return "SSE";
#elif defined(__NEON__)
    return "NEON";
#else
    return "Unknown";
#endif
}

inline void AudioEngineOptimizer::applyGainSimd(float* buffer, int numSamples, float gain) {
#if defined(__AVX2__)
    if (simdAvailable) {
        __m256 gainVec = _mm256_set1_ps(gain);
        int i = 0;

        for (; i + 8 <= numSamples; i += 8) {
            __m256 data = _mm256_loadu_ps(&buffer[i]);
            data = _mm256_mul_ps(data, gainVec);
            _mm256_storeu_ps(&buffer[i], data);
        }

        for (; i < numSamples; ++i) {
            buffer[i] *= gain;
        }

        getMetrics().simdOperations.fetch_add(numSamples / 8 + (numSamples % 8 != 0));
        return;
    }
#endif

    for (int i = 0; i < numSamples; ++i) {
        buffer[i] *= gain;
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::applyGainDoubleSimd(double* buffer, int numSamples, double gain) {
#if defined(__AVX2__)
    if (simdAvailable) {
        __m256d gainVec = _mm256_set1_pd(gain);
        int i = 0;

        for (; i + 4 <= numSamples; i += 4) {
            __m256d data = _mm256_loadu_pd(&buffer[i]);
            data = _mm256_mul_pd(data, gainVec);
            _mm256_storeu_pd(&buffer[i], data);
        }

        for (; i < numSamples; ++i) {
            buffer[i] *= gain;
        }

        getMetrics().simdOperations.fetch_add(numSamples / 4 + (numSamples % 4 != 0));
        return;
    }
#endif

    for (int i = 0; i < numSamples; ++i) {
        buffer[i] *= gain;
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::mixBuffersSimd(float* output, const float* input, int numSamples, float gain) {
#if defined(__AVX2__)
    if (simdAvailable) {
        __m256 gainVec = _mm256_set1_ps(gain);
        int i = 0;

        for (; i + 8 <= numSamples; i += 8) {
            __m256 outData = _mm256_loadu_ps(&output[i]);
            __m256 inData = _mm256_loadu_ps(&input[i]);
            inData = _mm256_mul_ps(inData, gainVec);
            outData = _mm256_add_ps(outData, inData);
            _mm256_storeu_ps(&output[i], outData);
        }

        for (; i < numSamples; ++i) {
            output[i] += input[i] * gain;
        }

        getMetrics().simdOperations.fetch_add(numSamples / 8 + (numSamples % 8 != 0));
        return;
    }
#endif

    for (int i = 0; i < numSamples; ++i) {
        output[i] += input[i] * gain;
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::mixBuffersDoubleSimd(double* output, const double* input, int numSamples, double gain) {
    for (int i = 0; i < numSamples; ++i) {
        output[i] += input[i] * gain;
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::clearBufferSimd(float* buffer, int numSamples) {
#if defined(__AVX2__)
    if (simdAvailable) {
        __m256 zero = _mm256_setzero_ps();
        int i = 0;

        for (; i + 8 <= numSamples; i += 8) {
            _mm256_storeu_ps(&buffer[i], zero);
        }

        for (; i < numSamples; ++i) {
            buffer[i] = 0.0f;
        }

        getMetrics().simdOperations.fetch_add(numSamples / 8 + (numSamples % 8 != 0));
        return;
    }
#endif

    memset(buffer, 0, numSamples * sizeof(float));
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::clearBufferDoubleSimd(double* buffer, int numSamples) {
    memset(buffer, 0, numSamples * sizeof(double));
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::copyBufferSimd(float* destination, const float* source, int numSamples) {
    memcpy(destination, source, numSamples * sizeof(float));
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::copyBufferDoubleSimd(double* destination, const double* source, int numSamples) {
    memcpy(destination, source, numSamples * sizeof(double));
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::addBuffersSimd(float* output, const float* input, int numSamples) {
#if defined(__AVX2__)
    if (simdAvailable) {
        int i = 0;

        for (; i + 8 <= numSamples; i += 8) {
            __m256 outData = _mm256_loadu_ps(&output[i]);
            __m256 inData = _mm256_loadu_ps(&input[i]);
            outData = _mm256_add_ps(outData, inData);
            _mm256_storeu_ps(&output[i], outData);
        }

        for (; i < numSamples; ++i) {
            output[i] += input[i];
        }

        getMetrics().simdOperations.fetch_add(numSamples / 8 + (numSamples % 8 != 0));
        return;
    }
#endif

    for (int i = 0; i < numSamples; ++i) {
        output[i] += input[i];
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::addBuffersDoubleSimd(double* output, const double* input, int numSamples) {
    for (int i = 0; i < numSamples; ++i) {
        output[i] += input[i];
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline float AudioEngineOptimizer::computePeakSimd(const float* buffer, int numSamples) {
    float peak = 0.0f;

#if defined(__AVX2__)
    if (simdAvailable) {
        __m256 maxVec = _mm256_setzero_ps();
        int i = 0;

        for (; i + 8 <= numSamples; i += 8) {
            __m256 data = _mm256_loadu_ps(&buffer[i]);
            __m256 absData = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), data);
            maxVec = _mm256_max_ps(maxVec, absData);
        }

        alignas(32) float maxValues[8];
        _mm256_store_ps(maxValues, maxVec);

        for (int j = 0; j < 8 && i + j < numSamples; ++j) {
            peak = juce::jmax(peak, maxValues[j]);
        }

        for (; i < numSamples; ++i) {
            peak = juce::jmax(peak, std::abs(buffer[i]));
        }

        getMetrics().simdOperations.fetch_add(1);
        return peak;
    }
#endif

    for (int i = 0; i < numSamples; ++i) {
        peak = juce::jmax(peak, std::abs(buffer[i]));
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);

    return peak;
}

inline double AudioEngineOptimizer::computePeakDoubleSimd(const double* buffer, int numSamples) {
    double peak = 0.0f;

    for (int i = 0; i < numSamples; ++i) {
        peak = juce::jmax(peak, std::abs(buffer[i]));
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);

    return peak;
}

inline float AudioEngineOptimizer::computeRmsSimd(const float* buffer, int numSamples) {
    float sum = 0.0f;

#if defined(__AVX2__)
    if (simdAvailable) {
        __m256 sumVec = _mm256_setzero_ps();
        int i = 0;

        for (; i + 8 <= numSamples; i += 8) {
            __m256 data = _mm256_loadu_ps(&buffer[i]);
            data = _mm256_mul_ps(data, data);
            sumVec = _mm256_add_ps(sumVec, data);
        }

        alignas(32) float sumValues[8];
        _mm256_store_ps(sumValues, sumVec);

        for (int j = 0; j < 8; ++j) {
            sum += sumValues[j];
        }

        for (; i < numSamples; ++i) {
            sum += buffer[i] * buffer[i];
        }

        getMetrics().simdOperations.fetch_add(1);
        return std::sqrt(sum / (float)numSamples);
    }
#endif

    for (int i = 0; i < numSamples; ++i) {
        sum += buffer[i] * buffer[i];
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);

    return std::sqrt(sum / (float)numSamples);
}

inline double AudioEngineOptimizer::computeRmsDoubleSimd(const double* buffer, int numSamples) {
    double sum = 0.0;

    for (int i = 0; i < numSamples; ++i) {
        sum += buffer[i] * buffer[i];
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);

    return std::sqrt(sum / (double)numSamples);
}

inline void AudioEngineOptimizer::applyStereoPanningSimd(float* left, float* right, int numSamples, float pan) {
    float leftGain = 1.0f;
    float rightGain = 1.0f;

    if (pan < 0.0f) {
        rightGain = 1.0f + pan;
    } else if (pan > 0.0f) {
        leftGain = 1.0f - pan;
    }

    applyGainSimd(left, numSamples, leftGain);
    applyGainSimd(right, numSamples, rightGain);
}

inline void AudioEngineOptimizer::convertToMonoSimd(float* mono, const float* stereo, int numSamples) {
    for (int i = 0; i < numSamples; ++i) {
        mono[i] = (stereo[i * 2] + stereo[i * 2 + 1]) * 0.5f;
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline void AudioEngineOptimizer::convertToStereoSimd(float* stereo, const float* mono, int numSamples) {
    for (int i = 0; i < numSamples; ++i) {
        stereo[i * 2] = mono[i];
        stereo[i * 2 + 1] = mono[i];
    }
    getMetrics().fallbackOperations.fetch_add(numSamples);
}

inline int AudioEngineOptimizer::getSimdVectorSize() {
    return simdVectorSize;
}

inline int AudioEngineOptimizer::getNumSimdRegisters() {
#if defined(__AVX512F__)
    return 32;
#elif defined(__AVX2__) || defined(__AVX__)
    return 16;
#elif defined(__SSE2__) || defined(__SSE3__) || defined(__SSE4_1__)
    return 8;
#else
    return 0;
#endif
}

inline void AudioEngineOptimizer::setOptimizationLevel(OptimizationLevel level) {
    currentOptimizationLevel = level;
}

inline AudioEngineOptimizer::OptimizationLevel AudioEngineOptimizer::getOptimizationLevel() {
    return currentOptimizationLevel;
}

inline void AudioEngineOptimizer::PerformanceMetrics::reset() {
    samplesProcessed = 0;
    simdOperations = 0;
    fallbackOperations = 0;
    averageProcessingTimeMs = 0.0;
}

inline juce::String AudioEngineOptimizer::PerformanceMetrics::getReport() const {
    juce::String report;
    report += "Audio Engine Performance Report\n";
    report += "================================\n";
    report += "Samples Processed: " + juce::String(samplesProcessed.load()) + "\n";
    report += "SIMD Operations: " + juce::String(simdOperations.load()) + "\n";
    report += "Fallback Operations: " + juce::String(fallbackOperations.load()) + "\n";

    uint64_t total = simdOperations.load() + fallbackOperations.load();
    if (total > 0) {
        double simdPercent = (double)simdOperations.load() / (double)total * 100.0;
        report += "SIMD Efficiency: " + juce::String(simdPercent, 1) + "%\n";
    }

    report += "Avg Processing Time: " + juce::String(averageProcessingTimeMs.load(), 3) + " ms\n";

    return report;
}

inline AudioEngineOptimizer::PerformanceMetrics& AudioEngineOptimizer::getMetrics() {
    static PerformanceMetrics metrics;
    return metrics;
}

AudioEngineOptimizer::OptimizationLevel AudioEngineOptimizer::currentOptimizationLevel = OptimizationLevel::Basic;
bool AudioEngineOptimizer::simdAvailable = false;
int AudioEngineOptimizer::simdVectorSize = 4;

inline void AudioEngineOptimizer::detectSimdCapabilities() {
#if defined(__AVX512F__)
    simdAvailable = true;
    simdVectorSize = 16;
#elif defined(__AVX2__)
    simdAvailable = true;
    simdVectorSize = 8;
#elif defined(__AVX__) || defined(__SSE2__) || defined(__SSE3__) || defined(__SSE4_1__)
    simdAvailable = true;
    simdVectorSize = 4;
#elif defined(__NEON__)
    simdAvailable = true;
    simdVectorSize = 4;
#else
    simdAvailable = false;
    simdVectorSize = 1;
#endif
}
