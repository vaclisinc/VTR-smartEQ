#include "ProcessFeatureExtractor.h"
#include <juce_core/juce_core.h>
#include <sstream>

ProcessFeatureExtractor::ProcessFeatureExtractor()
    : processManager(std::make_unique<PythonProcessManager>())
{
}

ProcessFeatureExtractor::~ProcessFeatureExtractor()
{
    shutdown();
}

bool ProcessFeatureExtractor::initialize()
{
    if (initialized)
        return true;
    
    DBG("Initializing ProcessFeatureExtractor...");
    
    if (!processManager->initialize())
    {
        lastError_ = "Failed to initialize Python process: " + processManager->getLastError().toStdString();
        DBG(lastError_);
        return false;
    }
    
    initialized = true;
    DBG("ProcessFeatureExtractor initialized successfully");
    return true;
}

std::vector<float> ProcessFeatureExtractor::extractFeatures(const std::vector<float>& audioData, 
                                                           double sampleRate)
{
    DBG("ProcessFeatureExtractor::extractFeatures called with " << audioData.size() << " samples");
    
    if (!initialized)
    {
        lastError_ = "Feature extraction failed: ProcessFeatureExtractor not initialized";
        DBG(lastError_);
        return std::vector<float>(17, 0.0f);
    }
    
    DBG("ProcessFeatureExtractor: Calling processManager->extractFeatures...");
    auto features = processManager->extractFeatures(audioData, sampleRate);
    DBG("ProcessFeatureExtractor: extractFeatures returned " << features.size() << " features");
    
    return features;
}

bool ProcessFeatureExtractor::isReady() const
{
    return initialized && processManager && processManager->isRunning();
}

void ProcessFeatureExtractor::shutdown()
{
    if (processManager)
    {
        processManager->shutdown();
    }
    initialized = false;
}

std::string ProcessFeatureExtractor::getDiagnosticInfo() const
{
    std::stringstream info;
    info << "Feature Extractor: " << getImplementationName() << "\n";
    info << "Status: " << (initialized ? "Initialized" : "Not Initialized") << "\n";
    
    if (processManager)
    {
        info << "Process Running: " << (processManager->isRunning() ? "YES" : "NO") << "\n";
        
        auto lastError = processManager->getLastError();
        if (lastError.isNotEmpty())
        {
            info << "Last Error: " << lastError.toStdString() << "\n";
        }
        
        // Get executable path
        auto bundlePath = juce::File::getSpecialLocation(juce::File::currentApplicationFile);
        juce::File resourcesDir;
        if (bundlePath.getFileExtension() == ".vst3" || bundlePath.getFileExtension() == ".component")
        {
            resourcesDir = bundlePath.getChildFile("Contents").getChildFile("Resources");
        }
        else
        {
            resourcesDir = bundlePath.getParentDirectory().getParentDirectory()
                                     .getChildFile("Resources");
        }
        
        auto extractorsDir = resourcesDir.getChildFile("FeatureExtractors");
        juce::String executableName;
        
#if JUCE_MAC
    #if JUCE_ARCH_ARM64
        executableName = "feature_extractor_macos_arm64";
    #else
        executableName = "feature_extractor_macos_x64";
    #endif
#elif JUCE_WINDOWS
        executableName = "feature_extractor_windows.exe";
#endif
        
        auto executablePath = extractorsDir.getChildFile(executableName);
        info << "Executable Path: " << executablePath.getFullPathName().toStdString() << "\n";
        info << "Executable Exists: " << (executablePath.exists() ? "YES" : "NO") << "\n";
    }
    
    return info.str();
}