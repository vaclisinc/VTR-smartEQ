/**
 * Debug test to compare C++ VTR implementation with Python
 * Shows all intermediate values during prediction
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <iomanip>
#include "../Source/VTR/VTRNetwork.h"
#include <juce_core/juce_core.h>

void printVector(const std::string& name, const std::vector<float>& vec, int maxElements = 10)
{
    std::cout << name << " (size=" << vec.size() << "):" << std::endl;
    int numToPrint = std::min((int)vec.size(), maxElements);
    
    for (int i = 0; i < numToPrint; ++i)
    {
        std::cout << "  [" << std::setw(2) << i << "] " 
                  << std::fixed << std::setprecision(6) << vec[i] << std::endl;
    }
    
    if (vec.size() > maxElements)
    {
        std::cout << "  ... (" << (vec.size() - maxElements) << " more elements)" << std::endl;
    }
}

void printStats(const std::string& name, const std::vector<float>& vec)
{
    if (vec.empty()) return;
    
    float min = vec[0], max = vec[0], sum = 0.0f;
    int zeros = 0;
    
    for (float val : vec)
    {
        min = std::min(min, val);
        max = std::max(max, val);
        sum += val;
        if (val == 0.0f) zeros++;
    }
    
    float mean = sum / vec.size();
    
    std::cout << name << " stats:" << std::endl;
    std::cout << "  Min: " << std::fixed << std::setprecision(6) << min
              << ", Max: " << max << ", Mean: " << mean;
    if (zeros > 0)
    {
        std::cout << ", Zeros: " << zeros;
    }
    std::cout << std::endl;
}

// Custom VTRNetwork class that exposes internals for debugging
class DebugVTRNetwork : public VTRNetwork
{
public:
    std::vector<float> debugPredict(const std::vector<float>& features)
    {
        std::cout << "\n=== C++ VTRNetwork::predict Debug ===" << std::endl;
        
        if (!isModelLoaded())
        {
            std::cout << "ERROR: Model not loaded!" << std::endl;
            return {};
        }
        
        // Step 1: Show raw features
        std::cout << "\n=== Step 1: Raw Features ===" << std::endl;
        printVector("Raw features", features, 17);
        
        // Step 2: Normalize features
        std::cout << "\n=== Step 2: Normalization ===" << std::endl;
        auto normalized = normalizeFeatures(features);
        printVector("Normalized features", normalized, 17);
        
        // Check for clamping
        int clampedCount = 0;
        for (float val : normalized)
        {
            if (val <= -3.0f || val >= 3.0f) clampedCount++;
        }
        if (clampedCount > 0)
        {
            std::cout << "WARNING: " << clampedCount << " features were clamped!" << std::endl;
        }
        
        // Now we need to manually do the forward pass to see internals
        // Since the base class hides the layers, we'll call predict and show the result
        std::cout << "\n=== Forward Pass ===" << std::endl;
        std::cout << "(Note: C++ implementation hides layer internals)" << std::endl;
        
        // Call the actual predict method
        auto output = predict(features);
        
        std::cout << "\n=== Final Output ===" << std::endl;
        const char* bands[] = {"80Hz", "240Hz", "2500Hz", "4000Hz", "10000Hz"};
        for (size_t i = 0; i < output.size(); ++i)
        {
            std::cout << "  [" << i << "] " << std::setw(8) << bands[i] 
                      << ": " << std::fixed << std::setprecision(3) 
                      << output[i] << " dB" << std::endl;
        }
        
        return output;
    }
};

int main(int argc, char* argv[])
{
    std::cout << "=== VTR C++ Debug Test ===" << std::endl;
    
    // Load the JSON test data
    juce::File jsonFile("debug_intermediate_values.json");
    if (!jsonFile.existsAsFile())
    {
        std::cerr << "Error: debug_intermediate_values.json not found!" << std::endl;
        std::cerr << "Run debug_step_by_step_simple.py first!" << std::endl;
        return 1;
    }
    
    auto jsonText = jsonFile.loadFileAsString();
    auto json = juce::JSON::parse(jsonText);
    
    if (!json.isObject())
    {
        std::cerr << "Error: Invalid JSON!" << std::endl;
        return 1;
    }
    
    // Extract raw features
    std::vector<float> rawFeatures;
    auto featuresVar = json.getProperty("raw_features", {});
    if (featuresVar.isArray())
    {
        auto* featuresArray = featuresVar.getArray();
        for (int i = 0; i < featuresArray->size(); ++i)
        {
            rawFeatures.push_back(static_cast<float>(featuresArray->getUnchecked(i)));
        }
    }
    
    std::cout << "Loaded " << rawFeatures.size() << " features from JSON" << std::endl;
    
    // Create and load model
    DebugVTRNetwork network;
    
    juce::File modelFile("/Users/vaclis./Documents/project/VTR-plugin/vtr-model/exported_model/model_weights.json");
    juce::File scalerFile("/Users/vaclis./Documents/project/VTR-plugin/vtr-model/exported_model/scaler_params.json");
    
    if (!network.loadModel(modelFile, scalerFile))
    {
        std::cerr << "Error: Failed to load model!" << std::endl;
        return 1;
    }
    
    std::cout << "Model loaded successfully" << std::endl;
    
    // Run prediction with debug output
    auto predictions = network.debugPredict(rawFeatures);
    
    // Compare with expected
    std::cout << "\n=== Comparison with Python ===" << std::endl;
    
    auto expectedVar = json.getProperty("expected_output", {});
    if (expectedVar.isArray())
    {
        auto* expectedArray = expectedVar.getArray();
        const char* bands[] = {"80Hz", "240Hz", "2500Hz", "4000Hz", "10000Hz"};
        
        std::cout << "\nExpected vs Actual:" << std::endl;
        for (int i = 0; i < std::min((int)predictions.size(), expectedArray->size()); ++i)
        {
            float expected = static_cast<float>(expectedArray->getUnchecked(i));
            float actual = predictions[i];
            float diff = std::abs(expected - actual);
            
            std::cout << "  " << std::setw(8) << bands[i] << ": "
                      << "Expected " << std::fixed << std::setprecision(3) << expected
                      << ", Got " << actual
                      << ", Diff: " << std::setprecision(6) << diff << std::endl;
        }
    }
    
    return 0;
}