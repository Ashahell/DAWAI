#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "../project/Project.h"
#include "../project/UndoableActions.h"
#include "../engine/Transport.h"
#include "../app/DawLogger.h"
#include "../app/Constants.h"
#include "WaveformCache.h"

class TimelineView : public juce::Component,
                    public juce::ChangeListener,
                    public juce::Timer,
                    public juce::ValueTree::Listener {
public:
    TimelineView(Project& project, Transport& transport);
    ~TimelineView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setTimeRange(double startSeconds, double endSeconds);
    void setZoomLevel(double pixelsPerSecond);
    double getZoomLevel() const { return pixelsPerSecond; }

    void setViewPosition(double timeSeconds);
    double getViewStartTime() const { return viewStartTime; }
    double getViewEndTime()   const { return viewEndTime; }

    enum class Tool { Pointer, Pencil, Eraser, Marquee, Zoom };
    void setCurrentTool(Tool tool) { currentTool = tool; }
    Tool getCurrentTool()   const  { return currentTool; }

    double timeToX(double timeSeconds) const;
    double xToTime(double x)           const;

    int  getTrackHeight() const     { return trackHeight; }
    void setTrackHeight(int height) { trackHeight = height; }

    void setFollowPlayhead(bool follow) { followPlayhead = follow; }
    bool isFollowingPlayhead()    const { return followPlayhead; }

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp  (const juce::MouseEvent& event) override;

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void timerCallback() override;

    void valueTreeChildAdded   (juce::ValueTree& parent, juce::ValueTree& child) override;
    void valueTreeChildRemoved (juce::ValueTree& parent, juce::ValueTree& child, int index) override;
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override;

    std::pair<int,int> getClipAtPosition(int x, int y) const;
    void selectClip(int trackIndex, int clipIndex, bool addToSelection = false);
    void clearSelection();
    bool isClipSelected(int trackIndex, int clipIndex) const;
    void deleteSelectedClips();
    void refreshClips() { repaint(); }
    const std::vector<std::pair<int,int>>& getSelectedClips() const { return selectedClips; }
    
    // Track selection
    int getSelectedTrackIndex() const { return selectedTrackIndex; }
    void selectTrack(int trackIndex);
    void clearTrackSelection();
    bool isTrackSelected(int trackIndex) const { return selectedTrackIndex == trackIndex; }

    // BUG FIX #2: set by DAWLayout so the audio graph is rebuilt whenever a clip
    // is committed to a new position (mouseUp after drag, or cross-track move).
    void setOnClipMoved(std::function<void()> cb) { onClipMovedCallback = std::move(cb); }
    
    // Callback for when clips are deleted - rebuilds audio graph
    void setOnClipDeleted(std::function<void()> cb) { onClipDeletedCallback = std::move(cb); }

private:
    void drawTimeRuler       (juce::Graphics& g);
    void drawTrackBackgrounds(juce::Graphics& g);
    void drawGridLines       (juce::Graphics& g);
    void updateViewBounds();
    void drawSelection       (juce::Graphics& g);
    void safeRepaint();

    // Returns track index for a pixel y, or -1 if in ruler / out of range.
    int yToTrackIndex(int y) const;

    Project&   project;
    Transport& transport;

    double viewStartTime   = 0.0;
    double viewEndTime     = Constants::Timeline::kDefaultViewDuration;  // 60.0 seconds
    double pixelsPerSecond = Constants::Timeline::kDefaultPixelsPerSecond;  // 10.0

    Tool currentTool    = Tool::Pointer;
    int  trackHeight    = Constants::UI::kDefaultTrackHeight;  // 40 pixels
    bool followPlayhead = false;

    // ── view / playhead drag ─────────────────────────────────────────────
    bool   isDraggingView      = false;
    bool   isDraggingPlayhead  = false;
    double dragStartX          = 0.0;
    double dragStartViewStart  = 0.0;

    // ── clip drag ────────────────────────────────────────────────────────
    bool   isDraggingClip        = false;
    int    dragClipTrack         = -1;  // source track
    int    dragClipIndex         = -1;  // source clip index
    int    dragClipTargetTrack   = -1;  // current target track (may differ from source)
    double dragClipOriginalStart = 0.0; // position when drag began (seconds)
    double dragClipCurrentStart  = 0.0; // live preview position (seconds)
    double dragStartMouseX       = 0.0; // mouse x at drag start

    // ── pencil draw ──────────────────────────────────────────────────────
    bool   isDrawingClip     = false;
    int    drawClipTrack     = -1;
    double drawClipStartTime = 0.0;  // live mouse position
    double drawClipMouseDown = 0.0;  // immutable anchor

    std::vector<std::pair<int,int>> selectedClips;
    int selectedTrackIndex = -1;  // -1 means no track selected
    std::function<void()> onClipMovedCallback;
    std::function<void()> onClipDeletedCallback;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TimelineView)
};

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::safeRepaint()
{
    if (juce::MessageManager::getInstance()->isThisTheMessageThread())
        repaint();
    else
        juce::MessageManager::callAsync(
            [safe = juce::Component::SafePointer<TimelineView>(this)] {
                if (safe != nullptr) safe->repaint();
            });
}

inline int TimelineView::yToTrackIndex(int y) const
{
    const int rulerH = 30;
    int trackY = y - rulerH;
    if (trackY < 0) return -1;
    int idx = trackY / trackHeight;
    if (idx < 0 || idx >= project.getNumTracks()) return -1;
    return idx;
}

// ─────────────────────────────────────────────────────────────────────────────
inline TimelineView::TimelineView(Project& p, Transport& t) : project(p), transport(t)
{
    setOpaque(true);
    startTimer(30);
    project.getState().addListener(this);
}

inline TimelineView::~TimelineView()
{
    stopTimer();
    project.getState().removeListener(this);
}

inline void TimelineView::valueTreeChildAdded   (juce::ValueTree&, juce::ValueTree&)              { safeRepaint(); }
inline void TimelineView::valueTreeChildRemoved (juce::ValueTree&, juce::ValueTree&, int)          { safeRepaint(); }
inline void TimelineView::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&)     { safeRepaint(); }

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::darkgrey);
    drawTrackBackgrounds(g);
    drawGridLines(g);
    drawTimeRuler(g);
    drawSelection(g);

    // Playhead
    double ct = transport.getDisplayTimeSeconds();
    if (ct >= viewStartTime && ct <= viewEndTime)
    {
        int x = (int)std::round(timeToX(ct));
        g.setColour(juce::Colours::red);
        g.drawLine((float)x, 0.0f, (float)x, (float)getHeight(), 2.0f);
    }

    // Pencil preview: anchor = drawClipMouseDown, live = drawClipStartTime
    if (isDrawingClip && drawClipTrack >= 0)
    {
        const int rulerH = 30;
        int    y  = rulerH + drawClipTrack * trackHeight;
        double s  = juce::jmin(drawClipMouseDown, drawClipStartTime);
        double e  = juce::jmax(drawClipMouseDown, drawClipStartTime);
        int    px = (int)std::round(timeToX(s));
        int    pw = juce::jmax(2, (int)std::round(timeToX(e)) - px);
        g.setColour(juce::Colours::green.withAlpha(0.5f));
        g.fillRect((float)px, (float)(y+2), (float)pw, (float)(trackHeight-4));
        g.setColour(juce::Colours::green);
        g.drawRect((float)px, (float)(y+2), (float)pw, (float)(trackHeight-4), 2.0f);
    }

    // Cross-track drag ghost on target track
    if (isDraggingClip && dragClipTargetTrack >= 0 && dragClipTargetTrack != dragClipTrack)
    {
        double duration = 0.0;
        auto srcTrack = project.getTrack(dragClipTrack);
        if (srcTrack.isValid())
        {
            auto clips = srcTrack.getChildWithName("Clips");
            if (dragClipIndex < clips.getNumChildren())
                duration = (double)clips.getChild(dragClipIndex).getProperty("duration", 0.0);
        }
        const int rulerH = 30;
        int y  = rulerH + dragClipTargetTrack * trackHeight;
        int px = (int)std::round(timeToX(dragClipCurrentStart));
        int pw = juce::jmax(4, (int)std::round(duration * pixelsPerSecond));
        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.fillRect((float)px, (float)(y+2), (float)pw, (float)(trackHeight-4));
        g.setColour(juce::Colours::white.withAlpha(0.8f));
        g.drawRect((float)px, (float)(y+2), (float)pw, (float)(trackHeight-4), 2.0f);
    }
}

inline void TimelineView::resized() { updateViewBounds(); }

inline void TimelineView::setTimeRange(double s, double e)
    { viewStartTime = s; viewEndTime = e; repaint(); }

inline void TimelineView::setZoomLevel(double pps)
{
    pixelsPerSecond = juce::jlimit(1.0, 1000.0, pps);
    if (viewStartTime <= 0.01) viewStartTime = 0.0;
    viewEndTime = viewStartTime + getWidth() / pixelsPerSecond;
    updateViewBounds();
    repaint();
}

inline void TimelineView::setViewPosition(double t)
{
    double dur = viewEndTime - viewStartTime;
    viewStartTime = t; viewEndTime = t + dur;
    updateViewBounds(); repaint();
}

inline void TimelineView::updateViewBounds()
{
    viewStartTime = juce::jmax(0.0, viewStartTime);
    if (viewEndTime < viewStartTime + 1.0) viewEndTime = viewStartTime + 1.0;
}

inline double TimelineView::timeToX(double t) const { return (t - viewStartTime) * pixelsPerSecond; }
inline double TimelineView::xToTime(double x) const { return viewStartTime + x / pixelsPerSecond; }

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::drawTimeRuler(juce::Graphics& g)
{
    const int rulerH = 30;
    g.setColour(juce::Colour(50,50,50));   // colour BEFORE fill
    g.fillRect(0, 0, getWidth(), rulerH);

    double minorI = 1.0, majorI = 10.0;
    if      (pixelsPerSecond > 50) { minorI = 0.1;  majorI = 1.0; }
    else if (pixelsPerSecond > 20) { minorI = 0.5;  majorI = 5.0; }
    else if (pixelsPerSecond > 5)  { minorI = 1.0;  majorI = 10.0; }

    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::Font(10.0f));
    for (double t = std::floor(viewStartTime/majorI)*majorI; t < viewEndTime; t += majorI)
    {
        int x = (int)std::round(timeToX(t));
        g.drawLine((float)x, 0.f, (float)x, (float)rulerH, 1.f);
        g.drawText(juce::String::formatted("%d:%02d", (int)t/60, (int)t%60),
                   x+2, 2, 50, 20, juce::Justification::centredLeft);
    }
    g.setColour(juce::Colours::grey);
    for (double t = std::floor(viewStartTime/minorI)*minorI; t < viewEndTime; t += minorI)
        if (std::fmod(t, majorI) > 0.001)
            g.drawLine((float)(int)std::round(timeToX(t)), (float)(rulerH-8),
                       (float)(int)std::round(timeToX(t)), (float)rulerH, 1.f);
}

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::drawTrackBackgrounds(juce::Graphics& g)
{
    const int numTracks = project.getNumTracks();
    const int rulerH    = 30;
    int y = rulerH;

    static const juce::Colour kColors[] = {
        juce::Colour(60,100,180), juce::Colour(100,60,180), juce::Colour(60,180,100),
        juce::Colour(180,100,60), juce::Colour(180,60,100)
    };

    for (int i = 0; i < numTracks; ++i)
    {
        // Highlight selected track
        if (i == selectedTrackIndex) {
            g.setColour(juce::Colour(80, 80, 40));  // Yellow-ish highlight
            g.fillRect(0, y, getWidth(), trackHeight);
            // Draw border for selected track
            g.setColour(juce::Colours::yellow);
            g.drawRect(0, y, getWidth(), trackHeight, 2);
        } else {
            g.setColour(i%2==0 ? juce::Colour(40,40,40) : juce::Colour(35,35,35));
            g.fillRect(0, y, getWidth(), trackHeight);
        }

        auto track = project.getTrack(i);
        if (track.isValid())
        {
            juce::Colour cc = kColors[i%5];
            auto clips = track.getChildWithName("Clips");
            int clipIndexWithSource = 0;  // Track index among clips with sources
            for (int j = 0; j < clips.getNumChildren(); ++j)
            {
                auto   clip = clips.getChild(j);
                double s    = clip.getProperty("start",    0.0);
                double dur  = clip.getProperty("duration", 0.0);

                // Skip clips without audio source (they won't play anyway)
                auto sourceFile = clip.getProperty("source", "").toString();
                if (sourceFile.isEmpty()) continue;

                if (s + dur < viewStartTime || s > viewEndTime) {
                    clipIndexWithSource++;
                    continue;
                }

                // Suppress source clip render during a cross-track drag —
                // the ghost overlay in paint() shows it on the target track.
                // Use j (actual ValueTree index) since dragClipIndex is now the actual index
                if (isDraggingClip && i == dragClipTrack && j == dragClipIndex
                    && dragClipTargetTrack != dragClipTrack) {
                    clipIndexWithSource++;
                    continue;
                }

                int px = (int)std::round(timeToX(s));
                int pw = juce::jmax(4, (int)std::round(dur * pixelsPerSecond));

                g.setColour(cc);
                g.fillRect((float)px, (float)(y+2), (float)pw, (float)(trackHeight-4));
                g.setColour(cc.overlaidWith(juce::Colours::white.withAlpha(0.3f)));
                g.fillRect((float)px, (float)(y+2), (float)pw, 8.f);
                
                // Draw waveform visualization if clip has audio source
                if (!sourceFile.isEmpty()) {
                    juce::File audioFile(sourceFile);
                    if (audioFile.exists()) {
                        // Get waveform from cache
                        int waveHeight = trackHeight - Constants::UI::kWaveformHeaderHeight;
                        juce::Image waveform = WaveformCache::getInstance().getWaveform(audioFile, pw, waveHeight);
                        if (!waveform.isNull()) {
                            // Draw waveform image centered in clip
                            g.drawImage(waveform, 
                                       px, y + Constants::UI::kWaveformHeaderHeight - 2, 
                                       pw, waveHeight - Constants::UI::kWaveformClipPadding,
                                       0, 0, 
                                       waveform.getWidth(), waveform.getHeight());
                        }
                    }
                }
                
                // Highlight clip if it's within the current playback range
                double currentTime = transport.getDisplayTimeSeconds();
                bool isPlaying = (currentTime >= s && currentTime < s + dur);
                if (isPlaying) {
                    // Draw a bright border to indicate this clip is currently playing
                    g.setColour(juce::Colours::green);
                    g.drawRect((float)px, (float)(y+2), (float)pw, (float)(trackHeight-4), 3.0f);
                }
                
                g.setColour(juce::Colours::white);
                g.setFont(juce::Font(11.f));
                g.drawText(clip.getProperty("name","Clip").toString(),
                           px+4, y+12, pw-8, 16, juce::Justification::centredLeft, true);
                
                clipIndexWithSource++;
            }
        }
        g.setColour(juce::Colour(60,60,60));
        g.drawHorizontalLine(y+trackHeight-1, 0.f, (float)getWidth());
        y += trackHeight;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::drawGridLines(juce::Graphics& g)
{
    const int n = project.getNumTracks();
    if (n == 0) return;
    double bi = 60.0 / transport.getTempo();
    if (bi <= 0.0) return;
    g.setColour(juce::Colour(80,80,80));
    float top = 30.f, bot = (float)(30 + n * trackHeight);
    for (double b = std::floor(viewStartTime/bi)*bi; b < viewEndTime; b += bi)
        g.drawVerticalLine((int)std::round(timeToX(b)), top, bot);
}

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::mouseWheelMove(const juce::MouseEvent& e,
                                         const juce::MouseWheelDetails& w)
{
    if (e.mods.isShiftDown() || e.mods.isCommandDown())
    {
        double mt = xToTime(e.x);
        setZoomLevel(pixelsPerSecond * (w.deltaY > 0 ? 1.1 : 0.9));
        setViewPosition(viewStartTime + (mt - xToTime(e.x)));
    }
    else
    {
        double sc = -w.deltaX * 10.0;
        if (sc == 0.0) sc = -w.deltaY * 2.0;
        setViewPosition(viewStartTime + sc);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::mouseDown(const juce::MouseEvent& event)
{
    if (event.y < 30)
    {
        transport.setPosition(xToTime(event.x));
        isDraggingPlayhead = true;
        dragStartX = event.x;
        return;
    }

    if (event.mods.isMiddleButtonDown() ||
        (event.mods.isAltDown() && event.mods.isLeftButtonDown()))
    {
        isDraggingView = true;
        dragStartX = event.x;
        dragStartViewStart = viewStartTime;
        return;
    }

    if (currentTool == Tool::Pointer)
    {
        auto cp = getClipAtPosition(event.x, event.y);
        LOG_INFO("TimelineView mouseDown: x=" + juce::String(event.x) + " y=" + juce::String(event.y) + 
                 " cp=(" + juce::String(cp.first) + "," + juce::String(cp.second) + ")");
        
        // Check if clicking on left edge (track selection zone) - first 30 pixels
        // This allows selecting the track even when clips exist
        bool isTrackZoneClick = (event.x < Constants::UI::kTrackZoneWidth);
        
        if (cp.second >= 0 && !isTrackZoneClick)
        {
            // Clicked on a clip - select the clip (unless in track zone)
            LOG_INFO("TimelineView: Clicked on clip at track=" + juce::String(cp.first) + ", clip=" + juce::String(cp.second));
            
            // Convert "with source" index to actual ValueTree index
            int actualClipIndex = -1;
            {
                auto track = project.getTrack(cp.first);
                if (track.isValid()) {
                    auto clips = track.getChildWithName("Clips");
                    int clipIndexWithSource = 0;
                    for (int j = 0; j < clips.getNumChildren(); ++j) {
                        auto clip = clips.getChild(j);
                        auto sourceFile = clip.getProperty("source", "").toString();
                        if (sourceFile.isEmpty()) continue;
                        if (clipIndexWithSource == cp.second) {
                            actualClipIndex = j;
                            break;
                        }
                        clipIndexWithSource++;
                    }
                }
            }
            
            if (actualClipIndex < 0) return;  // Failed to find clip
            
            auto clip = project.getTrack(cp.first).getChildWithName("Clips").getChild(actualClipIndex);
            dragClipOriginalStart = (double)clip.getProperty("start", 0.0);
            dragClipCurrentStart  = dragClipOriginalStart;
            dragClipTrack         = cp.first;
            dragClipTargetTrack   = cp.first;
            dragClipIndex         = actualClipIndex;  // Store actual ValueTree index for drag
            isDraggingClip        = true;
            dragStartMouseX       = event.x;
            selectClip(cp.first, cp.second, event.mods.isShiftDown());
        }
        else
        {
            // Clicked on track area (not on clip) or track zone - select/deselect track
            int trackIdx = yToTrackIndex(event.y);
            LOG_INFO("TimelineView: Clicked on track area, y=" + juce::String(event.y) + " trackIdx=" + juce::String(trackIdx) + " isTrackZone=" + juce::String(isTrackZoneClick ? 1 : 0));
            if (trackIdx >= 0) {
                selectTrack(trackIdx);
            } else {
                clearSelection();
            }
        }
    }
    else if (currentTool == Tool::Pencil)
    {
        int ti = yToTrackIndex(event.y);
        if (ti >= 0)
        {
            isDrawingClip     = true;
            drawClipTrack     = ti;
            drawClipMouseDown = xToTime(event.x);
            drawClipStartTime = drawClipMouseDown;
        }
    }
    else if (currentTool == Tool::Eraser)
    {
        auto cp = getClipAtPosition(event.x, event.y);
        if (cp.second >= 0)
        {
            auto track = project.getTrack(cp.first);
            if (track.isValid())
            {
                // cp.second is the index among sourced clips only.
                // DeleteClipAction needs the actual ValueTree child index.
                auto clips = track.getChildWithName("Clips");
                int actualIndex = -1;
                int sourceCount = 0;
                for (int j = 0; j < clips.getNumChildren(); ++j)
                {
                    auto sourceFile = clips.getChild(j).getProperty("source", "").toString();
                    if (sourceFile.isEmpty()) continue;
                    if (sourceCount == cp.second) { actualIndex = j; break; }
                    sourceCount++;
                }
                if (actualIndex >= 0)
                {
                    project.getUndoManager().beginNewTransaction("Delete Clip");
                    project.getUndoManager().perform(
                        new DeleteClipAction(clips, actualIndex));
                    if (onClipDeletedCallback)
                        onClipDeletedCallback();
                }
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::mouseDrag(const juce::MouseEvent& event)
{
    if (isDraggingView)
    {
        setViewPosition(dragStartViewStart - (event.x - dragStartX) / pixelsPerSecond);
        return;
    }
    if (isDraggingPlayhead)
    {
        transport.setPosition(xToTime(event.x));
        return;
    }
    if (isDraggingClip)
    {
        // Horizontal delta → new start position
        dragClipCurrentStart = juce::jmax(0.0,
            dragClipOriginalStart + (event.x - dragStartMouseX) / pixelsPerSecond);

        // Vertical → target track
        // BUG FIX #4: use current mouse Y to determine which track to drop onto.
        int targetTrack = yToTrackIndex(event.y);
        if (targetTrack >= 0) dragClipTargetTrack = targetTrack;

        if (dragClipTargetTrack == dragClipTrack)
        {
            // Same track: mutate ValueTree for live preview; VT listener repaints.
            auto track = project.getTrack(dragClipTrack);
            if (track.isValid())
            {
                auto clips = track.getChildWithName("Clips");
                if (dragClipIndex < clips.getNumChildren())
                    clips.getChild(dragClipIndex)
                         .setProperty("start", dragClipCurrentStart, nullptr);
            }
            repaint();
        }
        else
        {
            // Cross-track: keep source clip at its original position in the VT;
            // ghost overlay in paint() shows the preview on the target track.
            auto track = project.getTrack(dragClipTrack);
            if (track.isValid())
            {
                auto clips = track.getChildWithName("Clips");
                if (dragClipIndex < clips.getNumChildren())
                    clips.getChild(dragClipIndex)
                         .setProperty("start", dragClipOriginalStart, nullptr);
            }
            repaint();
        }
        return;
    }
    if (isDrawingClip)
    {
        drawClipStartTime = xToTime(event.x);
        repaint();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::mouseUp(const juce::MouseEvent&)
{
    bool graphNeedsRebuild = false;

    if (isDraggingClip && dragClipTrack >= 0 && dragClipIndex >= 0)
    {
        bool moved    = std::abs(dragClipCurrentStart - dragClipOriginalStart) > 0.001;
        bool newTrack = (dragClipTargetTrack != dragClipTrack) && (dragClipTargetTrack >= 0);

        if (newTrack)
        {
            // ── Cross-track move ──────────────────────────────────────────
            // BUG FIX #4: move the clip ValueTree from source track to dest track.
            auto srcVT = project.getTrack(dragClipTrack);
            auto dstVT = project.getTrack(dragClipTargetTrack);

            if (srcVT.isValid() && dstVT.isValid())
            {
                auto srcClips = srcVT.getChildWithName("Clips");
                auto dstClips = dstVT.getChildWithName("Clips");
                if (!dstClips.isValid())
                {
                    dstClips = juce::ValueTree("Clips");
                    dstVT.addChild(dstClips, -1, nullptr);
                }

                if (dragClipIndex < srcClips.getNumChildren())
                {
                    juce::ValueTree clipCopy = srcClips.getChild(dragClipIndex).createCopy();
                    clipCopy.setProperty("start", dragClipCurrentStart, nullptr);

                    project.getUndoManager().beginNewTransaction("Move Clip");
                    srcClips.removeChild(dragClipIndex,           &project.getUndoManager());
                    dstClips.addChild(clipCopy, -1,               &project.getUndoManager());

                    selectClip(dragClipTargetTrack, dstClips.getNumChildren() - 1, false);
                }
            }
            graphNeedsRebuild = true;
        }
        else if (moved)
        {
            // ── Same-track move ───────────────────────────────────────────
            auto track = project.getTrack(dragClipTrack);
            if (track.isValid())
            {
                auto clips = track.getChildWithName("Clips");
                if (dragClipIndex < clips.getNumChildren())
                {
                    auto clip = clips.getChild(dragClipIndex);
                    // Restore original so MoveClipAction captures correct before/after.
                    clip.setProperty("start", dragClipOriginalStart, nullptr);
                    project.getUndoManager().beginNewTransaction("Move Clip");
                    project.getUndoManager().perform(
                        new MoveClipAction(clip, dragClipCurrentStart,
                                           (double)clip.getProperty("duration", 0.0)));
                }
            }
            graphNeedsRebuild = true;
        }

        // BUG FIX #2: rebuild the audio graph on every committed clip position change
        // so AudioClipPlayer.clipStartSample reflects the new "start" value.
        if (graphNeedsRebuild && onClipMovedCallback)
            onClipMovedCallback();
    }

    if (isDrawingClip && drawClipTrack >= 0)
    {
        double fs  = juce::jmin(drawClipMouseDown, drawClipStartTime);
        double fe  = juce::jmax(drawClipMouseDown, drawClipStartTime);
        double dur = fe - fs;
        if (dur > 0.1)
        {
            auto track = project.getTrack(drawClipTrack);
            if (track.isValid())
            {
                auto clips = track.getChildWithName("Clips");
                juce::ValueTree nc("Clip");
                nc.setProperty("id",       juce::Uuid().toString(), nullptr);
                nc.setProperty("name",     "New Clip",              nullptr);
                nc.setProperty("start",    fs,                      nullptr);
                nc.setProperty("duration", dur,                     nullptr);
                nc.setProperty("offset",   0.0,                     nullptr);
                nc.setProperty("source",   "",                      nullptr);
                project.getUndoManager().beginNewTransaction("Add Clip");
                project.getUndoManager().perform(new AddClipAction(clips, nc));
            }
        }
    }

    isDraggingView      = false;
    isDraggingPlayhead  = false;
    isDraggingClip      = false;
    dragClipTrack       = -1;
    dragClipIndex       = -1;
    dragClipTargetTrack = -1;
    isDrawingClip       = false;
    drawClipTrack       = -1;
}

// ─────────────────────────────────────────────────────────────────────────────
inline void TimelineView::changeListenerCallback(juce::ChangeBroadcaster*) { repaint(); }

inline void TimelineView::timerCallback()
{
    if (transport.isPlaying())
    {
        double t = transport.getDisplayTimeSeconds();
        if (followPlayhead && (t < viewStartTime || t > viewEndTime - 1.0))
            setViewPosition(t - (viewEndTime - viewStartTime) * 0.5);
        else
            repaint();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
inline std::pair<int,int> TimelineView::getClipAtPosition(int x, int y) const
{
    int ti = yToTrackIndex(y);
    if (ti < 0) return {-1,-1};
    auto track = project.getTrack(ti);
    if (!track.isValid()) return {-1,-1};

    double ct   = xToTime(x);
    auto   clips = track.getChildWithName("Clips");
    int clipIndexWithSource = 0;  // Track index among clips with sources
    for (int j = 0; j < clips.getNumChildren(); ++j)
    {
        auto   clip = clips.getChild(j);
        double s    = clip.getProperty("start",    0.0);
        double dur  = clip.getProperty("duration", 0.0);
        double rd   = juce::jmax(dur, 4.0 / pixelsPerSecond);
        
        // Only count clips that have audio source (to match ProjectAudioGraph indexing)
        auto sourceFile = clip.getProperty("source", "").toString();
        if (sourceFile.isEmpty()) continue;
        
        if (ct >= s && ct <= s + rd) return {ti, clipIndexWithSource};
        
        clipIndexWithSource++;
    }
    return {ti, -1};
}

inline void TimelineView::selectClip(int ti, int ci, bool add)
{
    // Check if this clip is already selected
    bool alreadySelected = false;
    for (size_t i = 0; i < selectedClips.size(); ++i) {
        if (selectedClips[i].first == ti && selectedClips[i].second == ci) {
            alreadySelected = true;
            // Remove from selection (toggle off)
            selectedClips.erase(selectedClips.begin() + i);
            break;
        }
    }
    
    // If not already selected, add it
    if (!alreadySelected) {
        if (!add) selectedClips.clear();
        if (ti >= 0 && ci >= 0) selectedClips.push_back({ti, ci});
    }
    repaint();
}

inline void TimelineView::clearSelection() { 
    selectedClips.clear(); 
    selectedTrackIndex = -1;  // Also clear track selection
    repaint(); 
}

inline void TimelineView::selectTrack(int trackIndex)
{
    LOG_INFO("TimelineView: selectTrack called with trackIndex=" + juce::String(trackIndex) + 
             ", current selectedTrackIndex=" + juce::String(selectedTrackIndex));
    // Toggle: if clicking already-selected track, deselect it
    if (selectedTrackIndex == trackIndex) {
        selectedTrackIndex = -1;
        LOG_INFO("TimelineView: Deselected track " + juce::String(trackIndex));
    } else {
        selectedTrackIndex = trackIndex;
        // Also clear clip selection when selecting a track
        selectedClips.clear();
        LOG_INFO("TimelineView: Selected track " + juce::String(trackIndex));
    }
    LOG_INFO("TimelineView: About to repaint, selectedTrackIndex now=" + juce::String(selectedTrackIndex));
    repaint();
    LOG_INFO("TimelineView: repaint called");
}

inline void TimelineView::clearTrackSelection()
{
    selectedTrackIndex = -1;
    repaint();
}

inline bool TimelineView::isClipSelected(int t, int c) const
{
    for (const auto& s : selectedClips)
        if (s.first == t && s.second == c) return true;
    return false;
}

inline void TimelineView::deleteSelectedClips()
{
    if (selectedClips.empty()) return;
    project.getUndoManager().beginNewTransaction("Delete Clips");
    std::sort(selectedClips.begin(), selectedClips.end(),
              [](const auto& a, const auto& b) {
                  return a.first != b.first ? a.first > b.first : a.second > b.second;
              });
    for (const auto& sel : selectedClips)
    {
        auto track = project.getTrack(sel.first);
        if (track.isValid())
        {
            auto clips = track.getChildWithName("Clips");
            // Find the clip at the selected index that has a source
            int clipIndexWithSource = 0;
            for (int j = 0; j < clips.getNumChildren(); ++j) {
                auto clip = clips.getChild(j);
                auto sourceFile = clip.getProperty("source", "").toString();
                if (sourceFile.isEmpty()) continue;
                
                if (clipIndexWithSource == sel.second) {
                    project.getUndoManager().perform(new DeleteClipAction(clips, j));
                    break;
                }
                clipIndexWithSource++;
            }
        }
    }
    selectedClips.clear();
    
    // Rebuild audio graph after deletion
    if (onClipDeletedCallback)
        onClipDeletedCallback();
}

inline void TimelineView::drawSelection(juce::Graphics& g)
{
    const int rulerH = 30;
    for (const auto& sel : selectedClips)
    {
        auto track = project.getTrack(sel.first);
        if (!track.isValid()) continue;
        auto clips = track.getChildWithName("Clips");
        
        // Find the clip at the selected index that has a source
        int clipIndexWithSource = 0;
        bool found = false;
        for (int j = 0; j < clips.getNumChildren(); ++j) {
            auto clip = clips.getChild(j);
            auto sourceFile = clip.getProperty("source", "").toString();
            if (sourceFile.isEmpty()) continue;
            
            if (clipIndexWithSource == sel.second) {
                double s    = clip.getProperty("start", 0.0);
                double dur  = clip.getProperty("duration", 0.0);
                int    px   = (int)std::round(timeToX(s));
                int    pw   = juce::jmax(4, (int)std::round(dur * pixelsPerSecond));
                int    y    = rulerH + sel.first * trackHeight;
                g.setColour(juce::Colours::yellow.withAlpha(0.5f));
                g.drawRect((float)px, (float)(y+2), (float)pw, (float)(trackHeight-4), 2.f);
                found = true;
                break;
            }
            clipIndexWithSource++;
        }
    }
}
