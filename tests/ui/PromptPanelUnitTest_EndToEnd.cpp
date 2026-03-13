// End-to-end headless test for PromptPanel logic using a Mock ACE-Step client
#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
#include "PromptPanelTestHelpers.h"
#include "MockAcesStepClient.h"
#include <memory>

class PromptPanelUnitTest_EndToEnd : public juce::UnitTest {
public:
    PromptPanelUnitTest_EndToEnd() : juce::UnitTest("PromptPanelUnitTest_EndToEnd") {}
    void runTest() override {
        beginTest("End-to-end: prompt -> job -> progress -> complete (headless)");
        UIState s{ juce::String("end to end"), 4.0, 1, 1, juce::String("trkA") };
        TestGenRequest r = mapUIStateToTestRequest(s);
        expectEquals(r.prompt, juce::String("end to end"));

        MockAcesStepClient mock;
        bool progressed = false;
        float lastProgress = 0.0f;
        bool completed = false;
        auto onProgress = [&](float p){ progressed = true; lastProgress = p; };
        auto onComplete = [&](std::shared_ptr<void>){ completed = true; };
        bool errored_seen = false;
        auto onError = [&](const juce::String&){ errored_seen = true; };
        mock.submitJob(nullptr, onProgress, onComplete, onError);

        // simulate progress then completion
        mock.triggerProgress(0.25f);
        expectEquals(progressed, true);
        expectEquals(lastProgress, 0.25f);
        mock.triggerComplete(nullptr);
        expectEquals(completed, true);
        mock.triggerError("net error");
        // Validate error handler path was exercised
        expectEquals( errored_seen, true );

        // Additional end-to-end sub-flow: another mock ACE-Step path with its own progress
        {
            MockAcesStepClient mock3;
            bool progressed3=false; float lastProgress3=0.0f; bool completed3=false; bool errored3=false;
            auto onProgress3 = [&](float p){ progressed3 = true; lastProgress3 = p; };
            auto onComplete3 = [&](std::shared_ptr<void>){ completed3 = true; };
            auto onError3 = [&](const juce::String&){ errored3 = true; };
            mock3.submitJob(nullptr, onProgress3, onComplete3, onError3);
            mock3.triggerProgress(0.15f);
            mock3.triggerComplete(nullptr);
            mock3.triggerError("net3");
            expectEquals(progressed3, true);
            expectEquals(lastProgress3, 0.15f);
            expectEquals(completed3, true);
            expectEquals(errored3, true);
        }

        // Additional end-to-end sub-flow: another mock ACE-Step path with its own progress
        {
            MockAcesStepClient mock2;
            bool progressed2 = false; float lastProgress2 = 0.0f; bool completed2 = false; bool errored_seen2 = false;
            auto onProgress2 = [&](float p){ progressed2 = true; lastProgress2 = p; };
            auto onComplete2 = [&](std::shared_ptr<void>){ completed2 = true; };
            auto onError2 = [&](const juce::String&){ errored_seen2 = true; };
            mock2.submitJob(nullptr, onProgress2, onComplete2, onError2);
            mock2.triggerProgress(0.6f);
            expectEquals(progressed2, true);
            expectEquals(lastProgress2, 0.6f);
            mock2.triggerComplete(nullptr);
            expectEquals(completed2, true);
            mock2.triggerError("net2");
            expectEquals(errored_seen2, true);
        }
    }
};

static PromptPanelUnitTest_EndToEnd etest_endtoend;

// Optional: expose a main if needed (JUCE harness will drive all tests)
#else
int main(int argc, char** argv) { (void)argc; (void)argv; return 0; }
#endif
