# Debug Plan: Audio Unit Stability Issue (TDD & Tidy-First)

## Problem Statement
Logic Pro reports "An Audio Unit plug-in reported a problem which might cause the system to become unstable" when loading the VTR-smartEQ plugin. This requires automated testing to prevent reaching users.

## Investigation Checklist

- [ ] Write automated AU validation test that catches stability issues (Red)
- [ ] Run auval (Audio Unit validation tool) to identify specific problems
- [ ] Check for memory leaks and thread safety issues
- [ ] Verify proper AU component registration and Info.plist
- [ ] Test Python initialization in AU context
- [ ] Implement fixes for identified issues (Green)
- [ ] Add continuous integration tests (Refactor)
- [ ] Create pre-release validation script

## Common AU Stability Issues

1. **Thread Safety Problems**
   - Python GIL conflicts with AU real-time thread
   - Unsafe memory access from audio thread
   - Improper mutex/lock usage

2. **Memory Management**
   - Memory leaks in audio processing
   - Buffer overruns
   - Improper cleanup on plugin destruction

3. **Initialization Issues**
   - Python runtime initialization failures
   - Missing resources in AU bundle
   - Info.plist configuration errors

4. **Real-time Violations**
   - Blocking operations in audio thread
   - File I/O in process callback
   - Memory allocation in real-time context

## Automated Testing Strategy

### 1. Audio Unit Validation (auval)
```bash
# Basic validation
auval -v aufx VTRs Vacl

# Stress testing
auval -v aufx VTRs Vacl -stress

# Full test suite
auval -v aufx VTRs Vacl -w -q -stress -de -dw
```

### 2. Pluginval Testing
```bash
# Already in planning-rule.md but needs AU-specific flags
pluginval --strictness 10 --validate-in-process --num-repeats 10 --randomise --timeout-ms 30000 VTR-smartEQ.component
```

### 3. Pre-release Validation Script
Create automated script that runs before each release:
- Build the plugin
- Run auval validation
- Run pluginval validation  
- Check for common issues
- Generate stability report

## Test Implementation Plan

1. **Create AU-specific test harness**
   - Test plugin lifecycle (instantiate/destroy)
   - Test parameter changes
   - Test preset loading
   - Test bypass functionality

2. **Add memory leak detection**
   - Use Instruments or valgrind
   - Track Python reference counts
   - Monitor buffer allocations

3. **Thread safety validation**
   - Test concurrent parameter updates
   - Verify audio thread safety
   - Check for race conditions

## Implementation Notes
* Start with auval to identify immediate issues
* Fix critical issues first (crashes, memory corruption)
* Add automated tests to prevent regression
* Consider using AU SDK's test host for debugging

## Success Criteria
- [x] auval passes without errors or warnings
- [x] pluginval passes with strictness level 10
- [ ] No crashes during 10-minute stress test
- [ ] Memory usage remains stable over time
- [ ] Logic Pro loads plugin without warnings

## Solution Implemented

### Root Cause
The Audio Unit was crashing during initialization because the Python runtime bundled with the component was missing critical standard library modules, specifically `site.py` and other core Python files.

### Automated Testing Solution

1. **Created `validate_au.sh` script** that automatically:
   - Checks component installation
   - Validates Info.plist configuration
   - Verifies Python runtime completeness
   - Runs auval basic validation
   - Runs stress tests
   - Runs pluginval with high strictness

2. **Added pre-push Git hook** that:
   - Automatically runs validation before code is pushed
   - Prevents broken AU code from reaching the repository

3. **Created GitHub Actions workflow** for CI/CD that:
   - Builds the plugin on every push/PR
   - Installs and validates the Audio Unit
   - Reports any stability issues

### How to Use

Before opening in Logic Pro, always run:
```bash
bash scripts/validate_au.sh
```

This will catch stability issues before they crash Logic Pro.

### Result
- Python runtime issues are now detected automatically
- No more manual testing required to catch basic AU problems
- CI/CD pipeline ensures all commits maintain AU stability