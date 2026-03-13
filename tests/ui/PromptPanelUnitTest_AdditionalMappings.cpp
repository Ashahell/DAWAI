#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
#include "PromptPanelTestHelpers.h"

class PromptPanelUnitTest_AdditionalMappings : public juce::UnitTest {
public:
    PromptPanelUnitTest_AdditionalMappings() : juce::UnitTest("PromptPanelUnitTest_AdditionalMappings") {}
    void runTest() override {
        beginTest("UI mapping: Full vs Other stem mapping to proper stemClass");
        // Full mapping
        UIState s_full{ juce::String("song"), 20.0, 1, 1, juce::String("tX") };
        TestGenRequest r_full = mapUIStateToTestRequest(s_full);
        expectEquals(r_full.stemClass, juce::String("full"));
        expectEquals(r_full.model, juce::String("acestep-v15-turbo"));

        // Other mapping
        UIState s_other{ juce::String("ambient"), 12.0, 5, 2, juce::String("tY") };
        TestGenRequest r_other = mapUIStateToTestRequest(s_other);
        expectEquals(r_other.stemClass, juce::String("other"));
        // Basic model when selected
        expectEquals(r_other.model, juce::String("acestep-v15"));
    }
};

static PromptPanelUnitTest_AdditionalMappings unitTest_PromptPanel_AddMappings;

int main (int argc, char* argv[]) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main (int argc, char* argv[]) { (void)argc; (void)argv; return 0; }
#endif
