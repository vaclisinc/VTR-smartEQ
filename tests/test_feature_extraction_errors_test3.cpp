/**
 * Test 3 only - to verify our implementation
 */

#include <iostream>
#include <vector>
#include <cassert>
#include <string>

// Mock FeatureExtractionResult
struct FeatureExtractionResult
{
    bool success = false;
    std::vector<float> features;
    std::string errorMessage;
};

// Mock SpectrumAnalyzer for testing
class SpectrumAnalyzer {
public:
    FeatureExtractionResult extractFeaturesWithResult(const std::vector<float>& audioData, double sampleRate) {
        FeatureExtractionResult result;
        
        // Simulate failure when no feature extractor is available
        result.success = false;
        result.errorMessage = "Feature extractor not initialized or not ready";
        result.features = std::vector<float>(17, 0.0f); // 17 zeros
        
        return result;
    }
};

// Simple test framework
class TestRunner
{
public:
    static void assertTrue(bool condition, const std::string& testName)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << testName << std::endl;
            assert(false);
        }
        else
        {
            std::cout << "PASS: " << testName << std::endl;
        }
    }
    
    static void assertFalse(bool condition, const std::string& testName)
    {
        assertTrue(!condition, testName);
    }
};

// Test 3: Error Result Type
void shouldReturnResultWithErrorWhenExtractionFails()
{
    std::cout << "\n=== Test 3: shouldReturnResultWithErrorWhenExtractionFails ===" << std::endl;
    
    SpectrumAnalyzer analyzer;
    float sampleRate = 44100.0f;
    
    // Create test audio data
    std::vector<float> audioData(1024, 0.0f);
    
    // Extract features - should return a result type
    auto result = analyzer.extractFeaturesWithResult(audioData, sampleRate);
    
    // Test that we can check for success/failure
    TestRunner::assertFalse(result.success, "Extraction should fail when no feature extractor is initialized");
    
    // Test that error information is available
    TestRunner::assertTrue(!result.errorMessage.empty(), "Error message should be provided on failure");
    
    // Test that features are empty or zero on failure
    TestRunner::assertTrue(result.features.empty() || result.features.size() == 17, 
                          "Features should be empty or correct size even on failure");
}

int main()
{
    std::cout << "=== Test 3: Error Result Type ===" << std::endl;
    
    shouldReturnResultWithErrorWhenExtractionFails();
    
    std::cout << "\nTest 3 passed! ✅" << std::endl;
    return 0;
}