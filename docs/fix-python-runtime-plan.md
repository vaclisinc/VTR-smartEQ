# Debug Plan: Fix Incomplete Python Runtime for NumPy/Librosa (TDD & Tidy-First)

## Problem Statement
The portable Python runtime in the plugin bundle has incomplete NumPy and Librosa installations. They only contain compiled `.so` files but are missing essential Python source files like `__init__.py`, causing imports to fail and resulting in fallback to dummy implementations that return zeros.

## Root Cause
1. NumPy directory exists but lacks `__init__.py` and other `.py` files
2. Only binary `.so` files are present in the NumPy/Librosa packages
3. This causes `import numpy` to fail, triggering the DummyNumpy fallback
4. All feature extraction returns zeros because dummy implementations are used

## Investigation Checklist

### Phase 1: Verify Current State (Red)
- [x] Confirm test PythonExtractionVerificationTest fails with all zeros
- [x] Verify NumPy import fails due to missing __init__.py
- [x] Check that only .so files exist in numpy directory
- [ ] Document exact error when importing numpy from portable runtime

### Phase 2: Fix Python Runtime (Green)
- [ ] Create script to properly install NumPy/Librosa with all files
- [ ] Ensure __init__.py and all Python source files are included
- [ ] Update CMake to copy complete Python packages
- [ ] Verify imports work with portable runtime
- [ ] Run PythonExtractionVerificationTest to confirm non-zero values

### Phase 3: Refactor & Validate
- [ ] Clean up any temporary fixes or workarounds
- [ ] Update documentation about Python runtime requirements
- [ ] Run full Ninja build to confirm compilation
- [ ] Validate plugin with pluginval

## Implementation Plan

### 1. Create Complete Python Runtime Script
```bash
#!/bin/bash
# Script to create complete portable Python runtime with all dependencies

PYTHON_VERSION="3.9"
RUNTIME_DIR="Resources/python_runtime"

# Install packages with all files (not just binaries)
pip install --target="${RUNTIME_DIR}/lib/python${PYTHON_VERSION}/site-packages" \
    --no-compile \
    --no-binary :all: \
    numpy==2.0.2 \
    librosa==0.10.2
```

### 2. Update CMake Copy Process
Ensure CMake copies ALL files, not just specific extensions:
```cmake
# Copy complete Python runtime including .py files
file(GLOB_RECURSE PYTHON_FILES 
    "${CMAKE_SOURCE_DIR}/Resources/python_runtime/*"
)
```

### 3. Test Expected Values
The test should pass with these exact values for 440Hz sine wave:
```
spectral_centroid: 448.337499
spectral_bandwidth: 85.480133
spectral_rolloff: 457.147427
mfcc_1: -469.855164
... (13 MFCCs total)
rms_energy: 0.350266
```

## Success Criteria
1. `import numpy` succeeds from portable runtime
2. `np.array()` creates proper NumPy arrays
3. All 17 features match Python reference values within tolerance (1e-5)
4. No fallback to dummy implementations
5. Plugin passes pluginval validation

## Rollback Plan
If unable to fix portable runtime:
1. Document requirement for system Python with NumPy/Librosa
2. Show clear error message to user about missing dependencies
3. Do NOT provide incorrect fallback values

## Review Notes
- Current implementation correctly refuses to provide fallback values
- Error dialog properly notifies user of missing dependencies
- Test framework correctly validates exact feature matching