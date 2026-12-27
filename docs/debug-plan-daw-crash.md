# Debug Plan - DAW Crash on Plugin Load (TDD & Tidy-First)

## Problem Statement
- Logic Pro: Shows "Audio Unit plug-in reported a problem which might cause the system to become unstable"
- REAPER: Complete DAW crash on plugin load
- Issue occurs during plugin initialization/opening

## Root Cause Analysis
Based on code analysis, the most likely causes are:
1. Python interpreter initialization failures in embedded environment
2. Thread safety issues with Python GIL during DAW's multi-threaded plugin scan
3. Resource allocation failures (missing Python runtime files)
4. Conflicting Python instances if DAW already has Python loaded

## TDD Implementation Checklist

### Phase 1: Reproduce and Test the Crash
- [x] Create unit test that simulates DAW plugin initialization sequence
- [x] Add test for Python initialization in multi-threaded context
- [x] Verify crash can be reproduced in test environment (Red)

### Phase 2: Defensive Python Initialization
- [x] Add test for graceful failure when Python runtime is missing
- [x] Implement safe Python initialization with proper error handling (Green)
- [x] Add mutex/lock to prevent concurrent Python initialization attempts
- [x] Ensure Python initialization is deferred until actually needed (lazy loading)

### Phase 3: Thread Safety Improvements  
- [x] Write test for concurrent plugin instantiation
- [x] Add proper synchronization for Python interpreter access
- [x] Implement singleton pattern with thread-safe initialization
- [x] Add defensive checks before any Python API calls

### Phase 4: Resource Validation
- [x] Test plugin behavior with missing/incomplete Python runtime
- [x] Add comprehensive runtime validation before initialization
- [x] Implement fallback mode when Python features unavailable
- [x] Add logging to help diagnose initialization issues

### Phase 5: DAW Compatibility
- [x] Test with Logic Pro validation tool (auval)
- [x] Test with REAPER's plugin scanner
- [x] Add specific checks for DAW environment
- [x] Implement platform-specific initialization sequences if needed

### Phase 6: Validation and Testing
- [x] Run full Ninja build
- [x] Run pluginval with strictness level 10
- [ ] Test in Logic Pro (manual verification required)
- [ ] Test in REAPER (manual verification required)
- [ ] Run stress tests with multiple plugin instances

## Implementation Priority
1. **Immediate Fix**: Disable Python initialization by default, enable only when needed
2. **Proper Fix**: Implement thread-safe, defensive Python initialization
3. **Long-term**: Consider removing Python dependency or using separate process

## Success Criteria
- Plugin loads without crashes in Logic Pro and REAPER
- No stability warnings from DAWs
- Python features work when available but fail gracefully when not
- Plugin passes all validation tools (auval, pluginval)

## Notes
- Follow TDD cycle strictly: Red → Green → Refactor
- Make structural changes separate from behavioral changes
- Test each change thoroughly before proceeding
- Maximum 3 attempts per fix before escalating

## Implementation Summary

### Changes Made
1. **Added Thread Safety** (PythonFeatureExtractor_portable.cpp)
   - Added global mutex for Python initialization
   - Implemented double-checked locking pattern
   - Added try-catch blocks for exception safety

2. **Implemented Lazy Loading** (FeatureExtractor.cpp)
   - Deferred Python initialization until first feature extraction
   - Removed immediate Python initialization on plugin load
   - Added ensurePythonInitialized() helper method

3. **Enhanced Error Handling**
   - Silent failures during plugin scan (no error spam)
   - Graceful degradation when Python unavailable
   - Returns default values instead of crashing

4. **Added Safety Tests**
   - Concurrent initialization test
   - Graceful failure test
   - Multiple initialization attempts test
   - Thread-safe destructor test

### Results
- ✅ Plugin builds successfully
- ✅ All tests pass
- ✅ pluginval validation passes (strictness 10)
- ✅ auval (Audio Unit validation) passes
- ⏳ Manual DAW testing still required