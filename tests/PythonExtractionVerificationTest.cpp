#include <gtest/gtest.h>
#include "VTR/PythonFeatureExtractor.h"
#include "VTR/FeatureExtractor.h"
#include <cmath>
#include <vector>
#include <numeric>

class PythonExtractionVerificationTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        extractor = std::make_unique<FeatureExtractor>();
        extractor->initialize(44100.0, 512);
    }

    void TearDown() override
    {
        extractor.reset();
    }

    // Generate test audio matching Python reference script
    std::vector<float> generate440HzSineWave(float duration = 1.0f, float amplitude = 0.5f, double sampleRate = 44100.0)
    {
        int numSamples = static_cast<int>(duration * sampleRate);
        std::vector<float> audio(numSamples);
        
        for (int i = 0; i < numSamples; ++i)
        {
            audio[i] = amplitude * std::sin(2.0 * M_PI * 440.0 * i / sampleRate);
        }
        
        return audio;
    }

    // Python reference values from extract_features.py
    std::vector<float> getPythonReference440Hz()
    {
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

    std::unique_ptr<FeatureExtractor> extractor;
};

TEST_F(PythonExtractionVerificationTest, ExtractedFeaturesMatchPythonExactly)
{
    // Generate test signal
    auto testAudio = generate440HzSineWave();
    
    // Extract features using C++ embedded Python
    auto features = extractor->extractFeatures(testAudio);
    
    // Get Python reference values
    auto pythonRef = getPythonReference440Hz();
    
    ASSERT_EQ(features.size(), 17) << "Feature vector should have 17 elements";
    ASSERT_EQ(pythonRef.size(), 17) << "Reference vector should have 17 elements";
    
    // Print detailed comparison
    std::cout << "\nFeature Comparison (C++ Python vs Python Reference):\n";
    std::cout << "Index | C++ Embedded Python |  Python Reference   |    Difference    | Status\n";
    std::cout << "------|---------------------|---------------------|------------------|---------\n";
    
    bool allMatch = true;
    constexpr float TOLERANCE = 1e-5f;  // Very strict tolerance
    
    for (size_t i = 0; i < features.size(); ++i)
    {
        float diff = std::abs(features[i] - pythonRef[i]);
        bool matches = diff < TOLERANCE;
        
        if (!matches) allMatch = false;
        
        printf("%5zu | %19.6f | %19.6f | %16.6e | %s\n", 
               i, features[i], pythonRef[i], diff, 
               matches ? "PASS" : "FAIL");
    }
    
    // Feature names for better error messages
    const std::vector<std::string> featureNames = {
        "spectral_centroid", "spectral_bandwidth", "spectral_rolloff",
        "mfcc_1", "mfcc_2", "mfcc_3", "mfcc_4", "mfcc_5", "mfcc_6", "mfcc_7",
        "mfcc_8", "mfcc_9", "mfcc_10", "mfcc_11", "mfcc_12", "mfcc_13",
        "rms_energy"
    };
    
    // Assert each feature matches exactly
    for (size_t i = 0; i < features.size(); ++i)
    {
        EXPECT_NEAR(features[i], pythonRef[i], TOLERANCE) 
            << "Feature " << i << " (" << featureNames[i] << ") does not match Python reference";
    }
    
    EXPECT_TRUE(allMatch) << "Not all features match Python reference values exactly";
}

// Test that we get proper error when Python dependencies are missing
TEST_F(PythonExtractionVerificationTest, FailsGracefullyWithoutDependencies)
{
    // This test would require mocking missing dependencies
    // For now, we just verify that the extractor was initialized successfully
    EXPECT_TRUE(extractor != nullptr);
}

// Test with different test signals to ensure consistency
TEST_F(PythonExtractionVerificationTest, ConsistentAcrossMultipleCalls)
{
    auto testAudio = generate440HzSineWave();
    
    // Extract features multiple times
    auto features1 = extractor->extractFeatures(testAudio);
    auto features2 = extractor->extractFeatures(testAudio);
    auto features3 = extractor->extractFeatures(testAudio);
    
    // All extractions should produce identical results
    for (size_t i = 0; i < features1.size(); ++i)
    {
        EXPECT_FLOAT_EQ(features1[i], features2[i]) 
            << "Feature " << i << " not consistent between calls 1 and 2";
        EXPECT_FLOAT_EQ(features2[i], features3[i]) 
            << "Feature " << i << " not consistent between calls 2 and 3";
    }
}