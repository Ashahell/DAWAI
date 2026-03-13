/*
  test_main.cpp
  Simple test runner for DAW AI - no external test framework needed
*/

#include "test_harness.h"

#include <iostream>
#include <cassert>
#include <string>
#include <vector>

int failed_tests = 0;

// Test function declarations
void run_ai_tests();
void run_ui_tests();
void run_constants_tests();
void run_track_tests();
void run_audio_engine_tests();

int main(int argc, char* argv[])
{
    std::cout << "=== DAW AI Test Suite ===" << std::endl;
    
    // Run constants tests
    run_constants_tests();
    
    // Run track tests
    run_track_tests();
    
    // Run audio engine tests
    run_audio_engine_tests();
    
    // Run AI tests
    run_ai_tests();
    
    // Run UI tests
    run_ui_tests();
    
    std::cout << "\n=== Results ===" << std::endl;
    if (failed_tests > 0) {
        std::cout << "FAILED: " << failed_tests << " test(s)" << std::endl;
        return 1;
    } else {
        std::cout << "All tests passed!" << std::endl;
        return 0;
    }
}
