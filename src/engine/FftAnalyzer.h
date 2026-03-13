#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>

class FftAnalyzer
{
public:
    FftAnalyzer();
    ~FftAnalyzer() = default;

    void setFFTOrder(int order);
    int getFFTOrder() const { return fftOrder; }

    void performFFT(const float* input, int numSamples);
    void performFFT(const juce::AudioBuffer<float>& buffer);

    float getMagnitude(int bin) const;
    float getMagnitudeForFrequency(float frequencyHz, float sampleRate) const;

    int getNumBins() const { return fftSize / 2; }
    float getBinWidth(float sampleRate) const;

    void clear();

    std::vector<float> getMagnitudeSpectrum() const { return magnitudeSpectrum; }
    std::vector<float> getPhaseSpectrum() const { return phaseSpectrum; }

private:
    int fftOrder = 10;
    int fftSize = 1024;

    juce::dsp::FFT fft;
    std::vector<float> fftData;
    std::vector<float> magnitudeSpectrum;
    std::vector<float> phaseSpectrum;
    std::vector<float> window;

    void generateWindow();
};

inline FftAnalyzer::FftAnalyzer()
    : fft(fftOrder)
{
    fftSize = 1 << fftOrder;
    fftData.resize(fftSize * 2);
    magnitudeSpectrum.resize(fftSize / 2);
    phaseSpectrum.resize(fftSize / 2);
    generateWindow();
}

inline void FftAnalyzer::setFFTOrder(int order)
{
    fftOrder = juce::jlimit(8, 14, order);
    fftSize = 1 << fftOrder;
    fft = juce::dsp::FFT(fftOrder);
    fftData.resize(fftSize * 2);
    magnitudeSpectrum.resize(fftSize / 2);
    phaseSpectrum.resize(fftSize / 2);
    generateWindow();
}

inline void FftAnalyzer::generateWindow()
{
    window.resize(fftSize);
    for (int i = 0; i < fftSize; ++i) {
        window[i] = std::sin(juce::MathConstants<float>::pi * i / (fftSize - 1));
    }
}

inline void FftAnalyzer::performFFT(const float* input, int numSamples)
{
    if (numSamples < fftSize) {
        std::fill(fftData.begin(), fftData.end(), 0.0f);
        for (int i = 0; i < numSamples; ++i) {
            fftData[i * 2] = input[i] * window[i];
            fftData[i * 2 + 1] = 0.0f;
        }
    } else {
        for (int i = 0; i < fftSize; ++i) {
            fftData[i * 2] = input[i] * window[i];
            fftData[i * 2 + 1] = 0.0f;
        }
    }

    fft.performRealOnlyForwardTransform(fftData.data(), false);

    for (int i = 0; i < fftSize / 2; ++i) {
        float real = fftData[i * 2];
        float imag = fftData[i * 2 + 1];
        
        magnitudeSpectrum[i] = std::sqrt(real * real + imag * imag) / fftSize;
        phaseSpectrum[i] = std::atan2(imag, real);
    }
}

inline void FftAnalyzer::performFFT(const juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumSamples() < 1) return;

    auto* channelData = buffer.getReadPointer(0);
    performFFT(channelData, buffer.getNumSamples());
}

inline float FftAnalyzer::getMagnitude(int bin) const
{
    if (bin >= 0 && bin < (int)magnitudeSpectrum.size()) {
        return magnitudeSpectrum[bin];
    }
    return 0.0f;
}

inline float FftAnalyzer::getMagnitudeForFrequency(float frequencyHz, float sampleRate) const
{
    float binWidth = getBinWidth(sampleRate);
    int bin = static_cast<int>(frequencyHz / binWidth);
    return getMagnitude(bin);
}

inline float FftAnalyzer::getBinWidth(float sampleRate) const
{
    return sampleRate / fftSize;
}

inline void FftAnalyzer::clear()
{
    std::fill(magnitudeSpectrum.begin(), magnitudeSpectrum.end(), 0.0f);
    std::fill(phaseSpectrum.begin(), phaseSpectrum.end(), 0.0f);
    std::fill(fftData.begin(), fftData.end(), 0.0f);
}
