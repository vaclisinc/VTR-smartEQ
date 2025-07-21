#pragma once

#include <vector>
#include <memory>

/**
 * Base interface for feature extraction
 * Allows switching between embedded Python and external process
 */
class FeatureExtractorBase
{
public:
    virtual ~FeatureExtractorBase() = default;
    
    /** Initialize the feature extractor */
    virtual bool initialize() = 0;
    
    /** Extract feature vector from audio data */
    virtual std::vector<float> extractFeatures(const std::vector<float>& audioData, 
                                              double sampleRate) = 0;
    
    /** Check if extractor is ready */
    virtual bool isReady() const = 0;
    
    /** Get implementation name for debugging */
    virtual const char* getImplementationName() const = 0;
    
    /** Shutdown and cleanup */
    virtual void shutdown() = 0;
    
    /** Get diagnostic information about the current extractor */
    virtual std::string getDiagnosticInfo() const = 0;
    
    /** Get last error message */
    virtual std::string getLastError() const = 0;
    
    /** Feature extraction mode */
    enum class Mode
    {
        EmbeddedPython,    // Current approach with embedded Python
        ExternalProcess,   // New approach with PyInstaller executable
        Auto              // Automatically choose best available
    };
    
    /** Factory method to create appropriate extractor */
    static std::unique_ptr<FeatureExtractorBase> create(Mode mode = Mode::Auto);
};