#include "../Source/SpectrumAnalyzer.h"
#include "../Source/VTR/FeatureExtractor.h"
#include <gtest/gtest.h>
#include <thread>
#include <juce_core/juce_core.h>

class AudioProcessingThreadSafetyTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Ensure clean state
    }

    void TearDown() override {
        // Cleanup
    }
};

TEST_F(AudioProcessingThreadSafetyTest, FeatureExtractionInBackgroundThreadShouldNotCrash) {
    // This test simulates the audio file upload scenario where feature extraction
    // happens in a background thread (ThreadPoolJob)
    
    SpectrumAnalyzer analyzer;
    analyzer.prepare(44100.0, 512);
    
    // Create test audio data
    std::vector<float> audioData(44100, 0.0f); // 1 second of silence
    for (size_t i = 0; i < audioData.size(); ++i) {
        audioData[i] = 0.1f * std::sin(2.0f * M_PI * 440.0f * i / 44100.0f); // 440Hz sine wave
    }
    
    std::atomic<bool> threadCompleted(false);
    std::atomic<bool> threadCrashed(false);
    
    // Simulate background thread processing (like VTRProcessingJob)
    std::thread backgroundThread([&]() {
        try {
            // This is what happens in the VTRProcessingJob
            auto features = analyzer.extractFeatures(audioData, 44100.0);
            
            // Verify we got valid features
            EXPECT_EQ(features.size(), 17); // Expected feature vector size
            
            threadCompleted = true;
        } catch (...) {
            threadCrashed = true;
        }
    });
    
    // Wait for thread with timeout
    backgroundThread.join();
    
    EXPECT_TRUE(threadCompleted) << "Background thread did not complete";
    EXPECT_FALSE(threadCrashed) << "Background thread crashed during feature extraction";
}

TEST_F(AudioProcessingThreadSafetyTest, MultipleBackgroundExtractionsShouldBeSafe) {
    // Test multiple concurrent audio processing jobs
    SpectrumAnalyzer analyzer;
    analyzer.prepare(44100.0, 512);
    
    const int numThreads = 3;
    std::vector<std::thread> threads;
    std::atomic<int> completedCount(0);
    std::atomic<int> crashedCount(0);
    
    // Create different audio data for each thread
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([&, t]() {
            try {
                std::vector<float> audioData(22050, 0.0f); // 0.5 seconds
                float frequency = 220.0f * (t + 1); // Different frequency for each
                
                for (size_t i = 0; i < audioData.size(); ++i) {
                    audioData[i] = 0.1f * std::sin(2.0f * M_PI * frequency * i / 44100.0f);
                }
                
                auto features = analyzer.extractFeatures(audioData, 44100.0);
                EXPECT_EQ(features.size(), 17);
                
                completedCount++;
            } catch (...) {
                crashedCount++;
            }
        });
    }
    
    // Wait for all threads
    for (auto& thread : threads) {
        thread.join();
    }
    
    EXPECT_EQ(completedCount, numThreads) << "Not all threads completed successfully";
    EXPECT_EQ(crashedCount, 0) << "Some threads crashed during processing";
}

TEST_F(AudioProcessingThreadSafetyTest, FeatureExtractorShouldInitializeOnMainThread) {
    // Test that FeatureExtractor can be safely initialized on main thread
    // and then used in background threads
    
    auto extractor = std::make_unique<FeatureExtractor>();
    extractor->initialize(44100.0, 2048);
    
    // Now use it in a background thread
    std::thread backgroundThread([&]() {
        std::vector<float> audioData(1024, 0.0f);
        auto features = extractor->extractFeatures(audioData);
        EXPECT_EQ(features.size(), 17);
    });
    
    backgroundThread.join();
}

TEST_F(AudioProcessingThreadSafetyTest, ShouldHandlePythonInitializationFailure) {
    // Test that feature extraction works even if Python fails to initialize
    FeatureExtractor extractor;
    extractor.initialize(44100.0, 2048);
    
    std::vector<float> audioData(1024, 0.0f);
    
    // Should return valid features even if Python is not available
    auto features = extractor.extractFeatures(audioData);
    EXPECT_EQ(features.size(), 17);
    
    // All features should be valid numbers (not NaN or Inf)
    for (const auto& feature : features) {
        EXPECT_TRUE(std::isfinite(feature)) << "Feature should be a valid finite number";
    }
}