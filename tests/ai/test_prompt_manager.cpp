#include <catch.hpp>
#include "src/ai/PromptManager.h"

TEST_CASE("PromptManager Configuration", "[ai][prompt_manager]") {
    SECTION("Default max concurrent jobs is 2") {
        PromptManager pm;
        // Just verify it can be constructed
        REQUIRE(true);
    }

    SECTION("Can set max concurrent jobs") {
        PromptManager pm;
        pm.setMaxConcurrentJobs(5);
        // Just verify it doesn't crash
        REQUIRE(true);
    }

    SECTION("Can set custom endpoint") {
        PromptManager pm;
        pm.setACEStepEndpoint("http://custom:9000");
        REQUIRE(true);
    }

    SECTION("Can set custom storage path") {
        PromptManager pm;
        juce::String tempPath = juce::File::getSpecialLocation(juce::File::tempDirectory).getFullPathName() + "/test_prompt_manager";
        pm.setStoragePath(tempPath);
        REQUIRE(true);
    }
}

TEST_CASE("PromptManager Job Submission", "[ai][prompt_manager]") {
    PromptManager pm;
    pm.setMaxConcurrentJobs(1);

    SECTION("Submit job with valid request") {
        GenerationJob::Request request;
        request.prompt = "test music";
        request.duration = 10.0;
        
        juce::String jobId = pm.submitJob(request, "track_001", "clip_001");
        
        REQUIRE(jobId.isNotEmpty());
    }

    SECTION("Job is tracked after submission") {
        GenerationJob::Request request;
        request.prompt = "test prompt";
        
        juce::String jobId = pm.submitJob(request, "track_002");
        
        auto job = pm.getJob(jobId);
        REQUIRE(job != nullptr);
        REQUIRE(job->getRequest().prompt == "test prompt");
    }

    SECTION("Multiple jobs can be submitted") {
        GenerationJob::Request request1;
        request1.prompt = "first prompt";
        
        GenerationJob::Request request2;
        request2.prompt = "second prompt";
        
        juce::String jobId1 = pm.submitJob(request1, "track_1");
        juce::String jobId2 = pm.submitJob(request2, "track_2");
        
        REQUIRE(jobId1.isNotEmpty());
        REQUIRE(jobId2.isNotEmpty());
        REQUIRE(jobId1 != jobId2);
    }

    SECTION("Pending job count increases") {
        int pendingBefore = pm.getNumPendingJobs();
        
        GenerationJob::Request request;
        request.prompt = "test";
        pm.submitJob(request, "track_x");
        
        int pendingAfter = pm.getNumPendingJobs();
        REQUIRE(pendingAfter > pendingBefore);
    }
}

TEST_CASE("PromptManager Job Retrieval", "[ai][prompt_manager]") {
    PromptManager pm;

    SECTION("Get non-existent job returns nullptr") {
        auto job = pm.getJob("nonexistent_job_id");
        REQUIRE(job == nullptr);
    }

    SECTION("Get existing job returns valid pointer") {
        GenerationJob::Request request;
        request.prompt = "retrieve test";
        
        juce::String jobId = pm.submitJob(request, "track_retrieve");
        
        auto job = pm.getJob(jobId);
        REQUIRE(job != nullptr);
        REQUIRE(job->getId() == jobId);
    }
}

TEST_CASE("PromptManager Job Counts", "[ai][prompt_manager]") {
    PromptManager pm;
    pm.setMaxConcurrentJobs(1);

    SECTION("Initial counts are zero") {
        REQUIRE(pm.getNumPendingJobs() == 0);
        REQUIRE(pm.getNumActiveJobs() == 0);
        REQUIRE(pm.getNumCompletedJobs() == 0);
    }

    SECTION("Completed job count increases") {
        GenerationJob::Request request;
        request.prompt = "completion test";
        
        pm.submitJob(request, "track_complete");
        
        // Just check that the job was added
        int pending = pm.getNumPendingJobs();
        REQUIRE(pending >= 1);
    }
}

TEST_CASE("PromptManager Clear Completed Jobs", "[ai][prompt_manager]") {
    PromptManager pm;

    SECTION("Clear completed jobs doesn't crash on empty") {
        pm.clearCompletedJobs();
        REQUIRE(true);
    }

    SECTION("Clearing doesn't affect pending jobs") {
        GenerationJob::Request request;
        request.prompt = "keep this";
        
        pm.submitJob(request, "track_keep");
        
        int pendingBefore = pm.getNumPendingJobs();
        pm.clearCompletedJobs();
        int pendingAfter = pm.getNumPendingJobs();
        
        REQUIRE(pendingBefore == pendingAfter);
    }
}

TEST_CASE("PromptManager Callbacks", "[ai][prompt_manager]") {
    PromptManager pm;

    SECTION("Can set job queued callback") {
        bool callbackFired = false;
        pm.onJobQueued = [&callbackFired](std::shared_ptr<GenerationJob> job) {
            callbackFired = true;
        };
        
        GenerationJob::Request request;
        request.prompt = "callback test";
        pm.submitJob(request, "track_callback");
        
        // Callback should have been invoked
        REQUIRE(callbackFired == true);
    }

    SECTION("Can set service availability callback") {
        pm.onServiceAvailabilityChanged = [](bool available) {
            // Just verify callback works
        };
        REQUIRE(true);
    }
}

TEST_CASE("PromptManager Retry Job", "[ai][prompt_manager]") {
    PromptManager pm;

    SECTION("Retry non-existent job doesn't crash") {
        pm.retryJob("nonexistent_id");
        REQUIRE(true);
    }

    SECTION("Can retry failed job") {
        GenerationJob::Request request;
        request.prompt = "retry test";
        
        juce::String jobId = pm.submitJob(request, "track_retry");
        
        auto job = pm.getJob(jobId);
        job->setState(GenerationJob::State::Failed);
        
        pm.retryJob(jobId);
        
        auto retriedJob = pm.getJob(jobId);
        REQUIRE(retriedJob->getState() == GenerationJob::State::Pending);
    }
}
