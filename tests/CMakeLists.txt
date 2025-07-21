cmake_minimum_required(VERSION 3.15)
project(VTRModelTest VERSION 1.0.0)

# Find JUCE
find_package(JUCE CONFIG REQUIRED)

# Add the test executable
juce_add_console_app(VTRModelTest
    PRODUCT_NAME "VTR Model Test"
    VERSION 1.0.0
)

# Add source files
target_sources(VTRModelTest PRIVATE
    test_cpp_predictions.cpp
    ../Source/VTR/VTRNetwork.cpp
    ../Source/VTR/FeatureExtractorBase.cpp
    ../Source/VTR/ProcessFeatureExtractor.cpp
    ../Source/VTR/PythonFeatureExtractor.cpp
    ../Source/VTR/PythonProcessManager.cpp
)

# Include directories
target_include_directories(VTRModelTest PRIVATE
    ../Source
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Link libraries
target_link_libraries(VTRModelTest
    PRIVATE
        juce::juce_core
        juce::juce_audio_processors
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Platform-specific settings
if(APPLE)
    find_package(Python3 COMPONENTS Development REQUIRED)
    target_include_directories(VTRModelTest PRIVATE ${Python3_INCLUDE_DIRS})
    target_link_libraries(VTRModelTest PRIVATE ${Python3_LIBRARIES})
    
    # Find Python runtime location
    execute_process(
        COMMAND python3 -c "import sys; print(sys.prefix)"
        OUTPUT_VARIABLE PYTHON_PREFIX
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    
    target_compile_definitions(VTRModelTest PRIVATE
        PYTHON_RUNTIME_PATH="${PYTHON_PREFIX}"
    )
endif()

# Compile definitions
target_compile_definitions(VTRModelTest
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1
)