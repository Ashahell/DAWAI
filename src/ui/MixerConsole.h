#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include "../project/Project.h"

class ChannelStrip : public juce::Component {
public:
    ChannelStrip(int channelIndex);
    ~ChannelStrip() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setTrackName(const juce::String& name);
    void setVolume(float vol);
    float getVolume() const { return volume; }

    void setPan(float p);
    float getPan() const { return pan; }

    void setMuted(bool m);
    bool isMuted() const { return muted; }

    void setSolo(bool s);
    bool isSolo() const { return solo; }

    void setMeterLevel(float level);
    float getMeterLevel() const { return meterLevel; }

private:
    int channelIndex;
    juce::String trackName;
    float volume = 1.0f;
    float pan = 0.0f;
    bool muted = false;
    bool solo = false;
    float meterLevel = 0.0f;

    static constexpr int stripWidth = 100;
    static constexpr int faderHeight = 100;
    static constexpr int knobSize = 32;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStrip)
};

inline ChannelStrip::ChannelStrip(int index) : channelIndex(index) {
}

inline ChannelStrip::~ChannelStrip() {
}

inline void ChannelStrip::setTrackName(const juce::String& name) {
    trackName = name;
    repaint();
}

inline void ChannelStrip::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xFF1E1E1E));
    
    int w = getWidth();
    int h = getHeight();
    
    // Calculate relative positions based on actual height
    int labelHeight = 20;
    int faderAreaTop = 28;
    int faderAreaHeight = h - 50; // Leave room for M/S buttons and dB
    int msButtonY = h - 40;
    int dbY = h - 20;
    
    // Fader/meter background
    g.setColour(juce::Colour(0xFF2D2D2D));
    int meterX = w / 2 - 35;
    g.fillRect(meterX, faderAreaTop, 70, faderAreaHeight);

    // Meter levels
    float meterHeight = faderAreaHeight * meterLevel;
    if (meterLevel > 0.9f) {
        g.setColour(juce::Colours::red);
    } else if (meterLevel > 0.7f) {
        g.setColour(juce::Colours::yellow);
    } else {
        g.setColour(juce::Colours::green);
    }
    g.fillRect(meterX, faderAreaTop + faderAreaHeight - (int)meterHeight, 28, (int)meterHeight);
    g.fillRect(meterX + 35, faderAreaTop + faderAreaHeight - (int)meterHeight, 28, (int)meterHeight);

    // Fader
    int faderY = faderAreaTop + (int)((1.0f - volume) * (faderAreaHeight - 20));
    g.setColour(juce::Colour(0xFF505050));
    g.fillRect(8, faderY, w - 16, 20);

    g.setColour(juce::Colour(0xFF808080));
    g.drawRect(8.0f, (float)faderY, (float)(w - 16), 20.0f);

    // Track name label
    g.setColour(juce::Colours::white);
    juce::String label = trackName.isNotEmpty() ? trackName : "Ch " + juce::String(channelIndex + 1);
    if (label.length() > 8) label = label.substring(0, 8);
    g.drawText(label, 0, 4, w, labelHeight, juce::Justification::centred);

    // Mute button
    g.setColour(muted ? juce::Colours::red : juce::Colour(0xFF606060));
    g.fillRect(w/2 - 25, msButtonY, 20, 18);
    if (muted) g.setColour(juce::Colours::white);
    g.drawText("M", w/2 - 25, msButtonY, 20, 18, juce::Justification::centred);

    // Solo button
    g.setColour(solo ? juce::Colours::yellow : juce::Colour(0xFF606060));
    g.fillRect(w/2 + 5, msButtonY, 20, 18);
    if (solo) g.setColour(juce::Colours::black);
    g.drawText("S", w/2 + 5, msButtonY, 20, 18, juce::Justification::centred);

    // dB display
    float dB = (volume > 0.0001f) ? (20.0f * std::log10(volume)) : -60.0f;
    g.setColour(juce::Colour(0xFFB0B0B0));
    g.drawText(juce::String::formatted("%.1f", dB),
        0, dbY, w, 16, juce::Justification::centred);

    g.setColour(juce::Colour(0xFF404040));
    g.drawLine(0, 0, 0, h - 1);
}

inline void ChannelStrip::resized() {
}

inline void ChannelStrip::setVolume(float vol) {
    volume = juce::jlimit(0.0f, 2.0f, vol);
    repaint();
}

inline void ChannelStrip::setPan(float p) {
    pan = juce::jlimit(-1.0f, 1.0f, p);
    repaint();
}

inline void ChannelStrip::setMuted(bool m) {
    muted = m;
    repaint();
}

inline void ChannelStrip::setSolo(bool s) {
    solo = s;
    repaint();
}

inline void ChannelStrip::setMeterLevel(float level) {
    meterLevel = juce::jlimit(0.0f, 1.0f, level);
}

class MasterStrip : public juce::Component {
public:
    MasterStrip() {
        volumeSlider.setRange(0.0, 2.0);
        volumeSlider.setValue(1.0);
        volumeSlider.setSliderStyle(juce::Slider::LinearVertical);
        addAndMakeVisible(volumeSlider);

        meter.setOpaque(false);
        addAndMakeVisible(meter);

        setOpaque(true);
    }

    void setMeterLevel(float level) {
        meterLevel = juce::jlimit(0.0f, 1.0f, level);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xFF1E1E1E));

        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(11.0f, juce::Font::bold));
        g.drawText("MASTER", 0, 4, getWidth(), 16, juce::Justification::centred);

        int meterW = 12;
        int meterX = getWidth() / 2 - meterW - 2;
        float meterH = (float)(getHeight() - 40);
        float filledH = meterH * meterLevel;

        g.setColour(juce::Colour(0xFF303030));
        g.fillRect((float)meterX, 24.0f, (float)meterW, meterH);
        g.fillRect((float)(meterX + meterW + 4), 24.0f, (float)meterW, meterH);

        if (meterLevel > 0.01f) {
            g.setColour(meterLevel > 0.9f ? juce::Colours::red :
                        meterLevel > 0.7f ? juce::Colours::yellow :
                        juce::Colours::green);
            g.fillRect((float)meterX, 24.0f + meterH - filledH, (float)meterW, filledH);
            g.fillRect((float)(meterX + meterW + 4), 24.0f + meterH - filledH, (float)meterW, filledH);
        }

        volumeSlider.setBounds(4, 24, getWidth() - 8, (int)meterH);
    }

    void resized() override {
    }

private:
    float meterLevel = 0.0f;
    juce::Slider volumeSlider;
    class MeterDisplay : public juce::Component {
    public:
        void paint(juce::Graphics& g) override {
            g.fillAll(juce::Colour(0xFF303030));
        }
    } meter;
};

class MixerConsole : public juce::Component {
public:
    MixerConsole(Project& project);
    ~MixerConsole() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void updateFromProject();
    void setNumChannels(int num);
    void setMeterLevel(int channel, float level);
    void setMasterMeterLevel(float level);

private:
    Project& project;
    std::vector<std::unique_ptr<ChannelStrip>> channelStrips;
    int numChannels = 0;

    static constexpr int stripWidth = 100;
    static constexpr int masterStripWidth = 100;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerConsole)
};

inline MixerConsole::MixerConsole(Project& p) : project(p) {
    setOpaque(true);
    updateFromProject();
}

inline MixerConsole::~MixerConsole() = default;

inline void MixerConsole::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xFF1A1A1A));
    
    g.setColour(juce::Colour(0xFF303030));
    g.fillRect(0, 0, getWidth(), 28);
    
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(12.0f, juce::Font::bold));
    g.drawText("MIXER", 10, 6, 100, 16, juce::Justification::centredLeft);
}

inline void MixerConsole::resized() {
    int headerHeight = 28;
    int y = headerHeight;
    int h = getHeight() - headerHeight;
    int x = 0;
    for (auto& strip : channelStrips) {
        if (strip != nullptr) {
            strip->setBounds(x, y, stripWidth, h);
            x += stripWidth;
        }
    }
}

inline void MixerConsole::updateFromProject() {
    numChannels = project.getNumTracks();

    while ((int)channelStrips.size() < numChannels) {
        int index = (int)channelStrips.size();
        auto strip = std::make_unique<ChannelStrip>(index);
        channelStrips.push_back(std::move(strip));
        addAndMakeVisible(*channelStrips.back());
    }

    while ((int)channelStrips.size() > numChannels && !channelStrips.empty()) {
        channelStrips.pop_back();
    }

    for (int i = 0; i < numChannels && i < (int)channelStrips.size(); ++i) {
        auto track = project.getTrack(i);
        if (track.isValid()) {
            juce::String name = track.getProperty("name", "Track " + juce::String(i + 1)).toString();
            float vol = track.getProperty("volume", 1.0f);
            float pan = track.getProperty("pan", 0.0f);
            bool mute = track.getProperty("mute", false);
            bool solo = track.getProperty("solo", false);

            channelStrips[i]->setTrackName(name);
            channelStrips[i]->setVolume(vol);
            channelStrips[i]->setPan(pan);
            channelStrips[i]->setMuted(mute);
            channelStrips[i]->setSolo(solo);
        }
    }

    resized();
    repaint();
}

inline void MixerConsole::setNumChannels(int num) {
    numChannels = num;
    updateFromProject();
}

inline void MixerConsole::setMeterLevel(int channel, float level) {
    if (channel >= 0 && channel < (int)channelStrips.size()) {
        channelStrips[channel]->setMeterLevel(level);
        channelStrips[channel]->repaint();
    }
}

inline void MixerConsole::setMasterMeterLevel(float level) {
    (void)level;
}
