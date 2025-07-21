#pragma once

#include "FeatureExtractorBase.h"
#include "PythonProcessManager.h"
#include <memory>

/**
 * Feature extractor that uses external Python process
 */
class ProcessFeatureExtractor : public FeatureExtractorBase
{
public:
    ProcessFeatureExtractor();
    ~ProcessFeatureExtractor() override;
    
    bool initialize() override;
    
    std::vector<float> extractFeatures(const std::vector<float>& audioData, 
                                      double sampleRate) override;
    
    bool isReady() const override;
    
    const char* getImplementationName() const override { return "ExternalProcess"; }
    
    void shutdown() override;
    
    std::string getDiagnosticInfo() const override;
    
    std::string getLastError() const override { return lastError_; }
    
private:
    std::unique_ptr<PythonProcessManager> processManager;
    bool initialized = false;
    mutable std::string lastError_;
};