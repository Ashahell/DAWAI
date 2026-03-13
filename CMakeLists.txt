cmake_minimum_required(VERSION 3.25)
project(DAWAI VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# JUCE Configuration
# Enable native file dialogs and modal loops
add_compile_definitions(JUCE_MODAL_LOOPS_PERMITTED=1)

# JUCE Framework
# Use local clone at E:\projects\daw\JUCE
set(JUCE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE")

if(NOT EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_SOURCE_DIR}. If you're using JUCE as a submodule, ensure it is initialized (git submodule update --init --recursive).")
endif()

# Add JUCE as a submodule (out-of-tree if needed)
add_subdirectory(${JUCE_SOURCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)

# Main executable
add_executable(DAWAI WIN32
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
)

target_link_libraries(DAWAI PRIVATE
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_audio_basics
    juce::juce_core
    juce::juce_data_structures
    juce::juce_dsp
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
)

# Copy resources
target_sources(DAWAI PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/MainWindow.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/LockFreeRingBuffer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/AudioThreadState.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/Transport.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/AudioEngine.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/AudioClipPlayer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/ProjectAudioGraph.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/GraphSwapper.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/PluginManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/Engine.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/AudioManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/StemSplitter.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/StemSplitter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/VocalToMIDI.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/VocalToMIDI.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/project/Track.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/project/Clip.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/project/Region.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/project/TempoMap.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/project/Project.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/project/UndoableActions.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/GenerationJob.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/ACEStepClient.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/PromptManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/AudioStorage.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/AI.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/TimelineView.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/ClipComponent.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/Playhead.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/SelectionManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/SessionView.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/MixerConsole.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/PromptPanel.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/DAWLayout.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/UI.h
)

# Tests
enable_testing()
add_subdirectory(tests)
