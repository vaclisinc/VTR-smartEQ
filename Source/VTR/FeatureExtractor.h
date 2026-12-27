#pragma once

#include <vector>
#include <memory>
#include "PythonFeatureExtractor.h"

/**
 * Feature extraction class for VTR audio processing
 * Uses Python librosa backend for 100% model compatibility
 */
class FeatureExtractor
{
public:
    
    FeatureExtractor();
    ~FeatureExtractor();
    
    // Initialize with processing parameters
    void initialize(double sampleRate, int fftSize = 512);
    
    // Extract complete feature vector (17 dimensions)
    // Order: [spectral_centroid, spectral_bandwidth, spectral_rolloff, mfcc_1...mfcc_13, rms_energy]
    std::vector<float> extractFeatures(const std::vector<float>& audioData);
    
    // Individual feature extraction methods
    std::vector<float> extractMFCC(const std::vector<float>& audioData, int numCoeffs = 13);
    float extractSpectralCentroid(const std::vector<float>& audioData);
    float extractSpectralBandwidth(const std::vector<float>& audioData);
    float extractSpectralRolloff(const std::vector<float>& audioData, float rolloffPercent = 0.85f);
    float extractRMSEnergy(const std::vector<float>& audioData);
    
    // Utility method for loading audio files
    static std::vector<float> loadAudioFile(const std::string& filePath, double targetSampleRate = 44100.0);
    
private:
    // Helper to ensure Python is initialized on first use
    void ensurePythonInitialized();
    
    // Processing parameters
    double sampleRate_;
    int fftSize_;
    bool isInitialized_;
    
    // Python librosa backend
    std::unique_ptr<PythonFeatureExtractor> pythonExtractor_;
    
    // Constants
    static constexpr int NUM_MFCC_COEFFS = 13;
    static constexpr int NUM_MEL_FILTERS = 26;
    static constexpr int FEATURE_VECTOR_SIZE = 17;
};