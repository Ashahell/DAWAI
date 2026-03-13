#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../engine/Transport.h"
#include "../app/Constants.h"

class TransportBarView : public juce::Component,
                       private juce::Button::Listener,
                       private juce::Slider::Listener {
public:
    TransportBarView();
    ~TransportBarView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setTransport(Transport* transport);
    Transport* getTransport() const { return transport; }

    void updateDisplay();

    std::function<void()> onPlay;
    std::function<void()> onStop;
    std::function<void()> onRecord;
    std::function<void()> onRewind;
    std::function<void()> onForward;
    std::function<void()> onLoop;
    std::function<void()> onMetronome;
    std::function<void(double)> onTempoChanged;
    std::function<void(double)> onPositionChanged;

private:
    void buttonClicked(juce::Button* button) override;
    void sliderValueChanged(juce::Slider* slider) override;

    Transport* transport = nullptr;

    juce::TextButton playButton;
    juce::TextButton stopButton;
    juce::TextButton recordButton;
    juce::TextButton rewindButton;
    juce::TextButton forwardButton;
    juce::TextButton loopButton;
    juce::TextButton metronomeButton;

    juce::Slider tempoSlider;
    juce::Label tempoLabel;
    juce::Label timeDisplay;
    juce::Label beatDisplay;

    bool isPlaying = false;
    bool isRecording = false;
    bool isLooping = false;
    bool metronomeOn = false;

    static constexpr int buttonSize = 32;
};

inline TransportBarView::TransportBarView() {
    playButton.setButtonText(">");
    playButton.addListener(this);
    addAndMakeVisible(playButton);

    stopButton.setButtonText("[]");
    stopButton.addListener(this);
    addAndMakeVisible(stopButton);

    recordButton.setButtonText("R");
    recordButton.addListener(this);
    addAndMakeVisible(recordButton);

    rewindButton.setButtonText("<<");
    rewindButton.addListener(this);
    addAndMakeVisible(rewindButton);

    forwardButton.setButtonText(">>");
    forwardButton.addListener(this);
    addAndMakeVisible(forwardButton);

    loopButton.setButtonText("L");
    loopButton.setClickingTogglesState(true);
    loopButton.addListener(this);
    addAndMakeVisible(loopButton);

    metronomeButton.setButtonText("M");
    metronomeButton.setClickingTogglesState(true);
    metronomeButton.addListener(this);
    addAndMakeVisible(metronomeButton);

    tempoSlider.setRange(Constants::Transport::kMinBpmSlider, Constants::Transport::kMaxBpmSlider, Constants::Transport::kDefaultTempoSliderRange);
    tempoSlider.setValue(Constants::Transport::kDefaultBPM);
    tempoSlider.addListener(this);
    addAndMakeVisible(tempoSlider);

    tempoLabel.setText("120.0 BPM", juce::dontSendNotification);
    tempoLabel.setFont(juce::Font(12.0f));
    addAndMakeVisible(tempoLabel);

    timeDisplay.setText("00:00:00.000", juce::dontSendNotification);
    timeDisplay.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(timeDisplay);

    beatDisplay.setText("1|1|1", juce::dontSendNotification);
    beatDisplay.setFont(juce::Font(14.0f));
    addAndMakeVisible(beatDisplay);
}

inline TransportBarView::~TransportBarView() {
}

inline void TransportBarView::setTransport(Transport* t) {
    transport = t;
    updateDisplay();
}

inline void TransportBarView::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey.darker());
}

inline void TransportBarView::resized() {
    auto area = getLocalBounds();
    area.reduce(5, 5);

    auto transportSection = area.removeFromLeft(200);
    auto buttonRow = transportSection;

    rewindButton.setBounds(buttonRow.removeFromLeft(buttonSize));
    stopButton.setBounds(buttonRow.removeFromLeft(buttonSize));
    playButton.setBounds(buttonRow.removeFromLeft(buttonSize));
    recordButton.setBounds(buttonRow.removeFromLeft(buttonSize));
    forwardButton.setBounds(buttonRow.removeFromLeft(buttonSize));
    loopButton.setBounds(buttonRow.removeFromLeft(buttonSize));
    metronomeButton.setBounds(buttonRow.removeFromLeft(buttonSize));

    area.removeFromLeft(10);

    auto tempoSection = area.removeFromLeft(180);
    tempoSlider.setBounds(tempoSection.removeFromTop(20));
    tempoLabel.setBounds(tempoSection);

    area.removeFromLeft(10);

    timeDisplay.setBounds(area.removeFromLeft(150));

    beatDisplay.setBounds(area.removeFromLeft(80));
}

inline void TransportBarView::updateDisplay() {
    if (transport == nullptr) return;

    double position = transport->getDisplayTimeSeconds();
    int hours = static_cast<int>(position) / 3600;
    int minutes = (static_cast<int>(position) % 3600) / 60;
    int seconds = static_cast<int>(position) % 60;
    int millis = static_cast<int>((position - static_cast<int>(position)) * 1000);

    timeDisplay.setText(juce::String::formatted("%02d:%02d:%02d.%03d", hours, minutes, seconds, millis),
                       juce::dontSendNotification);

    double tempo = transport->getTempo();
    tempoSlider.setValue(tempo, juce::dontSendNotification);
    tempoLabel.setText(juce::String::formatted("%.1f BPM", tempo), juce::dontSendNotification);

    int beat = static_cast<int>(transport->getBeatPosition()) + 1;
    int bar = beat / transport->getNumerator() + 1;
    int tick = beat % transport->getNumerator() + 1;
    beatDisplay.setText(juce::String::formatted("%d|%d|%d", bar, tick, 1), juce::dontSendNotification);
}

inline void TransportBarView::buttonClicked(juce::Button* button) {
    if (button == &playButton) {
        if (transport) transport->start();
        isPlaying = true;
        if (onPlay) onPlay();
    } else if (button == &stopButton) {
        if (transport) transport->stop();
        isPlaying = false;
        isRecording = false;
        if (onStop) onStop();
    } else if (button == &recordButton) {
        if (transport) {
            transport->setRecording(!transport->isRecording());
            isRecording = transport->isRecording();
        }
        if (onRecord) onRecord();
    } else if (button == &rewindButton) {
        if (transport) transport->rewind();
        if (onRewind) onRewind();
    } else if (button == &forwardButton) {
        if (transport) transport->fastForward();
        if (onForward) onForward();
    } else if (button == &loopButton) {
        isLooping = !isLooping;
        if (transport) transport->setLoopEnabled(isLooping);
        if (onLoop) onLoop();
    } else if (button == &metronomeButton) {
        metronomeOn = !metronomeOn;
        if (onMetronome) onMetronome();
    }
}

inline void TransportBarView::sliderValueChanged(juce::Slider* slider) {
    if (slider == &tempoSlider && transport != nullptr) {
        transport->setTempo(tempoSlider.getValue());
        tempoLabel.setText(juce::String::formatted("%.1f BPM", tempoSlider.getValue()),
                          juce::dontSendNotification);
        if (onTempoChanged) {
            onTempoChanged(tempoSlider.getValue());
        }
    }
}
