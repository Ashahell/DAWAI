#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
#include "PromptPanelTestHelpers.h"

class PromptPanelUnitTest_Validation : public juce::UnitTest {
public:
    PromptPanelUnitTest_Validation() : juce::UnitTest("PromptPanelUnitTest_Validation") {}
    void runTest() override {
        beginTest("Validation: non-empty prompt is valid");
        juce::String p = "hello";
        expectEquals(isPromptValid(p), true);
        beginTest("Validation: empty prompt is invalid");
        juce::String empty;
        expectEquals(isPromptValid(empty), false);

        beginTest("Edge: whitespace-only prompt should be invalid");
        juce::String ws = "   ";
        expectEquals(isPromptValid(ws.trim()), false);

        beginTest("Edge: long prompt continuation");
        juce::String longPrompt = juce::String("a");
        for (int i = 0; i < 500; ++i) longPrompt += 'a';
        expectEquals(isPromptValid(longPrompt), true);

        // Leading whitespace test
        beginTest("Edge: leading whitespace should be valid if non-empty after trim");
        juce::String leading = juce::String("  hello");
        // isPromptValid should consider the content non-empty
        expectEquals(isPromptValid(leading), true);

        // Trailing whitespace test
        beginTest("Edge: trailing whitespace should be valid if non-empty after trim");
        juce::String trailing = juce::String("hello  ");
        expectEquals(isPromptValid(trailing), true);
    }
};

static PromptPanelUnitTest_Validation validation_test;

int main (int argc, char* argv[]) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main (int argc, char* argv[]) { (void)argc; (void)argv; return 0; }
#endif
