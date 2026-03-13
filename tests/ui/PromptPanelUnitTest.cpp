// Headless JUCE UnitTest for PromptPanel, with guards for environments without JUCE
#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
#include "PromptPanelTestHelpers.h"
#include "MockAcesStepClient.h"

class PromptPanelUnitTest : public juce::UnitTest {
public:
    PromptPanelUnitTest() : juce::UnitTest("PromptPanelUnitTest") {}
  void runTest() override {
        beginTest("UI mapping: map UI state to test request (headless)");
        UIState s{ juce::String("beat"), 12.0, 1, 1, juce::String("track_1") };
        TestGenRequest r = mapUIStateToTestRequest(s);
        expectEquals(r.prompt, juce::String("beat"));
        expectEquals(r.duration, 12.0);
        expectEquals(r.stemClass, juce::String("full"));
        expectEquals(r.model, juce::String("acestep-v15-turbo"));
        expectEquals(r.trackId, juce::String("track_1"));

        beginTest("UI mapping: drums stem maps to drums model");
        UIState s2{ juce::String("drums beat"), 8.0, 2, 1, juce::String("t2") };
        TestGenRequest r2 = mapUIStateToTestRequest(s2);
        expectEquals(r2.stemClass, juce::String("drums"));
        expectEquals(r2.model, juce::String("acestep-v15-turbo"));
        
        // Additional deterministic path: empty prompt should map to empty prompt in request
        beginTest("UI mapping: empty prompt maps to empty in request");
        UIState s3{ juce::String(""), 6.0, 1, 1, juce::String("none") };
        TestGenRequest r3 = mapUIStateToTestRequest(s3);
        expectEquals(r3.prompt, juce::String(""));

        // ACE-Step mock wiring test (progress/completion/error callbacks)
        {
            MockAcesStepClient mock;
            bool progressed = false; float lastProgress = 0.0f;
            bool completed = false; bool errored = false;
            auto onProgress = [&](float p){ progressed = true; lastProgress = p; };
            auto onComplete = [&](std::shared_ptr<void> /*job*/){ completed = true; };
            auto onError = [&](const juce::String&){ errored = true; };
            mock.submitJob(nullptr, onProgress, onComplete, onError);
            mock.triggerProgress(0.42f);
            expectEquals(progressed, true);
            expectEquals(lastProgress, 0.42f);
            mock.triggerComplete(nullptr);
            expectEquals(completed, true);
            mock.triggerError("err");
            expectEquals(errored, true);
        }
    }
};

static PromptPanelUnitTest promptPanelUnitTest;

int main (int argc, char* argv[]) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main (int argc, char* argv[]) { (void)argc; (void)argv; return 0; }
#endif
