#include <catch.hpp>
#include "../src/engine/Transport.h"
#include "../src/project/Track.h"
#include "../src/project/Clip.h"

TEST_CASE("Transport Basic Operations", "[transport]") {
    Transport transport;

    SECTION("Initial state") {
        REQUIRE(transport.isPlaying() == false);
        REQUIRE(transport.isRecording() == false);
        REQUIRE(transport.getPosition() == 0.0);
    }

    SECTION("Set playing") {
        transport.setPlaying(true);
        REQUIRE(transport.isPlaying() == true);
        
        transport.setPlaying(false);
        REQUIRE(transport.isPlaying() == false);
    }

    SECTION("Set position") {
        transport.setPosition(10.5);
        REQUIRE(transport.getPosition() == 10.5);
    }

    SECTION("Set tempo") {
        transport.setTempo(140.0);
        REQUIRE(transport.getTempo() == 140.0);
    }
}

TEST_CASE("Transport Tempo Conversion", "[transport]") {
    Transport transport;
    transport.setTempo(120.0);

    SECTION("Beats to seconds") {
        double seconds = transport.beatsToSeconds(4.0);
        REQUIRE(seconds == Approx(2.0).margin(0.001));
    }

    SECTION("Seconds to beats") {
        double beats = transport.secondsToBeats(2.0);
        REQUIRE(beats == Approx(4.0).margin(0.001));
    }
}

TEST_CASE("Transport Loop Points", "[transport]") {
    Transport transport;

    SECTION("Set loop enabled") {
        transport.setLoopEnabled(true);
        REQUIRE(transport.isLoopEnabled() == true);
        
        transport.setLoopEnabled(false);
        REQUIRE(transport.isLoopEnabled() == false);
    }

    SECTION("Set loop points") {
        transport.setLoopPoints(5.0, 10.0);
        REQUIRE(transport.getLoopStart() == Approx(5.0));
        REQUIRE(transport.getLoopEnd() == Approx(10.0));
    }
}

TEST_CASE("Transport Punch Points", "[transport]") {
    Transport transport;

    SECTION("Set punch enabled") {
        transport.setPunchEnabled(true);
        REQUIRE(transport.isPunchEnabled() == true);
        
        transport.setPunchEnabled(false);
        REQUIRE(transport.isPunchEnabled() == false);
    }

    SECTION("Set punch points") {
        transport.setPunchInPoint(2.0);
        transport.setPunchOutPoint(8.0);
        REQUIRE(transport.getPunchInPoint() == Approx(2.0));
        REQUIRE(transport.getPunchOutPoint() == Approx(8.0));
    }
}
