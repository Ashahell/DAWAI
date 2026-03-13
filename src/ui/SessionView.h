#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../project/Project.h"
#include "../engine/Transport.h"

class SessionView : public juce::Component {
public:
    SessionView(Project& project, Transport& transport);
    ~SessionView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void addScene();
    void removeScene(int index);
    void addTrackRow();
    void removeTrackRow(int index);

    void launchClip(int trackIndex, int sceneIndex);
    void stopAll();

    void setLaunchQuantization(double beats) { launchQuantization = beats; }
    double getLaunchQuantization() const { return launchQuantization; }

    void setNumScenes(int num);
    int getNumScenes() const { return numScenes; }

private:
    void drawGrid(juce::Graphics& g);
    void drawClipSlots(juce::Graphics& g);

    Project& project;
    Transport& transport;

    int numScenes = 8;
    int numTracks = 0;
    double launchQuantization = 1.0;

    static constexpr int cellWidth = 120;
    static constexpr int cellHeight = 80;
    static constexpr int sceneLabelWidth = 60;
    static constexpr int trackLabelHeight = 30;

    std::vector<std::vector<bool>> clipLaunchState;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SessionView)
};

inline SessionView::SessionView(Project& p, Transport& t)
    : project(p), transport(t) {
    setOpaque(true);
    numTracks = project.getNumTracks();
    clipLaunchState.resize(numTracks, std::vector<bool>(numScenes, false));
}

inline SessionView::~SessionView() {
}

inline void SessionView::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey);
    drawGrid(g);
    drawClipSlots(g);
}

inline void SessionView::resized() {
}

inline void SessionView::drawGrid(juce::Graphics& g) {
    g.setColour(juce::Colours::black.withAlpha(0.3f));

    for (int scene = 0; scene <= numScenes; ++scene) {
        int x = sceneLabelWidth + scene * cellWidth;
        g.drawVerticalLine(x, 0, getHeight());
    }

    for (int track = 0; track <= numTracks; ++track) {
        int y = trackLabelHeight + track * cellHeight;
        g.drawHorizontalLine(y, 0, getWidth());
    }

    g.setColour(juce::Colours::white);
    for (int scene = 0; scene < numScenes; ++scene) {
        int x = sceneLabelWidth + scene * cellWidth + cellWidth / 2;
        juce::String label = "Scene " + juce::String(scene + 1);
        g.drawText(label, sceneLabelWidth + scene * cellWidth, 0, cellWidth, trackLabelHeight,
            juce::Justification::centred);
    }
}

inline void SessionView::drawClipSlots(juce::Graphics& g) {
    for (int track = 0; track < numTracks; ++track) {
        for (int scene = 0; scene < numScenes; ++scene) {
            int x = sceneLabelWidth + scene * cellWidth;
            int y = trackLabelHeight + track * cellHeight;

            bool isLaunched = (track < (int)clipLaunchState.size() && 
                              scene < (int)clipLaunchState[track].size() &&
                              clipLaunchState[track][scene]);

            if (isLaunched) {
                g.setColour(juce::Colours::green.withAlpha(0.5f));
                g.fillRect(x + 2, y + 2, cellWidth - 4, cellHeight - 4);
            } else {
                g.setColour(juce::Colours::grey.withAlpha(0.3f));
                g.drawRect(x + 2, y + 2, cellWidth - 4, cellHeight - 4, 1);
            }
        }
    }
}

inline void SessionView::addScene() {
    numScenes++;
    for (auto& row : clipLaunchState) {
        row.push_back(false);
    }
    repaint();
}

inline void SessionView::removeScene(int index) {
    if (index >= 0 && index < numScenes) {
        numScenes--;
        for (auto& row : clipLaunchState) {
            if (index < (int)row.size()) {
                row.erase(row.begin() + index);
            }
        }
        repaint();
    }
}

inline void SessionView::addTrackRow() {
    numTracks++;
    clipLaunchState.push_back(std::vector<bool>(numScenes, false));
    repaint();
}

inline void SessionView::removeTrackRow(int index) {
    if (index >= 0 && index < numTracks) {
        numTracks--;
        if (index < (int)clipLaunchState.size()) {
            clipLaunchState.erase(clipLaunchState.begin() + index);
        }
        repaint();
    }
}

inline void SessionView::launchClip(int trackIndex, int sceneIndex) {
    if (trackIndex >= 0 && trackIndex < numTracks &&
        sceneIndex >= 0 && sceneIndex < numScenes) {
        
        for (int t = 0; t < numTracks; ++t) {
            for (int s = 0; s < numScenes; ++s) {
                clipLaunchState[t][s] = false;
            }
        }
        
        clipLaunchState[trackIndex][sceneIndex] = true;
        repaint();
    }
}

inline void SessionView::stopAll() {
    for (int t = 0; t < numTracks; ++t) {
        for (int s = 0; s < numScenes; ++s) {
            clipLaunchState[t][s] = false;
        }
    }
    repaint();
}

inline void SessionView::setNumScenes(int num) {
    numScenes = juce::jmax(1, num);
    for (auto& row : clipLaunchState) {
        while ((int)row.size() < numScenes) {
            row.push_back(false);
        }
    }
    repaint();
}
