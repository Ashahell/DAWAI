#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
class PromptPanelUnitTestAlt : public juce::UnitTest {
public:
    PromptPanelUnitTestAlt() : juce::UnitTest("PromptPanelUnitTestAlt") {}
    void runTest() override {
        beginTest("dummy alt test");
        expect(true);
    }
};
static PromptPanelUnitTestAlt g_PromptPanelUnitTestAlt;

int main(int argc, char** argv) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main(int argc, char** argv) { return 0; }
#endif
