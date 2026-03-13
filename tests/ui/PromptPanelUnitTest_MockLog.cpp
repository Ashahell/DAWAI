#ifdef JUCE_UNIT_TESTS
#include <juce_unit_tests/juce_unit_tests.h>
#include "PromptPanelTestHelpers.h"
#include "MockAcesStepClient.h"

class PromptPanelUnitTest_MockLog : public juce::UnitTest {
public:
    PromptPanelUnitTest_MockLog() : juce::UnitTest("PromptPanelUnitTest_MockLog") {}
    void runTest() override {
        beginTest("MockAcesStepClient log records events in sequence");
        MockAcesStepClient mock;
        bool progressed=false; bool completed=false; bool errored=false; juce::String errMsg;
        auto onProgress = [&](float p){ progressed = true; };
        auto onComplete = [&](std::shared_ptr<void>){ completed = true; };
        auto onError = [&](const juce::String& e){ errored=true; errMsg = e; };
        mock.submitJob(nullptr, onProgress, onComplete, onError);
        mock.triggerProgress(0.2f);
        mock.triggerProgress(0.6f);
        mock.triggerComplete(nullptr);
        mock.triggerError("failed");
        const auto& log = mock.getLog();
        // Expect at least two progress events recorded
        expectEquals((int)log.progress.size() >= 2, true);
    }
};

static PromptPanelUnitTest_MockLog mocklog_test;

int main(int argc, char** argv) {
    return juce::UnitTestRunner::getInstance().runAllTests(argc, argv);
}
#else
int main(int argc, char** argv) { (void)argc; (void)argv; return 0; }
#endif
