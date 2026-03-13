#include <catch.hpp>
#include "../src/engine/LatencyCompensator.h"

TEST_CASE("LatencyCompensator Basic Operations", "[latency]") {
    LatencyCompensator compensator;

    SECTION("Can create instance") {
        REQUIRE(true);
    }
}

TEST_CASE("LatencyCompensator PDC Calculation", "[latency]") {
    LatencyCompensator compensator;

    SECTION("Empty graph returns empty map") {
        juce::AudioProcessorGraph graph;
        auto result = compensator.computePDC(graph);
        REQUIRE(result.empty());
    }
}
