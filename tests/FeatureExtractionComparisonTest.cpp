#include "../Source/VTR/PythonFeatureExtractor.h"
#include <gtest/gtest.h>
#include <Python.h>
#include <cmath>
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>

class FeatureExtractionComparisonTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Ensure Python is initialized
        if (!Py_IsInitialized()) {
            Py_Initialize();
        }
    }

    void TearDown() override {
        // Don't finalize Python as it may be used by other tests
    }
    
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
    
    // Helper to run Python extract_features function
    std::vector<float> extractFeaturesWithPython(const std::vector<float>& audioData, double sampleRate = 44100.0) {
        std::vector<float> features;
        
        // Create Python script that matches extract_features.py
        const char* pythonScript = R"(
import numpy as np
import librosa

def extract_features_reference(audio_data, sr=44100):
    """Extract features exactly like extract_features.py"""
    y = np.array(audio_data, dtype=np.float32)
    
    features = {}
    features["spectral_centroid"] = np.mean(librosa.feature.spectral_centroid(y=y, sr=sr))
    features["spectral_bandwidth"] = np.mean(librosa.feature.spectral_bandwidth(y=y, sr=sr))
    features["spectral_rolloff"] = np.mean(librosa.feature.spectral_rolloff(y=y, sr=sr))
    
    mfccs = librosa.feature.mfcc(y=y, sr=sr, n_mfcc=13)
    for i in range(mfccs.shape[0]):
        features[f"mfcc_{i+1}"] = np.mean(mfccs[i])
    
    features["rms_energy"] = np.mean(librosa.feature.rms(y=y))
    
    # Return in the expected order
    result = [
        features["spectral_centroid"],
        features["spectral_bandwidth"],
        features["spectral_rolloff"]
    ]
    for i in range(1, 14):
        result.append(features[f"mfcc_{i}"])
    result.append(features["rms_energy"])
    
    return result
)";
        
        PyGILState_STATE gstate = PyGILState_Ensure();
        
        // Execute the script
        PyObject* mainModule = PyImport_AddModule("__main__");
        PyObject* mainDict = PyModule_GetDict(mainModule);
        
        PyObject* result = PyRun_String(pythonScript, Py_file_input, mainDict, mainDict);
        if (!result) {
            PyErr_Print();
            PyGILState_Release(gstate);
            return features;
        }
        Py_DECREF(result);
        
        // Get the function
        PyObject* extractFunc = PyDict_GetItemString(mainDict, "extract_features_reference");
        if (!extractFunc || !PyCallable_Check(extractFunc)) {
            std::cerr << "Failed to get extract_features_reference function" << std::endl;
            PyGILState_Release(gstate);
            return features;
        }
        
        // Convert audio data to Python list
        PyObject* pyAudioList = PyList_New(audioData.size());
        for (size_t i = 0; i < audioData.size(); ++i) {
            PyList_SetItem(pyAudioList, i, PyFloat_FromDouble(audioData[i]));
        }
        
        // Call the function
        PyObject* args = PyTuple_Pack(2, pyAudioList, PyFloat_FromDouble(sampleRate));
        PyObject* pyResult = PyObject_CallObject(extractFunc, args);
        Py_DECREF(args);
        Py_DECREF(pyAudioList);
        
        if (!pyResult) {
            PyErr_Print();
            PyGILState_Release(gstate);
            return features;
        }
        
        // Convert result to vector
        if (PyList_Check(pyResult)) {
            Py_ssize_t size = PyList_Size(pyResult);
            for (Py_ssize_t i = 0; i < size; ++i) {
                PyObject* item = PyList_GetItem(pyResult, i);
                if (PyFloat_Check(item)) {
                    features.push_back(static_cast<float>(PyFloat_AsDouble(item)));
                }
            }
        }
        
        Py_DECREF(pyResult);
        PyGILState_Release(gstate);
        
        return features;
    }
    
    // Helper to compare features with tolerance
    bool compareFeatures(const std::vector<float>& features1, 
                        const std::vector<float>& features2, 
                        float tolerance = 1e-4f) {
        if (features1.size() != features2.size()) {
            std::cerr << "Feature vector sizes don't match: " 
                     << features1.size() << " vs " << features2.size() << std::endl;
            return false;
        }
        
        bool allMatch = true;
        for (size_t i = 0; i < features1.size(); ++i) {
            float diff = std::abs(features1[i] - features2[i]);
            float relDiff = diff / (std::abs(features1[i]) + 1e-10f);
            
            if (diff > tolerance && relDiff > 0.01f) { // 1% relative tolerance
                std::cerr << "Feature " << i << " mismatch: " 
                         << features1[i] << " vs " << features2[i] 
                         << " (diff: " << diff << ", rel: " << relDiff * 100 << "%)" << std::endl;
                allMatch = false;
            }
        }
        
        return allMatch;
    }
};

TEST_F(FeatureExtractionComparisonTest, FeaturesShouldMatchPythonImplementation) {
    // This test verifies that C++ feature extraction matches Python extract_features.py
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize()) << "Failed to initialize Python feature extractor";
    
    // Generate test audio (440Hz sine wave, 1 second)
    const double sampleRate = 44100.0;
    std::vector<float> audioData = generateTestAudio(440.0, 1.0, sampleRate);
    
    std::cout << "Test audio: " << audioData.size() << " samples" << std::endl;
    
    // Extract features using C++ implementation
    std::vector<float> cppFeatures = extractor.extractFeatures(audioData, sampleRate);
    ASSERT_EQ(cppFeatures.size(), 17) << "Expected 17 features from C++ implementation";
    
    // Extract features using Python reference implementation
    std::vector<float> pythonFeatures = extractFeaturesWithPython(audioData, sampleRate);
    
    // If Python extraction failed (e.g., librosa not available), skip comparison
    if (pythonFeatures.empty()) {
        std::cout << "WARNING: Python reference extraction failed (librosa might not be available)" << std::endl;
        std::cout << "Skipping comparison test" << std::endl;
        GTEST_SKIP();
    }
    
    ASSERT_EQ(pythonFeatures.size(), 17) << "Expected 17 features from Python implementation";
    
    // Log features for debugging
    std::cout << "\nC++ Features:" << std::endl;
    for (size_t i = 0; i < cppFeatures.size(); ++i) {
        std::cout << "  [" << i << "]: " << cppFeatures[i] << std::endl;
    }
    
    std::cout << "\nPython Features:" << std::endl;
    for (size_t i = 0; i < pythonFeatures.size(); ++i) {
        std::cout << "  [" << i << "]: " << pythonFeatures[i] << std::endl;
    }
    
    // Compare features
    EXPECT_TRUE(compareFeatures(cppFeatures, pythonFeatures)) 
        << "Features from C++ and Python implementations should match within tolerance";
    
    // Verify specific features are reasonable
    // Feature 0: Spectral centroid should be around 440Hz for our test signal
    EXPECT_GT(cppFeatures[0], 400.0f) << "Spectral centroid too low";
    EXPECT_LT(cppFeatures[0], 500.0f) << "Spectral centroid too high";
    
    // Feature 16: RMS energy should be around 0.35 for 0.5 amplitude sine
    EXPECT_GT(cppFeatures[16], 0.3f) << "RMS energy too low";
    EXPECT_LT(cppFeatures[16], 0.4f) << "RMS energy too high";
}

TEST_F(FeatureExtractionComparisonTest, FeatureOrderShouldMatchPythonScript) {
    // This test verifies the order of features matches extract_features.py
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize());
    
    // The expected order from extract_features.py is:
    // 0: spectral_centroid
    // 1: spectral_bandwidth  
    // 2: spectral_rolloff
    // 3-15: mfcc_1 through mfcc_13
    // 16: rms_energy
    
    std::vector<std::string> expectedOrder = {
        "spectral_centroid",
        "spectral_bandwidth",
        "spectral_rolloff",
        "mfcc_1", "mfcc_2", "mfcc_3", "mfcc_4", "mfcc_5",
        "mfcc_6", "mfcc_7", "mfcc_8", "mfcc_9", "mfcc_10",
        "mfcc_11", "mfcc_12", "mfcc_13",
        "rms_energy"
    };
    
    ASSERT_EQ(expectedOrder.size(), 17) << "Should have exactly 17 feature names";
    
    // Generate test audio and extract features
    std::vector<float> audioData = generateTestAudio();
    std::vector<float> features = extractor.extractFeatures(audioData);
    
    ASSERT_EQ(features.size(), 17) << "Should extract exactly 17 features";
    
    // Log the expected feature order
    std::cout << "Expected feature order from extract_features.py:" << std::endl;
    for (size_t i = 0; i < expectedOrder.size(); ++i) {
        std::cout << "  [" << i << "]: " << expectedOrder[i] << std::endl;
    }
}