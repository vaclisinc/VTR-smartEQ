#!/bin/bash

# Script to create a portable Python environment for VTR plugin
# This will bundle Python and all dependencies into the plugin

set -e

echo "Creating portable Python environment for VTR plugin..."

# Configuration
PYTHON_VERSION="3.9.13"
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
PORTABLE_DIR="$PROJECT_ROOT/portable_python"
PLUGIN_RESOURCES="$PROJECT_ROOT/Resources"

# Clean previous builds
rm -rf "$PORTABLE_DIR"
mkdir -p "$PORTABLE_DIR"
mkdir -p "$PLUGIN_RESOURCES"

# Option 1: Use python-build-standalone (Recommended)
echo "Downloading standalone Python..."
cd "$PORTABLE_DIR"

# Download pre-built Python for macOS
if [[ "$OSTYPE" == "darwin"* ]]; then
    # For Apple Silicon
    if [[ $(uname -m) == "arm64" ]]; then
        PYTHON_URL="https://github.com/indygreg/python-build-standalone/releases/download/20230726/cpython-3.9.17+20230726-aarch64-apple-darwin-install_only.tar.gz"
    else
        # For Intel
        PYTHON_URL="https://github.com/indygreg/python-build-standalone/releases/download/20230726/cpython-3.9.17+20230726-x86_64-apple-darwin-install_only.tar.gz"
    fi
    
    curl -L -o python.tar.gz "$PYTHON_URL"
    tar -xzf python.tar.gz
    rm python.tar.gz
    
    # Check what was extracted
    ls -la
    echo "Contents of extracted directory:"
    find . -maxdepth 2 -type d
    
    # Move Python to a consistent location (adjust based on actual structure)
    if [ -d "python" ]; then
        mv python python_runtime
    else
        # If extracted directly
        mkdir python_runtime
        mv bin lib include python_runtime/
    fi
fi

# Create virtual environment
echo "Creating virtual environment..."
cd "$PORTABLE_DIR"
./python_runtime/bin/python3 -m venv vtr_env

# Activate virtual environment
source vtr_env/bin/activate

# Install required packages
echo "Installing required packages..."
pip install --upgrade pip
pip install numpy==1.21.6
pip install scipy==1.7.3
pip install librosa==0.9.2
pip install numba==0.56.4
pip install soundfile==0.11.0
pip install scikit-learn==1.0.2

# Create a minimal Python distribution
echo "Creating minimal distribution..."
DIST_DIR="$PORTABLE_DIR/python_dist"
mkdir -p "$DIST_DIR"

# Copy Python executable and essential libraries
cp -R "$PORTABLE_DIR/python_runtime/lib/python3.9" "$DIST_DIR/"
cp "$PORTABLE_DIR/python_runtime/bin/python3.9" "$DIST_DIR/"

# Copy site-packages from virtual environment
cp -R "$PORTABLE_DIR/vtr_env/lib/python3.9/site-packages" "$DIST_DIR/python3.9/"

# Create launcher script
cat > "$DIST_DIR/run_python.sh" << 'EOF'
#!/bin/bash
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
export PYTHONHOME="$SCRIPT_DIR"
export PYTHONPATH="$SCRIPT_DIR/python3.9:$SCRIPT_DIR/python3.9/site-packages"
"$SCRIPT_DIR/python3.9" "$@"
EOF
chmod +x "$DIST_DIR/run_python.sh"

# Copy to plugin resources
echo "Copying to plugin resources..."
cp -R "$DIST_DIR" "$PLUGIN_RESOURCES/python_runtime"

# Create initialization script for C++
cat > "$PROJECT_ROOT/Source/VTR/portable_python_init.h" << 'EOF'
#pragma once
#include <string>
#include <juce_core/juce_core.h>

inline std::string getPortablePythonPath()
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
            resourcesDir = bundlePath.getParentDirectory().getChildFile("Resources");
        }
        
        auto pythonDir = resourcesDir.getChildFile("python_runtime");
        return pythonDir.getFullPathName().toStdString();
    #else
        return "";
    #endif
}

inline void initializePortablePython()
{
    #if JUCE_MAC
        auto pythonPath = getPortablePythonPath();
        if (!pythonPath.empty())
        {
            // Set Python home
            setenv("PYTHONHOME", pythonPath.c_str(), 1);
            
            // Set Python path
            std::string pythonPathEnv = pythonPath + "/python3.9:" + pythonPath + "/python3.9/site-packages";
            setenv("PYTHONPATH", pythonPathEnv.c_str(), 1);
            
            // Set executable path
            std::string pythonExe = pythonPath + "/python3.9";
            setenv("PYTHON_EXECUTABLE", pythonExe.c_str(), 1);
        }
    #endif
}
EOF

echo "Portable Python environment created successfully!"
echo "Total size: $(du -sh "$PLUGIN_RESOURCES/python_runtime" | cut -f1)"
echo ""
echo "Next steps:"
echo "1. Update PythonFeatureExtractor.cpp to use portable Python"
echo "2. Update CMakeLists.txt to include Resources in the plugin bundle"
echo "3. Test on a clean system without Python installed"