#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include <vector>

struct ParameterEnvelope {
    struct Point {
        double beat;
        float value;
        bool isAuto;
    };
    
    juce::String paramId;
    std::vector<Point> points;
    
    float valueAt(double beat) const {
        if (points.empty()) return 0.5f;
        
        if (points.size() == 1) return points[0].value;
        
        for (size_t i = 0; i + 1 < points.size(); ++i) {
            if (beat >= points[i].beat && beat < points[i + 1].beat) {
                double t = (beat - points[i].beat) / (points[i + 1].beat - points[i].beat);
                return points[i].value + (float)t * (points[i + 1].value - points[i].value);
            }
        }
        
        return points.back().value;
    }
    
    bool isAutoRange(double start, double end) const {
        for (const auto& p : points) {
            if (p.beat >= start && p.beat <= end && !p.isAuto) {
                return false;
            }
        }
        return true;
    }
    
    void addPoint(double beat, float value, bool isAuto = false) {
        Point p;
        p.beat = beat;
        p.value = value;
        p.isAuto = isAuto;
        points.push_back(p);
        
        std::sort(points.begin(), points.end(),
            [](const Point& a, const Point& b) { return a.beat < b.beat; });
    }
    
    void removePointsInRange(double start, double end) {
        points.erase(
            std::remove_if(points.begin(), points.end(),
                [start, end](const Point& p) {
                    return p.beat >= start && p.beat <= end;
                }),
            points.end());
    }
    
    void clear() {
        points.clear();
    }
};

class VocalParameterLane : public juce::Component {
public:
    VocalParameterLane(const juce::String& paramId, const juce::String& label)
        : paramId(paramId), label(label)
    {
        setSize(800, 40);
        
        addAndMakeVisible(enableButton);
        addAndMakeVisible(paramLabel);
        
        enableButton.setButtonText("●");
        enableButton.setClickingTogglesState(true);
        enableButton.setToggleState(true, juce::dontSendNotification);
        enableButton.setColour(juce::TextButton::buttonColourId, juce::Colours::green);
        
        paramLabel.setText(label, juce::dontSendNotification);
        paramLabel.setFont(juce::Font(10.0f));
        paramLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        
        globalKnob.setRange(-1.0, 1.0);
        globalKnob.setValue(0.0);
        globalKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        globalKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(globalKnob);
        
        globalKnob.onValueChange = [this]() {
            globalOffset = (float)globalKnob.getValue();
            repaint();
        };
    }
    
    void setEnvelope(ParameterEnvelope* env) {
        envelope = env;
        repaint();
    }
    
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xFF1A1A2E));
        
        auto bounds = getLocalBounds();
        enableButton.setBounds(bounds.getX() + 4, bounds.getY() + 4, 20, bounds.getHeight() - 8);
        paramLabel.setBounds(bounds.getX() + 28, bounds.getY() + 4, 60, bounds.getHeight() - 8);
        globalKnob.setBounds(bounds.getRight() - 50, bounds.getY() + 4, 40, bounds.getHeight() - 8);
        
        auto curveArea = bounds;
        curveArea.setX(100);
        curveArea.setWidth(bounds.getWidth() - 160);
        
        if (!envelope) return;
        
        g.setColour(juce::Colour(0xFF252540));
        g.fillRect(curveArea.getX(), curveArea.getY(), curveArea.getWidth(), curveArea.getHeight());
        
        juce::Path path;
        bool started = false;
        
        for (int px = 0; px < curveArea.getWidth(); px += 2) {
            double beat = screenXToBeat(curveArea.getX() + px);
            float val = envelope->valueAt(beat) + globalOffset;
            val = juce::jlimit(0.0f, 1.0f, val);
            float y = juce::jmap(val, 0.0f, 1.0f, (float)curveArea.getBottom(), (float)curveArea.getY());
            
            if (!started) {
                path.startNewSubPath((float)px + curveArea.getX(), y);
                started = true;
            } else {
                path.lineTo((float)px + curveArea.getX(), y);
            }
        }
        
        g.setColour(juce::Colours::orange.withAlpha(0.8f));
        g.strokePath(path, juce::PathStrokeType(1.5f));
        
        path.lineTo(curveArea.getRight(), curveArea.getBottom());
        path.lineTo(curveArea.getX(), curveArea.getBottom());
        path.closeSubPath();
        g.setColour(juce::Colours::orange.withAlpha(0.15f));
        g.fillPath(path);
    }
    
    void mouseDrag(const juce::MouseEvent& e) override {
        if (!envelope) return;
        
        double beat = screenXToBeat(e.getPosition().x);
        float value = screenYToValue(e.getPosition().y);
        
        if (e.mods.isRightButtonDown()) {
            envelope->removePointsInRange(beat - 0.25, beat + 0.25);
        } else {
            envelope->addPoint(beat, value, false);
        }
        
        repaint();
    }

private:
    double screenXToBeat(int x) const {
        return (double)x / pixelsPerBeat;
    }
    
    float screenYToValue(int y) const {
        return juce::jmap((float)y, 0.0f, (float)getHeight(), 0.0f, 1.0f);
    }
    
    juce::String paramId;
    juce::String label;
    ParameterEnvelope* envelope = nullptr;
    float globalOffset = 0.0f;
    
    int pixelsPerBeat = 40;
    
    juce::ToggleButton enableButton;
    juce::Label paramLabel;
    juce::Slider globalKnob;
};

class VocalParameterLanesContainer : public juce::Component {
public:
    VocalParameterLanesContainer() {
        setSize(800, 200);
        
        addLane("power", "Power");
        addLane("breathy", "Breathy");
        addLane("chest", "Chest");
        addLane("soft", "Soft");
    }
    
    void setClipId(int id) {
        currentClipId = id;
    }
    
    ParameterEnvelope* getEnvelope(const juce::String& paramId) {
        auto it = envelopes.find(paramId);
        if (it != envelopes.end()) {
            return &it->second;
        }
        return nullptr;
    }
    
    void resized() override {
        int y = 0;
        int height = 45;
        for (auto* lane : lanes) {
            lane->setBounds(0, y, getWidth(), height);
            y += height;
        }
    }

private:
    void addLane(const juce::String& paramId, const juce::String& label) {
        auto* lane = new VocalParameterLane(paramId, label);
        lane->setEnvelope(&envelopes[paramId]);
        lanes.add(lane);
        addAndMakeVisible(lane);
    }
    
    int currentClipId = -1;
    std::map<juce::String, ParameterEnvelope> envelopes;
    juce::OwnedArray<VocalParameterLane> lanes;
};
