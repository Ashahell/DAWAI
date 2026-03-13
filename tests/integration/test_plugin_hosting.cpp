#include <catch.hpp>
#include "../src/engine/PluginManager.h"
#include "../src/project/Project.h"

TEST_CASE("Plugin Hosting Basic", "[plugin]") {
    PluginManager manager;

    SECTION("Can create manager") {
        REQUIRE(true);
    }

    SECTION("VST3 supported") {
        REQUIRE(manager.isVST3Supported() == true);
    }
}

TEST_CASE("Project Lifecycle", "[project]") {
    Project project;

    SECTION("Empty project has tracks") {
        auto tracks = project.getTracks();
        REQUIRE(tracks.getNumChildren() == 0);
    }

    SECTION("Can add track") {
        auto tracks = project.getTracks();
        juce::ValueTree track("Track");
        track.setProperty("id", juce::Uuid().toString(), nullptr);
        track.setProperty("name", "Test Track", nullptr);
        tracks.addChild(track, -1, nullptr);
        
        REQUIRE(tracks.getNumChildren() == 1);
    }

    SECTION("Can save and load") {
        auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                           .getChildFile("test_project.daw");
        
        bool saved = project.save(tempFile);
        REQUIRE(saved == true);
        
        Project loadedProject;
        bool loaded = loadedProject.load(tempFile);
        REQUIRE(loaded == true);
        
        tempFile.deleteFile();
    }
}

TEST_CASE("Project Undo/Redo", "[project]") {
    Project project;
    auto& undoManager = project.getUndoManager();

    SECTION("Can undo empty") {
        bool canUndo = undoManager.canUndo();
        REQUIRE(canUndo == false);
    }

    SECTION("Can redo empty") {
        bool canRedo = undoManager.canRedo();
        REQUIRE(canRedo == false);
    }
}
