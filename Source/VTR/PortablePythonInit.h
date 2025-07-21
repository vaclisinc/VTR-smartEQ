#pragma once
#include <string>
#include <juce_core/juce_core.h>

class PortablePythonInit
{
public:
    static std::string getPortablePythonPath()
    {
        #if JUCE_MAC
            // Get the plugin bundle path
            auto bundlePath = juce::File::getSpecialLocation(juce::File::currentApplicationFile);
            
            // For VST3/AU, navigate to Resources directory
            juce::File resourcesDir;
            if (bundlePath.getFileExtension() == ".vst3" || bundlePath.getFileExtension() == ".component")
            {
                resourcesDir = bundlePath.getChildFile("Contents").getChildFile("Resources");
            }
            else
            {
                // For development/testing
                resourcesDir = bundlePath.getParentDirectory().getChildFile("Resources");
            }
            
            auto pythonDir = resourcesDir.getChildFile("python_runtime");
            if (pythonDir.exists())
            {
                return pythonDir.getFullPathName().toStdString();
            }
        #endif
        return "";
    }
    
    static bool initializePortablePython()
    {
        auto pythonPath = getPortablePythonPath();
        if (pythonPath.empty())
        {
            std::cerr << "PortablePython: Could not find bundled Python runtime!" << std::endl;
            return false;
        }
        
        std::cout << "PortablePython: Using bundled Python at: " << pythonPath << std::endl;
        
        #if JUCE_MAC
            // Set Python home to our bundled Python
            setenv("PYTHONHOME", pythonPath.c_str(), 1);
            
            // Set Python path to include our bundled libraries
            std::string pythonPathEnv = pythonPath + "/lib/python3.9:" + pythonPath + "/lib/python3.9/site-packages";
            setenv("PYTHONPATH", pythonPathEnv.c_str(), 1);
            
            // Set executable path for subprocess calls
            std::string pythonExe = pythonPath + "/bin/python3.9";
            setenv("PYTHON_EXECUTABLE", pythonExe.c_str(), 1);
            
            // Disable system site packages
            setenv("PYTHONNOUSERSITE", "1", 1);
            
            // Set to use our bundled Python
            auto libPath = pythonPath + "/python3.9/lib-dynload";
            setenv("PYTHONPLATLIBDIR", libPath.c_str(), 1);
            
            std::cout << "PortablePython: Environment configured successfully" << std::endl;
            return true;
        #endif
        
        return false;
    }
    
    static bool isPortablePythonAvailable()
    {
        return !getPortablePythonPath().empty();
    }
};