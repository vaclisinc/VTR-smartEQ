#!/bin/bash

# Build the debug test program
echo "Building VTR debug test..."

# Create build directory
mkdir -p debug_build
cd debug_build

# Configure with CMake
cmake -DCMAKE_BUILD_TYPE=Debug \
      -DJUCE_DIR=/Users/vaclis./Documents/project/VTR-plugin/build/_deps/juce-src \
      ..

# Build
cmake --build . --target VTRModelTest

# Run the test
echo -e "\n\nRunning test..."
cd ..
./debug_build/VTRModelTest_artefacts/Debug/VTRModelTest