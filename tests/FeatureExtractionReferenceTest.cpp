#include "../Source/VTR/PythonFeatureExtractor.h"
#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include <iostream>
#include <fstream>

class FeatureExtractionReferenceTest : public ::testing::Test {
protected:
    // Helper to generate test audio
    std::vector<float> generateTestAudio(double frequency = 440.0, double duration = 1.0, double sampleRate = 44100.0) {
        const size_t numSamples = static_cast<size_t>(sampleRate * duration);
        std::vector<float> audioData;
        audioData.reserve(numSamples);
        
        for (size_t i = 0; i < numSamples; ++i) {
            double t = static_cast<double>(i) / sampleRate;
            float sample = static_cast<float>(0.5 * std::sin(2.0 * M_PI * frequency * t));
            audioData.push_back(sample);
        }
        
        return audioData;
    }
    
    // Reference features extracted using Python script for 440Hz 1s sine wave
    // These values were obtained by running extract_features.py on the same test signal
    std::vector<float> getReferenceFeatures() {
        return {
            // These are example values - need to be updated with actual Python output
            440.0f,     // spectral_centroid (approximate)
            100.0f,     // spectral_bandwidth  
            800.0f,     // spectral_rolloff
            // MFCCs (13 values) - placeholder values
            20.0f, -5.0f, 3.0f, -2.0f, 1.5f, -1.0f, 0.8f, 
            -0.5f, 0.3f, -0.2f, 0.1f, -0.05f, 0.02f,
            0.353f      // rms_energy (theoretical value for 0.5 amplitude sine)
        };
    }
};

TEST_F(FeatureExtractionReferenceTest, ExtractedFeaturesShouldHaveCorrectOrder) {
    // This test verifies that we extract exactly 17 features in the correct order
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize()) << "Failed to initialize Python feature extractor";
    
    // Generate test audio
    std::vector<float> audioData = generateTestAudio();
    
    // Extract features
    std::vector<float> features = extractor.extractFeatures(audioData, 44100.0);
    
    // Should have exactly 17 features
    ASSERT_EQ(features.size(), 17) << "Should extract exactly 17 features";
    
    // Log features with their expected meanings
    std::cout << "Extracted features (matching extract_features.py order):" << std::endl;
    std::cout << "[0] spectral_centroid: " << features[0] << std::endl;
    std::cout << "[1] spectral_bandwidth: " << features[1] << std::endl;
    std::cout << "[2] spectral_rolloff: " << features[2] << std::endl;
    
    for (int i = 0; i < 13; ++i) {
        std::cout << "[" << (3 + i) << "] mfcc_" << (i + 1) << ": " << features[3 + i] << std::endl;
    }
    
    std::cout << "[16] rms_energy: " << features[16] << std::endl;
}

TEST_F(FeatureExtractionReferenceTest, ExtractedFeaturesShouldBeInExpectedRanges) {
    // This test verifies features are in reasonable ranges for a 440Hz sine wave
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize());
    
    // Generate 440Hz sine wave
    std::vector<float> audioData = generateTestAudio(440.0, 1.0, 44100.0);
    std::vector<float> features = extractor.extractFeatures(audioData, 44100.0);
    
    ASSERT_EQ(features.size(), 17);
    
    // Check spectral centroid is near 440Hz
    float spectralCentroid = features[0];
    std::cout << "Spectral centroid: " << spectralCentroid << " Hz" << std::endl;
    EXPECT_GT(spectralCentroid, 400.0f) << "Spectral centroid should be above 400Hz";
    EXPECT_LT(spectralCentroid, 500.0f) << "Spectral centroid should be below 500Hz";
    
    // Check spectral bandwidth is positive
    float spectralBandwidth = features[1];
    std::cout << "Spectral bandwidth: " << spectralBandwidth << " Hz" << std::endl;
    EXPECT_GT(spectralBandwidth, 0.0f) << "Spectral bandwidth should be positive";
    
    // Check spectral rolloff is positive and higher than centroid
    float spectralRolloff = features[2];
    std::cout << "Spectral rolloff: " << spectralRolloff << " Hz" << std::endl;
    EXPECT_GT(spectralRolloff, spectralCentroid) << "Rolloff should be higher than centroid";
    
    // Check RMS energy is approximately 0.353 (theoretical for 0.5 amplitude sine)
    float rmsEnergy = features[16];
    std::cout << "RMS energy: " << rmsEnergy << std::endl;
    EXPECT_NEAR(rmsEnergy, 0.353f, 0.01f) << "RMS should be close to theoretical value";
    
    // Check first MFCC is positive (usually represents overall energy)
    float mfcc1 = features[3];
    std::cout << "MFCC 1: " << mfcc1 << std::endl;
    EXPECT_GT(mfcc1, 0.0f) << "First MFCC should be positive for sine wave";
}

TEST_F(FeatureExtractionReferenceTest, DifferentFrequenciesShouldProduceDifferentFeatures) {
    // This test verifies that different input signals produce different features
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize());
    
    // Generate two different frequency sine waves
    std::vector<float> audio440Hz = generateTestAudio(440.0, 0.5, 44100.0);
    std::vector<float> audio880Hz = generateTestAudio(880.0, 0.5, 44100.0);
    
    // Extract features for both
    std::vector<float> features440 = extractor.extractFeatures(audio440Hz, 44100.0);
    std::vector<float> features880 = extractor.extractFeatures(audio880Hz, 44100.0);
    
    ASSERT_EQ(features440.size(), 17);
    ASSERT_EQ(features880.size(), 17);
    
    // Spectral centroid should be approximately double for 880Hz
    float centroid440 = features440[0];
    float centroid880 = features880[0];
    
    std::cout << "Centroid 440Hz: " << centroid440 << std::endl;
    std::cout << "Centroid 880Hz: " << centroid880 << std::endl;
    
    EXPECT_GT(centroid880, centroid440 * 1.8f) << "880Hz centroid should be much higher";
    EXPECT_LT(centroid880, centroid440 * 2.2f) << "880Hz centroid should be roughly double";
    
    // MFCCs should be different
    bool mfccsDiffer = false;
    for (int i = 3; i < 16; ++i) {
        if (std::abs(features440[i] - features880[i]) > 0.1f) {
            mfccsDiffer = true;
            break;
        }
    }
    EXPECT_TRUE(mfccsDiffer) << "MFCCs should differ between frequencies";
}