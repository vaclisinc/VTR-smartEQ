#!/bin/bash

# Build and run feature extraction error tests
echo "Building feature extraction error tests..."

# Find JUCE include path
JUCE_PATH="../build/_deps/juce-src"
if [ ! -d "$JUCE_PATH" ]; then
    JUCE_PATH="../_deps/juce-src"
fi

# Compile the test
echo "Compiling test_feature_extraction_errors.cpp..."
clang++ -std=c++17 \
    -I.. \
    -I"$JUCE_PATH/modules" \
    -I/opt/homebrew/include \
    -DJUCE_STANDALONE_APPLICATION=1 \
    -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
    -DJUCE_USE_CURL=0 \
    -DJUCE_WEB_BROWSER=0 \
    test_feature_extraction_errors.cpp \
    ../Source/SpectrumAnalyzer.cpp \
    ../Source/VTR/FeatureExtractorBase.cpp \
    ../Source/VTR/PythonFeatureExtractor.cpp \
    ../Source/VTR/ProcessFeatureExtractor.cpp \
    ../Source/VTR/PythonProcessManager.cpp \
    "$JUCE_PATH/modules/juce_core/juce_core.cpp" \
    "$JUCE_PATH/modules/juce_audio_basics/juce_audio_basics.cpp" \
    "$JUCE_PATH/modules/juce_audio_processors/juce_audio_processors.cpp" \
    "$JUCE_PATH/modules/juce_dsp/juce_dsp.cpp" \
    "$JUCE_PATH/modules/juce_events/juce_events.cpp" \
    "$JUCE_PATH/modules/juce_data_structures/juce_data_structures.cpp" \
    -framework CoreFoundation \
    -framework CoreServices \
    -framework CoreAudio \
    -framework AudioToolbox \
    -framework Accelerate \
    -lpython3.9 \
    -o test_feature_extraction_errors \
    2>&1 | tee compile_output.txt

# Check if compilation was successful
if [ $? -eq 0 ]; then
    echo -e "\n✅ Compilation successful!"
    echo -e "\n🏃 Running tests...\n"
    ./test_feature_extraction_errors
else
    echo -e "\n❌ Compilation failed! This is expected in the Red phase of TDD."
    echo "The test is trying to use a method that doesn't exist yet."
    echo "Next step: Implement the minimal code to make this test compile and pass."
fi