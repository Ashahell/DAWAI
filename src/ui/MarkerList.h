#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_core/juce_core.h>

class MarkerList : public juce::Component,
                  public juce::ListBoxModel,
                  public juce::ChangeListener
{
public:
    MarkerList();
    ~MarkerList() override;

    struct Marker {
        juce::String id;
        double position;
        juce::String name;
        juce::Colour colour;
        enum class Type { Position, Region, Loop, Skip } type;
    };

    void addMarker(const Marker& marker);
    void removeMarker(const juce::String& id);
    void updateMarker(const Marker& marker);

    Marker* getMarker(int index);
    int getNumMarkers() const { return markers.size(); }

    void clearAllMarkers();

    void setTimeScale(double secondsPerPixel);
    double getTimeScale() const { return timeScale; }

    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent& e) override;

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    std::function<void(const Marker&)> onMarkerSelected;
    std::function<void(const Marker&)> onMarkerDoubleClicked;

private:
    juce::ListBox listBox;
    juce::Array<Marker> markers;
    double timeScale = 1.0;

    void sortMarkers();
};

inline MarkerList::MarkerList()
{
    addAndMakeVisible(listBox);
    listBox.setModel(this);
    listBox.setMultipleSelectionEnabled(false);
    listBox.setRowHeight(24);
}

inline MarkerList::~MarkerList() = default;

inline void MarkerList::addMarker(const Marker& marker)
{
    markers.add(marker);
    sortMarkers();
    listBox.updateContent();
    repaint();
}

inline void MarkerList::removeMarker(const juce::String& id)
{
    for (int i = 0; i < markers.size(); ++i) {
        if (markers[i].id == id) {
            markers.remove(i);
            listBox.updateContent();
            repaint();
            return;
        }
    }
}

inline void MarkerList::updateMarker(const Marker& marker)
{
    for (int i = 0; i < markers.size(); ++i) {
        if (markers[i].id == marker.id) {
            markers.set(i, marker);
            sortMarkers();
            listBox.updateContent();
            repaint();
            return;
        }
    }
}

inline MarkerList::Marker* MarkerList::getMarker(int index)
{
    if (index >= 0 && index < markers.size()) {
        return &markers.getReference(index);
    }
    return nullptr;
}

inline void MarkerList::clearAllMarkers()
{
    markers.clear();
    listBox.updateContent();
    repaint();
}

inline void MarkerList::setTimeScale(double secondsPerPixel)
{
    timeScale = secondsPerPixel;
}

inline void MarkerList::sortMarkers()
{
    markers.sort([](const Marker& a, const Marker& b) {
        return a.position < b.position;
    });
}

inline int MarkerList::getNumRows()
{
    return markers.size();
}

inline void MarkerList::paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
    if (rowNumber >= markers.size()) return;

    auto& marker = markers[rowNumber];

    if (rowIsSelected) {
        g.fillAll(juce::Colours::highlight);
    }

    g.setColour(marker.colour);
    g.fillRect(0, 0, 4, height);

    g.setColour(rowIsSelected ? juce::Colours::white : juce::Colours::lightgrey);
    g.setFont(14.0f);

    int mins = (int)marker.position / 60;
    int secs = (int)marker.position % 60;
    juce::String timeStr = juce::String::formatted("%02d:%02d", mins, secs);

    g.drawText(timeStr, 10, 0, 60, height, juce::Justification::centredLeft);
    g.drawText(marker.name, 80, 0, width - 90, height, juce::Justification::centredLeft);
}

inline void MarkerList::listBoxItemDoubleClicked(int row, const juce::MouseEvent& e)
{
    if (row >= 0 && row < markers.size()) {
        if (onMarkerDoubleClicked) {
            onMarkerDoubleClicked(markers[row]);
        }
    }
}

inline void MarkerList::changeListenerCallback(juce::ChangeBroadcaster* source)
{
}
