#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class Project;

class ClipBrowser : public juce::Component,
                  private juce::Button::Listener,
                  private juce::ListBoxModel {
public:
    explicit ClipBrowser(class Project& project);
    ~ClipBrowser() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setRootDirectory(const juce::File& directory);
    juce::File getRootDirectory() const { return rootDirectory; }

    void refresh();
    
    void addListener(class ClipBrowserListener* listener);
    void removeListener(class ClipBrowserListener* listener);

    std::function<void(const juce::File&)> onClipSelected;

private:
    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int rowNumber, const juce::MouseEvent& e) override;

    void buttonClicked(juce::Button* button) override;

    juce::File rootDirectory;
    juce::Array<juce::File> audioFiles;

    juce::Label titleLabel;
    juce::ListBox fileList;
    juce::TextButton refreshButton;
    juce::TextButton openFolderButton;
    juce::TextButton importButton;
    juce::Label pathLabel;

    juce::Array<class ClipBrowserListener*> listeners;

    static juce::StringArray supportedExtensions;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClipBrowser)
};

class ClipBrowserListener {
public:
    virtual ~ClipBrowserListener() = default;
    virtual void clipBrowserFileSelected(const juce::File& file) = 0;
    virtual void clipBrowserFileImported(const juce::File& file) = 0;
};

juce::StringArray ClipBrowser::supportedExtensions = {"wav", "aiff", "aif", "flac", "mp3", "ogg", "m4a", "wma", "caf"};

inline ClipBrowser::ClipBrowser(Project&) {
    titleLabel.setText("Audio Files", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    fileList.setModel(this);
    addAndMakeVisible(fileList);

    refreshButton.setButtonText("Refresh");
    refreshButton.addListener(this);
    addAndMakeVisible(refreshButton);

    openFolderButton.setButtonText("Open Folder");
    openFolderButton.addListener(this);
    addAndMakeVisible(openFolderButton);

    importButton.setButtonText("Import");
    importButton.addListener(this);
    addAndMakeVisible(importButton);

    pathLabel.setText("No folder selected", juce::dontSendNotification);
    pathLabel.setFont(juce::Font(10.0f));
    addAndMakeVisible(pathLabel);

    setOpaque(true);

    supportedExtensions = {"wav", "aiff", "aif", "flac", "mp3", "ogg", "m4a", "wma", "caf"};
}

inline ClipBrowser::~ClipBrowser() {
}

inline void ClipBrowser::setRootDirectory(const juce::File& directory) {
    rootDirectory = directory;
    pathLabel.setText(directory.getFullPathName(), juce::dontSendNotification);
    refresh();
}

inline void ClipBrowser::refresh() {
    audioFiles.clear();

    if (!rootDirectory.exists()) {
        fileList.updateContent();
        return;
    }

    auto files = rootDirectory.findChildFiles(juce::File::findFiles, false);
    for (const auto& file : files) {
        juce::String ext = file.getFileExtension().toLowerCase().replace(".", "");
        if (supportedExtensions.contains(ext)) {
            audioFiles.add(file);
        }
    }

    fileList.updateContent();
}

inline void ClipBrowser::addListener(ClipBrowserListener* listener) {
    listeners.add(listener);
}

inline void ClipBrowser::removeListener(ClipBrowserListener* listener) {
    listeners.removeAllInstancesOf(listener);
}

inline void ClipBrowser::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::darkgrey);
}

inline void ClipBrowser::resized() {
    auto area = getLocalBounds();
    area.reduce(10, 10);

    titleLabel.setBounds(area.removeFromTop(25));

    pathLabel.setBounds(area.removeFromTop(20));
    area.removeFromTop(5);

    fileList.setBounds(area.removeFromTop(area.getHeight() - 50));

    auto buttonRow = area.removeFromBottom(30);
    refreshButton.setBounds(buttonRow.removeFromLeft(80));
    openFolderButton.setBounds(buttonRow.removeFromLeft(100));
    importButton.setBounds(buttonRow.removeFromRight(80));
}

inline int ClipBrowser::getNumRows() {
    return audioFiles.size();
}

inline void ClipBrowser::paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) {
    if (rowIsSelected) {
        g.fillAll(juce::Colours::darkblue);
    } else {
        g.fillAll(rowNumber % 2 == 0 ? juce::Colours::darkgrey : juce::Colours::grey);
    }

    g.setColour(juce::Colours::white);
    g.setFont(14.0f);

    if (rowNumber >= 0 && rowNumber < audioFiles.size()) {
        juce::File file = audioFiles[rowNumber];
        g.drawText(file.getFileName(), 10, 0, width - 20, height, juce::Justification::centredLeft);

        g.setColour(juce::Colours::lightgrey);
        g.setFont(10.0f);
        juce::String info = file.getFileExtension() + " - " + 
            juce::String(file.getSize() / 1024) + " KB";
        g.drawText(info, 10, height / 2, width - 20, height / 2, juce::Justification::centredLeft);
    }
}

inline void ClipBrowser::listBoxItemDoubleClicked(int rowNumber, const juce::MouseEvent& e) {
    if (rowNumber >= 0 && rowNumber < audioFiles.size()) {
        juce::File file = audioFiles[rowNumber];
        for (auto* listener : listeners) {
            listener->clipBrowserFileSelected(file);
        }
    }
}

inline void ClipBrowser::buttonClicked(juce::Button* button) {
    if (button == &refreshButton) {
        refresh();
    } else if (button == &openFolderButton) {
        juce::FileChooser chooser("Select Audio Folder", rootDirectory, "*");
        if (chooser.browseForDirectory()) {
            setRootDirectory(chooser.getResult());
        }
    } else if (button == &importButton) {
        int selectedRow = fileList.getSelectedRow();
        if (selectedRow >= 0 && selectedRow < audioFiles.size()) {
            juce::File file = audioFiles[selectedRow];
            for (auto* listener : listeners) {
                listener->clipBrowserFileImported(file);
            }
        }
    }
}
