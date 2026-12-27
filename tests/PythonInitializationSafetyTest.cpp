#include "../Source/VTR/PythonFeatureExtractor.h"
#include <gtest/gtest.h>
#include <thread>
#include <vector>
#include <atomic>

class PythonInitializationSafetyTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Ensure clean state before each test
    }

    void TearDown() override {
        // Cleanup after test
    }
};

TEST_F(PythonInitializationSafetyTest, ConcurrentInitializationShouldNotCrash) {
    // Test that multiple threads trying to initialize Python simultaneously don't crash
    const int numThreads = 5;
    std::vector<std::thread> threads;
    std::atomic<int> successCount(0);
    std::atomic<int> failureCount(0);
    std::atomic<bool> hasCrashed(false);
    
    // Create multiple threads that try to initialize Python
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([&successCount, &failureCount, &hasCrashed]() {
            try {
                PythonFeatureExtractor extractor;
                bool initialized = extractor.initialize();
                
                if (initialized) {
                    successCount++;
                } else {
                    failureCount++;
                }
            } catch (...) {
                hasCrashed = true;
            }
        });
    }
    
    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Verify no crashes occurred
    EXPECT_FALSE(hasCrashed) << "Python initialization crashed during concurrent access";
    
    // At least one initialization should succeed or fail gracefully
    EXPECT_GT(successCount + failureCount, 0) << "No initialization attempts completed";
}

TEST_F(PythonInitializationSafetyTest, InitializationWithoutRuntimeShouldFailGracefully) {
    // Test that initialization fails gracefully when Python runtime is missing
    // This simulates the DAW plugin scan scenario
    
    PythonFeatureExtractor extractor;
    
    // Should not crash, but may return false
    bool initialized = false;
    EXPECT_NO_THROW({
        initialized = extractor.initialize();
    });
    
    // If initialization failed, the extractor should still be in a valid state
    // and subsequent operations should not crash
    if (!initialized) {
        // Verify that calling methods on uninitialized extractor doesn't crash
        EXPECT_NO_THROW({
            std::vector<float> dummyData(1024, 0.0f);
            auto features = extractor.extractFeatures(dummyData, 44100);
        });
    }
}

TEST_F(PythonInitializationSafetyTest, MultipleInitializationAttemptsShouldBeSafe) {
    // Test that calling initialize() multiple times is safe
    PythonFeatureExtractor extractor;
    
    // First initialization
    bool first = false;
    EXPECT_NO_THROW({
        first = extractor.initialize();
    });
    
    // Second initialization should be safe (either succeed or return same result)
    bool second = false;
    EXPECT_NO_THROW({
        second = extractor.initialize();
    });
    
    // Both attempts should have the same result
    EXPECT_EQ(first, second) << "Inconsistent initialization results";
}

TEST_F(PythonInitializationSafetyTest, DestructorShouldBeThreadSafe) {
    // Test that destructor is safe even with ongoing Python operations
    std::atomic<bool> destructorCrashed(false);
    
    std::thread t1([&destructorCrashed]() {
        try {
            PythonFeatureExtractor extractor;
            extractor.initialize();
            // Destructor called here
        } catch (...) {
            destructorCrashed = true;
        }
    });
    
    std::thread t2([&destructorCrashed]() {
        try {
            PythonFeatureExtractor extractor;
            extractor.initialize();
            // Destructor called here
        } catch (...) {
            destructorCrashed = true;
        }
    });
    
    t1.join();
    t2.join();
    
    EXPECT_FALSE(destructorCrashed) << "Destructor crashed during concurrent cleanup";
}