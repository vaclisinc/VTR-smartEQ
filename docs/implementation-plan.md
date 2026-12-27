# TDD Implementation Plan: Remove NumPy Dependency

## Objective
Remove NumPy dependency from Python feature extraction while maintaining exact compatibility with the current implementation. This addresses the complexity of bundling NumPy's C extensions in the portable Python runtime.

## Analysis Summary
Current NumPy usage in the Python feature extraction:
1. `np.array()` - Converting Python lists to NumPy arrays
2. `np.mean()` - Computing mean values of arrays
3. Librosa dependency - Librosa internally requires NumPy for all operations

Since Librosa fundamentally depends on NumPy, we cannot use Librosa without NumPy. Therefore, we need to implement pure Python alternatives for audio feature extraction.

## Implementation Plan

### Phase 1: Create Pure Python Feature Extraction Library

#### [ ] 1.1 Write failing test for pure Python mean function
- **Test**: Create test to verify pure Python mean function matches NumPy's behavior
- **Implementation**: Implement mean function using standard Python
- **Refactor**: Optimize for performance if needed
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

#### [ ] 1.2 Write failing test for FFT implementation
- **Test**: Create test comparing pure Python FFT with NumPy's FFT for known inputs
- **Implementation**: Implement FFT using Python's math module
- **Refactor**: Ensure numerical precision matches requirements
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

#### [ ] 1.3 Write failing test for spectral centroid
- **Test**: Compare pure Python implementation with Librosa's output
- **Implementation**: Implement spectral centroid calculation
- **Refactor**: Match Librosa's exact algorithm
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

#### [ ] 1.4 Write failing test for spectral bandwidth
- **Test**: Compare pure Python implementation with Librosa's output
- **Implementation**: Implement spectral bandwidth calculation
- **Refactor**: Ensure numerical accuracy
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

#### [ ] 1.5 Write failing test for spectral rolloff
- **Test**: Compare pure Python implementation with Librosa's output
- **Implementation**: Implement spectral rolloff calculation
- **Refactor**: Optimize algorithm if needed
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

### Phase 2: MFCC Implementation

#### [ ] 2.1 Write failing test for DCT (Discrete Cosine Transform)
- **Test**: Compare pure Python DCT with scipy.fftpack.dct
- **Implementation**: Implement DCT Type II
- **Refactor**: Ensure proper normalization
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

#### [ ] 2.2 Write failing test for Mel filterbank
- **Test**: Compare with Librosa's mel filterbank generation
- **Implementation**: Create Mel frequency scale filterbank
- **Refactor**: Match Librosa's frequency warping
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

#### [ ] 2.3 Write failing test for complete MFCC extraction
- **Test**: Compare 13 MFCC coefficients with Librosa's output
- **Implementation**: Combine FFT, Mel filterbank, log, and DCT
- **Refactor**: Ensure exact coefficient matching
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

### Phase 3: RMS Energy and Integration

#### [ ] 3.1 Write failing test for RMS energy calculation
- **Test**: Compare pure Python RMS with Librosa's implementation
- **Implementation**: Implement root mean square calculation
- **Refactor**: Handle edge cases (empty arrays, etc.)
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

#### [ ] 3.2 Write integration test for complete feature vector
- **Test**: Verify all 17 features match the reference values exactly
- **Implementation**: Update PythonFeatureExtractor_portable.cpp to use pure Python
- **Refactor**: Remove NumPy/Librosa imports and dependencies
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`

### Phase 4: Runtime Optimization and Cleanup

#### [ ] 4.1 Write performance benchmark test
- **Test**: Measure feature extraction time for various audio lengths
- **Implementation**: Optimize critical paths if needed
- **Refactor**: Balance accuracy vs performance
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`
- **User Check**: Ask user to verify performance is acceptable

#### [ ] 4.2 Update Python runtime setup
- **Test**: Verify minimal Python runtime works without NumPy/Librosa
- **Implementation**: Remove NumPy/Librosa from setup_python_runtime.py
- **Refactor**: Minimize Python standard library modules needed
- **Compile**: Run `ninja` to ensure plugin compiles
- **Validate**: Run `pluginval --strictness high --validate-in-process`
- **Commit**: "Remove NumPy/Librosa dependencies from Python runtime"

## Success Criteria
1. All feature extraction tests pass with exact value matching
2. Plugin compiles successfully with Ninja
3. Plugin passes pluginval validation
4. No NumPy or Librosa imports remain in the codebase
5. Python runtime size is significantly reduced
6. Performance remains acceptable for real-time audio processing

## Failure Handling
- If exact matching proves impossible due to numerical precision differences, document acceptable tolerance levels
- If performance is inadequate, consider hybrid approach or C++ implementation
- After 3 failed attempts at any step, stop and consult with user

## Notes
- This is a significant undertaking that essentially reimplements audio DSP algorithms in pure Python
- The main challenge will be matching Librosa's exact algorithms and numerical behavior
- Consider using Python's built-in `math` and `cmath` modules for mathematical operations
- May need to reference Librosa's source code to ensure algorithm compatibility