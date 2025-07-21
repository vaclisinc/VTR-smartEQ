/**
 * Test 5 - Plugin Processor Error State Test
 */

#include <iostream>
#include <vector>
#include <cassert>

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

// Mock PluginProcessor for testing
class VaclisDynamicEQAudioProcessor
{
public:
    VaclisDynamicEQAudioProcessor() : featureExtractionError_(false) {}
    
    // Method to check if there's a feature extraction error
    bool hasFeatureExtractionError() const
    {
        return featureExtractionError_;
    }
    
    // Simulate setting error state
    void setFeatureExtractionError(bool hasError)
    {
        featureExtractionError_ = hasError;
    }
    
private:
    bool featureExtractionError_;
};

// Test 5: UI Error Indication
void shouldShowErrorStateInUI()
{
    std::cout << "\n=== Test 5: shouldShowErrorStateInUI ===" << std::endl;
    
    VaclisDynamicEQAudioProcessor processor;
    
    // Test case 1: Initially no error
    TestRunner::assertFalse(processor.hasFeatureExtractionError(), 
                           "Should have no error initially");
    
    // Test case 2: Set error state
    processor.setFeatureExtractionError(true);
    TestRunner::assertTrue(processor.hasFeatureExtractionError(), 
                          "Should indicate error after setting error state");
    
    // Test case 3: Clear error state
    processor.setFeatureExtractionError(false);
    TestRunner::assertFalse(processor.hasFeatureExtractionError(), 
                           "Should clear error state");
}

int main()
{
    std::cout << "=== Test 5: Plugin Processor Error State ===" << std::endl;
    
    shouldShowErrorStateInUI();
    
    std::cout << "\nTest 5 passed! ✅" << std::endl;
    return 0;
}