# Debug Plan: Rebuild Python Runtime from Scratch (TDD & Tidy-First)

## Problem Statement
The current portable Python runtime has fundamental issues:
1. NumPy refuses to import, detecting it's in a "source directory"
2. Missing dependencies like `lazy_loader`
3. Incomplete Python standard library
4. All features return zeros due to fallback to DummyNumpy

## Root Cause Analysis
The issue stems from attempting to copy an existing Python installation piecemeal, which creates:
- Incomplete module structures
- Missing binary dependencies
- Path configuration issues
- NumPy's anti-source-directory import protection triggering falsely

## Solution: Complete Python Runtime Rebuild

### Investigation Checklist

#### Phase 1: Clean Removal (Structural Change)
- [ ] Delete entire existing python_runtime directory
- [ ] Remove all Python-related artifacts from build
- [ ] Verify clean state

#### Phase 2: Fresh Python Installation (Behavioral Change)
- [ ] Use Python's venv or embedded distribution approach
- [ ] Install all required packages in isolated environment
- [ ] Verify packages work in isolation before bundling

#### Phase 3: Test and Validate (Red → Green → Refactor)
- [ ] Run PythonExtractionVerificationTest - expect failure initially
- [ ] Fix any path or import issues
- [ ] Verify all 17 features match reference values
- [ ] Run full plugin validation

## Implementation Plan

### Step 1: Complete Cleanup
```bash
# Remove all Python runtime artifacts
rm -rf Resources/python_runtime
rm -rf build/VTR-smartEQ_artefacts
```

### Step 2: Create Isolated Python Environment
```bash
# Create a proper Python virtual environment
python3 -m venv Resources/python_runtime_env

# Activate and install packages
source Resources/python_runtime_env/bin/activate
pip install numpy==2.0.2 scipy librosa==0.10.2.post1 lazy_loader

# Copy the site-packages to our runtime
cp -r Resources/python_runtime_env/lib/python3.9/site-packages Resources/python_runtime/lib/python3.9/
```

### Step 3: Alternative - Use Embedded Python Distribution
For macOS, we should:
1. Download official Python embedded distribution
2. Extract to Resources/python_runtime
3. Use pip to install packages directly into it
4. Ensure all dependencies are self-contained

### Step 4: Fix Path Configuration
Ensure Py_SetPythonHome and Py_SetPath point to the correct locations without triggering NumPy's source directory detection.

## Success Criteria
1. `import numpy` succeeds without errors
2. `np.array()` creates proper NumPy arrays
3. All 17 features match Python reference values exactly (tolerance: 1e-5)
4. No fallback to DummyNumpy
5. Plugin passes pluginval validation

## Risk Mitigation
If embedded Python continues to fail:
1. Document requirement for system Python installation
2. Provide installer script for users
3. Keep error dialog implementation
4. Consider native C++ implementation for critical features

## Validation Steps
1. Test in clean environment (no system Python in PATH)
2. Test on different macOS versions
3. Verify AU and VST3 formats both work
4. Run extended stress tests with pluginval