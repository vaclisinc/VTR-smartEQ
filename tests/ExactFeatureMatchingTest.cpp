#include "../Source/VTR/PythonFeatureExtractor.h"
#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include <iostream>
#include <iomanip>

class ExactFeatureMatchingTest : public ::testing::Test {
protected:
    // Helper to generate test audio - must match Python exactly
    std::vector<float> generateTestAudio(double frequency = 440.0, double duration = 1.0, double sampleRate = 44100.0) {
        const size_t numSamples = static_cast<size_t>(sampleRate * duration);
        std::vector<float> audioData;
        audioData.reserve(numSamples);
        
        // Match Python: t = np.linspace(0, duration, int(sr * duration), False)
        for (size_t i = 0; i < numSamples; ++i) {
            double t = static_cast<double>(i) / sampleRate;
            // Match Python: amplitude * np.sin(2 * np.pi * frequency * t)
            float sample = static_cast<float>(0.5 * std::sin(2.0 * M_PI * frequency * t));
            audioData.push_back(sample);
        }
        
        return audioData;
    }
    
    // Exact reference values from Python extract_features.py
    std::vector<float> getPythonReference440Hz() {
        return {
            448.337499f,   // [0] spectral_centroid
            85.480133f,    // [1] spectral_bandwidth
            457.147427f,   // [2] spectral_rolloff
            -469.855164f,  // [3] mfcc_1
            75.604576f,    // [4] mfcc_2
            56.132648f,    // [5] mfcc_3
            36.504208f,    // [6] mfcc_4
            15.264056f,    // [7] mfcc_5
            -7.110487f,    // [8] mfcc_6
            -26.561525f,   // [9] mfcc_7
            -41.118324f,   // [10] mfcc_8
            -49.494366f,   // [11] mfcc_9
            -51.125027f,   // [12] mfcc_10
            -46.684090f,   // [13] mfcc_11
            -37.499290f,   // [14] mfcc_12
            -25.449766f,   // [15] mfcc_13
            0.350266f      // [16] rms_energy
        };
    }
    
    void compareFeatures(const std::vector<float>& actual, const std::vector<float>& expected) {
        ASSERT_EQ(actual.size(), expected.size()) << "Feature vector size mismatch";
        
        for (size_t i = 0; i < actual.size(); ++i) {
            // Strict comparison - must match within floating point precision
            EXPECT_NEAR(actual[i], expected[i], 1e-5f) 
                << "Feature [" << i << "] mismatch: "
                << "actual=" << std::setprecision(9) << actual[i] 
                << ", expected=" << std::setprecision(9) << expected[i]
                << ", diff=" << std::abs(actual[i] - expected[i]);
        }
    }
};

TEST_F(ExactFeatureMatchingTest, FeaturesMustMatchPythonExactly) {
    // This test enforces exact matching with Python implementation
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize()) << "Failed to initialize feature extractor";
    
    // Generate test signal exactly as Python does
    std::vector<float> audioData = generateTestAudio(440.0, 1.0, 44100.0);
    ASSERT_EQ(audioData.size(), 44100) << "Audio data size must be exactly 44100 samples";
    
    // Extract features
    std::vector<float> features = extractor.extractFeatures(audioData, 44100.0);
    std::vector<float> expected = getPythonReference440Hz();
    
    // Print comparison table
    std::cout << "\nFeature Comparison (C++ vs Python Reference):" << std::endl;
    std::cout << std::setw(5) << "Index" << " | " 
              << std::setw(15) << "C++ Value" << " | "
              << std::setw(15) << "Python Value" << " | "
              << std::setw(15) << "Difference" << " | "
              << "Status" << std::endl;
    std::cout << std::string(70, '-') << std::endl;
    
    for (size_t i = 0; i < features.size(); ++i) {
        float diff = std::abs(features[i] - expected[i]);
        bool matches = diff < 1e-5f;
        
        std::cout << std::setw(5) << i << " | " 
                  << std::setw(15) << std::setprecision(6) << features[i] << " | "
                  << std::setw(15) << std::setprecision(6) << expected[i] << " | "
                  << std::setw(15) << std::scientific << diff << " | "
                  << (matches ? "PASS" : "FAIL") << std::endl;
    }
    
    // Strict assertion - all features must match
    compareFeatures(features, expected);
}

TEST_F(ExactFeatureMatchingTest, RMSCalculationMustMatchLibrosa) {
    // Test RMS calculation specifically
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize());
    
    // Test case 1: 440Hz sine wave
    std::vector<float> audioData = generateTestAudio(440.0, 1.0, 44100.0);
    std::vector<float> features = extractor.extractFeatures(audioData, 44100.0);
    
    // Python librosa RMS for 440Hz sine: 0.350266
    float actualRMS = features[16];
    float expectedRMS = 0.350266f;
    
    std::cout << "\nRMS Calculation Test:" << std::endl;
    std::cout << "Actual RMS: " << std::setprecision(9) << actualRMS << std::endl;
    std::cout << "Expected RMS: " << std::setprecision(9) << expectedRMS << std::endl;
    std::cout << "Difference: " << std::scientific << std::abs(actualRMS - expectedRMS) << std::endl;
    
    // Must match exactly (within floating point precision)
    EXPECT_NEAR(actualRMS, expectedRMS, 1e-5f) 
        << "RMS calculation must match librosa exactly";
}

TEST_F(ExactFeatureMatchingTest, SpectralFeaturesMustMatchLibrosa) {
    // Test spectral features specifically
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize());
    
    std::vector<float> audioData = generateTestAudio(440.0, 1.0, 44100.0);
    std::vector<float> features = extractor.extractFeatures(audioData, 44100.0);
    
    // Expected values from Python
    struct {
        std::string name;
        size_t index;
        float expected;
    } spectralTests[] = {
        {"Spectral Centroid", 0, 448.337499f},
        {"Spectral Bandwidth", 1, 85.480133f},
        {"Spectral Rolloff", 2, 457.147427f}
    };
    
    std::cout << "\nSpectral Features Test:" << std::endl;
    for (const auto& test : spectralTests) {
        float actual = features[test.index];
        float diff = std::abs(actual - test.expected);
        
        std::cout << test.name << ": " 
                  << "actual=" << std::setprecision(9) << actual
                  << ", expected=" << std::setprecision(9) << test.expected
                  << ", diff=" << std::scientific << diff << std::endl;
        
        EXPECT_NEAR(actual, test.expected, 1e-5f)
            << test.name << " must match librosa exactly";
    }
}

TEST_F(ExactFeatureMatchingTest, MFCCsMustMatchLibrosa) {
    // Test MFCC calculation specifically
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize());
    
    std::vector<float> audioData = generateTestAudio(440.0, 1.0, 44100.0);
    std::vector<float> features = extractor.extractFeatures(audioData, 44100.0);
    
    // Expected MFCCs from Python
    float expectedMFCCs[] = {
        -469.855164f, 75.604576f, 56.132648f, 36.504208f, 15.264056f,
        -7.110487f, -26.561525f, -41.118324f, -49.494366f, -51.125027f,
        -46.684090f, -37.499290f, -25.449766f
    };
    
    std::cout << "\nMFCC Test:" << std::endl;
    for (int i = 0; i < 13; ++i) {
        float actual = features[3 + i];  // MFCCs start at index 3
        float expected = expectedMFCCs[i];
        float diff = std::abs(actual - expected);
        
        std::cout << "MFCC[" << (i+1) << "]: "
                  << "actual=" << std::setprecision(9) << actual
                  << ", expected=" << std::setprecision(9) << expected
                  << ", diff=" << std::scientific << diff << std::endl;
        
        EXPECT_NEAR(actual, expected, 1e-5f)
            << "MFCC " << (i+1) << " must match librosa exactly";
    }
}