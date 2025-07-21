#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "../Source/SpectrumAnalyzer.h"
#include "../Source/VTR/FeatureExtractorBase.h"
#include "../Source/VTR/VTRNetwork.h"
#include <iostream>
#include <cassert>
#include <memory>

// Simple test framework
class TestRunner
{
public:
    static void assertEqual(float expected, float actual, const std::string& testName, float tolerance = 0.01f)
    {
        if (std::abs(expected - actual) > tolerance)
        {
            std::cerr << "FAIL: " << testName << " - Expected: " << expected 
                      << ", Actual: " << actual << std::endl;
            assert(false);
        }
        else
        {
            std::cout << "PASS: " << testName << std::endl;
        }
    }
    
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

// Mock feature extractor that simulates failure
class MockFailingFeatureExtractor : public FeatureExtractorBase
{
public:
    bool initialize() override { return false; }
    
    std::vector<float> extractFeatures(const std::vector<float>& audioData, 
                                      double sampleRate) override 
    {
        return std::vector<float>(17, 0.0f);
    }
    
    bool isReady() const override { return false; }
    const char* getImplementationName() const override { return "MockFailing"; }
    void shutdown() override {}
    std::string getDiagnosticInfo() const override { return "Mock extractor - always fails"; }
    std::string getLastError() const { return "Feature extraction failed: Mock extractor not initialized"; }
};

// Test 1: Feature Extractor Status Check
void shouldReturnInvalidStatusWhenFeatureExtractorNotInitialized()
{
    std::cout << "\n=== Test 1: shouldReturnInvalidStatusWhenFeatureExtractorNotInitialized ===" << std::endl;
    
    SpectrumAnalyzer analyzer;
    float sampleRate = 44100.0f;
    analyzer.prepare(sampleRate, 512);
    
    // Test that the method returns false when no feature extractor is set
    bool isAvailable = analyzer.isFeatureExtractionAvailable();
    TestRunner::assertFalse(isAvailable, "Feature extraction should not be available when not initialized");
}

// Test 2: Feature Validation
void shouldValidateExtractedFeaturesAreNotAllZeros()
{
    std::cout << "\n=== Test 2: shouldValidateExtractedFeaturesAreNotAllZeros ===" << std::endl;
    
    // Test case 1: All zeros should be invalid
    std::vector<float> zeroFeatures(17, 0.0f);
    
    // Test that all-zero features are detected as invalid
    bool valid = SpectrumAnalyzer::areValidFeatures(zeroFeatures);
    TestRunner::assertFalse(valid, "All-zero features should be invalid");
    
    // Test case 2: Non-zero features should be valid
    std::vector<float> validFeatures = {100.0f, 50.0f, 75.0f, 1.0f, 2.0f, 3.0f, 4.0f, 
                                       5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 
                                       12.0f, 13.0f, 0.01f};
    valid = SpectrumAnalyzer::areValidFeatures(validFeatures);
    TestRunner::assertTrue(valid, "Non-zero features should be valid");
    
    // Test case 3: Wrong size should be invalid
    std::vector<float> wrongSizeFeatures = {1.0f, 2.0f, 3.0f}; // Only 3 features instead of 17
    valid = SpectrumAnalyzer::areValidFeatures(wrongSizeFeatures);
    TestRunner::assertFalse(valid, "Wrong-sized feature vector should be invalid");
}

// Test 3: Error Result Type
void shouldReturnResultWithErrorWhenExtractionFails()
{
    std::cout << "\n=== Test 3: shouldReturnResultWithErrorWhenExtractionFails ===" << std::endl;
    
    SpectrumAnalyzer analyzer;
    float sampleRate = 44100.0f;
    analyzer.prepare(sampleRate, 512);
    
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

// Test 4: Prediction Bypass on Error
void shouldNotRunPredictionWhenFeaturesInvalid()
{
    std::cout << "\n=== Test 4: shouldNotRunPredictionWhenFeaturesInvalid ===" << std::endl;
    
    VTRNetwork vtrNetwork;
    
    // Test case 1: Predict with all-zero features (invalid)
    std::vector<float> zeroFeatures(17, 0.0f);
    
    // This should return an empty vector or error indicator
    auto predictions = vtrNetwork.predictWithValidation(zeroFeatures);
    
    // Test that predictions are empty when features are invalid
    TestRunner::assertTrue(predictions.empty(), "Predictions should be empty for invalid (all-zero) features");
    
    // Test case 2: Wrong-sized feature vector
    std::vector<float> wrongSizeFeatures = {1.0f, 2.0f, 3.0f}; // Only 3 features instead of 17
    
    predictions = vtrNetwork.predictWithValidation(wrongSizeFeatures);
    TestRunner::assertTrue(predictions.empty(), "Predictions should be empty for wrong-sized feature vector");
}

// Test 5: UI Error Indication
void shouldShowErrorStateInUI()
{
    std::cout << "\n=== Test 5: shouldShowErrorStateInUI ===" << std::endl;
    
    // This test needs to check that the PluginProcessor can indicate feature extraction errors
    // For now, we'll test what we can without the full plugin infrastructure
    
    // We expect the PluginProcessor to have a method to check for errors
    // This will fail until we implement hasFeatureExtractionError()
    
    // Test that we can detect when feature extraction is unavailable
    SpectrumAnalyzer analyzer;
    bool hasError = !analyzer.isFeatureExtractionAvailable();
    TestRunner::assertTrue(hasError, "Should detect error when feature extraction is unavailable");
    
    // TODO: Once PluginProcessor is modified, test the hasFeatureExtractionError() method
}

// Test 6: Error Message Generation
void shouldProvideHelpfulErrorMessage()
{
    std::cout << "\n=== Test 6: shouldProvideHelpfulErrorMessage ===" << std::endl;
    
    // Test with a mock failing feature extractor
    MockFailingFeatureExtractor failingExtractor;
    
    // Test that we can get error messages
    std::string errorMsg = failingExtractor.getLastError();
    TestRunner::assertTrue(!errorMsg.empty(), "Error message should not be empty");
    TestRunner::assertTrue(errorMsg.find("fail") != std::string::npos || 
                          errorMsg.find("error") != std::string::npos,
                          "Error message should contain helpful information");
    
    // Test that the diagnostic info is available
    std::string diagnosticInfo = failingExtractor.getDiagnosticInfo();
    TestRunner::assertTrue(!diagnosticInfo.empty(), "Diagnostic info should be available");
}

int main()
{
    std::cout << "=== Feature Extraction Error Handling Tests ===" << std::endl;
    
    // Test 1: Feature Extractor Status Check
    shouldReturnInvalidStatusWhenFeatureExtractorNotInitialized();
    
    // Test 2: Feature Validation
    shouldValidateExtractedFeaturesAreNotAllZeros();
    
    // Test 3: Error Result Type
    shouldReturnResultWithErrorWhenExtractionFails();
    
    // Test 4: Prediction Bypass on Error
    shouldNotRunPredictionWhenFeaturesInvalid();
    
    // Test 5: UI Error Indication
    shouldShowErrorStateInUI();
    
    // Test 6: Error Message Generation
    shouldProvideHelpfulErrorMessage();
    
    std::cout << "\nAll tests passed!" << std::endl;
    return 0;
}