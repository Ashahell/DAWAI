#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>

int main (int argc, char** argv) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main (int argc, char** argv) { (void)argc; (void)argv; return 0; }
#endif
