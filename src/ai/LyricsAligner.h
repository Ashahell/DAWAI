#pragma once

#include <juce_dsp/juce_dsp.h>
#include "../ai/LyricsEngine.h"
#include <vector>
#include <algorithm>

class LyricsAligner {
public:
    LyricsAligner();
    ~LyricsAligner();

    bool align(const juce::AudioBuffer<float>& audio,
               double sampleRate,
               std::vector<LyricEntry>& lyrics);

    void setOnsetThreshold(float thresholdDb) { onsetThresholdDb = thresholdDb; }
    void setSakoeChibaBand(int bandWidth) { sakoeChibaBand = bandWidth; }

private:
    float onsetThresholdDb = -40.0f;
    int sakoeChibaBand = 50;

    void extractFeatures(const juce::AudioBuffer<float>& audio,
                         double sampleRate,
                         std::vector<std::vector<float>>& features);

    void computeOnsets(const juce::AudioBuffer<float>& audio,
                       double sampleRate,
                       std::vector<double>& onsets);

    void computeDTW(const std::vector<std::vector<float>>& audioFeatures,
                    const std::vector<juce::String>& phonemes,
                    std::vector<std::pair<int, int>>& alignmentPath);

    void applyAlignment(const std::vector<std::pair<int, int>>& path,
                       const std::vector<double>& onsets,
                       std::vector<LyricEntry>& lyrics);

    std::vector<float> computeMelSpectrum(const juce::AudioBuffer<float>& buffer,
                                           int channel,
                                           int startSample,
                                           int numSamples);

    float hammingWindow(int i, int N);
};

inline LyricsAligner::LyricsAligner() {
}

inline LyricsAligner::~LyricsAligner() {
}

inline bool LyricsAligner::align(const juce::AudioBuffer<float>& audio,
                                  double sampleRate,
                                  std::vector<LyricEntry>& lyrics) {
    if (audio.getNumSamples() < (int)(sampleRate * 0.1)) {
        return false;
    }

    if (lyrics.empty()) {
        return false;
    }

    std::vector<double> onsets;
    computeOnsets(audio, sampleRate, onsets);

    std::vector<std::vector<float>> audioFeatures;
    extractFeatures(audio, sampleRate, audioFeatures);

    std::vector<juce::String> phonemes;
    for (const auto& entry : lyrics) {
        phonemes.push_back(entry.text);
    }

    std::vector<std::pair<int, int>> alignmentPath;
    computeDTW(audioFeatures, phonemes, alignmentPath);

    applyAlignment(alignmentPath, onsets, lyrics);

    return true;
}

inline void LyricsAligner::extractFeatures(const juce::AudioBuffer<float>& audio,
                                           double sampleRate,
                                           std::vector<std::vector<float>>& features) {
    const int fftSize = 2048;
    const int hopSize = 512;
    const int numBins = 64;

    int numFrames = (audio.getNumSamples() - fftSize) / hopSize;
    if (numFrames < 1) numFrames = 1;

    features.resize(numFrames);

    juce::dsp::FFT forwardFFT(11);
    std::vector<float> window(fftSize);
    std::vector<float> fftBuffer(fftSize * 2);

    for (int i = 0; i < fftSize; ++i) {
        window[i] = hammingWindow(i, fftSize);
    }

    for (int frame = 0; frame < numFrames; ++frame) {
        int startSample = frame * hopSize;
        int effectiveSamples = juce::jmin(fftSize, audio.getNumSamples() - startSample);

        std::fill(fftBuffer.begin(), fftBuffer.end(), 0.0f);

        for (int ch = 0; ch < audio.getNumChannels(); ++ch) {
            const float* channelData = audio.getReadPointer(ch);
            for (int i = 0; i < effectiveSamples; ++i) {
                fftBuffer[i * 2] += channelData[startSample + i] * window[i];
            }
        }

        if (audio.getNumChannels() > 0) {
            for (int i = 0; i < effectiveSamples; ++i) {
                fftBuffer[i * 2] /= (float)audio.getNumChannels();
            }
        }

        forwardFFT.performRealOnlyForwardTransform(fftBuffer.data(), false);

        std::vector<float> magnitudes(numBins);
        int binsPerBand = fftSize / 4 / numBins;
        if (binsPerBand < 1) binsPerBand = 1;

        for (int band = 0; band < numBins; ++band) {
            float sum = 0.0f;
            int startBin = band * binsPerBand + 1;
            int endBin = juce::jmin((band + 1) * binsPerBand + 1, fftSize / 2);

            for (int bin = startBin; bin < endBin; ++bin) {
                float real = fftBuffer[bin * 2];
                float imag = fftBuffer[bin * 2 + 1];
                sum += std::sqrt(real * real + imag * imag);
            }
            magnitudes[band] = sum / (float)(endBin - startBin);
        }

        float maxMag = 0.0f;
        for (float mag : magnitudes) {
            if (mag > maxMag) maxMag = mag;
        }

        if (maxMag > 0.0f) {
            for (float& mag : magnitudes) {
                mag = 20.0f * std::log10(mag / maxMag + 1e-10f);
            }
        }

        features[frame] = magnitudes;
    }
}

inline void LyricsAligner::computeOnsets(const juce::AudioBuffer<float>& audio,
                                          double sampleRate,
                                          std::vector<double>& onsets) {
    const int fftSize = 1024;
    const int hopSize = 256;

    int numFrames = (audio.getNumSamples() - fftSize) / hopSize;
    if (numFrames < 2) {
        onsets.push_back(0.0);
        return;
    }

    std::vector<float> prevMagnitudes(fftSize / 2);
    std::vector<float> currentMagnitudes(fftSize / 2);

    juce::dsp::FFT forwardFFT(10);
    std::vector<float> window(fftSize);
    std::vector<float> fftBuffer(fftSize * 2);

    for (int i = 0; i < fftSize; ++i) {
        window[i] = hammingWindow(i, fftSize);
    }

    for (int frame = 0; frame < numFrames; ++frame) {
        int startSample = frame * hopSize;
        int effectiveSamples = juce::jmin(fftSize, audio.getNumSamples() - startSample);

        std::fill(fftBuffer.begin(), fftBuffer.end(), 0.0f);

        for (int ch = 0; ch < audio.getNumChannels(); ++ch) {
            const float* channelData = audio.getReadPointer(ch);
            for (int i = 0; i < effectiveSamples; ++i) {
                fftBuffer[i * 2] += channelData[startSample + i] * window[i];
            }
        }

        if (audio.getNumChannels() > 0) {
            for (int i = 0; i < effectiveSamples; ++i) {
                fftBuffer[i * 2] /= (float)audio.getNumChannels();
            }
        }

        forwardFFT.performRealOnlyForwardTransform(fftBuffer.data(), false);

        float sumEnergy = 0.0f;
        for (int i = 1; i < fftSize / 2; ++i) {
            float real = fftBuffer[i * 2];
            float imag = fftBuffer[i * 2 + 1];
            float mag = real * real + imag * imag;
            currentMagnitudes[i] = mag;
            sumEnergy += mag;
        }

        if (frame == 0) {
            prevMagnitudes = currentMagnitudes;
            continue;
        }

        float onsetStrength = 0.0f;
        for (int i = 1; i < fftSize / 2; ++i) {
            float diff = currentMagnitudes[i] - prevMagnitudes[i];
            if (diff > 0.0f) {
                onsetStrength += diff;
            }
        }

        prevMagnitudes = currentMagnitudes;

        double timeSeconds = (double)startSample / sampleRate;
        onsets.push_back(timeSeconds);
    }
}

inline void LyricsAligner::computeDTW(const std::vector<std::vector<float>>& audioFeatures,
                                       const std::vector<juce::String>& phonemes,
                                       std::vector<std::pair<int, int>>& alignmentPath) {
    if (audioFeatures.empty() || phonemes.empty()) {
        return;
    }

    int N = (int)audioFeatures.size();
    int M = (int)phonemes.size();

    std::vector<std::vector<float>> dtw(N + 1, std::vector<float>(M + 1, std::numeric_limits<float>::infinity()));

    dtw[0][0] = 0.0f;

    for (int i = 1; i <= N; ++i) {
        for (int j = 1; j <= M; ++j) {
            int band = sakoeChibaBand;
            if (std::abs(i - j) > band) {
                continue;
            }

            float cost = 0.0f;
            const auto& audioFrame = audioFeatures[i - 1];
            float phonemeValue = (float)j / (float)M;

            for (size_t k = 0; k < audioFrame.size() && k < 10; ++k) {
                float expected = phonemeValue * 100.0f;
                cost += std::abs(audioFrame[k] - expected);
            }

            float insertion = dtw[i - 1][j];
            float deletion = dtw[i][j - 1];
            float match = dtw[i - 1][j - 1];

            dtw[i][j] = cost + std::min({insertion, deletion, match});
        }
    }

    int i = N;
    int j = M;

    while (i > 0 || j > 0) {
        alignmentPath.emplace_back(i - 1, j - 1);

        if (i > 0 && j > 0) {
            float diag = dtw[i - 1][j - 1];
            float left = dtw[i][j - 1];
            float up = dtw[i - 1][j];

            if (diag <= left && diag <= up) {
                --i;
                --j;
            } else if (left < up) {
                --j;
            } else {
                --i;
            }
        } else if (i > 0) {
            --i;
        } else {
            --j;
        }
    }

    std::reverse(alignmentPath.begin(), alignmentPath.end());
}

inline void LyricsAligner::applyAlignment(const std::vector<std::pair<int, int>>& path,
                                           const std::vector<double>& onsets,
                                           std::vector<LyricEntry>& lyrics) {
    if (path.empty() || lyrics.empty()) {
        return;
    }

    int numOnsets = (int)onsets.size();
    int numLyrics = (int)lyrics.size();

    std::vector<double> alignedTimes(numLyrics, 0.0);

    for (const auto& [audioIdx, lyricIdx] : path) {
        if (lyricIdx >= 0 && lyricIdx < numLyrics) {
            if (audioIdx >= 0 && audioIdx < numOnsets) {
                alignedTimes[lyricIdx] = onsets[audioIdx];
            }
        }
    }

    for (int i = 0; i < numLyrics; ++i) {
        if (alignedTimes[i] > 0.0) {
            lyrics[i].startTime = alignedTimes[i];
        }

        if (i < numLyrics - 1 && alignedTimes[i + 1] > 0.0) {
            lyrics[i].duration = alignedTimes[i + 1] - lyrics[i].startTime;
        }
    }

    if (numLyrics > 0 && lyrics[numLyrics - 1].duration <= 0.0) {
        lyrics[numLyrics - 1].duration = 3.0;
    }
}

inline float LyricsAligner::hammingWindow(int i, int N) {
    return 0.54f - 0.46f * std::cos(2.0f * float_Pi * i / (N - 1));
}
