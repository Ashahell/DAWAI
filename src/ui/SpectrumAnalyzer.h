#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "engine/FftAnalyzer.h"

class SpectrumAnalyzer : public juce::Component,
                      private juce::Timer
{
public:
    SpectrumAnalyzer();
    ~SpectrumAnalyzer() override;

    void setFFTSize(int size);
    int getFFTSize() const { return fftSize; }

    void setRange(float minFreq, float maxFreq);
    void setRefreshRate(int hz);

    void pushBuffer(const float* data, int numSamples);

    void setLogarithmicScale(bool logarithmic);
    bool getLogarithmicScale() const { return logarithmicScale; }

    void setHighResolution(bool highRes);
    bool getHighResolution() const { return highResolution; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawSpectrum(juce::Graphics& g);

    FftAnalyzer analyzer;
    int fftSize = 1024;

    float minFrequency = 20.0f;
    float maxFrequency = 20000.0f;
    int refreshRate = 30;

    bool logarithmicScale = true;
    bool highResolution = false;

    std::vector<float> scopeData;
    juce::CriticalSection dataLock;
};

inline SpectrumAnalyzer::SpectrumAnalyzer()
{
    setOpaque(true);
    startTimer(1000 / refreshRate);
    scopeData.resize(fftSize / 2);
}

inline SpectrumAnalyzer::~SpectrumAnalyzer()
{
    stopTimer();
}

inline void SpectrumAnalyzer::setFFTSize(int size)
{
    fftSize = size;
    analyzer.setFFTOrder(static_cast<int>(std::log2(size)));
    scopeData.resize(fftSize / 2);
}

inline void SpectrumAnalyzer::setRange(float minFreq, float maxFreq)
{
    minFrequency = minFreq;
    maxFrequency = maxFreq;
    repaint();
}

inline void SpectrumAnalyzer::setRefreshRate(int hz)
{
    refreshRate = hz;
    startTimer(1000 / refreshRate);
}

inline void SpectrumAnalyzer::pushBuffer(const float* data, int numSamples)
{
    juce::ScopedLock lock(dataLock);
    analyzer.performFFT(data, numSamples);
    
    auto spectrum = analyzer.getMagnitudeSpectrum();
    for (size_t i = 0; i < scopeData.size() && i < spectrum.size(); ++i) {
        scopeData[i] = spectrum[i];
    }
}

inline void SpectrumAnalyzer::setLogarithmicScale(bool logarithmic)
{
    logarithmicScale = logarithmic;
    repaint();
}

inline void SpectrumAnalyzer::setHighResolution(bool highRes)
{
    highResolution = highRes;
    repaint();
}

inline void SpectrumAnalyzer::timerCallback()
{
    repaint();
}

inline void SpectrumAnalyzer::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);

    g.setColour(juce::Colours::darkgrey);
    for (int i = 0; i < 10; ++i) {
        float y = getHeight() * (i + 1) / 10;
        g.drawHorizontalLine((int)y, 0.0f, (float)getWidth());
    }

    for (int i = 0; i < 10; ++i) {
        float x = getWidth() * i / 10;
        g.drawVerticalLine((int)x, 0.0f, (float)getHeight());
    }

    drawSpectrum(g);
}

inline void SpectrumAnalyzer::resized()
{
}

inline void SpectrumAnalyzer::drawSpectrum(juce::Graphics& g)
{
    juce::ScopedLock lock(dataLock);

    if (scopeData.empty()) return;

    juce::Path spectrumPath;
    bool pathStarted = false;

    for (int x = 0; x < getWidth(); ++x) {
        float freq;
        if (logarithmicScale) {
            float t = (float)x / getWidth();
            freq = minFrequency * std::pow(maxFrequency / minFrequency, t);
        } else {
            freq = minFrequency + (maxFrequency - minFrequency) * x / getWidth();
        }

        float binWidth = 44100.0f / fftSize;
        int bin = static_cast<int>(freq / binWidth);

        if (bin >= 0 && bin < (int)scopeData.size()) {
            float magnitude = scopeData[bin];
            float db = 20.0f * std::log10(magnitude + 0.0001f);
            float normalizedDb = (db + 60.0f) / 60.0f;
            normalizedDb = juce::jlimit(0.0f, 1.0f, normalizedDb);

            float y = getHeight() * (1.0f - normalizedDb);

            if (!pathStarted) {
                spectrumPath.startNewSubPath(x, y);
                pathStarted = true;
            } else {
                spectrumPath.lineTo(x, y);
            }
        }
    }

    juce::ColourGradient gradient(juce::Colours::green, 0, getHeight(),
                                   juce::Colours::red, 0, 0);
    g.setGradientFill(gradient);

    g.strokePath(spectrumPath, juce::PathStrokeType(2.0f));

    g.setColour(juce::Colours::white);
    g.setFont(10.0f);

    if (logarithmicScale) {
        float frequencies[] = {100, 1000, 10000};
        for (float freq : frequencies) {
            float t = std::log10(freq / minFrequency) / std::log10(maxFrequency / minFrequency);
            int x = static_cast<int>(t * getWidth());
            if (x >= 0 && x < getWidth()) {
                g.drawText(juce::String(freq >= 1000 ? freq/1000 : freq) + (freq >= 1000 ? "k" : "Hz"),
                    x - 15, getHeight() - 15, 30, 15, juce::Justification::centred);
            }
        }
    }
}
