#include "FeatureExtractor.h"
#include <iostream>

FeatureExtractor::FeatureExtractor()
    : sampleRate_(44100.0)
    , fftSize_(512)
    , isInitialized_(false)
    , pythonExtractor_(nullptr)
{
}

FeatureExtractor::~FeatureExtractor() = default;

void FeatureExtractor::initialize(double sampleRate, int fftSize)
{
    sampleRate_ = sampleRate;
    fftSize_ = fftSize;
    
    // Don't initialize Python yet - use lazy initialization
    // This prevents crashes during DAW plugin scanning
    isInitialized_ = true; // Mark as initialized, but Python will be loaded on first use
}

void FeatureExtractor::ensurePythonInitialized()
{
    if (!pythonExtractor_)
    {
        pythonExtractor_ = std::make_unique<PythonFeatureExtractor>();
        if (!pythonExtractor_->initialize())
        {
            pythonExtractor_.reset();
        }
    }
}

std::vector<float> FeatureExtractor::extractFeatures(const std::vector<float>& audioData)
{
    if (!isInitialized_)
    {
        return std::vector<float>(FEATURE_VECTOR_SIZE, 0.0f);
    }
    
    ensurePythonInitialized();
    
    if (!pythonExtractor_)
    {
        return std::vector<float>(FEATURE_VECTOR_SIZE, 0.0f);
    }
    
    return pythonExtractor_->extractFeatures(audioData, sampleRate_);
}

std::vector<float> FeatureExtractor::extractMFCC(const std::vector<float>& audioData, int numCoeffs)
{
    if (!isInitialized_)
    {
        return std::vector<float>(numCoeffs, 0.0f);
    }
    
    ensurePythonInitialized();
    
    if (!pythonExtractor_)
    {
        return std::vector<float>(numCoeffs, 0.0f);
    }
    
    // Extract full features and return just the MFCC coefficients
    auto features = pythonExtractor_->extractFeatures(audioData, sampleRate_);
    if (features.size() >= 16)
    {
        // MFCCs are at indices 3-15
        return std::vector<float>(features.begin() + 3, features.begin() + 3 + numCoeffs);
    }
    
    return std::vector<float>(numCoeffs, 0.0f);
}

float FeatureExtractor::extractSpectralCentroid(const std::vector<float>& audioData)
{
    if (!isInitialized_ || !pythonExtractor_)
    {
        return 0.0f;
    }
    
    auto features = pythonExtractor_->extractFeatures(audioData, sampleRate_);
    return features.size() > 0 ? features[0] : 0.0f;
}

float FeatureExtractor::extractSpectralBandwidth(const std::vector<float>& audioData)
{
    if (!isInitialized_ || !pythonExtractor_)
    {
        return 0.0f;
    }
    
    auto features = pythonExtractor_->extractFeatures(audioData, sampleRate_);
    return features.size() > 1 ? features[1] : 0.0f;
}

float FeatureExtractor::extractSpectralRolloff(const std::vector<float>& audioData, float rolloffPercent)
{
    if (!isInitialized_ || !pythonExtractor_)
    {
        return 0.0f;
    }
    
    auto features = pythonExtractor_->extractFeatures(audioData, sampleRate_);
    return features.size() > 2 ? features[2] : 0.0f;
}

float FeatureExtractor::extractRMSEnergy(const std::vector<float>& audioData)
{
    if (!isInitialized_ || !pythonExtractor_)
    {
        return 0.0f;
    }
    
    auto features = pythonExtractor_->extractFeatures(audioData, sampleRate_);
    return features.size() > 16 ? features[16] : 0.0f;
}

std::vector<float> FeatureExtractor::loadAudioFile(const std::string& filePath, double targetSampleRate)
{
    // This is a static utility method that doesn't need Python
    // For now, return empty vector - could implement using JUCE if needed
    return std::vector<float>();
}