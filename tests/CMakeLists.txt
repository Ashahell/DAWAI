# Tests CMakeLists.txt
# Simple test framework that doesn't require Catch2

# Include directories for source files
set(TEST_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../src
)

# Test executable - Core tests that compile without complex JUCE dependencies
add_executable(tests 
    test_main.cpp
    # Engine tests
    engine/test_constants.cpp
    engine/test_audio_engine.cpp
    # Project tests
    project/test_track.cpp
    # AI tests
    ai/test_generation_job.cpp
    ai/test_acestep_client.cpp
    # UI trigger tests
    ui/test_prompt_panel_triggers.cpp
    ui/test_notification_manager.cpp
)

target_include_directories(tests PRIVATE ${TEST_INCLUDE_DIRS})

target_link_libraries(tests
    PRIVATE
        juce::juce_core
        juce::juce_events
        juce::juce_data_structures
        juce::juce_gui_basics
        juce::juce_audio_processors
        juce::juce_audio_devices
)

# Link additional Windows libraries needed
if(WIN32)
    target_link_libraries(tests PRIVATE
        legacy_stdio_definitions.lib
    )
endif()

include(CTest)

# Lightweight UI logic tests (headless) using a tiny harness
add_executable(PromptPanelUITestLogic
  ui/PromptPanelLogicTests.cpp
  ui/PromptPanelTestHelpers.h
)
target_include_directories(PromptPanelUITestLogic PRIVATE ${TEST_INCLUDE_DIRS})

# JUCE-based PromptPanel unit tests (full JUCE UnitTest harness)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/ui/PromptPanelUnitTest.cpp)
  add_executable(PromptPanelUnitTestRunner
  ui/PromptPanelUnitTest.cpp
  ui/PromptPanelUnitTest_EndToEnd.cpp
  ui/PromptPanelUnitTest_GenerateFlow.cpp
  ui/PromptPanelUnitTest_MockLog.cpp
  ui/PromptPanelUnitTest_AdditionalMappings.cpp
  ui/PromptPanelUnitTest_Validation.cpp
  ui/PromptPanelUnitTest_FlowTests.cpp
    ui/PromptPanelUnitTestRunnerMain.cpp
    ui/PromptPanelTestHelpers.h
    ui/MockAcesStepClient.h
  )
  target_include_directories(PromptPanelUnitTestRunner PRIVATE ${TEST_INCLUDE_DIRS})
  # Link JUCE UnitTest module if available
  find_package(JUCE CONFIG QUIET)
  if(JUCE_FOUND)
    target_link_libraries(PromptPanelUnitTestRunner PRIVATE juce_unit_tests)
  endif()
endif()
