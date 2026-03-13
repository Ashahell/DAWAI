#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Track.h"

class TrackHeader : public juce::Component,
                   private juce::Button::Listener,
                   private juce::Slider::Listener,
                   private juce::MouseListener {
public:
    TrackHeader();
    ~TrackHeader() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setTrack(Track* track);
    Track* getTrack() const { return track; }

    void setTrackIndex(int index) { trackIndex = index; repaint(); }
    int getTrackIndex() const { return trackIndex; }

    std::function<void()> onMuteChanged;
    std::function<void()> onSoloChanged;
    std::function<void()> onRecordChanged;
    std::function<void()> onNameChanged;
    std::function<void()> onVolumeChanged;
    std::function<void()> onPanChanged;
    std::function<void()> onFXClicked;
    std::function<void()> onIconClicked;

private:
    void buttonClicked(juce::Button* button) override;
    void sliderValueChanged(juce::Slider* slider) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    Track* track = nullptr;
    int trackIndex = 0;
    bool isHovered = false;

    juce::ImageComponent trackIcon;
    juce::Label nameLabel;
    juce::Label indexLabel;
    juce::TextButton muteButton;
    juce::TextButton soloButton;
    juce::TextButton fxButton;
    
    juce::Slider volumeSlider;
    juce::Slider panSlider;
    
    juce::Label volumeLabel;
    juce::Label panLabel;

    static constexpr int buttonSize = 22;
    static constexpr int sliderHeight = 14;
};

inline TrackHeader::TrackHeader() {
    addMouseListener(this, true);
    
    trackIcon.addMouseListener(this, true);
    trackIcon.setInterceptsMouseClicks(true, true);
    trackIcon.onClick = [this]() { if (onIconClicked) onIconClicked(); };
    addAndMakeVisible(trackIcon);

    nameLabel.setJustificationType(juce::Justification::centredLeft);
    nameLabel.setEditable(true);
    nameLabel.addListener(this);
    nameLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(nameLabel);

    indexLabel.setJustificationType(juce::Justification::centred);
    indexLabel.setFont(juce::Font(10.0f));
    indexLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(indexLabel);

    muteButton.addListener(this);
    muteButton.setButtonText("M");
    muteButton.setClickingTogglesState(true);
    muteButton.setVisible(false);
    addAndMakeVisible(muteButton);

    soloButton.addListener(this);
    soloButton.setButtonText("S");
    soloButton.setClickingTogglesState(true);
    soloButton.setVisible(false);
    addAndMakeVisible(soloButton);

    fxButton.addListener(this);
    fxButton.setButtonText("FX");
    fxButton.setVisible(false);
    addAndMakeVisible(fxButton);

    volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volumeSlider.setRange(-60.0, 6.0, 0.1);
    volumeSlider.setValue(0.0);
    volumeSlider.addListener(this);
    addAndMakeVisible(volumeSlider);

    panSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    panSlider.setRange(-1.0, 1.0, 0.01);
    panSlider.setValue(0.0);
    panSlider.addListener(this);
    addAndMakeVisible(panSlider);

    volumeLabel.setText("Vol", juce::dontSendNotification);
    volumeLabel.setFont(juce::Font(9.0f));
    volumeLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(volumeLabel);

    panLabel.setText("Pan", juce::dontSendNotification);
    panLabel.setFont(juce::Font(9.0f));
    panLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(panLabel);
}

inline TrackHeader::~TrackHeader() {
    removeMouseListener(this);
}

inline void TrackHeader::setTrack(Track* t) {
    track = t;
    
    if (track != nullptr) {
        nameLabel.setText(track->getName(), juce::dontSendNotification);
        muteButton.setToggleState(track->isMuted(), juce::dontSendNotification);
        soloButton.setToggleState(track->isSolo(), juce::dontSendNotification);
        volumeSlider.setValue(track->getVolume());
        panSlider.setValue(track->getPan());
    }
    
    repaint();
}

inline void TrackHeader::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xFF2D2D2D));
    
    if (track != nullptr) {
        g.setColour(track->getColour());
        g.fillRect(0, 0, 4, getHeight());
    }
    
    g.setColour(juce::Colours::grey.withAlpha(0.3f));
    g.drawLine(0, getHeight() - 1, getWidth(), getHeight() - 1);
}

inline void TrackHeader::resized() {
    auto area = getLocalBounds();
    
    trackIcon.setBounds(area.getX() + 4, area.getY() + 4, 32, 32);
    
    int labelX = trackIcon.getRight() + 8;
    nameLabel.setBounds(labelX, area.getY() + 4, area.getWidth() - labelX - 30, 18);
    
    indexLabel.setBounds(labelX, area.getY() + 22, 30, 14);
    
    int buttonY = area.getBottom() - 30;
    int buttonX = area.getX() + 4;
    muteButton.setBounds(buttonX, buttonY, buttonSize, buttonSize);
    soloButton.setBounds(muteButton.getRight() + 2, buttonY, buttonSize, buttonSize);
    fxButton.setBounds(soloButton.getRight() + 2, buttonY, buttonSize * 1.5, buttonSize);

    auto volumeArea = area;
    volumeArea.setY(buttonY - 24);
    volumeArea.setHeight(20);
    volumeLabel.setBounds(volumeArea.getX() + 4, volumeArea.getY(), 28, 14);
    volumeSlider.setBounds(volumeArea.getX() + 32, volumeArea.getY() + 2, volumeArea.getWidth() - 36, 16);
    
    auto panArea = area;
    panArea.setY(buttonY - 44);
    panArea.setHeight(20);
    panLabel.setBounds(panArea.getX() + 4, panArea.getY(), 28, 14);
    panSlider.setBounds(panArea.getX() + 32, panArea.getY() + 2, panArea.getWidth() - 36, 16);
}

inline void TrackHeader::mouseEnter(const juce::MouseEvent&) {
    isHovered = true;
    muteButton.setVisible(true);
    soloButton.setVisible(true);
    fxButton.setVisible(true);
    repaint();
}

inline void TrackHeader::mouseExit(const juce::MouseEvent&) {
    isHovered = false;
    muteButton.setVisible(false);
    soloButton.setVisible(false);
    fxButton.setVisible(false);
    repaint();
}

inline void TrackHeader::buttonClicked(juce::Button* button) {
    if (track == nullptr) return;

    if (button == &muteButton) {
        track->setMuted(muteButton.getToggleState());
        if (onMuteChanged) onMuteChanged();
    } else if (button == &soloButton) {
        track->setSolo(soloButton.getToggleState());
        if (onSoloChanged) onSoloChanged();
    } else if (button == &fxButton) {
        if (onFXClicked) onFXClicked();
    }
}

inline void TrackHeader::sliderValueChanged(juce::Slider* slider) {
    if (track == nullptr) return;

    if (slider == &volumeSlider) {
        track->setVolume(static_cast<float>(volumeSlider.getValue()));
        if (onVolumeChanged) onVolumeChanged();
    } else if (slider == &panSlider) {
        track->setPan(static_cast<float>(panSlider.getValue()));
        if (onPanChanged) onPanChanged();
    }
}
