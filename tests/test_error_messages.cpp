/**
 * Test 6 - Error Message Generation Test
 */

#include <iostream>
#include <vector>
#include <cassert>
#include <string>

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
};

// Mock FeatureExtractorBase
class FeatureExtractorBase
{
public:
    virtual ~FeatureExtractorBase() = default;
    virtual bool initialize() = 0;
    virtual std::vector<float> extractFeatures(const std::vector<float>& audioData, 
                                              double sampleRate) = 0;
    virtual bool isReady() const = 0;
    virtual const char* getImplementationName() const = 0;
    virtual void shutdown() = 0;
    virtual std::string getDiagnosticInfo() const = 0;
    
    // New method for error messages
    virtual std::string getLastError() const = 0;
};

// Mock failing feature extractor
class MockFailingFeatureExtractor : public FeatureExtractorBase
{
public:
    bool initialize() override { 
        lastError_ = "Failed to initialize: Python interpreter not found";
        return false; 
    }
    
    std::vector<float> extractFeatures(const std::vector<float>& audioData, 
                                      double sampleRate) override 
    {
        lastError_ = "Feature extraction failed: Feature extractor not initialized";
        return std::vector<float>(17, 0.0f);
    }
    
    bool isReady() const override { return false; }
    const char* getImplementationName() const override { return "MockFailing"; }
    void shutdown() override {}
    
    std::string getDiagnosticInfo() const override { 
        return "Mock extractor - always fails\nPython path: Not found\nLibraries: Missing"; 
    }
    
    std::string getLastError() const override { 
        return lastError_; 
    }
    
private:
    mutable std::string lastError_ = "No error";
};

// Test 6: Error Message Generation
void shouldProvideHelpfulErrorMessage()
{
    std::cout << "\n=== Test 6: shouldProvideHelpfulErrorMessage ===" << std::endl;
    
    // Test with a mock failing feature extractor
    MockFailingFeatureExtractor failingExtractor;
    
    // Test initialization error message
    bool initResult = failingExtractor.initialize();
    TestRunner::assertTrue(!initResult, "Initialization should fail");
    
    std::string errorMsg = failingExtractor.getLastError();
    TestRunner::assertTrue(!errorMsg.empty(), "Error message should not be empty");
    TestRunner::assertTrue(errorMsg.find("Python") != std::string::npos,
                          "Error message should mention Python");
    
    // Test extraction error message
    std::vector<float> dummyData(1024, 0.0f);
    auto features = failingExtractor.extractFeatures(dummyData, 44100.0);
    
    errorMsg = failingExtractor.getLastError();
    TestRunner::assertTrue(errorMsg.find("not initialized") != std::string::npos,
                          "Error message should mention initialization failure");
    
    // Test diagnostic info
    std::string diagnosticInfo = failingExtractor.getDiagnosticInfo();
    TestRunner::assertTrue(!diagnosticInfo.empty(), "Diagnostic info should be available");
    TestRunner::assertTrue(diagnosticInfo.find("Python") != std::string::npos,
                          "Diagnostic info should include Python information");
}

int main()
{
    std::cout << "=== Test 6: Error Message Generation ===" << std::endl;
    
    shouldProvideHelpfulErrorMessage();
    
    std::cout << "\nTest 6 passed! ✅" << std::endl;
    return 0;
}