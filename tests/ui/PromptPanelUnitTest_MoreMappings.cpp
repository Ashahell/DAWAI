// Phase 2.2: Additional mapping tests for PromptPanel (headless JUCE UnitTests)
#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
#include "PromptPanelTestHelpers.h"

class PromptPanelUnitTest_MoreMappings : public juce::UnitTest {
public:
    PromptPanelUnitTest_MoreMappings() : juce::UnitTest("PromptPanelUnitTest_MoreMappings") {}
    void runTest() override {
        beginTest("UI mapping: drums + basic maps to drums stem and basic model");
        UIState s{ juce::String("drums test"), 9.0, 2, 2, juce::String("tD") };
        TestGenRequest r = mapUIStateToTestRequest(s);
        expectEquals(r.stemClass, juce::String("drums"));
        expectEquals(r.model, juce::String("acestep-v15"));

        beginTest("UI mapping: Bass + Turbo maps to bass stem and turbo model");
        UIState s2{ juce::String("bass test"), 6.0, 3, 1, juce::String("tB") };
        TestGenRequest r2 = mapUIStateToTestRequest(s2);
        expectEquals(r2.stemClass, juce::String("bass"));
        expectEquals(r2.model, juce::String("acestep-v15-turbo"));
    }
};

static PromptPanelUnitTest_MoreMappings unit_more_mappings;

int main (int argc, char* argv[]) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main (int argc, char* argv[]) { (void)argc; (void)argv; return 0; }
#endif
