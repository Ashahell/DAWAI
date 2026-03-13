#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../engine/SystemMonitor.h"

class SystemMonitorView : public juce::Component,
                       private juce::Timer {
public:
    SystemMonitorView();
    ~SystemMonitorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setSystemMonitor(SystemMonitor* monitor);
    SystemMonitor* getSystemMonitor() const { return systemMonitor; }

    void setUpdateInterval(int milliseconds);
    int getUpdateInterval() const { return updateIntervalMs; }

private:
    void timerCallback() override;
    void drawMeter(juce::Graphics& g, const juce::Rectangle<int>& bounds, float value, 
                   const juce::String& label, juce::Colour colour);

    SystemMonitor* systemMonitor = nullptr;
    int updateIntervalMs = 500;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SystemMonitorView)
};

inline SystemMonitorView::SystemMonitorView() {
    startTimer(updateIntervalMs);
    setOpaque(true);
}

inline SystemMonitorView::~SystemMonitorView() {
    stopTimer();
}

inline void SystemMonitorView::setSystemMonitor(SystemMonitor* monitor) {
    systemMonitor = monitor;
    repaint();
}

inline void SystemMonitorView::setUpdateInterval(int milliseconds) {
    updateIntervalMs = milliseconds;
    stopTimer();
    startTimer(updateIntervalMs);
}

inline void SystemMonitorView::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::black);

    if (systemMonitor == nullptr) {
        g.setColour(juce::Colours::grey);
        g.setFont(14.0f);
        g.drawText("No System Monitor", getLocalBounds(), juce::Justification::centred);
        return;
    }

    auto area = getLocalBounds();
    area.reduce(10, 10);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(14.0f, juce::Font::bold));
    g.drawText("System Monitor", area.removeFromTop(20), juce::Justification::centredLeft);

    area.removeFromTop(10);

    float cpuUsage = systemMonitor->getCpuMonitor().getCpuUsage();
    auto cpuBounds = area.removeFromTop(25);
    drawMeter(g, cpuBounds, cpuUsage, "CPU", juce::Colours::green);

    float memoryUsage = systemMonitor->getMemoryMonitor().getUsagePercentage();
    auto memBounds = area.removeFromTop(25);
    drawMeter(g, memBounds, memoryUsage, "Memory", juce::Colours::cyan);

    float audioCpu = systemMonitor->getCpuMonitor().getCpuUsage();
    auto audioBounds = area.removeFromTop(25);
    drawMeter(g, audioBounds, audioCpu, "Audio", juce::Colours::orange);

    g.setColour(juce::Colours::lightgrey);
    g.setFont(12.0f);
    g.drawText("Sample Rate: " + juce::String(systemMonitor->getSampleRate() / 1000.0, 1) + " kHz", area.removeFromTop(20), juce::Justification::centredLeft);
    g.drawText("Buffer Size: " + juce::String(systemMonitor->getBufferSize()) + " samples", area.removeFromTop(20), juce::Justification::centredLeft);
}

inline void SystemMonitorView::resized() {
    repaint();
}

inline void SystemMonitorView::timerCallback() {
    if (systemMonitor != nullptr) {
        systemMonitor->update();
    }
    repaint();
}

inline void SystemMonitorView::drawMeter(juce::Graphics& g, const juce::Rectangle<int>& bounds, 
                                        float value, const juce::String& label, juce::Colour colour) {
    g.setColour(juce::Colours::darkgrey);
    g.fillRect(bounds);

    int barWidth = static_cast<int>((bounds.getWidth() - 4) * juce::jlimit(0.0f, 1.0f, value / 100.0f));

    g.setColour(colour);
    g.fillRect(bounds.getX() + 2, bounds.getY() + 2, barWidth, bounds.getHeight() - 4);

    g.setColour(juce::Colours::white);
    g.setFont(12.0f);
    g.drawText(label + ": " + juce::String(value, 1) + "%", 
               bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
               juce::Justification::centredLeft);
}
