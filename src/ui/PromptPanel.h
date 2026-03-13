#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdio>
#include "../project/Project.h"
#include "../project/Track.h"
#include "../app/DawLogger.h"  // Include BEFORE ACEStepClient to use correct LOG macros
#include "../ai/ACEStepClient.h"
#include "../ai/GenerationJob.h"
#include "../engine/StemSplitter.h"
#include "../engine/AudioFormatManagerService.h"

// Forward declaration to avoid circular include
class DAWLayout;

class PromptPanel : public juce::Component,
                    private juce::Button::Listener {
public:
    PromptPanel(Project& project);
    ~PromptPanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setTrackId(const juce::String& trackId);
    juce::String getTrackId() const { return currentTrackId; }
    void refreshTrackList();

    void show(int selectedTrackIndex = -1);
    void hide();
    bool isVisible() const { return isPanelVisible; }
    
    // Callback for when a clip is added (to rebuild audio graph)
    void setOnClipAdded(std::function<void()> callback) { onClipAddedCallback = callback; }

private:
    Project& project;
    juce::String currentTrackId;
    bool isPanelVisible = false;
    juce::String currentStemClass = "full";  // Track current stem selection

    std::unique_ptr<ACEStepClient> aceClient;
    std::unique_ptr<StemSplitter> stemSplitter;  // For stem separation when stemClass != "full"

    // Mouse event handlers
    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

public:
    // Getter for ACE-Step client (needed for offline mode detection)
    ACEStepClient* getAceClient() const { return aceClient.get(); }

    // Public interface for button clicks and job callbacks
    void buttonClicked(juce::Button* button) override;
    void onGenerateClicked();
    void onJobProgress(float progress);
    void onJobComplete(std::shared_ptr<GenerationJob> job);

    // Title bar components for dragging
    juce::Label titleLabel;
    juce::TextButton closeButton;
    juce::ComponentBoundsConstrainer sizeConstrainer;
    juce::ResizableBorderComponent resizer;
    juce::ComponentDragger dragger;

    // UI components
    juce::TextEditor promptEditor;
    juce::Label promptLabel;

    // Filename field
    juce::TextEditor filenameEditor;
    juce::Label filenameLabel;

    juce::Slider durationSlider;
    juce::Label durationLabel;
    juce::Label durationValue;

    juce::ComboBox stemSelector;
    juce::Label stemLabel;

    juce::ComboBox modelSelector;
    juce::Label modelLabel;

    juce::ComboBox trackSelector;
    juce::Label trackLabel;

    juce::TextButton generateButton;

    juce::Label statusLabel;
    juce::Label progressLabel;

    // Button hover state
    bool isGenerateButtonHovered = false;
    
    // Callback for when clip is added
    std::function<void()> onClipAddedCallback;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PromptPanel)
};

inline PromptPanel::PromptPanel(Project& project)
    : project(project),
      resizer(this, &sizeConstrainer)
{
    aceClient = std::make_unique<ACEStepClient>();
    stemSplitter = std::make_unique<StemSplitter>();

    // Set minimum size constraints for the resizer
    sizeConstrainer.setMinimumSize(250, 300);

    // Enable mouse events on this component
    setInterceptsMouseClicks(true, true);

    // Title bar - allow mouse clicks to pass through to parent for dragging
    titleLabel.setInterceptsMouseClicks(false, false);
    titleLabel.setText("AI Generation", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(titleLabel);

    // Close button (X)
    closeButton.setButtonText("X");
    closeButton.setTooltip("Close panel");
    closeButton.addListener(this);
    addAndMakeVisible(closeButton);

    // Add resizer
    addAndMakeVisible(resizer);

    promptLabel.setText("Prompt:", juce::dontSendNotification);
    promptLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(promptLabel);

    promptEditor.setMultiLine(true);
    promptEditor.setReturnKeyStartsNewLine(true);
    promptEditor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF2D2D2D));
    promptEditor.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    addAndMakeVisible(promptEditor);

    // Filename field
    filenameLabel.setText("Filename:", juce::dontSendNotification);
    filenameLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(filenameLabel);

    filenameEditor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF2D2D2D));
    filenameEditor.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    filenameEditor.setText("my-clip");
    addAndMakeVisible(filenameEditor);

    durationLabel.setText("Duration:", juce::dontSendNotification);
    durationLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(durationLabel);

    durationSlider.setRange(1.0, 60.0, 1.0);
    durationSlider.setValue(10.0);
    durationSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    addAndMakeVisible(durationSlider);

    durationValue.setText("10s", juce::dontSendNotification);
    durationValue.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(durationValue);

    durationSlider.onValueChange = [this]() {
        durationValue.setText(juce::String((int)durationSlider.getValue()) + "s", juce::dontSendNotification);
    };

    stemLabel.setText("Stem:", juce::dontSendNotification);
    stemLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(stemLabel);

    stemSelector.addItem("Full Mix", 1);
    stemSelector.addItem("Drums", 2);
    stemSelector.addItem("Bass", 3);
    stemSelector.addItem("Vocals", 4);
    stemSelector.addItem("Other", 5);
    stemSelector.setSelectedId(1);
    stemSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF2D2D2D));
    stemSelector.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    addAndMakeVisible(stemSelector);

    modelLabel.setText("Model:", juce::dontSendNotification);
    modelLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(modelLabel);

    modelSelector.addItem("acestep-v15-turbo", 1);
    modelSelector.addItem("acestep-v15", 2);
    modelSelector.setSelectedId(1);
    modelSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF2D2D2D));
    modelSelector.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    addAndMakeVisible(modelSelector);

    trackLabel.setText("Target Track:", juce::dontSendNotification);
    trackLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(trackLabel);
    refreshTrackList();
    trackSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF2D2D2D));
    trackSelector.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    addAndMakeVisible(trackSelector);

    generateButton.setButtonText("Generate");
    generateButton.addListener(this);
    generateButton.addMouseListener(static_cast<juce::MouseListener*>(this), true);
    
    // Style the generate button - bright orange when enabled
    generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFF8C00));
    generateButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(generateButton);

    statusLabel.setText("Enter a prompt and click Generate", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF3D3D3D));
    addAndMakeVisible(statusLabel);

    progressLabel.setText("", juce::dontSendNotification);
    progressLabel.setColour(juce::Label::textColourId, juce::Colour(0xFFFF8C00));
    addAndMakeVisible(progressLabel);

    // Set minimum size constraints
    setSize(300, 430);
}

inline PromptPanel::~PromptPanel() = default;

inline void PromptPanel::paint(juce::Graphics& g) {
    // Dark background
    g.fillAll(juce::Colour(0xFF1E1E1E));
    
    // Title bar background
    g.setColour(juce::Colour(0xFF2D2D2D));
    g.fillRect(0, 0, getWidth(), 35);
    
    // Border
    g.setColour(juce::Colour(0xFF3D3D3D));
    g.drawRect(getLocalBounds(), 1);
}

inline void PromptPanel::resized() {
    auto area = getLocalBounds();
    
    // Title bar area
    auto titleArea = area.removeFromTop(35);
    closeButton.setBounds(titleArea.removeFromRight(30).reduced(2));
    titleLabel.setBounds(titleArea.reduced(5));
    
    // Resizer in bottom-right corner
    resizer.setBounds(area.removeFromBottom(15).removeFromRight(15));
    
    area.reduce(10, 10);

    promptLabel.setBounds(area.removeFromTop(20));
    promptEditor.setBounds(area.removeFromTop(80));
    area.removeFromTop(5);

    // Filename row
    auto row = area.removeFromTop(25);
    filenameLabel.setBounds(row.removeFromLeft(70));
    filenameEditor.setBounds(row.removeFromLeft(180));

    area.removeFromTop(5);
    row = area.removeFromTop(25);
    durationLabel.setBounds(row.removeFromLeft(70));
    durationSlider.setBounds(row.removeFromLeft(150));
    durationValue.setBounds(row.removeFromLeft(50));

    area.removeFromTop(5);
    row = area.removeFromTop(25);
    stemLabel.setBounds(row.removeFromLeft(70));
    stemSelector.setBounds(row.removeFromLeft(150));

    area.removeFromTop(5);
    row = area.removeFromTop(25);
    modelLabel.setBounds(row.removeFromLeft(70));
    modelSelector.setBounds(row.removeFromLeft(150));

    area.removeFromTop(5);
    row = area.removeFromTop(25);
    trackLabel.setBounds(row.removeFromLeft(90));
    trackSelector.setBounds(row.removeFromLeft(150));

    area.removeFromTop(10);
    generateButton.setBounds(area.removeFromTop(30));

    area.removeFromTop(5);
    progressLabel.setBounds(area.removeFromTop(20));

    area.removeFromTop(5);
    statusLabel.setBounds(area.removeFromTop(30));
}

inline void PromptPanel::mouseEnter(const juce::MouseEvent& e) {
    if (e.eventComponent == &generateButton && generateButton.isEnabled()) {
        isGenerateButtonHovered = true;
        generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xA76715)); // Dark orange
        generateButton.repaint();
    }
}

inline void PromptPanel::mouseExit(const juce::MouseEvent& e) {
    if (e.eventComponent == &generateButton) {
        isGenerateButtonHovered = false;
        if (generateButton.isEnabled()) {
            generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFF8C00)); // Normal orange
        } else {
            generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF5A5A5A)); // Disabled grey
        }
        generateButton.repaint();
    }
}

inline void PromptPanel::mouseDown(const juce::MouseEvent& e) {
    // Handle generate button press state
    if (e.eventComponent == &generateButton && generateButton.isEnabled()) {
        generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xA76715)); // Dark orange
        generateButton.repaint();
    }
    // Start dragging if clicking on title bar (top 35 pixels, excluding close button)
    else if (e.y < 35 && e.x < getWidth() - 30) {
        dragger.startDraggingComponent(this, e);
    }
}

inline void PromptPanel::mouseDrag(const juce::MouseEvent& e) {
    // First let dragger move the component
    dragger.dragComponent(this, e, nullptr);
    
    // Then manually constrain to parent bounds to prevent painting outside
    if (getParentComponent()) {
        auto parentBounds = getParentComponent()->getLocalBounds();
        auto myBounds = getBounds();
        
        int newX = myBounds.getX();
        int newY = myBounds.getY();
        
        // Constrain x position
        if (newX < parentBounds.getX()) {
            newX = parentBounds.getX();
        }
        if (myBounds.getRight() > parentBounds.getRight()) {
            newX = parentBounds.getRight() - myBounds.getWidth();
        }
        
        // Constrain y position - keep below toolbar (y >= 150)
        int minY = 150;
        if (newY < minY) {
            newY = minY;
        }
        if (myBounds.getBottom() > parentBounds.getBottom()) {
            newY = parentBounds.getBottom() - myBounds.getHeight();
        }
        
        setTopLeftPosition(newX, newY);
    }
}

inline void PromptPanel::mouseUp(const juce::MouseEvent& e) {
    // Restore button color after click
    if (e.eventComponent == &generateButton && generateButton.isEnabled()) {
        if (isGenerateButtonHovered) {
        generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xA76715)); // Dark orange
        } else {
            generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFF8C00)); // Normal orange
        }
        generateButton.repaint();
    }
}

inline void PromptPanel::setTrackId(const juce::String& trackId) {
    currentTrackId = trackId;
}

inline void PromptPanel::refreshTrackList() {
    trackSelector.clear();
    int trackCount = project.getNumTracks();
    
    if (trackCount == 0) {
        trackSelector.addItem("No tracks - will create new", 1);
        trackSelector.setSelectedId(1, juce::dontSendNotification);
    } else {
        for (int i = 0; i < trackCount; i++) {
            auto track = project.getTrack(i);
            juce::String name = track.getProperty("name", "Track " + juce::String(i + 1)).toString();
            trackSelector.addItem(name, i + 1);
        }
        // Select first track by default
        trackSelector.setSelectedId(1, juce::dontSendNotification);
    }
}

inline void PromptPanel::show(int selectedTrackIndex) {
    refreshTrackList();
    
    // If a track is selected in the DAW, default to that track in the selector
    if (selectedTrackIndex >= 0 && selectedTrackIndex < project.getNumTracks()) {
        trackSelector.setSelectedId(selectedTrackIndex + 1, juce::dontSendNotification);
    }
    
    // Get parent bounds and center on screen
    if (getParentComponent()) {
        auto parentBounds = getParentComponent()->getBounds();
        // Center the panel on screen
        int centerX = parentBounds.getX() + (parentBounds.getWidth() - getWidth()) / 2;
        int centerY = parentBounds.getY() + (parentBounds.getHeight() - getHeight()) / 2;
        setBounds(centerX, centerY, getWidth(), getHeight());
        
        // Set constrainer limits to keep panel within parent bounds
        sizeConstrainer.setMinimumSize(250, 430);
        sizeConstrainer.setMaximumSize(parentBounds.getWidth(), parentBounds.getHeight());
    }
    isPanelVisible = true;
    setVisible(true);
    toFront(true);
    repaint();
}

inline void PromptPanel::hide() {
    isPanelVisible = false;
    setVisible(false);
    repaint();
}

inline void PromptPanel::buttonClicked(juce::Button* button) {
    juce::Logger::writeToLog("PromptPanel: buttonClicked called");
    
    if (button == &closeButton) {
        hide();
    } else if (button == &generateButton) {
        onGenerateClicked();
    }
}

inline void PromptPanel::onGenerateClicked() {
    auto prompt = promptEditor.getText();
    if (prompt.isEmpty()) {
        statusLabel.setText("Please enter a prompt", juce::dontSendNotification);
        return;
    }

    // Disable button and change color to indicate working state
    generateButton.setEnabled(false);
    // Use a contrasting color - grey when disabled
    generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF5A5A5A));
    generateButton.setColour(juce::TextButton::textColourOnId, juce::Colours::lightgrey);
    generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::lightgrey);
    
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF3D3D3D));
    progressLabel.setText("Starting...", juce::dontSendNotification);

    juce::String stemClass = "full";
    switch (stemSelector.getSelectedId()) {
        case 2: stemClass = "drums"; break;
        case 3: stemClass = "bass"; break;
        case 4: stemClass = "vocals"; break;
        case 5: stemClass = "other"; break;
        default: stemClass = "full"; break;
    }
    
    // Save stemClass for use in onJobComplete
    currentStemClass = stemClass;

    juce::String model = "acestep-v15-turbo";
    if (modelSelector.getSelectedId() == 2) {
        model = "acestep-v15";
    }

    GenerationJob::Request request;
    request.prompt = prompt;
    request.duration = durationSlider.getValue();
    request.bpm = 120;
    request.task = "text2music";
    request.stemClass = stemClass;
    request.model = model;
    request.trackId = currentTrackId;
    request.filename = filenameEditor.getText();

    auto job = std::make_shared<GenerationJob>(request);

    statusLabel.setText("Connecting to ACE-Step service...", juce::dontSendNotification);
    LOG_INFO("PromptPanel: Submitting generation job for prompt: " + prompt);
    
    if (!aceClient) {
        LOG_ERROR("PromptPanel: aceClient is null!");
        statusLabel.setText("Error: ACE client not initialized", juce::dontSendNotification);
        generateButton.setEnabled(true);
        generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFF8C00));
        generateButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
        return;
    }
    
    // Check if ACE-Step service is available
    if (!aceClient->isServiceAvailable()) {
        LOG_WARN("PromptPanel: ACE-Step service is not available!");
        statusLabel.setText("Error: ACE-Step service not available. Please start the ACE-Step server.", juce::dontSendNotification);
        statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF8B0000));
        
        // Re-enable button with original colors
        generateButton.setEnabled(true);
        generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFF8C00));
        generateButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
        
        return;
    }
    
    aceClient->submitJob(job,
        [this](float progress) {
            juce::MessageManager::callAsync([this, progress]() {
                onJobProgress(progress);
            });
        },
        [this](std::shared_ptr<GenerationJob> completedJob) {
            juce::MessageManager::callAsync([this, completedJob]() {
                onJobComplete(completedJob);
            });
        },
        [this](juce::String error) {
            juce::MessageManager::callAsync([this, error]() {
                statusLabel.setText("Error: " + error, juce::dontSendNotification);
                statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
                statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF8B0000));
                
                // Re-enable button with original colors
                generateButton.setEnabled(true);
                generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFF8C00));
                generateButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
                generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
                
                progressLabel.setText("", juce::dontSendNotification);
            });
        });
}

inline void PromptPanel::onJobProgress(float progress) {
    if (progress <= 0.0f) {
        statusLabel.setText("Job submitted, waiting in queue...", juce::dontSendNotification);
    } else {
        progressLabel.setText(juce::String(int(progress * 100)) + "%", juce::dontSendNotification);
        statusLabel.setText("Generating... " + juce::String(int(progress * 100)) + "%", juce::dontSendNotification);
    }
}

inline void PromptPanel::onJobComplete(std::shared_ptr<GenerationJob> job) {
    // Safety check: ensure job is valid
    if (!job) {
        LOG_ERROR("PromptPanel: onJobComplete called with null job!");
        statusLabel.setText("Error: Invalid job", juce::dontSendNotification);
        return;
    }

    // Re-enable button with original colors
    generateButton.setEnabled(true);
    generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFF8C00));
    generateButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    progressLabel.setText("", juce::dontSendNotification);

    if (job->getState() == GenerationJob::State::Completed) {
        auto response = job->getResponse();
        if (response.success && response.audioFilePath.isNotEmpty()) {
            statusLabel.setText("Generation complete!", juce::dontSendNotification);
            statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
            statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF006400));
            LOG_INFO("PromptPanel: Generation complete, file: " + response.audioFilePath);

            // BUG FIX #1: capture the user's selection BEFORE refreshTrackList().
            // refreshTrackList() calls trackSelector.clear() then setSelectedId(1),
            // which would reset to track index 0 regardless of what the user picked.
            int selectedTrackIndex = trackSelector.getSelectedId() - 1;

            // Now safe to refresh labels/names (selection index already captured above)
            refreshTrackList();
            
            // If no tracks exist or selected index is invalid, create a new track
            if (project.getNumTracks() == 0 || selectedTrackIndex < 0) {
                project.addTrack("AI Generated", Track::Type::Audio);
                selectedTrackIndex = project.getNumTracks() - 1;
            } else if (selectedTrackIndex >= project.getNumTracks()) {
                // Selected track no longer exists, use last track
                selectedTrackIndex = project.getNumTracks() - 1;
            }

            // Create Track wrapper from ValueTree - this wraps, not copies
            juce::ValueTree trackVT = project.getTrack(selectedTrackIndex);
            if (!trackVT.isValid()) {
                LOG_ERROR("PromptPanel: Invalid track ValueTree for index " + juce::String(selectedTrackIndex));
                statusLabel.setText("Error: Invalid track", juce::dontSendNotification);
                statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
                statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF8B0000));
                return;
            }
            Track audioTrack(trackVT);
            juce::String newClipId = juce::Uuid().toString();
            auto clip = audioTrack.addClip(newClipId);
            if (!clip.isValid()) {
                LOG_ERROR("PromptPanel: Failed to add clip to track");
                statusLabel.setText("Error: Failed to add clip", juce::dontSendNotification);
                statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
                statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF8B0000));
                return;
            }
            
            // Get filename from editor (without extension - Ace-step determines extension)
            juce::String clipName = filenameEditor.getText();
            if (clipName.isEmpty()) {
                clipName = "AI Generated";
            }
            
            // The response contains the path to the file Ace-Step created (with UUID name)
            // We need to copy/rename it to the user's requested filename
            juce::String originalFilePath = response.audioFilePath;
            juce::String finalFilePath = originalFilePath;
            
            if (originalFilePath.isNotEmpty()) {
                juce::File originalFile(originalFilePath);
                
                // Check if the original file exists
                if (originalFile.exists()) {
                    // Get the file extension
                    juce::String extension = originalFile.getFileExtension();
                    juce::String directory = originalFile.getParentDirectory().getFullPathName();
                    juce::String newFilePath = directory + "\\" + clipName + extension;
                    juce::File newFile(newFilePath);
                    
                    // If file with user's name already exists, delete it first
                    if (newFile.exists()) {
                        newFile.deleteFile();
                    }
                    
                    // Copy the file to user's requested name
                    if (originalFile.copyFileTo(newFile)) {
                        LOG_INFO("PromptPanel: Copied file from " + originalFilePath + " to " + newFilePath);
                        finalFilePath = newFilePath;
                    } else {
                        LOG_ERROR("PromptPanel: Failed to copy file to " + newFilePath + ", using original");
                        // Fall back to original UUID-named file
                    }
                    
                    // If stemClass is not "full", use StemSplitter to extract the requested stem
                    if (currentStemClass != "full" && stemSplitter != nullptr) {
                        LOG_INFO("PromptPanel: Stem splitting requested for: " + currentStemClass);
                        statusLabel.setText("Extracting " + currentStemClass + "...", juce::dontSendNotification);
                        
                        // Create a unique job ID for the stem split
                        juce::String stemJobId = juce::Uuid().toString();
                        
                        // Prepare the stem split job
                        StemSplitJob stemJob;
                        stemJob.jobId = stemJobId;
                        stemJob.inputAudioPath = finalFilePath;
                        stemJob.model = StemModel::HTDEMUCS_4;  // 4 stems: vocals, drums, bass, other
                        stemJob.useGpu = false;  // Use CPU for now
                        
                        // Set up callbacks
                        stemJob.onProgress = [this](float progress) {
                            juce::MessageManager::callAsync([this, progress]() {
                                statusLabel.setText("Extracting " + currentStemClass + "... " + 
                                    juce::String(int(progress * 100)) + "%", juce::dontSendNotification);
                            });
                        };
                        
                        stemJob.onComplete = [this, clipName, selectedTrackIndex, job, finalFilePath](const std::vector<StemResult>& results) {
                            juce::MessageManager::callAsync([this, results, clipName, selectedTrackIndex, job, finalFilePath]() {
                                // Find the requested stem in results
                                juce::String stemFilePath;
                                for (const auto& result : results) {
                                    if (result.stemName.toLowerCase() == currentStemClass.toLowerCase()) {
                                        stemFilePath = result.audioFilePath;
                                        break;
                                    }
                                }
                                
                                if (stemFilePath.isNotEmpty()) {
                                    LOG_INFO("PromptPanel: Stem extracted successfully: " + stemFilePath);
                                    
                                    // FIX: Copy the stem file to the user-specified filename (finalFilePath)
                                    // This overwrites the full audio with just the stem
                                    juce::File stemFile(stemFilePath);
                                    juce::File targetFile(finalFilePath);
                                    
                                    if (stemFile.exists()) {
                                        // Delete existing file if it exists
                                        if (targetFile.exists()) {
                                            targetFile.deleteFile();
                                        }
                                        // Copy stem to user-specified filename
                                        if (stemFile.copyFileTo(targetFile)) {
                                            LOG_INFO("PromptPanel: Copied stem to user file: " + finalFilePath);
                                            stemFilePath = finalFilePath;  // Use user-specified path
                                        } else {
                                            LOG_ERROR("PromptPanel: Failed to copy stem to: " + finalFilePath);
                                        }
                                    }
                                    
                                    // Get the track and update the clip
                                    juce::ValueTree trackVT = project.getTrack(selectedTrackIndex);
                                    if (trackVT.isValid()) {
                                        Track audioTrack(trackVT);
                                        // Find the clip we just added (should be the last one)
                                        auto clips = trackVT.getChildWithName("Clips");
                                        if (clips.getNumChildren() > 0) {
                                            auto clip = clips.getChild(clips.getNumChildren() - 1);
                                            
                                            // Get actual duration from the stem audio file
                                            double actualDuration = job->getRequest().duration;  // fallback
                                            juce::File stemAudioFile(stemFilePath);
                                            if (stemAudioFile.exists()) {
                                                std::unique_ptr<juce::AudioFormatReader> reader(AudioFormatManagerService::getInstance().createReaderFor(stemAudioFile));
                                                if (reader != nullptr) {
                                                    actualDuration = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
                                                    LOG_INFO("PromptPanel: Setting clip duration to: " + juce::String(actualDuration) + "s from stem file");
                                                }
                                            }
                                            
                                            clip.setProperty("source", stemFilePath, nullptr);
                                            clip.setProperty("name", clipName, nullptr);
                                            clip.setProperty("duration", actualDuration, nullptr);  // FIX: Set actual duration
                                            
                                            LOG_INFO("PromptPanel: Updated clip with stem file: " + stemFilePath + " duration=" + juce::String(actualDuration));
                                            
                                            // FIX: Refresh track list to show the clip in UI
                                            refreshTrackList();
                                            
                                            // Rebuild audio graph
                                            if (onClipAddedCallback) {
                                                onClipAddedCallback();
                                            }
                                        }
                                    }
                                } else {
                                    LOG_ERROR("PromptPanel: Stem not found in results: " + currentStemClass);
                                    statusLabel.setText("Stem extraction failed", juce::dontSendNotification);
                                }
                                
                                // Re-enable button
                                generateButton.setEnabled(true);
                            });
                        };
                        
                        stemJob.onError = [this](const juce::String& error) {
                            juce::MessageManager::callAsync([this, error]() {
                                LOG_ERROR("PromptPanel: Stem split error: " + error);
                                statusLabel.setText("Stem extraction failed: " + error, juce::dontSendNotification);
                                
                                // Re-enable button
                                generateButton.setEnabled(true);
                            });
                        };
                        
                        // Submit the stem split job (disable button while processing)
                        generateButton.setEnabled(false);
                        stemSplitter->submitJob(stemJob);
                        
                        // Return early - the callback will handle the rest
                        return;
                    }
                } else {
                    LOG_ERROR("PromptPanel: Generated file does not exist at: " + originalFilePath);
                    statusLabel.setText("Error: Generated file not found", juce::dontSendNotification);
                    statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
                    statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF8B0000));
                    
                    // Re-enable button
                    generateButton.setEnabled(true);
                    generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFFFF8C00));
                    generateButton.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
                    generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
                    progressLabel.setText("", juce::dontSendNotification);
                    return;
                }
            }
            
            // Get actual duration from the audio file, not from request
            // This is critical for stem-split clips where duration differs from original request
            double actualDuration = job->getRequest().duration;  // fallback to request duration
            juce::File audioFile(finalFilePath);
            if (audioFile.exists()) {
                // Try to read the audio file to get actual duration
                std::unique_ptr<juce::AudioFormatReader> reader(AudioFormatManagerService::getInstance().createReaderFor(audioFile));
                if (reader != nullptr) {
                    actualDuration = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
                    LOG_INFO("PromptPanel: Using actual audio duration: " + juce::String(actualDuration) + "s");
                }
            }
            
            clip.setProperty("name", clipName, nullptr);
            clip.setProperty("source", finalFilePath, nullptr);
            clip.setProperty("start", 0.0, nullptr);
            clip.setProperty("duration", actualDuration, nullptr);

            LOG_INFO("PromptPanel: Added clip to track " + juce::String(selectedTrackIndex) + " from: " + response.audioFilePath);
            
            // Refresh timeline to show the new clip and rebuild audio graph
            if (getParentComponent()) {
                getParentComponent()->repaint();
            }
            
            LOG_INFO("PromptPanel: About to call onClipAddedCallback");
            // Notify that clip was added (to rebuild audio graph)
            if (onClipAddedCallback) {
                LOG_INFO("PromptPanel: Calling onClipAddedCallback");
                onClipAddedCallback();
                LOG_INFO("PromptPanel: onClipAddedCallback returned");
            } else {
                LOG_INFO("PromptPanel: onClipAddedCallback is null!");
            }
        } else {
            statusLabel.setText("Generation failed: " + response.errorMessage, juce::dontSendNotification);
            statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
            statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF8B0000));
        }
    } else {
        statusLabel.setText("Generation failed: " + job->getStatusMessage(), juce::dontSendNotification);
        statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        statusLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF8B0000));
    }
}
