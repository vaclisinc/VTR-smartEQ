cmake_minimum_required(VERSION 3.22)

project(VTR-smartEQ VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Configure for host CPU architecture only (not universal binary)
set(CMAKE_OSX_ARCHITECTURES ${CMAKE_HOST_SYSTEM_PROCESSOR})

# Find JUCE
include(FetchContent)
FetchContent_Declare(
  JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG        8.0.8
  GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# Add chowdsp_utils
add_subdirectory(third-party/chowdsp_utils)

# Find Python for embedded Python support
find_package(Python3 COMPONENTS Interpreter Development REQUIRED)

# Plugin configuration
juce_add_plugin(VTR-smartEQ
    COMPANY_NAME "vaclis."
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Vaclis
    PLUGIN_CODE VsEQ
    FORMATS AU VST3
    PRODUCT_NAME "VTR-smartEQ"
    BUNDLE_ID "com.vaclis.VTR-smartEQ"
    DESCRIPTION "AI-Powered Smart EQ Plugin"
)

# Source files
target_sources(VTR-smartEQ
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/Parameters/ParameterManager.cpp
        Source/Parameters/ParameterManager.h
        Source/DSP/EQBand.cpp
        Source/DSP/EQBand.h
        Source/DSP/GainProcessor.cpp
        Source/DSP/GainProcessor.h
        Source/SpectrumAnalyzer.cpp
        Source/SpectrumAnalyzer.h
        Source/SpectrumDisplay.cpp
        Source/SpectrumDisplay.h
        Source/FrequencyResponseDisplay.cpp
        Source/FrequencyResponseDisplay.h
        Source/LevelMeter.cpp
        Source/LevelMeter.h
        Source/VTR/VTRNetwork.cpp
        Source/VTR/VTRNetwork.h
        Source/VTR/FeatureExtractor.cpp
        Source/VTR/FeatureExtractor.h
        Source/VTR/PythonFeatureExtractor_portable.cpp
        Source/VTR/PythonFeatureExtractor.h
)

# Compile definitions
target_compile_definitions(VTR-smartEQ
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_ALSA=0
        JUCE_JACK=0
        JUCE_COREAUDIO=1
        JUCE_WASAPI=1
        JUCE_DIRECTSOUND=1
        JUCE_ASIO=1
)

# Link libraries
target_link_libraries(VTR-smartEQ
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
        chowdsp_filters
        chowdsp_eq
        chowdsp_compressor
        chowdsp_visualizers        
        Python3::Python
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Copy portable Python runtime to plugin bundle

if(EXISTS "${CMAKE_SOURCE_DIR}/Resources/python_runtime")
    if(APPLE)
        # For macOS, copy to Resources folder in the bundle
        set(PYTHON_DEST_VST3 "${CMAKE_BINARY_DIR}/VTR-smartEQ_artefacts/VST3/VTR-smartEQ.vst3/Contents/Resources/python_runtime")
        set(PYTHON_DEST_AU "${CMAKE_BINARY_DIR}/VTR-smartEQ_artefacts/AU/VTR-smartEQ.component/Contents/Resources/python_runtime")
        
        add_custom_command(TARGET VTR-smartEQ POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E remove_directory "${PYTHON_DEST_VST3}"
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/Resources/python_runtime"
            "${PYTHON_DEST_VST3}"
            COMMENT "Copying portable Python to VST3 bundle..."
        )
        
        add_custom_command(TARGET VTR-smartEQ POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E remove_directory "${PYTHON_DEST_AU}"  
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/Resources/python_runtime"
            "${PYTHON_DEST_AU}"
            COMMENT "Copying portable Python to AU bundle..."
        )
    elseif(WIN32)
        # For Windows, copy next to the plugin
        set(PYTHON_DEST "${CMAKE_BINARY_DIR}/VTR-smartEQ_artefacts/VST3/python_runtime")
        
        add_custom_command(TARGET VTR-smartEQ POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/Resources/python_runtime"
            "${PYTHON_DEST}"
            COMMENT "Copying portable Python to VST3 directory..."
        )
    endif()
endif()

# Testing support
enable_testing()

# Add Google Test
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.14.0
  GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(googletest)

# Test executable
add_executable(VTRTests
    tests/PythonFeatureExtractorTest.cpp
    tests/PythonInitializationSafetyTest.cpp
    tests/AudioProcessingThreadSafetyTest.cpp
    tests/FeatureExtractionComparisonTest.cpp
    tests/FeatureExtractionReferenceTest.cpp
    tests/FeatureExtractionAccuracyTest.cpp
    tests/ExactFeatureMatchingTest.cpp
    tests/PythonExtractionVerificationTest.cpp
    Source/VTR/PythonFeatureExtractor_portable.cpp
    Source/VTR/FeatureExtractor.cpp
    Source/SpectrumAnalyzer.cpp
)

target_include_directories(VTRTests PRIVATE 
    Source
    ${Python3_INCLUDE_DIRS}
)

target_link_libraries(VTRTests
    PRIVATE
        gtest_main
        Python3::Python
        juce::juce_core
        juce::juce_audio_basics
        juce::juce_dsp
        juce::juce_graphics
        juce::juce_gui_basics
        chowdsp_filters
)

# Add test to CTest
add_test(NAME VTRTests COMMAND VTRTests)


