#include <iostream>
#include "PromptPanelTestHelpers.h"

bool test_mapUIStateToTestRequest_basic(){
    UIState s{ "beat", 12.0, StemChoice::Full, ModelChoice::Turbo, "track_1" };
    TestGenRequest r = mapUIStateToTestRequest(s);
    bool ok = true;
    ok = ok && (r.prompt == "beat");
    ok = ok && (r.duration == 12.0);
    ok = ok && (r.stemClass == "full");
    ok = ok && (r.model == "acestep-v15-turbo");
    ok = ok && (r.trackId == "track_1");
    return ok;
}

int main(){
    bool ok = test_mapUIStateToTestRequest_basic();
    std::cout << (ok ? "PROMPT_PANEL_LOGIC_TEST_PASS" : "PROMPT_PANEL_LOGIC_TEST_FAIL") << std::endl;
    return ok ? 0 : 1;
}
