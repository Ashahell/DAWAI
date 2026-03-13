/*
  Test harness header for simple tests
  Provides TEST_ASSERT macro
*/

#ifndef TEST_HARNESS_H
#define TEST_HARNESS_H

#include <iostream>

// Global test counter (defined in test_main.cpp)
extern int failed_tests;

#define TEST_ASSERT(condition, message) \
    do { \
        if (!(condition)) { \
            std::cerr << "FAIL: " << message << " at " << __FILE__ << ":" << __LINE__ << std::endl; \
            failed_tests++; \
        } else { \
            std::cout << "PASS: " << message << std::endl; \
        } \
    } while(0)

#endif // TEST_HARNESS_H
