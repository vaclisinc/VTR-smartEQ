/**
 * Test program to compare C++ model predictions against Python reference
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <iomanip>
#include "../Source/VTR/FeatureExtractorBase.h"
#include "../Source/VTR/VTRNetwork.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>

class TestApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "VTR Model Test"; }
    const juce::String getApplicationVersion() override { return "1.0"; }
    
    void initialise(const juce::String& commandLine) override
    {
        // Initialize audio format manager
        audioFormatManager.registerBasicFormats();
        
        // Test audio file
        const juce::String audioPath = "/Users/vaclis./Documents/project/vtr/audio_samples/reaper/processed/01_eq_loshelf_12_bell1_12_bell2_12_bell3_12_hishelf_-12.wav";
        
        std::cout << "=== C++ VTR Model Prediction Test ===" << std::endl;
        std::cout << "Audio file: " << audioPath << std::endl;
        
        // Load audio file
        juce::File audioFile(audioPath);
        if (!audioFile.existsAsFile())
        {
            std::cerr << "Error: Audio file not found!" << std::endl;
            quit();
            return;
        }
        
        std::unique_ptr<juce::AudioFormatReader> reader(audioFormatManager.createReaderFor(audioFile));
        if (!reader)
        {
            std::cerr << "Error: Could not create audio reader!" << std::endl;
            quit();
            return;
        }
        
        // Read audio data
        const int numChannels = reader->numChannels;
        const int numSamples = (int)reader->lengthInSamples;
        const double sampleRate = reader->sampleRate;
        
        juce::AudioBuffer<float> audioBuffer(numChannels, numSamples);
        reader->read(&audioBuffer, 0, numSamples, 0, true, true);
        
        // Convert to mono if stereo
        std::vector<float> audioData;
        audioData.reserve(numSamples);
        
        for (int i = 0; i < numSamples; ++i)
        {
            float sample = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
            {
                sample += audioBuffer.getSample(ch, i);
            }
            audioData.push_back(sample / numChannels);
        }
        
        std::cout << "Audio loaded: " << numSamples << " samples, " << sampleRate << " Hz" << std::endl;
        std::cout << std::endl;
        
        // Create feature extractor
        auto featureExtractor = FeatureExtractorBase::create();
        if (!featureExtractor)
        {
            std::cerr << "Error: Could not create feature extractor!" << std::endl;
            quit();
            return;
        }
        
        if (!featureExtractor->initialize())
        {
            std::cerr << "Error: Could not initialize feature extractor!" << std::endl;
            quit();
            return;
        }
        
        std::cout << "Feature extractor: " << featureExtractor->getImplementationName() << std::endl;
        std::cout << std::endl;
        
        // Extract features
        std::cout << "Extracting features..." << std::endl;
        auto features = featureExtractor->extractFeatures(audioData, sampleRate);
        
        std::cout << "Raw features:" << std::endl;
        const char* featureNames[] = {
            "spectral_centroid", "spectral_bandwidth", "spectral_rolloff",
            "mfcc_0", "mfcc_1", "mfcc_2", "mfcc_3", "mfcc_4", "mfcc_5",
            "mfcc_6", "mfcc_7", "mfcc_8", "mfcc_9", "mfcc_10", "mfcc_11",
            "mfcc_12", "rms_energy"
        };
        
        for (size_t i = 0; i < features.size(); ++i)
        {
            std::cout << "  [" << std::setw(2) << i << "] " 
                      << std::setw(20) << std::left << featureNames[i] 
                      << ": " << std::setw(12) << std::fixed << std::setprecision(6) 
                      << features[i] << std::endl;
        }
        std::cout << std::endl;
        
        // Load and run model
        juce::File modelFile("/Users/vaclis./Documents/project/VTR-plugin/vtr-model/exported_model/model_weights.json");
        juce::File scalerFile("/Users/vaclis./Documents/project/VTR-plugin/vtr-model/exported_model/scaler_params.json");
        
        VTRNetwork network;
        if (!network.loadModel(modelFile, scalerFile))
        {
            std::cerr << "Error: Could not load model!" << std::endl;
            quit();
            return;
        }
        
        std::cout << "Model loaded successfully" << std::endl;
        
        // Get normalized features for comparison
        auto normalizedFeatures = network.normalizeFeatures(features);
        std::cout << "Normalized features:" << std::endl;
        for (size_t i = 0; i < normalizedFeatures.size(); ++i)
        {
            std::cout << "  [" << std::setw(2) << i << "] " 
                      << std::setw(20) << std::left << featureNames[i] 
                      << ": " << std::setw(12) << std::fixed << std::setprecision(6) 
                      << normalizedFeatures[i] << std::endl;
        }
        std::cout << std::endl;
        
        // Run prediction
        auto predictions = network.predict(features);
        
        std::cout << "Final predictions (EQ gains in dB):" << std::endl;
        const char* eqBands[] = {"80Hz", "240Hz", "2500Hz", "4000Hz", "10000Hz"};
        for (size_t i = 0; i < predictions.size(); ++i)
        {
            std::cout << "  " << std::setw(8) << std::left << eqBands[i] 
                      << ": " << std::setw(8) << std::fixed << std::setprecision(3) 
                      << predictions[i] << " dB" << std::endl;
        }
        std::cout << std::endl;
        
        // Save results for comparison
        saveResults(features, normalizedFeatures, predictions);
        
        quit();
    }
    
    void shutdown() override {}
    
private:
    juce::AudioFormatManager audioFormatManager;
    
    void saveResults(const std::vector<float>& rawFeatures,
                     const std::vector<float>& normalizedFeatures,
                     const std::vector<float>& predictions)
    {
        juce::var result;
        result.getDynamicObject()->setProperty("raw_features", juce::Array<juce::var>(rawFeatures.begin(), rawFeatures.end()));
        result.getDynamicObject()->setProperty("normalized_features", juce::Array<juce::var>(normalizedFeatures.begin(), normalizedFeatures.end()));
        result.getDynamicObject()->setProperty("predictions", juce::Array<juce::var>(predictions.begin(), predictions.end()));
        
        juce::File outputFile("cpp_prediction_results.json");
        outputFile.replaceWithText(juce::JSON::toString(result));
        
        std::cout << "Results saved to: " << outputFile.getFullPathName() << std::endl;
    }
};

START_JUCE_APPLICATION(TestApp)