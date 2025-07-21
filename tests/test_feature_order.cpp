#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "../Source/SpectrumAnalyzer.h"
#include <iostream>
#include <cassert>
#include <cmath>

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
    
    static void assertInRange(float value, float min, float max, const std::string& testName)
    {
        if (value < min || value > max)
        {
            std::cerr << "FAIL: " << testName << " - Value " << value 
                      << " not in range [" << min << ", " << max << "]" << std::endl;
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
};

// Generate a test signal - pure sine wave
std::vector<float> generateSineWave(float frequency, float sampleRate, float duration)
{
    int numSamples = static_cast<int>(sampleRate * duration);
    std::vector<float> signal(numSamples);
    
    for (int i = 0; i < numSamples; ++i)
    {
        signal[i] = std::sin(2.0f * juce::MathConstants<float>::pi * frequency * i / sampleRate);
    }
    
    return signal;
}

// Generate white noise
std::vector<float> generateWhiteNoise(float sampleRate, float duration)
{
    int numSamples = static_cast<int>(sampleRate * duration);
    std::vector<float> signal(numSamples);
    
    juce::Random random;
    for (int i = 0; i < numSamples; ++i)
    {
        signal[i] = random.nextFloat() * 2.0f - 1.0f;
    }
    
    return signal;
}

void testFeatureOrder()
{
    std::cout << "\n=== Testing Feature Order ===" << std::endl;
    
    SpectrumAnalyzer analyzer;
    float sampleRate = 44100.0f;
    analyzer.prepare(sampleRate, 512);
    
    // Test with a 1000 Hz sine wave
    auto sineWave = generateSineWave(1000.0f, sampleRate, 1.0f);
    auto features = analyzer.extractFeatures(sineWave, sampleRate);
    
    // Verify we have exactly 17 features
    TestRunner::assertTrue(features.size() == 17, "Feature vector size should be 17");
    
    // Feature order verification
    std::cout << "\nFeature values:" << std::endl;
    std::cout << "Index 0 (spectral_centroid): " << features[0] << " Hz" << std::endl;
    std::cout << "Index 1 (spectral_bandwidth): " << features[1] << " Hz" << std::endl;
    std::cout << "Index 2 (spectral_rolloff): " << features[2] << " Hz" << std::endl;
    
    for (int i = 0; i < 13; ++i)
    {
        std::cout << "Index " << (3 + i) << " (mfcc_" << (i + 1) << "): " << features[3 + i] << std::endl;
    }
    
    std::cout << "Index 16 (rms_energy): " << features[16] << std::endl;
    
    // Verify spectral centroid is around 1000 Hz for the sine wave
    TestRunner::assertInRange(features[0], 900.0f, 1100.0f, "Spectral centroid for 1kHz sine wave");
    
    // Verify RMS energy is at the correct index (16)
    TestRunner::assertInRange(features[16], 0.6f, 0.8f, "RMS energy at index 16");
    
    // MFCC values should be at indices 3-15
    for (int i = 3; i < 16; ++i)
    {
        TestRunner::assertTrue(!std::isnan(features[i]) && !std::isinf(features[i]), 
                              "MFCC value at index " + std::to_string(i) + " is valid");
    }
}

void testSilenceFeatures()
{
    std::cout << "\n=== Testing Silence Features ===" << std::endl;
    
    SpectrumAnalyzer analyzer;
    float sampleRate = 44100.0f;
    analyzer.prepare(sampleRate, 512);
    
    // Test with silence
    std::vector<float> silence(44100, 0.0f);
    auto features = analyzer.extractFeatures(silence, sampleRate);
    
    // RMS should be near 0 for silence
    TestRunner::assertInRange(features[16], 0.0f, 0.001f, "RMS energy for silence");
    
    // All features should be valid numbers
    for (size_t i = 0; i < features.size(); ++i)
    {
        TestRunner::assertTrue(!std::isnan(features[i]) && !std::isinf(features[i]), 
                              "Feature " + std::to_string(i) + " is valid for silence");
    }
}

void testNoiseFeatures()
{
    std::cout << "\n=== Testing White Noise Features ===" << std::endl;
    
    SpectrumAnalyzer analyzer;
    float sampleRate = 44100.0f;
    analyzer.prepare(sampleRate, 512);
    
    // Test with white noise
    auto noise = generateWhiteNoise(sampleRate, 1.0f);
    auto features = analyzer.extractFeatures(noise, sampleRate);
    
    // For white noise, spectral centroid should be relatively high
    TestRunner::assertInRange(features[0], 5000.0f, 15000.0f, "Spectral centroid for white noise");
    
    // RMS should be reasonable for noise
    TestRunner::assertInRange(features[16], 0.4f, 0.7f, "RMS energy for white noise");
}

int main()
{
    std::cout << "VTR Feature Order Test Suite" << std::endl;
    std::cout << "============================" << std::endl;
    
    try
    {
        testFeatureOrder();
        testSilenceFeatures();
        testNoiseFeatures();
        
        std::cout << "\n✅ All tests passed!" << std::endl;
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "\n❌ Test failed with exception: " << e.what() << std::endl;
        return 1;
    }
}