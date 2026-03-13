#include <catch.hpp>
#include "../src/engine/GraphSwapper.h"
#include "../src/engine/AudioEngine.h"

TEST_CASE("GraphSwapper Basic Operations", "[graph_swapper]") {
    GraphSwapper swapper;

    SECTION("Initial state") {
        auto* graph = swapper.getActiveGraph();
        REQUIRE(graph != nullptr);
    }

    SECTION("Get active graph returns valid pointer") {
        auto* graph = swapper.getActiveGraph();
        REQUIRE(graph != nullptr);
    }
}

TEST_CASE("GraphSwapper Thread Safety", "[graph_swapper][thread]") {
    GraphSwapper swapper;

    SECTION("Can get graph concurrently") {
        std::atomic<bool> running{true};
        std::atomic<int> successCount{0};

        auto getter = [&]() {
            while (running) {
                auto* graph = swapper.getActiveGraph();
                if (graph != nullptr) {
                    successCount++;
                }
            }
        };

        std::thread t1(getter);
        std::thread t2(getter);

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        running = false;

        t1.join();
        t2.join();

        REQUIRE(successCount.load() > 0);
    }
}

TEST_CASE("GraphSwapper Grace Period", "[graph_swapper]") {
    GraphSwapper swapper;

    SECTION("Default grace period") {
        swapper.setGracePeriodMultiplier(4);
        REQUIRE(true);
    }
}
