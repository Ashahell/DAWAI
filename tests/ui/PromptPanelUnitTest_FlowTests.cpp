#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
#include "PromptPanelTestHelpers.h"
#include "MockAcesStepClient.h"

// Phase 2.2: Validate basic UI flow logic with a mock ACE-Step client (headless)
class PromptPanelUnitTest_FlowTests : public juce::UnitTest {
public:
    PromptPanelUnitTest_FlowTests() : juce::UnitTest("PromptPanelUnitTest_FlowTests") {}
    void runTest() override {
        beginTest("Flow: empty prompt -> invalid");
        UIState empty{ juce::String(""), 5.0, 1, 1, juce::String("") };
        TestGenRequest t1 = mapUIStateToTestRequest(empty);
        // Empty prompt should map to an empty prompt in the test surface
        expectEquals(t1.prompt, juce::String(""));
        expectEquals(isPromptValid(empty.prompt), false);

        beginTest("Flow: valid prompt -> mapping fields");
        UIState ok{ juce::String("hello"), 15.0, 1, 1, juce::String("track1") };
        TestGenRequest okReq = mapUIStateToTestRequest(ok);
        expectEquals(okReq.prompt, juce::String("hello"));
        expectEquals(okReq.duration, 15.0);
        expectEquals(okReq.stemClass, juce::String("full"));

        beginTest("Flow: progress and completion with MockAcesStepClient");
        MockAcesStepClient mock;
        bool progressed=false; float lastP=0.0f; bool completed=false; bool errored=false;
        auto onProgress = [&](float p){ progressed=true; lastP=p; };
        auto onComplete = [&](std::shared_ptr<void>){ completed=true; };
        auto onError = [&](const juce::String&){ errored=true; };
        mock.submitJob(nullptr, onProgress, onComplete, onError);
        mock.triggerProgress(0.42f);
        expectEquals(progressed, true);
        expectEquals(lastP, 0.42f);
        mock.triggerComplete(nullptr);
        expectEquals(completed, true);
        mock.triggerError("err");
        expectEquals(errored, true);
    }
};

static PromptPanelUnitTest_FlowTests flow_tests;

int main (int argc, char* argv[]) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main (int argc, char* argv[]) { (void)argc; (void)argv; return 0; }
#endif
