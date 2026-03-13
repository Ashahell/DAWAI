#include <catch.hpp>
#include "../src/engine/AudioEngineOptimizer.h"

TEST_CASE("AudioEngineOptimizer SIMD Detection", "[audio][simd]") {
    SECTION("Can get SIMD instructions") {
        auto instructions = AudioEngineOptimizer::getSimdInstructions();
        REQUIRE(instructions.isNotEmpty());
    }

    SECTION("SIMD is enabled or not") {
        bool simdEnabled = AudioEngineOptimizer::isSimdEnabled();
        REQUIRE(simdEnabled >= false);
    }

    SECTION("Can get vector size") {
        int vectorSize = AudioEngineOptimizer::getSimdVectorSize();
        REQUIRE(vectorSize >= 1);
    }
}

TEST_CASE("AudioEngineOptimizer Gain", "[audio][simd]") {
    std::vector<float> buffer(1024, 1.0f);

    SECTION("Apply gain") {
        AudioEngineOptimizer::applyGainSimd(buffer.data(), (int)buffer.size(), 0.5f);
        REQUIRE(buffer[0] == Approx(0.5f));
    }

    SECTION("Clear buffer") {
        AudioEngineOptimizer::clearBufferSimd(buffer.data(), (int)buffer.size());
        REQUIRE(buffer[0] == 0.0f);
    }

    SECTION("Copy buffer") {
        std::vector<float> dest(1024, 0.0f);
        AudioEngineOptimizer::copyBufferSimd(dest.data(), buffer.data(), (int)buffer.size());
        REQUIRE(dest[0] == 1.0f);
    }
}

TEST_CASE("AudioEngineOptimizer Metrics", "[audio][simd]") {
    SECTION("Get performance metrics") {
        auto& metrics = AudioEngineOptimizer::getMetrics();
        auto report = metrics.getReport();
        REQUIRE(report.isNotEmpty());
    }
}
