#include "../Source/VTR/PythonFeatureExtractor.h"
#include <gtest/gtest.h>
#include <Python.h>
#include <cmath>
#include <vector>
#include <iostream>

class PythonFeatureExtractorTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Ensure Python is not already initialized
        if (Py_IsInitialized()) {
            Py_Finalize();
        }
    }

    void TearDown() override {
        if (Py_IsInitialized()) {
            Py_Finalize();
        }
    }
};

TEST_F(PythonFeatureExtractorTest, PythonRuntimeShouldHaveAbcModule) {
    // This test verifies that the Python runtime has the abc module available
    // which is essential for Python initialization
    
    PythonFeatureExtractor extractor;
    
    // The initialization should not crash
    bool initialized = false;
    EXPECT_NO_THROW({
        initialized = extractor.initialize();
    });
    
    // After initialization, Python should be initialized
    EXPECT_TRUE(initialized);
    EXPECT_TRUE(Py_IsInitialized());
    
    // The abc module should be importable
    // Acquire GIL before Python API calls
    PyGILState_STATE gstate = PyGILState_Ensure();
    
    PyObject* abc_module = PyImport_ImportModule("abc");
    EXPECT_NE(abc_module, nullptr) << "Failed to import 'abc' module - this is required for Python's standard library initialization";
    
    if (abc_module) {
        Py_DECREF(abc_module);
    }
    
    PyGILState_Release(gstate);
}

TEST_F(PythonFeatureExtractorTest, PythonRuntimeShouldHaveAllCoreModules) {
    // List of core modules that must be present for Python to function
    const char* core_modules[] = {
        "abc",
        "io", 
        "os",
        "sys",
        "importlib",
        "encodings",
        "_weakref",
        "_thread",
        "_warnings",
        "_io",
        "builtins"
    };
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize());
    ASSERT_TRUE(Py_IsInitialized());
    
    // Acquire GIL before Python API calls
    PyGILState_STATE gstate = PyGILState_Ensure();
    
    for (const char* module_name : core_modules) {
        PyObject* module = PyImport_ImportModule(module_name);
        EXPECT_NE(module, nullptr) << "Failed to import core module: " << module_name;
        
        if (module) {
            Py_DECREF(module);
        }
    }
    
    PyGILState_Release(gstate);
}

TEST_F(PythonFeatureExtractorTest, FeatureExtractionShouldReturnNonZeroValues) {
    // This test verifies that feature extraction returns non-zero values
    // for valid audio data
    
    PythonFeatureExtractor extractor;
    ASSERT_TRUE(extractor.initialize()) << "Failed to initialize Python feature extractor";
    
    // Create a simple sine wave as test audio (440Hz A note)
    const double sampleRate = 44100.0;
    const double frequency = 440.0;
    const double duration = 0.1; // 100ms
    const size_t numSamples = static_cast<size_t>(sampleRate * duration);
    
    std::vector<float> audioData;
    audioData.reserve(numSamples);
    
    // Generate sine wave
    for (size_t i = 0; i < numSamples; ++i) {
        double t = static_cast<double>(i) / sampleRate;
        float sample = static_cast<float>(0.5 * std::sin(2.0 * M_PI * frequency * t));
        audioData.push_back(sample);
    }
    
    // Extract features
    std::vector<float> features = extractor.extractFeatures(audioData, sampleRate);
    
    // Verify we got the expected number of features (17)
    ASSERT_EQ(features.size(), 17) << "Expected 17 features from VTR model";
    
    // Verify at least some features are non-zero
    bool hasNonZeroFeatures = false;
    for (size_t i = 0; i < features.size(); ++i) {
        if (std::abs(features[i]) > 1e-6) {
            hasNonZeroFeatures = true;
            break;
        }
    }
    
    EXPECT_TRUE(hasNonZeroFeatures) << "All features are zero - feature extraction is not working properly";
    
    // Log features for debugging
    std::cout << "Extracted features: ";
    for (size_t i = 0; i < features.size(); ++i) {
        std::cout << features[i] << " ";
    }
    std::cout << std::endl;
    
    // Verify specific features are reasonable
    // Feature 0: Spectral centroid should be around 440Hz
    EXPECT_GT(features[0], 0.0f) << "Spectral centroid should be positive";
    
    // Feature 1: Spectral bandwidth should be positive
    EXPECT_GT(features[1], 0.0f) << "Spectral bandwidth should be positive";
    
    // Feature 16: RMS energy should be positive
    EXPECT_GT(features[16], 0.0f) << "RMS energy should be positive for non-silent audio";
}