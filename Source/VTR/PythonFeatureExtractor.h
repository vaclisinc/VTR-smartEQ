#pragma once

#include "FeatureExtractorBase.h"
#include <vector>
#include <string>
#include <memory>

// Forward declaration to avoid Python.h in header
struct _object;
typedef _object PyObject;

class PythonFeatureExtractor : public FeatureExtractorBase
{
public:
    PythonFeatureExtractor();
    ~PythonFeatureExtractor() override;
    
    // FeatureExtractorBase interface
    bool initialize() override;
    std::vector<float> extractFeatures(const std::vector<float>& audioData, 
                                      double sampleRate) override;
    bool isReady() const override { return pythonInitialized_; }
    const char* getImplementationName() const override { return "EmbeddedPython"; }
    void shutdown() override { cleanup(); }
    std::string getDiagnosticInfo() const override;
    std::string getLastError() const override { return lastError_; }
    
    // Additional cleanup method
    void cleanup();
    
    // Individual feature extraction (for compatibility)
    float extractSpectralCentroid(const std::vector<float>& audioData, double sampleRate = 44100.0);
    float extractSpectralBandwidth(const std::vector<float>& audioData, double sampleRate = 44100.0);
    float extractSpectralRolloff(const std::vector<float>& audioData, double sampleRate = 44100.0);
    std::vector<float> extractMFCC(const std::vector<float>& audioData, int numCoeffs = 13, double sampleRate = 44100.0);
    float extractRMSEnergy(const std::vector<float>& audioData, double sampleRate = 44100.0);
    
    bool isInitialized() const { return pythonInitialized_; }
    
private:
    bool initializePython();
    PyObject* convertAudioDataToPython(const std::vector<float>& audioData);
    std::vector<float> convertPythonToVector(PyObject* pyList);
    float convertPythonToFloat(PyObject* pyFloat);
    
    bool pythonInitialized_;
    PyObject* pModule_;           // Python module
    PyObject* pExtractFeatures_;  // extract_features function
    PyObject* pExtractCentroid_;  // extract_spectral_centroid function
    PyObject* pExtractBandwidth_; // extract_spectral_bandwidth function
    PyObject* pExtractRolloff_;   // extract_spectral_rolloff function
    PyObject* pExtractMFCC_;      // extract_mfcc function
    PyObject* pExtractRMS_;       // extract_rms function
    
    // Constants matching librosa defaults
    static constexpr int HOP_LENGTH = 512;
    static constexpr int N_FFT = 2048;
    static constexpr int N_MELS = 128;
    static constexpr int N_MFCC = 13;
    
    // Error tracking
    mutable std::string lastError_;
};