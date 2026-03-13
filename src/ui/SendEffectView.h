#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../engine/SendReturnBus.h"

class SendEffectView : public juce::Component,
                    private juce::Button::Listener,
                    private juce::Slider::Listener {
public:
    SendEffectView();
    ~SendEffectView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setSendReturnBus(SendReturnBus* bus);
    SendReturnBus* getSendReturnBus() const { return sendReturnBus; }

    void updateFromBus();

private:
    void buttonClicked(juce::Button* button) override;
    void sliderValueChanged(juce::Slider* slider) override;

    SendReturnBus* sendReturnBus = nullptr;

    juce::Label titleLabel;
    juce::Label sendLabel;
    juce::Slider sendLevelSlider;
    juce::Label sendLevelValue;
    juce::Label returnLabel;
    juce::Slider returnLevelSlider;
    juce::Label returnLevelValue;
    juce::TextButton bypassButton;
    juce::TextButton closeButton;

    static constexpr int labelWidth = 80;
    static constexpr int sliderWidth = 150;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SendEffectView)
};

inline SendEffectView::SendEffectView() {
    titleLabel.setText("Send / Return", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    sendLabel.setText("Send Level:", juce::dontSendNotification);
    addAndMakeVisible(sendLabel);

    sendLevelSlider.setRange(-60.0, 6.0, 0.1);
    sendLevelSlider.setValue(0.0);
    sendLevelSlider.addListener(this);
    addAndMakeVisible(sendLevelSlider);

    sendLevelValue.setText("0.0 dB", juce::dontSendNotification);
    addAndMakeVisible(sendLevelValue);

    returnLabel.setText("Return Level:", juce::dontSendNotification);
    addAndMakeVisible(returnLabel);

    returnLevelSlider.setRange(-60.0, 6.0, 0.1);
    returnLevelSlider.setValue(0.0);
    returnLevelSlider.addListener(this);
    addAndMakeVisible(returnLevelSlider);

    returnLevelValue.setText("0.0 dB", juce::dontSendNotification);
    addAndMakeVisible(returnLevelValue);

    bypassButton.setButtonText("Bypass");
    bypassButton.setClickingTogglesState(true);
    bypassButton.addListener(this);
    addAndMakeVisible(bypassButton);

    closeButton.setButtonText("X");
    closeButton.addListener(this);
    addAndMakeVisible(closeButton);

    setOpaque(true);
}

inline SendEffectView::~SendEffectView() {
}

inline void SendEffectView::setSendReturnBus(SendReturnBus* bus) {
    sendReturnBus = bus;
    updateFromBus();
}

inline void SendEffectView::updateFromBus() {
    if (sendReturnBus == nullptr) return;

    sendLevelSlider.setValue(sendReturnBus->getSendLevel());
    sendLevelValue.setText(juce::String(sendReturnBus->getSendLevel(), 1) + " dB", juce::dontSendNotification);

    returnLevelSlider.setValue(sendReturnBus->getReturnLevel());
    returnLevelValue.setText(juce::String(sendReturnBus->getReturnLevel(), 1) + " dB", juce::dontSendNotification);

    bypassButton.setToggleState(sendReturnBus->isBypassed(), juce::dontSendNotification);
}

inline void SendEffectView::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey);
}

inline void SendEffectView::resized() {
    auto area = getLocalBounds();
    area.reduce(10, 10);

    closeButton.setBounds(area.getWidth() - 30, 0, 30, 25);
    titleLabel.setBounds(area.removeFromTop(25));

    area.removeFromTop(10);

    auto sendRow = area.removeFromTop(25);
    sendLabel.setBounds(sendRow.removeFromLeft(labelWidth));
    sendLevelSlider.setBounds(sendRow.removeFromLeft(sliderWidth));
    sendLevelValue.setBounds(sendRow);

    area.removeFromTop(5);

    auto returnRow = area.removeFromTop(25);
    returnLabel.setBounds(returnRow.removeFromLeft(labelWidth));
    returnLevelSlider.setBounds(returnRow.removeFromLeft(sliderWidth));
    returnLevelValue.setBounds(returnRow);

    area.removeFromTop(10);
    bypassButton.setBounds(area.removeFromTop(25));
}

inline void SendEffectView::buttonClicked(juce::Button* button) {
    if (button == &closeButton) {
        setVisible(false);
    } else if (button == &bypassButton) {
        if (sendReturnBus != nullptr) {
            sendReturnBus->setBypassed(bypassButton.getToggleState());
        }
    }
}

inline void SendEffectView::sliderValueChanged(juce::Slider* slider) {
    if (sendReturnBus == nullptr) return;

    if (slider == &sendLevelSlider) {
        sendReturnBus->setSendLevel(static_cast<float>(sendLevelSlider.getValue()));
        sendLevelValue.setText(juce::String(sendLevelSlider.getValue(), 1) + " dB", juce::dontSendNotification);
    } else if (slider == &returnLevelSlider) {
        sendReturnBus->setReturnLevel(static_cast<float>(returnLevelSlider.getValue()));
        returnLevelValue.setText(juce::String(returnLevelSlider.getValue(), 1) + " dB", juce::dontSendNotification);
    }
}
