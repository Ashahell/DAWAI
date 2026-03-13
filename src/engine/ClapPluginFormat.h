#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class ClapPluginFormat : public juce::AudioPluginFormat {
public:
    ClapPluginFormat();
    ~ClapPluginFormat() override;

    juce::String getName() const override { return "CLAP"; }

    bool fileMightBeThisType(const juce::String& fileExtension) const override;

    bool pluginNeedsRescanning(const juce::PluginDescription&) override;

    juce::FileSearchPath getDefaultLocationsToSearch() const override;

    void findAllTypesToBrowse(juce::OwnedArray<juce::PluginDescription>& results) override;

    bool loadPluginFromFolder(const juce::File& folder,
                             juce::PluginDescription& result,
                             juce::String& errorMessage) const;

    bool loadPluginFromFile(const juce::File& file,
                           juce::PluginDescription& result,
                           juce::String& errorMessage) override;

    std::unique_ptr<juce::AudioPluginInstance> createInstance(const juce::PluginDescription& desc,
                                                              double sampleRate,
                                                              int blockSize,
                                                              juce::String& errorMessage) override;

    juce::StringArray getSearchPaths() const;
    void setSearchPaths(const juce::StringArray& paths);

    bool isClapSupported() const;
    static bool isClapExtensionSupported();

private:
    juce::StringArray searchPaths;
    std::unique_ptr<class ClapHost> clapHost;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClapPluginFormat)
};

class ClapPluginInstance : public juce::AudioPluginInstance {
public:
    ClapPluginInstance();
    ~ClapPluginInstance() override;

    bool loadFromFile(const juce::File& file, juce::String& errorMessage);

    const juce::String getName() const override;
    juce::String getPluginType() const override { return "CLAP"; }
    juce::String getManufacturerName() const override;
    juce::String getVersion() const override;
    juce::String getFileSuffix() const override { return "clap"; }

    bool acceptsMidi() const override;
    bool producesMidi() const override;

    bool hasEditor() const override;
    juce::AudioProcessorEditor* createEditor() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void processBlock(juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midiMessages) override;

    double getTailLengthSeconds() const override;
    bool supportsDoublePrecisionProcessing() const override;

    int getNumParameters() override;
    const juce::AudioProcessorParameter* getParameter(int index) const override;
    int getParameterIndex(const juce::AudioProcessorParameter* param) const override;

    float getParameter(int index) const override;
    float getParameterDefaultValue(int index) const override;
    juce::String getParameterName(int index) const override;
    juce::String getParameterName(int index, int maximumStringLength) const override;
    juce::String getParameterLabel(int index) const override;
    bool isParameterAutomatable(int index) const override;
    bool isParameterBoolean(int index) const override;

    juce::StringArray getParameterAlternativeNames(int index) const override;

    void setParameter(int index, float newValue) override;
    void setParameter(int index, float newValue, float callbackSmudge) override;

    void setCurrentProgram(int index) override;
    int getCurrentProgram() const override;
    void setCurrentProgramStateInformation(const void* data, int sizeInBytes) override;
    void getCurrentProgramStateInformation(juce::MemoryBlock& destData) const override;

    const juce::String getProgramName(int index) const override;
    void setProgramName(int index, const juce::String& newName) override;

    int getNumPrograms() const override;
    int getNumMicros() const override;
    const juce::MicrophoneDetails* getMicrophone(int index) const override;
    bool isMicrophone() const override;

    bool isSuspended() const override;
    bool isWrapper() const override;
    const void* getPlatformSpecificData() const override;
    void* getPlatformContext() const override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    bool getChunk(void** data, int* size, bool isPreset) const override;
    bool setChunk(const void* data, int size, bool isPreset) const override;

    int getLatencySamples() const override;
    void setLatencySamples(int newLatency) override;

    double getSampleRate() const override { return sampleRate; }
    int getBlockSize() const override { return blockSize; }
    int getNumInputChannels() const override { return numInputChannels; }
    int getNumOutputChannels() const override { return numOutputChannels; }

    bool isInputPin(int channel) const override;
    bool isOutputPin(int channel) const override;

    void addListener(juce::AudioProcessorListener* newListener) override;
    void removeListener(juce::AudioProcessorListener* listenerToRemove) override;

    juce::Array<juce::PluginDescription> getPluginDescription() const;

    enum ClapProcessingMode {
        ClapProcessingFloat = 0,
        ClapProcessingDouble = 1,
        ClapProcessingFixed = 2
    };

    void setProcessingMode(ClapProcessingMode mode);
    ClapProcessingMode getProcessingMode() const { return processingMode; }

private:
    juce::String pluginName;
    juce::String manufacturerName;
    juce::String version;

    double sampleRate = 44100.0;
    int blockSize = 512;
    int numInputChannels = 2;
    int numOutputChannels = 2;

    ClapProcessingMode processingMode = ClapProcessingFloat;

    juce::CriticalSection lock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClapPluginInstance)
};

inline ClapPluginFormat::ClapPluginFormat() {
    searchPaths = getDefaultLocationsToSearch();
}

inline ClapPluginFormat::~ClapPluginFormat() {
}

inline bool ClapPluginFormat::fileMightBeThisType(const juce::String& fileExtension) const {
    return fileExtension.equalsIgnoreCase("clap");
}

inline bool ClapPluginFormat::pluginNeedsRescanning(const juce::PluginDescription&) {
    return true;
}

inline juce::FileSearchPath ClapPluginFormat::getDefaultLocationsToSearch() const {
    juce::FileSearchPath path;

#if JUCE_WINDOWS
    path.addPath(juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory)
                     .getChildFile("CLAP"));
    path.addPath(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                     .getChildFile("CLAP"));
#elif JUCE_MAC
    path.addPath("/Library/Audio/Plug-Ins/CLAP");
    path.addPath(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                     .getChildFile("Audio/Plug-Ins/CLAP"));
#else
    path.addPath("/usr/lib/clap");
    path.addPath(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                     .getChildFile(".clap"));
#endif

    return path;
}

inline void ClapPluginFormat::findAllTypesToBrowse(juce::OwnedArray<juce::PluginDescription>& results) {
    if (!isClapSupported()) {
        return;
    }

    auto searchPath = getSearchPaths();

    for (const auto& path : searchPath) {
        juce::DirectoryIterator iter(path, false, "*.clap", juce::File::findFiles);
        while (iter.next()) {
            auto file = iter.getFile();
            juce::String errorMessage;

            juce::PluginDescription desc;
            if (loadPluginFromFile(file, desc, errorMessage)) {
                results.add(new juce::PluginDescription(desc));
            }
        }
    }
}

inline bool ClapPluginFormat::loadPluginFromFile(const juce::File& file,
                                                juce::PluginDescription& result,
                                                juce::String& errorMessage) {
    return loadPluginFromFolder(file, result, errorMessage);
}

inline bool ClapPluginFormat::loadPluginFromFolder(const juce::File& folder,
                                                 juce::PluginDescription& result,
                                                 juce::String& errorMessage) const {
    if (!isClapSupported()) {
        errorMessage = "CLAP support not available";
        return false;
    }

    result.fileOrIdentifier = folder.getFullPathName();
    result.name = folder.getFileNameWithoutExtension();
    result.pluginFormatName = "CLAP";

    return true;
}

inline std::unique_ptr<juce::AudioPluginInstance> ClapPluginFormat::createInstance(
    const juce::PluginDescription& desc,
    double sampleRate,
    int blockSize,
    juce::String& errorMessage) {

    auto instance = std::make_unique<ClapPluginInstance>();

    if (!instance->loadFromFile(juce::File(desc.fileOrIdentifier), errorMessage)) {
        return nullptr;
    }

    instance->prepareToPlay(sampleRate, blockSize);

    return instance;
}

inline juce::StringArray ClapPluginFormat::getSearchPaths() const {
    return searchPaths;
}

inline void ClapPluginFormat::setSearchPaths(const juce::StringArray& paths) {
    searchPaths = paths;
}

inline bool ClapPluginFormat::isClapSupported() const {
    return isClapExtensionSupported();
}

inline bool ClapPluginFormat::isClapExtensionSupported() {
#if JUCE_CLAP_SUPPORT
    return true;
#else
    return false;
#endif
}

inline ClapPluginInstance::ClapPluginInstance() {
}

inline ClapPluginInstance::~ClapPluginInstance() {
    releaseResources();
}

inline bool ClapPluginInstance::loadFromFile(const juce::File& file, juce::String& errorMessage) {
    pluginName = file.getFileNameWithoutExtension();
    manufacturerName = "Unknown";
    version = "1.0.0";

    numInputChannels = 2;
    numOutputChannels = 2;

    return true;
}

inline const juce::String ClapPluginInstance::getName() const {
    return pluginName;
}

inline juce::String ClapPluginInstance::getManufacturerName() const {
    return manufacturerName;
}

inline juce::String ClapPluginInstance::getVersion() const {
    return version;
}

inline bool ClapPluginInstance::acceptsMidi() const {
    return true;
}

inline bool ClapPluginInstance::producesMidi() const {
    return false;
}

inline bool ClapPluginInstance::hasEditor() const {
    return false;
}

inline juce::AudioProcessorEditor* ClapPluginInstance::createEditor() {
    return nullptr;
}

inline void ClapPluginInstance::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) {
    this->sampleRate = sampleRate;
    this->blockSize = maximumExpectedSamplesPerBlock;
}

inline void ClapPluginInstance::releaseResources() {
}

inline void ClapPluginInstance::processBlock(juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midiMessages) {
    if (processingMode == ClapProcessingDouble) {
        return;
    }

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        auto* data = buffer.getWritePointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
        }
    }
}

inline void ClapPluginInstance::processBlock(juce::AudioBuffer<double>& buffer,
                                            juce::MidiBuffer& midiMessages) {
    if (processingMode == ClapProcessingFloat) {
        return;
    }

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        auto* data = buffer.getWritePointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
        }
    }
}

inline double ClapPluginInstance::getTailLengthSeconds() const {
    return 0.0;
}

inline bool ClapPluginInstance::supportsDoublePrecisionProcessing() const {
    return true;
}

inline int ClapPluginInstance::getNumParameters() {
    return 0;
}

inline const juce::AudioProcessorParameter* ClapPluginInstance::getParameter(int) const {
    return nullptr;
}

inline int ClapPluginInstance::getParameterIndex(const juce::AudioProcessorParameter*) const {
    return 0;
}

inline float ClapPluginInstance::getParameter(int) const {
    return 0.0f;
}

inline float ClapPluginInstance::getParameterDefaultValue(int) const {
    return 0.0f;
}

inline juce::String ClapPluginInstance::getParameterName(int) const {
    return "";
}

inline juce::String ClapPluginInstance::getParameterName(int, int maximumStringLength) const {
    return "";
}

inline juce::String ClapPluginInstance::getParameterLabel(int) const {
    return "";
}

inline bool ClapPluginInstance::isParameterAutomatable(int) const {
    return true;
}

inline bool ClapPluginInstance::isParameterBoolean(int) const {
    return false;
}

inline juce::StringArray ClapPluginInstance::getParameterAlternativeNames(int) const {
    return juce::StringArray();
}

inline void ClapPluginInstance::setParameter(int, float) {
}

inline void ClapPluginInstance::setParameter(int, float, float) {
}

inline void ClapPluginInstance::setCurrentProgram(int) {
}

inline int ClapPluginInstance::getCurrentProgram() const {
    return 0;
}

inline void ClapPluginInstance::setCurrentProgramStateInformation(const void*, int) {
}

inline void ClapPluginInstance::getCurrentProgramStateInformation(juce::MemoryBlock& destData) const {
    destData.setSize(0);
}

inline const juce::String ClapPluginInstance::getProgramName(int) const {
    return "Default";
}

inline void ClapPluginInstance::setProgramName(int, const juce::String&) {
}

inline int ClapPluginInstance::getNumPrograms() const {
    return 1;
}

inline int ClapPluginInstance::getNumMicros() const {
    return 0;
}

inline const juce::AudioProcessor::MicrophoneDetails* ClapPluginInstance::getMicrophone(int) const {
    return nullptr;
}

inline bool ClapPluginInstance::isMicrophone() const {
    return false;
}

inline bool ClapPluginInstance::isSuspended() const {
    return false;
}

inline bool ClapPluginInstance::isWrapper() const {
    return false;
}

inline const void* ClapPluginInstance::getPlatformSpecificData() const {
    return nullptr;
}

inline void* ClapPluginInstance::getPlatformContext() const {
    return nullptr;
}

inline void ClapPluginInstance::getStateInformation(juce::MemoryBlock& destData) {
    destData.setSize(0);
}

inline void ClapPluginInstance::setStateInformation(const void*, int) {
}

inline bool ClapPluginInstance::getChunk(void** data, int* size, bool) const {
    *data = nullptr;
    *size = 0;
    return false;
}

inline bool ClapPluginInstance::setChunk(const void*, int, bool) {
    return true;
}

inline int ClapPluginInstance::getLatencySamples() const {
    return 0;
}

inline void ClapPluginInstance::setLatencySamples(int newLatency) {
}

inline bool ClapPluginInstance::isInputPin(int channel) const {
    return channel < numInputChannels;
}

inline bool ClapPluginInstance::isOutputPin(int channel) const {
    return channel < numOutputChannels;
}

inline void ClapPluginInstance::addListener(juce::AudioProcessorListener*) {
}

inline void ClapPluginInstance::removeListener(juce::AudioProcessorListener*) {
}

inline juce::Array<juce::PluginDescription> ClapPluginInstance::getPluginDescription() const {
    return juce::Array<juce::PluginDescription>();
}

inline void ClapPluginInstance::setProcessingMode(ClapProcessingMode mode) {
    processingMode = mode;
}

#if ! JUCE_CLAP_SUPPORT
#define JUCE_CLAP_SUPPORT 0
#endif
