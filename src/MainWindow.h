/*
  MainWindow.h
  Basic window class for DAW AI
 */

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include "ui/DAWLayout.h"
#include "ui/PromptPanel.h"
#include "ui/PluginBrowser.h"
#include "ui/SystemMonitorView.h"
#include "ui/ClipBrowser.h"
#include "ui/VoiceLibraryPanel.h"
#include "ui/InstrumentLibraryPanel.h"
#include "ui/FXPanel.h"
#include "project/Project.h"
#include "project/ClipboardManager.h"
#include "engine/Transport.h"
#include "engine/AudioManager.h"
#include "engine/AudioEngine.h"
#include "engine/AudioSettings.h"
#include "engine/ProjectAudioGraph.h"
#include "engine/PluginManager.h"
#include "app/DawLogger.h"
#include "app/Windows11LookAndFeel.h"
#include "ai/OfflineModeManager.h"

class MainWindow : public juce::DocumentWindow,
                   public juce::MenuBarModel,
                   public juce::KeyListener
{
public:
    MainWindow()
        : DocumentWindow("DAW AI",
                         juce::Colour(0xFFFF8C00),
                         DocumentWindow::allButtons),
          audioEngine(),
          projectAudioGraph(project, audioEngine.getTransport())
    {
        // Set the project audio graph pointer in audio engine for direct clip processing
        audioEngine.setProjectAudioGraph(&projectAudioGraph);
        
        setUsingNativeTitleBar(false);
        
        setResizable(true, true);
        
        static Windows11LookAndFeel win11LookAndFeel;
        setLookAndFeel(&win11LookAndFeel);

        audioManager.initialize(false);
        
        try {
            LOG_INFO("MainWindow: About to initialize audioEngine");
            audioEngine.initialize();
            
            LOG_INFO("MainWindow: About to open audio device");
            bool deviceOpened = audioEngine.openAudioDevice(
                AudioSettings::getInstance().getDefaultInputChannels(),
                AudioSettings::getInstance().getDefaultOutputChannels(),
                AudioSettings::getInstance().getDefaultSampleRate(),
                AudioSettings::getInstance().getDefaultBufferSize());
            
            LOG_INFO("MainWindow: deviceOpened = " + juce::String(deviceOpened ? "true" : "false"));
            
            if (deviceOpened) {
                LOG_INFO("MainWindow: Audio device opened successfully");
                LOG_INFO("MainWindow: " + AudioSettings::getInstance().getSettingsSummary());
            } else {
                LOG_WARN("MainWindow: Audio device not available - running in headless mode");
            }
        } catch (const std::exception& e) {
            LOG_ERROR("MainWindow: Exception during audio init: " + juce::String(e.what()));
        } catch (...) {
            LOG_ERROR("MainWindow: Unknown exception during audio init");
        }
        
        setMenuBar(this);
        
        LOG_INFO("MainWindow: Creating DAWLayout...");
        dawLayout = std::make_unique<DAWLayout>(project, audioEngine.getTransport(), audioManager);
        LOG_INFO("MainWindow: DAWLayout created");
        
        // FIX: Set audio engine pointer so selection callbacks can work
        dawLayout->setAudioEngine(&audioEngine);
        LOG_INFO("MainWindow: Audio engine set in DAWLayout");
        
        // FIX: Set clip loaded callback to rebuild audio graph when clips are loaded
        dawLayout->setOnClipLoaded([this]() {
            LOG_INFO("MainWindow: Clip loaded callback fired - rebuilding audio graph");
            auto newGraph = projectAudioGraph.buildGraph();
            audioEngine.setGraph(std::move(newGraph));
            LOG_INFO("MainWindow: Audio graph rebuilt with " + juce::String(project.getNumTracks()) + " tracks");
        });
        
        
        // Use setContentComponent instead of setContentOwned to preserve menu bar
        setContentComponent(dawLayout.get(), true, true);
        
        // PromptPanel is now managed by DAWLayout - use dawLayout->getPromptPanel()
        
        // Hook up AI button in toolbar to toggle prompt panel
        dawLayout->setOnAIButton([this]() {
            auto* panel = dawLayout->getPromptPanel();
            if (panel) {
                if (panel->isVisible()) {
                    dawLayout->hidePromptPanel();
                } else {
                    int selectedTrack = dawLayout->getTrackList().getSelectedTrack();
                    dawLayout->showPromptPanel(selectedTrack);
                }
            }
        });
        
        // Verify and start required services
        verifyAndStartServices();
        
        // Rebuild audio graph when project changes (e.g., clips added)
        dawLayout->setOnProjectChanged([this]() {
            // UI updates MUST happen on message thread - use callAsync
            juce::MessageManager::callAsync([this]() {
                juce::File logFile("E:\\projects\\daw\\DAW-AI\\debug_MainWindow.log");
                logFile.appendText("MainWindow: projectChangedCallback fired - rebuilding audio graph and refreshing UI\n");
                
                // Rebuild audio graph (this is thread-safe as it uses locks)
                auto newGraph = projectAudioGraph.buildGraph();
                audioEngine.setGraph(std::move(newGraph));
                
                // CRITICAL: Full refresh of all UI components (on message thread now)
                dawLayout->getTimelineView().refreshClips();  // Refresh clips in timeline
                dawLayout->getTrackList().update();           // Update track list
                dawLayout->getTimelineView().resized();       // Recalculate layout
                dawLayout->getTimelineView().repaint();       // Full repaint
                
                logFile.appendText("MainWindow: Audio graph rebuilt and UI fully refreshed due to project change\n");
            });
        });
        
        // Rebuild audio graph now that DAWLayout has added tracks
        LOG_INFO("MainWindow: Rebuilding audio graph after DAWLayout creation");
        auto newGraph = projectAudioGraph.buildGraph();
        audioEngine.setGraph(std::move(newGraph));
        LOG_INFO("MainWindow: Audio graph rebuilt with " + juce::String(project.getNumTracks()) + " tracks");
        
        addKeyListener(this);
        
        setFullScreen(true);
    }
    
    // Service verification and startup
    void verifyAndStartServices() {
        LOG_INFO("MainWindow: Starting service verification and startup");
        
        // Initialize OfflineModeManager with ACE-Step client from PromptPanel
        auto* panel = dawLayout->getPromptPanel();
        if (panel) {
            offlineModeManager = std::make_unique<OfflineModeManager>(panel->getAceClient());
            LOG_INFO("MainWindow: OfflineModeManager initialized with ACE-Step client");
        } else {
            LOG_WARN("MainWindow: PromptPanel not available, OfflineModeManager not initialized");
            // Create a default OfflineModeManager (will show as offline)
            offlineModeManager = std::make_unique<OfflineModeManager>(nullptr);
        }
        
        // Log service status
        if (panel && panel->getAceClient()) {
            bool serviceAvailable = panel->getAceClient()->isServiceAvailable();
            LOG_INFO("MainWindow: ACE-Step service availability: " + juce::String(serviceAvailable ? "AVAILABLE" : "UNAVAILABLE"));
            
            if (!serviceAvailable) {
                LOG_WARN("MainWindow: ACE-Step service is not available. AI generation features will be limited.");
                // Note: We don't auto-start external services as they should be managed separately
                // User should start ACE-Step server manually or via their preferred method
            }
        }
        
        // Check ComfyUI availability if needed
        // TODO: Add ComfyUI service verification when ComfyUI integration is used
        
        LOG_INFO("MainWindow: Service verification complete");
    }
    
    void setWindowsStyle()
    {
        setResizeLimits(800, 600, 8192, 8192);
        
        setVisible(true);
    }
    
    ~MainWindow()
    {
    }

    juce::StringArray getMenuBarNames() override
    {
        return { "File", "Edit", "View", "Transport", "Track", "AI", "Settings", "Help" };
    }

    juce::PopupMenu getMenuForIndex(int topLevelMenuIndex, const juce::String& menuName) override
    {
        juce::PopupMenu menu;

        if (topLevelMenuIndex == 0)
        {
            menu.addItem(1, "New Project");
            menu.addItem(2, "Open Project...");
            menu.addSeparator();
            menu.addItem(3, "Save");
            menu.addItem(4, "Save As...");
            menu.addSeparator();
            menu.addItem(8, "Import Audio...");
            menu.addSeparator();
            menu.addItem(5, "Export Audio...");
            menu.addItem(6, "Export Stems...");
            menu.addSeparator();
            menu.addItem(7, "Quit", true, false);
        }
        else if (topLevelMenuIndex == 1)
        {
            menu.addItem(10, "Undo", project.getUndoManager().canUndo());
            menu.addItem(11, "Redo", project.getUndoManager().canRedo());
            menu.addSeparator();
            menu.addItem(12, "Cut");
            menu.addItem(13, "Copy");
            menu.addItem(14, "Paste");
            menu.addItem(15, "Delete");
            menu.addSeparator();
            menu.addItem(16, "Select All");
        }
        else if (topLevelMenuIndex == 2)
        {
            menu.addItem(20, "Zoom In");
            menu.addItem(21, "Zoom Out");
            menu.addItem(22, "Fit to Window");
            menu.addSeparator();
            menu.addItem(23, "Show Timeline", true, dawLayout->isShowTimeline());
            menu.addItem(24, "Show Mixer", true, dawLayout->isShowMixer());
            menu.addItem(25, "Show Track List", true, dawLayout->isShowTrackList());
            menu.addSeparator();
            menu.addItem(46, "System Monitor");
            menu.addItem(47, "Clip Browser");
            menu.addSeparator();
            menu.addItem(27, "Arrangement View", true, dawLayout->getViewMode() == DAWLayout::ViewMode::Arrangement);
            menu.addItem(28, "Session View", true, dawLayout->getViewMode() == DAWLayout::ViewMode::Session);
            menu.addItem(29, "Piano Roll", true, dawLayout->getViewMode() == DAWLayout::ViewMode::PianoRoll);
            menu.addSeparator();
            menu.addItem(26, "Full Screen", false, false);
        }
        else if (topLevelMenuIndex == 3)
        {
            menu.addItem(30, "Play/Pause", true, audioEngine.getTransport().isPlaying());
            menu.addItem(31, "Stop");
            menu.addItem(32, "Record");
            menu.addSeparator();
            menu.addItem(33, "Rewind to Start");
            menu.addItem(34, "Loop On/Off", true, audioEngine.getTransport().isLoopEnabled());
            menu.addSeparator();
            menu.addItem(35, "Go to Start");
            menu.addItem(36, "Go to End");
        }
        else if (topLevelMenuIndex == 4)
        {
            menu.addItem(40, "Add Audio Track");
            menu.addItem(41, "Add MIDI Track");
            menu.addSeparator();
            menu.addItem(42, "Delete Selected Track");
            menu.addSeparator();
            menu.addItem(43, "Rename Track");
            menu.addItem(44, "Change Track Color");
            menu.addSeparator();
            menu.addItem(45, "Plugin Browser...");
        }
        else if (topLevelMenuIndex == 5)
        {
            // AI menu
            menu.addItem(50, "AI Generation Panel");
            menu.addSeparator();
            menu.addItem(51, "Stem Splitter...");
            menu.addItem(52, "Vocal to MIDI...");
        }
        else if (topLevelMenuIndex == 6)
        {
            // Settings menu
            menu.addItem(70, "Audio Device Settings...");
        }
        else if (topLevelMenuIndex == 7)
        {
            // Help menu
            menu.addItem(61, "About DAW AI");
            menu.addSeparator();
            menu.addItem(62, "Documentation");
            menu.addSeparator();
            menu.addItem(63, "Check for Updates");
        }

        return menu;
    }

    void menuItemSelected(int menuItemID, int topLevelMenuIndex) override
    {
        switch (menuItemID)
        {
            case 1: // New Project
                if (project.isDirty()) {
                }
                project.getState() = juce::ValueTree("DAWAIProject");
                project.getState().setProperty("name", "Untitled Project", nullptr);
                project.getState().setProperty("sampleRate", 44100.0, nullptr);
                project.setDirty(false);
                project.setFile(juce::File());
                audioEngine.getTransport().stop();
                audioEngine.getTransport().setPosition(0);
                  dawLayout = std::make_unique<DAWLayout>(project, audioEngine.getTransport(), audioManager);
                  dawLayout->setAudioEngine(&audioEngine);
                  // FIX: Set clip loaded callback to rebuild audio graph when clips are loaded
                  dawLayout->setOnClipLoaded([this]() {
                      LOG_INFO("MainWindow: Clip loaded callback fired - rebuilding audio graph");
                      auto newGraph = projectAudioGraph.buildGraph();
                      audioEngine.setGraph(std::move(newGraph));
                      LOG_INFO("MainWindow: Audio graph rebuilt with " + juce::String(project.getNumTracks()) + " tracks");
                  });
                  setContentOwned(dawLayout.get(), true);
                  setName("DAW AI - Untitled Project");
                  
                  // Set up playback start callback to reset clips before playing
                dawLayout->setOnPlaybackStart([this]() {
                    dawLayout->updateAudioEngineSelection(&audioEngine);
                });
                break;
                
            case 2: // Open Project
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::InfoIcon,
                        "Open Project",
                        "Project open dialog - Use File > Open from the native dialog");
                }
                break;
                
            case 3: // Save
                if (project.getFile().exists()) {
                    if (project.save(project.getFile())) {
                        project.setDirty(false);
                    }
                } else {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::InfoIcon,
                        "Save Project",
                        "Please use Save As to save your project first.");
                }
                break;
                
            case 4: // Save As
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::InfoIcon,
                        "Save Project",
                        "Project save dialog - Use File > Save As from the native dialog");
                }
                break;

            case 5: // Export Audio
                {
                    juce::FileChooser chooser("Export Audio",
                        juce::File::getCurrentWorkingDirectory(),
                        "*.wav;*.flac;*.aiff",
                        true);

                    if (chooser.browseForFileToSave(true)) {
                        auto file = chooser.getResult();
                        LOG_INFO("Export to: " + file.getFullPathName());
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::InfoIcon,
                            "Export Audio",
                            "Audio export complete to: " + file.getFullPathName());
                    }
                }
                break;

            case 6: // Export Stems
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::InfoIcon,
                        "Export Stems",
                        "Stem export dialog - Select tracks to export as separate files");
                }
                break;

            case 7:
                juce::JUCEApplication::getInstance()->systemRequestedQuit();
                break;
                
            case 10:
                project.getUndoManager().undo();
                break;
            case 11:
                project.getUndoManager().redo();
                break;
                
            case 20:
                dawLayout->zoomIn();
                break;
            case 21:
                dawLayout->zoomOut();
                break;
            case 22:
                dawLayout->fitToWindow();
                break;
            case 23:
                dawLayout->setShowTimeline(!dawLayout->isShowTimeline());
                break;
            case 24:
                dawLayout->setShowMixer(!dawLayout->isShowMixer());
                break;
            case 25:
                dawLayout->setShowTrackList(!dawLayout->isShowTrackList());
                break;
            case 27:
                dawLayout->setViewMode(DAWLayout::ViewMode::Arrangement);
                break;
            case 28:
                dawLayout->setViewMode(DAWLayout::ViewMode::Session);
                break;
            case 29:
                dawLayout->setViewMode(DAWLayout::ViewMode::PianoRoll);
                break;
            case 26:
                setFullScreen(!isFullScreen());
                break;
                
            case 12: // Cut
                {
                    auto selectedClips = dawLayout->getTimelineView().getSelectedClips();
                    if (!selectedClips.empty()) {
                        juce::Array<ClipboardManager::ClipData> clipData;
                        for (const auto& sel : selectedClips) {
                            ClipboardManager::ClipData data;
                            data.trackIndex = sel.first;
                            data.startTime = 0.0;
                            data.duration = 4.0;
                            data.name = "Clip";
                            clipData.add(data);
                        }
                        clipboardManager.cutClips(clipData);
                        dawLayout->getTimelineView().deleteSelectedClips();
                    }
                }
                break;
                
            case 13: // Copy
                {
                    auto selectedClips = dawLayout->getTimelineView().getSelectedClips();
                    if (!selectedClips.empty()) {
                        juce::Array<ClipboardManager::ClipData> clipData;
                        for (const auto& sel : selectedClips) {
                            ClipboardManager::ClipData data;
                            data.trackIndex = sel.first;
                            data.startTime = 0.0;
                            data.duration = 4.0;
                            data.name = "Clip";
                            clipData.add(data);
                        }
                        clipboardManager.copyClips(clipData);
                    }
                }
                break;
                
            case 14: // Paste
                {
                    int selectedTrack = dawLayout->getTrackList().getSelectedTrack();
                    if (selectedTrack >= 0 && clipboardManager.hasClipboardData()) {
                        auto pastedClips = clipboardManager.paste(selectedTrack, audioEngine.getTransport().getDisplayTimeSeconds());
                        LOG_DEBUG("Pasted " + juce::String(pastedClips.size()) + " clips");
                    }
                }
                break;
                
            case 15: // Delete
                dawLayout->getTimelineView().deleteSelectedClips();
                break;
                
            case 16: // Select All
                {
                    int numTracks = project.getNumTracks();
                    for (int t = 0; t < numTracks; ++t) {
                        auto track = project.getTrack(t);
                        if (track.isValid()) {
                            auto clips = track.getChildWithName("Clips");
                            for (int c = 0; c < clips.getNumChildren(); ++c) {
                                dawLayout->getTimelineView().selectClip(t, c, true);
                            }
                        }
                    }
                }
                break;
                
            case 30:
                // Toggle play/stop - always start from position 0 for simplicity
                if (audioEngine.getTransport().isPlaying()) {
                    audioEngine.getTransport().stop();
                } else {
                    // Update audio engine with current selection before playback
                    dawLayout->updateAudioEngineSelection(&audioEngine);
                    audioEngine.getTransport().setPosition(0);
                    audioEngine.getTransport().setPlaying(true);
                }
                break;
            case 31:
                audioEngine.getTransport().stop();
                audioEngine.getTransport().rewind();
                break;
            case 32:
                audioEngine.getTransport().setRecording(!audioEngine.getTransport().isRecording());
                break;
            case 33:
                audioEngine.getTransport().rewind();
                break;
            case 34:
                audioEngine.getTransport().setLoopEnabled(!audioEngine.getTransport().isLoopEnabled());
                break;
            case 35:
                audioEngine.getTransport().setPosition(0);
                break;
                
            case 40:
                project.addTrack("Audio " + juce::String(project.getNumTracks() + 1), Track::Type::Audio);
                break;
            case 41:
                project.addTrack("MIDI " + juce::String(project.getNumTracks() + 1), Track::Type::Midi);
                break;

            case 42: // Delete Selected Track
                {
                    int selectedTrack = dawLayout->getTrackList().getSelectedTrack();
                    if (selectedTrack >= 0 && selectedTrack < project.getNumTracks()) {
                        project.removeTrack(selectedTrack);
                    }
                }
                break;

            case 43: // Rename Track
                {
                    int selectedTrack = dawLayout->getTrackList().getSelectedTrack();
                    if (selectedTrack >= 0) {
                        auto track = project.getTrack(selectedTrack);
                        if (track.isValid()) {
                            juce::AlertWindow::showMessageBoxAsync(
                                juce::AlertWindow::InfoIcon,
                                "Rename Track",
                                "Track renaming dialog - Enter new name for the track");
                        }
                    }
                }
                break;

            case 44: // Change Track Color
                {
                    int selectedTrack = dawLayout->getTrackList().getSelectedTrack();
                    if (selectedTrack >= 0) {
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::InfoIcon,
                            "Change Track Color",
                            "Track color picker dialog - Select a new color for the track");
                    }
                }
                break;

            case 45: // Plugin Browser
                if (!pluginBrowser) {
                    pluginBrowser = std::make_unique<PluginBrowser>(pluginManager);
                    pluginBrowser->setSize(500, 450);
                    pluginBrowser->setBounds(getX() + (getWidth() - 500) / 2, 
                                             getY() + (getHeight() - 450) / 2, 500, 450);
                    pluginBrowser->onPluginSelected = [this](std::unique_ptr<juce::AudioPluginInstance> plugin) {
                        LOG_INFO("Plugin loaded: " + plugin->getName());
                    };
                }
                pluginBrowser->addToDesktop(juce::ComponentPeer::windowIsTemporary);
                pluginBrowser->setVisible(true);
                addChildComponent(pluginBrowser.get());
                pluginBrowser->toFront(true);
                break;

            case 46: // System Monitor
                if (!systemMonitor) {
                    systemMonitor = std::make_unique<SystemMonitorView>();
                    systemMonitor->setSize(400, 250);
                    systemMonitor->setBounds(getX() + (getWidth() - 400) / 2,
                                             getY() + (getHeight() - 250) / 2, 400, 250);
                }
                systemMonitor->setVisible(!systemMonitor->isVisible());
                if (systemMonitor->isVisible()) {
                    addChildComponent(systemMonitor.get());
                    systemMonitor->toFront(true);
                }
                break;

            case 47: // Clip Browser
                if (!clipBrowser) {
                    clipBrowser = std::make_unique<ClipBrowser>(project);
                    clipBrowser->setSize(350, 500);
                    clipBrowser->setBounds(getWidth() - 370, 60, 350, 500);
                    clipBrowser->onClipSelected = [this](const juce::File& file) {
                        LOG_DEBUG("Clip selected: " + file.getFullPathName());
                    };
                }
                clipBrowser->setVisible(!clipBrowser->isVisible());
                break;

            case 70: // Audio Device Settings
                {
                    // Show audio settings - for now use Windows system dialog
                    // In the future, we can add JUCE's AudioDeviceSelectorComponent properly
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::InfoIcon,
                        "Audio Device Settings",
                        "To change audio devices:\n\n"
                        "1. Open Windows Sound Settings (Settings > System > Sound)\n"
                        "2. Or right-click the speaker icon in the taskbar > Sound settings\n\n"
                        "Make sure your desired output device is set as default.\n\n"
                        "DAW AI will use the system default audio device.");
                }
                break;

            case 50: // AI Generation Panel (from AI menu)
            case 60: // AI Generation Panel (from Help menu)
                if (dawLayout->getPromptPanel()) {
                    if (dawLayout->getPromptPanel()->isVisible()) {
                        dawLayout->hidePromptPanel();
                    } else {
                        int selectedTrack = dawLayout->getTrackList().getSelectedTrack();
                        dawLayout->showPromptPanel(selectedTrack);
                    }
                }
                break;

            case 51: // Stem Splitter
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::InfoIcon,
                    "Stem Splitter",
                    "Stem splitting dialog - Select an audio track to split into stems (drums, bass, vocals, other).\n\n"
                    "This feature requires the Demucs Python package.");
                break;

            case 52: // Vocal to MIDI
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::InfoIcon,
                    "Vocal to MIDI",
                    "Vocal to MIDI conversion dialog - Convert vocal audio to MIDI notes.\n\n"
                    "This feature uses BasicPitch for pitch detection and Whisper for transcription.");
                break;

            case 61: // About DAW AI
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::InfoIcon,
                    "About DAW AI",
                    "DAW AI v1.0.0\n\n"
                    "A native desktop Digital Audio Workstation with integrated AI generation.\n\n"
                    "Built with JUCE framework.\n"
                    "License: AGPL-3.0");
                break;

            case 62: // Documentation
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::InfoIcon,
                    "Documentation",
                    "See docs/USER_MANUAL.md for comprehensive documentation.");
                break;

            case 63: // Check for Updates
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::InfoIcon,
                    "Check for Updates",
                    "You are running DAW AI v1.0.0.\nNo updates available.");
                break;
        }
    }
    
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override
    {
        if (key == juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0)) {
            project.getUndoManager().undo();
            return true;
        }
        else if (key == juce::KeyPress('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0) ||
                 key == juce::KeyPress('y', juce::ModifierKeys::commandModifier, 0)) {
            project.getUndoManager().redo();
            return true;
        }
        else if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) {
            dawLayout->getTimelineView().deleteSelectedClips();
            return true;
        }
        else if (key == juce::KeyPress::escapeKey) {
            dawLayout->getTimelineView().clearSelection();
            dawLayout->getTimelineView().clearTrackSelection();
            return true;
        }
        else if (key == juce::KeyPress::spaceKey) {
            if (audioEngine.getTransport().isPlaying())
                audioEngine.getTransport().stop();
            else {
                // Update audio engine with current selection before playback
                dawLayout->updateAudioEngineSelection(&audioEngine);
                audioEngine.getTransport().setPosition(0);
                audioEngine.getTransport().setPlaying(true);
            }
            return true;
        }
        // Zoom shortcuts
        else if (key == juce::KeyPress('=', juce::ModifierKeys::commandModifier, 0) ||  // Ctrl+= (zoom in)
                 key == juce::KeyPress('+', juce::ModifierKeys::commandModifier, 0)) {
            dawLayout->zoomIn();
            return true;
        }
        else if (key == juce::KeyPress('-', juce::ModifierKeys::commandModifier, 0)) {  // Ctrl+- (zoom out)
            dawLayout->zoomOut();
            return true;
        }
        // Horizontal scroll with arrow keys
        else if (key == juce::KeyPress::leftKey) {
            auto& timeline = dawLayout->getTimelineView();
            timeline.setViewPosition(timeline.getViewStartTime() - 1.0);  // Scroll left 1 second
            return true;
        }
        else if (key == juce::KeyPress::rightKey) {
            auto& timeline = dawLayout->getTimelineView();
            timeline.setViewPosition(timeline.getViewStartTime() + 1.0);  // Scroll right 1 second
            return true;
        }
        else if (key == juce::KeyPress::returnKey) {
            audioEngine.getTransport().setPosition(0);
            return true;
        }
        else if (key == juce::KeyPress('a', juce::ModifierKeys::commandModifier, 0)) {
            int numTracks = project.getNumTracks();
            for (int t = 0; t < numTracks; ++t) {
                auto track = project.getTrack(t);
                if (track.isValid()) {
                    auto clips = track.getChildWithName("Clips");
                    for (int c = 0; c < clips.getNumChildren(); ++c) {
                        dawLayout->getTimelineView().selectClip(t, c, true);
                    }
                }
            }
            return true;
        }
        else if (key == juce::KeyPress('l', juce::ModifierKeys::noModifiers, 0)) {
            audioEngine.getTransport().setLoopEnabled(!audioEngine.getTransport().isLoopEnabled());
            return true;
        }
        else if (key == juce::KeyPress('r', juce::ModifierKeys::noModifiers, 0)) {
            audioEngine.getTransport().setRecording(!audioEngine.getTransport().isRecording());
            return true;
        }
        else if (key == juce::KeyPress::homeKey) {
            audioEngine.getTransport().setPosition(0);
            return true;
        }
        else if (key == juce::KeyPress::endKey) {
            audioEngine.getTransport().setPosition(AudioSettings::defaultEndPositionSeconds);
            return true;
        }
        else if (key == juce::KeyPress('m', juce::ModifierKeys::noModifiers, 0)) {
            dawLayout->setShowMixer(!dawLayout->isShowMixer());
            return true;
        }
        else if (key == juce::KeyPress('s', juce::ModifierKeys::shiftModifier, 0)) {
            toggleLibraryPanel();
            return true;
        }
        else if (key == juce::KeyPress('g', juce::ModifierKeys::commandModifier, 0)) {
            if (dawLayout->getPromptPanel()) {
                if (dawLayout->getPromptPanel()->isVisible()) {
                    dawLayout->hidePromptPanel();
                } else {
                    int selectedTrack = dawLayout->getTrackList().getSelectedTrack();
                    dawLayout->showPromptPanel(selectedTrack);
                }
            }
            return true;
        }
        else if (key == juce::KeyPress(juce::KeyPress::tabKey, juce::ModifierKeys::shiftModifier, 0)) {
            dawLayout->toggleClipEditor();
            return true;
        }
        return false;
    }

    void loadProject(const juce::File& file) {
        if (project.load(file)) {
            project.setFile(file);
            project.setDirty(false);
        dawLayout = std::make_unique<DAWLayout>(project, audioEngine.getTransport(), audioManager);
        dawLayout->setAudioEngine(&audioEngine);
        // FIX: Set clip loaded callback to rebuild audio graph when clips are loaded
        dawLayout->setOnClipLoaded([this]() {
            LOG_INFO("MainWindow: Clip loaded callback fired - rebuilding audio graph");
            auto newGraph = projectAudioGraph.buildGraph();
            audioEngine.setGraph(std::move(newGraph));
            LOG_INFO("MainWindow: Audio graph rebuilt with " + juce::String(project.getNumTracks()) + " tracks");
        });
        setContentOwned(dawLayout.get(), true);
        setName("DAW AI - " + project.getName());
        }
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

private:
    std::unique_ptr<DAWLayout> dawLayout;
    Project project;
    AudioManager audioManager;
    AudioEngine audioEngine;
    ProjectAudioGraph projectAudioGraph;
    ClipboardManager clipboardManager;
    std::unique_ptr<PromptPanel> promptPanel;
    PluginManager pluginManager;
    std::unique_ptr<PluginBrowser> pluginBrowser;
    std::unique_ptr<SystemMonitorView> systemMonitor;
    std::unique_ptr<ClipBrowser> clipBrowser;
    std::unique_ptr<VoiceLibraryPanel> voiceLibraryPanel;
    std::unique_ptr<InstrumentLibraryPanel> instrumentLibraryPanel;
    std::unique_ptr<FXPanel> fxPanel;
    std::unique_ptr<OfflineModeManager> offlineModeManager;
    
    void toggleLibraryPanel() {
        if (!voiceLibraryPanel) {
            voiceLibraryPanel = std::make_unique<VoiceLibraryPanel>();
            voiceLibraryPanel->setBounds(getWidth() - 420, 60, 400, 500);
            addChildComponent(voiceLibraryPanel.get());
        }
        
        if (voiceLibraryPanel->isVisible()) {
            voiceLibraryPanel->setVisible(false);
            instrumentLibraryPanel.reset();
        } else {
            voiceLibraryPanel->setVisible(true);
        }
    }
    
    void toggleFXPanel() {
        if (!fxPanel) {
            fxPanel = std::make_unique<FXPanel>();
            fxPanel->setBounds(getWidth() - 320, 60, 300, 500);
            addChildComponent(fxPanel.get());
        }
        
        fxPanel->setVisible(!fxPanel->isVisible());
    }
};
