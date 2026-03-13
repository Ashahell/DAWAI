#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

class WaveformDisplay : public juce::Component {
public:
    WaveformDisplay();
    ~WaveformDisplay() override;

    void setAudioBuffer(const juce::AudioBuffer<float>* buffer, double sampleRate);
    void clearAudioBuffer();

    void setPlayheadPosition(double positionSeconds);
    double getPlayheadPosition() const { return playheadPosition; }

    void setLoopRegion(double startSeconds, double endSeconds);
    void clearLoopRegion();

    void setZoomLevel(double pixelsPerSecond);
    double getZoomLevel() const { return pixelsPerSecond; }

    void setScrollOffset(double offsetSeconds);
    double getScrollOffset() const { return scrollOffset; }

    void setWaveformColor(juce::Colour color);
    void setBackgroundColor(juce::Colour color);
    void setPlayheadColor(juce::Colour color);
    void setLoopRegionColor(juce::Colour color);

    void setCenterLineVisible(bool visible);
    void setGridVisible(bool visible);

    void setRange(double startTime, double endTime);

    enum class DisplayMode {
        Normal,
        Mini,
        Stem
    };
    void setDisplayMode(DisplayMode mode);
    DisplayMode getDisplayMode() const { return displayMode; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    const juce::AudioBuffer<float>* audioBuffer = nullptr;
    double sampleRate = 44100.0;

    double playheadPosition = -1.0;
    double loopStart = -1.0;
    double loopEnd = -1.0;

    double pixelsPerSecond = 100.0;
    double scrollOffset = 0.0;

    double rangeStart = 0.0;
    double rangeEnd = 0.0;

    juce::Colour waveformColor = juce::Colours::lightgreen;
    juce::Colour backgroundColor = juce::Colour(0xFF2D2D2D);
    juce::Colour playheadColor = juce::Colours::red;
    juce::Colour loopRegionColor = juce::Colour(0x40FFFF00);
    juce::Colour gridColor = juce::Colour(0xFF3E3E3E);
    juce::Colour centerLineColor = juce::Colour(0xFF5E5E5E);

    bool showCenterLine = true;
    bool showGrid = false;

    DisplayMode displayMode = DisplayMode::Normal;

    void drawWaveform(juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawPlayhead(juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawLoopRegion(juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawGrid(juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawCenterLine(juce::Graphics& g, juce::Rectangle<int> bounds);

    double timeToX(double time) const;
    double xToTime(int x) const;

    void computeMinMax(int startSample, int numSamples, float& minVal, float& maxVal) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};

inline WaveformDisplay::WaveformDisplay() {
    setOpaque(true);
}

inline WaveformDisplay::~WaveformDisplay() {
}

inline void WaveformDisplay::setAudioBuffer(const juce::AudioBuffer<float>* buffer, double sampleRate) {
    audioBuffer = buffer;
    this->sampleRate = sampleRate;

    if (buffer != nullptr && sampleRate > 0) {
        rangeEnd = buffer->getNumSamples() / sampleRate;
    } else {
        rangeEnd = 0.0;
    }

    repaint();
}

inline void WaveformDisplay::clearAudioBuffer() {
    audioBuffer = nullptr;
    repaint();
}

inline void WaveformDisplay::setPlayheadPosition(double positionSeconds) {
    playheadPosition = positionSeconds;
    repaint();
}

inline void WaveformDisplay::setLoopRegion(double startSeconds, double endSeconds) {
    loopStart = startSeconds;
    loopEnd = endSeconds;
    repaint();
}

inline void WaveformDisplay::clearLoopRegion() {
    loopStart = -1.0;
    loopEnd = -1.0;
    repaint();
}

inline void WaveformDisplay::setZoomLevel(double pixelsPerSecond) {
    this->pixelsPerSecond = juce::jmax(1.0, pixelsPerSecond);
    repaint();
}

inline void WaveformDisplay::setScrollOffset(double offsetSeconds) {
    scrollOffset = juce::jmax(0.0, offsetSeconds);
    repaint();
}

inline void WaveformDisplay::setWaveformColor(juce::Colour color) {
    waveformColor = color;
    repaint();
}

inline void WaveformDisplay::setBackgroundColor(juce::Colour color) {
    backgroundColor = color;
    repaint();
}

inline void WaveformDisplay::setPlayheadColor(juce::Colour color) {
    playheadColor = color;
    repaint();
}

inline void WaveformDisplay::setLoopRegionColor(juce::Colour color) {
    loopRegionColor = color;
    repaint();
}

inline void WaveformDisplay::setCenterLineVisible(bool visible) {
    showCenterLine = visible;
    repaint();
}

inline void WaveformDisplay::setGridVisible(bool visible) {
    showGrid = visible;
    repaint();
}

inline void WaveformDisplay::setRange(double startTime, double endTime) {
    rangeStart = startTime;
    rangeEnd = endTime;
    repaint();
}

inline void WaveformDisplay::setDisplayMode(DisplayMode mode) {
    displayMode = mode;

    switch (mode) {
        case DisplayMode::Mini:
            setWaveformColor(juce::Colours::lightblue);
            showGrid = false;
            showCenterLine = false;
            break;
        case DisplayMode::Stem:
            setWaveformColor(juce::Colours::orange);
            showGrid = true;
            showCenterLine = true;
            break;
        case DisplayMode::Normal:
        default:
            setWaveformColor(juce::Colours::lightgreen);
            showGrid = false;
            showCenterLine = true;
            break;
    }

    repaint();
}

inline void WaveformDisplay::paint(juce::Graphics& g) {
    g.fillAll(backgroundColor);

    auto bounds = getLocalBounds();

    if (showGrid) {
        drawGrid(g, bounds);
    }

    if (showCenterLine) {
        drawCenterLine(g, bounds);
    }

    if (loopStart >= 0 && loopEnd > loopStart) {
        drawLoopRegion(g, bounds);
    }

    if (audioBuffer != nullptr && audioBuffer->getNumSamples() > 0) {
        drawWaveform(g, bounds);
    }

    if (playheadPosition >= 0) {
        drawPlayhead(g, bounds);
    }
}

inline void WaveformDisplay::resized() {
    repaint();
}

inline void WaveformDisplay::drawWaveform(juce::Graphics& g, juce::Rectangle<int> bounds) {
    if (audioBuffer == nullptr) return;

    const int width = bounds.getWidth();
    const int height = bounds.getHeight();
    const int centerY = bounds.getCentreY();

    g.setColour(waveformColor);

    const double visibleStart = scrollOffset;
    const double visibleEnd = scrollOffset + (width / pixelsPerSecond);

    const int startSample = juce::jmax(0, (int)(visibleStart * sampleRate));
    const int endSample = juce::jmin(audioBuffer->getNumSamples(), (int)(visibleEnd * sampleRate));

    if (endSample <= startSample) return;

    const int numChannels = audioBuffer->getNumChannels();

    juce::Path waveformPath;

    for (int ch = 0; ch < numChannels; ++ch) {
        const float* channelData = audioBuffer->getReadPointer(ch);

        const int samplesPerPixel = juce::jmax(1, (endSample - startSample) / width);

        for (int x = 0; x < width; ++x) {
            const int sampleStart = startSample + (x * samplesPerPixel);
            const int sampleEnd = juce::jmin(sampleStart + samplesPerPixel, endSample);

            if (sampleStart >= sampleEnd) continue;

            float minVal = 1.0f;
            float maxVal = -1.0f;

            for (int s = sampleStart; s < sampleEnd; ++s) {
                float sample = channelData[s];
                if (sample < minVal) minVal = sample;
                if (sample > maxVal) maxVal = sample;
            }

            const int yMin = centerY + (int)(minVal * (height / 2.0f));
            const int yMax = centerY + (int)(maxVal * (height / 2.0f));

            g.drawVerticalLine(bounds.getX() + x, (float)yMin, (float)yMax);
        }
    }
}

inline void WaveformDisplay::drawPlayhead(juce::Graphics& g, juce::Rectangle<int> bounds) {
    if (playheadPosition < scrollOffset) return;

    double relativeTime = playheadPosition - scrollOffset;
    int x = (int)(relativeTime * pixelsPerSecond);

    if (x >= 0 && x < bounds.getWidth()) {
        g.setColour(playheadColor);
        g.drawVerticalLine(bounds.getX() + x, (float)bounds.getY(), (float)bounds.getBottom());
    }
}

inline void WaveformDisplay::drawLoopRegion(juce::Graphics& g, juce::Rectangle<int> bounds) {
    if (loopStart < scrollOffset && loopEnd < scrollOffset) return;

    int startX = timeToX(loopStart);
    int endX = timeToX(loopEnd);

    startX = juce::jmax(0, startX);
    endX = juce::jmin(bounds.getWidth(), endX);

    if (endX > startX) {
        g.setColour(loopRegionColor);
        g.fillRect(bounds.getX() + startX, bounds.getY(), endX - startX, bounds.getHeight());
    }
}

inline void WaveformDisplay::drawGrid(juce::Graphics& g, juce::Rectangle<int> bounds) {
    g.setColour(gridColor);

    const double pixelsPerBeat = pixelsPerSecond * (60.0 / 120.0);
    const int beatSpacing = juce::jmax(1, (int)(pixelsPerBeat / 4.0));

    for (int x = 0; x < bounds.getWidth(); x += beatSpacing) {
        g.drawVerticalLine(bounds.getX() + x, (float)bounds.getY(), (float)bounds.getBottom());
    }

    const int numHorizontalLines = 4;
    const int lineSpacing = bounds.getHeight() / numHorizontalLines;
    for (int y = lineSpacing; y < bounds.getHeight(); y += lineSpacing) {
        g.drawHorizontalLine(bounds.getY() + y, (float)bounds.getX(), (float)bounds.getRight());
    }
}

inline void WaveformDisplay::drawCenterLine(juce::Graphics& g, juce::Rectangle<int> bounds) {
    g.setColour(centerLineColor);
    g.drawHorizontalLine((float)bounds.getCentreY(), (float)bounds.getX(), (float)bounds.getRight());
}

inline double WaveformDisplay::timeToX(double time) const {
    return (time - scrollOffset) * pixelsPerSecond;
}

inline double WaveformDisplay::xToTime(int x) const {
    return scrollOffset + (x / pixelsPerSecond);
}

inline void WaveformDisplay::computeMinMax(int startSample, int numSamples, float& minVal, float& maxVal) const {
    if (audioBuffer == nullptr || numSamples <= 0) {
        minVal = 0.0f;
        maxVal = 0.0f;
        return;
    }

    minVal = 1.0f;
    maxVal = -1.0f;

    const int numChannels = audioBuffer->getNumChannels();

    for (int ch = 0; ch < numChannels; ++ch) {
        const float* channelData = audioBuffer->getReadPointer(ch);

        for (int i = 0; i < numSamples; ++i) {
            int sampleIdx = startSample + i;
            if (sampleIdx >= audioBuffer->getNumSamples()) break;

            float sample = channelData[sampleIdx];
            if (sample < minVal) minVal = sample;
            if (sample > maxVal) maxVal = sample;
        }
    }
}
