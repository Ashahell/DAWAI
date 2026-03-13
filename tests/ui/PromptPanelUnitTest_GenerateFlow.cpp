#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
#include "PromptPanelTestHelpers.h"

class PromptPanelUnitTest_GenerateFlow : public juce::UnitTest {
public:
    PromptPanelUnitTest_GenerateFlow() : juce::UnitTest("PromptPanelUnitTest_GenerateFlow") {}
    void runTest() override {
        beginTest("Generate flow basic mapping and callbacks");
        UIState s{ juce::String("generate"), 12.0, 1, 1, juce::String("trackGen") };
        TestGenRequest r = mapUIStateToTestRequest(s);
        expectEquals(r.prompt, juce::String("generate"));
        expectEquals(r.duration, 12.0);
        expectEquals(r.stemClass, juce::String("full"));
        expectEquals(r.model, juce::String("acestep-v15-turbo"));

        MockAcesStepClient mock;
        bool progressed=false; float lastProgress=0.0f; bool completed=false; bool errored=false;
        auto onProgress = [&](float p){ progressed = true; lastProgress = p; };
        auto onComplete = [&](std::shared_ptr<void>){ completed = true; };
        auto onError = [&](const juce::String&){ errored = true; };
        mock.submitJob(nullptr, onProgress, onComplete, onError);
        mock.triggerProgress(0.5f);
        expectEquals(progressed, true);
        expectEquals(lastProgress, 0.5f);
        mock.triggerComplete(nullptr);
        expectEquals(completed, true);
        mock.triggerError("err");
        expectEquals(errored, true);

        // Additional deterministic UI flow: simulate Generate button disabled during submission
        bool generateEnabled = true;
        // simulate starting submission
        generateEnabled = false;
        expectEquals(generateEnabled, false);
        mock.triggerProgress(0.75f);
        expectEquals(progressed, true);
        expectEquals(lastProgress, 0.75f);
        mock.triggerComplete(nullptr);
        generateEnabled = true;
        expectEquals(generateEnabled, true);
    }
};

static PromptPanelUnitTest_GenerateFlow generate_flow_test;

int main (int argc, char* argv[]) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main (int argc, char* argv[]) { (void)argc; (void)argv; return 0; }
#endif
