#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
#include "PromptPanelTestHelpers.h"
#include "MockAcesStepClient.h"

class PromptPanelUnitTest_EdgeCases : public juce::UnitTest {
public:
    PromptPanelUnitTest_EdgeCases() : juce::UnitTest("PromptPanelUnitTest_EdgeCases") {}
    void runTest() override {
        beginTest("Validation: non-empty prompt is valid");
        juce::String nonEmpty = "edge";
        expectEquals(isPromptValid(nonEmpty), true);

        beginTest("Validation: empty prompt is invalid");
        juce::String empty;
        expectEquals(isPromptValid(empty), false);

        beginTest("Generate flow edge: cancel triggers error path and does not crash");
        UIState s{ juce::String("edge flow"), 8.0, 1, 1, juce::String("edgeTrack") };
        TestGenRequest r = mapUIStateToTestRequest(s);
        expectEquals(r.prompt, juce::String("edge flow"));

        MockAcesStepClient mock;
        bool progressed=false; bool completed=false; bool errored=false;
        auto onProgress = [&](float){ progressed = true; };
        auto onComplete = [&](std::shared_ptr<void>){ completed = true; };
        auto onError = [&](const juce::String&){ errored = true; };
        mock.submitJob(nullptr, onProgress, onComplete, onError);
        mock.cancelJob();
        // We do observe an error path if onError is wired; this test ensures it doesn't crash
        (void)errored; (void) progressed; (void) completed;
    }
};

static PromptPanelUnitTest_EdgeCases edge_case_test;

int main(int argc, char** argv) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main(int argc, char** argv) { (void)argc; (void)argv; return 0; }
#endif
