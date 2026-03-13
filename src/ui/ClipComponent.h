#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "../project/Clip.h"

class ClipComponent : public juce::Component {
public:
    ClipComponent(const juce::ValueTree& clipData);
    ~ClipComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setWaveformData(const float* data, int numSamples);
    void clearWaveformData();

    void setSelected(bool selected);
    bool isSelected() const { return selected; }

    const juce::ValueTree& getClipData() const { return clipData; }

    double getStartTime() const;
    double getDuration() const;

    std::function<void(ClipComponent*)> onClicked;
    std::function<void(ClipComponent*, const juce::String&)> onDoubleClicked;

private:
    void drawWaveform(juce::Graphics& g);
    void drawPlayhead(juce::Graphics& g);

    juce::ValueTree clipData;
    std::vector<float> waveformData;
    bool selected = false;
    bool muted = false;

    static constexpr int waveformDownsample = 4;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClipComponent)
};

inline ClipComponent::ClipComponent(const juce::ValueTree& data)
    : clipData(data) {
    setOpaque(true);
    muted = data.getProperty("muted", false);
}

inline ClipComponent::~ClipComponent() {
}

inline void ClipComponent::paint(juce::Graphics& g) {
    if (muted) {
        g.fillAll(juce::Colours::grey);
    } else {
        g.fillAll(juce::Colours::blue.withAlpha(0.6f));
    }

    if (selected) {
        g.setColour(juce::Colours::yellow);
        g.drawRect(getLocalBounds(), 2);
    } else {
        g.setColour(juce::Colours::black.withAlpha(0.3f));
        g.drawRect(getLocalBounds(), 1);
    }

    if (!waveformData.empty()) {
        drawWaveform(g);
    } else {
        g.setColour(juce::Colours::white.withAlpha(0.5f));
        g.drawText(getClipData().getProperty("name", "Clip"),
            5, 5, getWidth() - 10, getHeight() - 10,
            juce::Justification::centred);
    }

    drawPlayhead(g);
}

inline void ClipComponent::resized() {
}

inline void ClipComponent::setWaveformData(const float* data, int numSamples) {
    waveformData.clear();
    if (data == nullptr || numSamples <= 0) return;

    int downsampledSize = numSamples / waveformDownsample;
    waveformData.reserve(downsampledSize);

    for (int i = 0; i < downsampledSize; ++i) {
        float maxVal = 0.0f;
        for (int j = 0; j < waveformDownsample; ++j) {
            maxVal = std::max(maxVal, std::abs(data[i * waveformDownsample + j]));
        }
        waveformData.push_back(maxVal);
    }

    repaint();
}

inline void ClipComponent::clearWaveformData() {
    waveformData.clear();
    repaint();
}

inline void ClipComponent::setSelected(bool sel) {
    if (selected != sel) {
        selected = sel;
        repaint();
    }
}

inline double ClipComponent::getStartTime() const {
    return clipData.getProperty("start", 0.0);
}

inline double ClipComponent::getDuration() const {
    return clipData.getProperty("duration", 0.0);
}

inline void ClipComponent::drawWaveform(juce::Graphics& g) {
    if (waveformData.empty()) return;

    g.setColour(juce::Colours::white.withAlpha(0.8f));
    
    int w = getWidth();
    int h = getHeight();
    int centerY = h / 2;
    
    float* channelData = waveformData.data();
    int numSamples = static_cast<int>(waveformData.size());
    
    juce::Path waveformPath;
    waveformPath.startNewSubPath(0, centerY);
    
    for (int x = 0; x < w; ++x) {
        int sampleIndex = (x * numSamples) / w;
        sampleIndex = juce::jlimit(0, numSamples - 1, sampleIndex);
        
        float amplitude = channelData[sampleIndex];
        int y = centerY - (int)(amplitude * (h / 2 - 2));
        y = juce::jlimit(2, h - 2, y);
        
        waveformPath.lineTo(x, y);
    }
    
    for (int x = w - 1; x >= 0; --x) {
        int sampleIndex = (x * numSamples) / w;
        sampleIndex = juce::jlimit(0, numSamples - 1, sampleIndex);
        
        float amplitude = channelData[sampleIndex];
        int y = centerY + (int)(amplitude * (h / 2 - 2));
        y = juce::jlimit(2, h - 2, y);
        
        waveformPath.lineTo(x, y);
    }
    
    waveformPath.closeSubPath();
    g.fillPath(waveformPath);
}

inline void ClipComponent::drawPlayhead(juce::Graphics& g) {
    g.setColour(juce::Colours::red);
    int playheadX = getWidth() / 4;
    g.drawLine(playheadX, 0, playheadX, getHeight());
}
