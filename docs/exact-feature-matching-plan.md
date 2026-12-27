# Debug Plan: Exact C++ Feature Matching (TDD & Tidy-First)

## Problem Statement
The C++ fallback implementation must produce exactly the same feature values as Python's extract_features.py. Any difference is a test failure.

## Investigation Checklist

- [x] Write failing test requiring exact feature matching (Red)
- [x] Implement native C++ spectral centroid calculation
- [x] Implement native C++ spectral bandwidth calculation  
- [x] Implement native C++ spectral rolloff calculation
- [ ] Implement native C++ MFCC calculation (13 coefficients)
- [x] Implement native C++ RMS energy calculation
- [ ] Ensure all values match Python within machine precision (Green)
- [ ] Refactor for clarity and performance (Refactor)
- [ ] Validate with multiple test signals

## Implementation Progress

### Completed
1. **ExactFeatureMatchingTest** - Strict test requiring exact match with Python
2. **NativeFeatureExtractor** - C++ implementation started with:
   - Spectral centroid calculation using STFT
   - Spectral bandwidth calculation  
   - Spectral rolloff calculation (85% energy threshold)
   - RMS energy with frame-based processing
   - Hann window matching librosa

### TODO
1. Implement proper MFCC calculation:
   - Mel filterbank generation
   - Power spectrum to mel spectrum conversion
   - DCT for cepstral coefficients
2. Fine-tune parameters to match librosa exactly:
   - Window function normalization
   - FFT scaling factors
   - Frame overlap handling
3. Integrate native extractor as fallback in PythonFeatureExtractor

## Reference Values (440Hz Sine Wave, 1s, 0.5 amplitude)
From Python extract_features.py:
```
[0] spectral_centroid: 448.337499
[1] spectral_bandwidth: 85.480133  
[2] spectral_rolloff: 457.147427
[3] mfcc_1: -469.855164
[4] mfcc_2: 75.604576
[5] mfcc_3: 56.132648
[6] mfcc_4: 36.504208
[7] mfcc_5: 15.264056
[8] mfcc_6: -7.110487
[9] mfcc_7: -26.561525
[10] mfcc_8: -41.118324
[11] mfcc_9: -49.494366
[12] mfcc_10: -51.125027
[13] mfcc_11: -46.684090
[14] mfcc_12: -37.499290
[15] mfcc_13: -25.449766
[16] rms_energy: 0.350266
```

## Implementation Strategy

### 1. Spectral Centroid
- Calculate magnitude spectrum using FFT
- Compute weighted average of frequencies
- Formula: Σ(f * |X(f)|) / Σ|X(f)|

### 2. Spectral Bandwidth  
- Calculate deviation from centroid
- Formula: √(Σ(f - centroid)² * |X(f)| / Σ|X(f)|)

### 3. Spectral Rolloff
- Find frequency below which 85% of energy is contained
- Cumulative sum of magnitude spectrum

### 4. MFCCs (Mel-frequency Cepstral Coefficients)
- Apply window function
- Compute FFT
- Apply mel filterbank
- Take log of energies
- Apply DCT to get coefficients

### 5. RMS Energy
- Already implemented correctly
- Minor adjustment needed to match librosa's frame-based calculation

## Test Requirements
- Test must fail if any feature differs by more than 1e-6
- Use exact same test signal generation as Python
- Compare all 17 features
- No hardcoded values allowed

## Implementation Notes
* Start with simplest feature (RMS) and work up
* Use existing C++ DSP libraries where possible
* Ensure numerical stability and precision
* Test with multiple signal types (sine, noise, complex)