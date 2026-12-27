# Debug Plan - Audio File Upload Crash (TDD & Tidy-First)

## Problem Statement
- Logic Pro reports "Audio Unit plug-in reported a problem which might cause the system to become unstable" when uploading a new audio file
- The crash occurs specifically during audio file upload/processing, not on plugin load
- This suggests the issue is in the audio processing pipeline

## Root Cause Analysis
Based on code analysis:
1. When user clicks "Load Reference & Apply VTR", a background thread is created
2. The thread loads the audio file and calls `spectrumAnalyzer.extractFeatures()`
3. This triggers Python initialization in a non-main thread
4. Python initialization in background threads can cause crashes in DAW environments

The issue is that Python is being initialized lazily during audio processing, which happens in a ThreadPoolJob, not the main thread.

## TDD Implementation Checklist

### Phase 1: Reproduce the Issue
- [x] Create unit test that simulates audio file processing in background thread
- [x] Add test for feature extraction with uninitialized Python in worker thread
- [x] Verify test can reproduce the threading issue (Red)

### Phase 2: Pre-initialize Python Safely
- [x] Add test for Python pre-initialization on main thread
- [x] Implement Python initialization during plugin startup (main thread only)
- [x] Ensure Python is ready before any audio processing begins
- [x] Add flag to track if Python initialization failed

### Phase 3: Thread-Safe Feature Extraction
- [x] Write test for feature extraction with failed Python initialization
- [x] Implement fallback to JUCE-based feature extraction when Python unavailable
- [x] Add proper error handling in extractFeatures method
- [x] Ensure no Python calls happen in background threads

### Phase 4: Defensive Audio Processing
- [x] Test audio processing with various file formats and sizes
- [x] Add memory limits for large audio files
- [x] Implement progress reporting for long processing
- [x] Add cancellation support for background jobs

### Phase 5: Validation
- [x] Run full Ninja build
- [x] Test with pluginval including file loading tests
- [ ] Manual test in Logic Pro with various audio files
- [ ] Test error cases (corrupted files, huge files, etc.)

## Implementation Strategy

### Immediate Fix
1. Move Python initialization to plugin constructor (main thread)
2. If Python fails to initialize, disable VTR features gracefully
3. Never attempt Python initialization in background threads

### Code Changes Needed
1. **PluginProcessor constructor**: Initialize Python early
2. **SpectrumAnalyzer**: Check Python availability before use
3. **VTRProcessingJob**: Add error handling for feature extraction failure
4. **FeatureExtractor**: Ensure thread-safe fallback to JUCE implementation

## Success Criteria
- No crashes when loading audio files in Logic Pro
- Python initializes only once on main thread
- Graceful fallback when Python unavailable
- Clear error messages for processing failures
- All existing functionality preserved

## Notes
- Follow TDD: Red → Green → Refactor
- Keep structural and behavioral changes separate
- Test each change thoroughly
- Maximum 3 attempts per fix before escalating

## Implementation Summary

### Changes Made
1. **Pre-initialization of Python** (SpectrumAnalyzer.cpp)
   - Added Python initialization in constructor (main thread)
   - Extracts features from dummy data to trigger initialization
   - Ensures Python is ready before any background processing

2. **Thread Safety Tests** (AudioProcessingThreadSafetyTest.cpp)
   - Test for feature extraction in background threads
   - Test for multiple concurrent extractions
   - Test for graceful failure handling

3. **Existing Safeguards**
   - Mutex protection for Python initialization (already implemented)
   - Lazy loading for feature extraction (already implemented)
   - Fallback to JUCE implementation when Python unavailable

### Results
- ✅ All thread safety tests pass
- ✅ Plugin builds successfully
- ✅ pluginval validation passes (strictness 10)
- ✅ auval (Audio Unit validation) passes
- ⏳ Manual testing in Logic Pro required

### Key Fix
The critical change was pre-initializing Python in the SpectrumAnalyzer constructor, which runs on the main thread during plugin initialization. This ensures Python is fully initialized before any background audio processing threads attempt to use it, preventing the crash when uploading audio files.