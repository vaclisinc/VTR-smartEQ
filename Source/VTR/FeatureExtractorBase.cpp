#include "FeatureExtractorBase.h"
#include "ProcessFeatureExtractor.h"
#include "PythonFeatureExtractor.h"
#include <juce_core/juce_core.h>

std::unique_ptr<FeatureExtractorBase> FeatureExtractorBase::create(Mode mode)
{
    // Check if we should auto-detect
    if (mode == Mode::Auto)
    {
        // Check if external executable exists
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
        
        // Check for platform-specific executable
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
        
        if (executablePath.exists())
        {
            DBG("=== FEATURE EXTRACTOR SELECTION ===");
            DBG("Found external feature extractor at: " << executablePath.getFullPathName());
            DBG("Using: ProcessFeatureExtractor (External Python Process)");
            mode = Mode::ExternalProcess;
        }
        else
        {
            DBG("=== FEATURE EXTRACTOR SELECTION ===");
            DBG("External feature extractor not found at: " << executablePath.getFullPathName());
            DBG("Using: PythonFeatureExtractor (Embedded Python)");
            mode = Mode::EmbeddedPython;
        }
    }
    
    // Create appropriate implementation
    std::unique_ptr<FeatureExtractorBase> extractor;
    
    switch (mode)
    {
        case Mode::ExternalProcess:
            DBG("Creating ProcessFeatureExtractor instance...");
            extractor = std::make_unique<ProcessFeatureExtractor>();
            break;
            
        case Mode::EmbeddedPython:
            DBG("Creating PythonFeatureExtractor instance...");
            extractor = std::make_unique<PythonFeatureExtractor>();
            break;
            
        case Mode::Auto:
            // Should never reach here after auto-detection above
            jassertfalse;
            DBG("WARNING: Auto mode should have been resolved!");
            extractor = std::make_unique<PythonFeatureExtractor>();
            break;
    }
    
    // Log diagnostic info after creation
    if (extractor)
    {
        DBG("Feature Extractor created successfully");
        DBG("\n" << extractor->getDiagnosticInfo());
    }
    
    return extractor;
}