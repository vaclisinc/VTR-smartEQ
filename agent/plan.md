# TDD Plan: Fix Python Feature Extraction Failure Handling

## Problem Statement
When Python feature extraction fails (not initialized, missing libraries, or runtime errors), the system returns zero-filled feature vectors. These zeros are fed to the VTR model, producing nonsense -17.5 dB predictions across all frequency bands.

## Root Causes
1. `PythonFeatureExtractor::extractFeatures()` returns zeros on failure
2. `SpectrumAnalyzer::extractFeatures()` doesn't validate feature extractor status
3. `VTRNetwork::predict()` accepts zero features without validation
4. No error state propagation or user feedback when extraction fails

## TDD Implementation Plan

### Phase 1: Error Detection Tests (Red → Green)

#### Test 1: Feature Extractor Status Check
- [x] Write test: `shouldReturnInvalidStatusWhenFeatureExtractorNotInitialized()`
  - Test that SpectrumAnalyzer reports extraction failure status
  - Expected: New method `isFeatureExtractionAvailable()` returns false
  
- [x] Implement minimal code:
  - Add `bool isFeatureExtractionAvailable()` to SpectrumAnalyzer
  - Return `featureExtractorBase && featureExtractorBase->isReady()`

#### Test 2: Feature Validation
- [x] Write test: `shouldValidateExtractedFeaturesAreNotAllZeros()`
  - Test that feature vectors are validated for all-zero condition
  - Expected: New validation method detects invalid features
  
- [x] Implement minimal code:
  - Add `bool areValidFeatures(const std::vector<float>& features)`
  - Check if all values are zero or if size != 17

#### Test 3: Error Result Type
- [x] Write test: `shouldReturnResultWithErrorWhenExtractionFails()`
  - Test that extraction returns a Result<Features, Error> type
  - Expected: Can distinguish between success and failure
  
- [x] Implement minimal code:
  - Create `FeatureExtractionResult` struct with success flag
  - Modify `extractFeatures()` to return this result type

### Phase 2: Error Propagation Tests (Red → Green)

#### Test 4: Prediction Bypass on Error
- [x] Write test: `shouldNotRunPredictionWhenFeaturesInvalid()`
  - Test that VTRNetwork skips prediction on invalid features
  - Expected: Returns error state instead of predictions
  
- [x] Implement minimal code:
  - Add validation in `VTRNetwork::predict()`
  - Return special error indicator (e.g., empty vector)

#### Test 5: UI Error Indication
- [x] Write test: `shouldShowErrorStateInUI()`
  - Test that PluginProcessor propagates error to UI
  - Expected: Error flag accessible to editor
  
- [x] Implement minimal code:
  - Add `bool hasFeatureExtractionError()` to PluginProcessor
  - Set flag when extraction fails

#### Test 6: Error Message Generation
- [x] Write test: `shouldProvideHelpfulErrorMessage()`
  - Test that specific error messages are generated
  - Expected: Clear message about Python initialization failure
  
- [x] Implement minimal code:
  - Add `std::string getLastError()` to feature extractor
  - Populate with specific failure reasons

### Phase 3: Fallback Behavior Tests (Red → Green)

#### Test 7: Graceful Degradation
- [x] Write test: `shouldDisableVTRWhenFeatureExtractionUnavailable()`
  - Test that VTR processing is bypassed on error
  - Expected: Audio passes through unmodified
  
- [x] Implement minimal code:
  - Add bypass logic in PluginProcessor when extraction fails
  - Ensure clean audio passthrough

#### Test 8: Error Recovery
- [x] Write test: `shouldAttemptRecoveryOnNextBuffer()`
  - Test that system retries initialization periodically
  - Expected: Can recover if Python becomes available
  
- [x] Implement minimal code:
  - Add retry counter and periodic re-initialization attempts
  - Reset error state on successful recovery

### Phase 4: Structural Refactoring (Tidy First)

After all tests pass, perform these structural changes:

1. **Extract Error Types** (Structural)
   - [ ] Create `FeatureExtractionError` enum class
   - [ ] Define specific error codes (NotInitialized, PythonError, InvalidData)
   - [ ] Run all tests to ensure no behavior change

2. **Extract Result Type** (Structural)
   - [ ] Create generic `Result<T, E>` template
   - [ ] Replace custom result types with generic one
   - [ ] Run all tests to ensure no behavior change

3. **Extract Error Handler** (Structural)
   - [ ] Create `ErrorHandler` class for consistent error management
   - [ ] Move error message formatting to central location
   - [ ] Run all tests to ensure no behavior change

### Phase 5: User Experience Tests (Red → Green)

#### Test 9: Visual Error Feedback
- [ ] Write test: `shouldDisplayErrorIconInUI()`
  - Test that error state triggers visual indicator
  - Expected: Red icon or text appears in UI
  
- [ ] Implement minimal code:
  - Add error display component to PluginEditor
  - Show/hide based on error state

#### Test 10: Error Logging
- [ ] Write test: `shouldLogDetailedErrorInformation()`
  - Test that errors are logged with context
  - Expected: Detailed log entries for debugging
  
- [ ] Implement minimal code:
  - Add structured logging with timestamps
  - Include Python diagnostics in logs

## Testing Strategy

### Unit Tests Location
- Create `tests/test_feature_extraction_errors.cpp`
- Add tests to existing `tests/test_vtr_*.cpp` files where appropriate

### Test Execution Plan
1. Write one test at a time
2. See it fail (Red)
3. Write minimal code to pass (Green)
4. Run ALL tests after each change
5. Commit after each successful test

### Mock/Stub Requirements
- Mock `FeatureExtractorBase` for failure scenarios
- Stub Python initialization to simulate failures

## Success Criteria
1. No -17.5 dB predictions when feature extraction fails
2. Clear error indication in UI
3. Helpful error messages in logs
4. System continues to function (audio passthrough)
5. Can recover when Python becomes available
6. All existing tests still pass

## Commit Strategy
- Behavioral changes: One commit per test (test + implementation)
- Structural changes: Separate commits after all tests pass
- Commit message format:
  - Behavioral: "feat: Add validation for zero features (Test 2)"
  - Structural: "refactor: Extract FeatureExtractionError enum"

## Notes
- Keep changes minimal and focused
- Don't add features beyond fixing the error handling
- Ensure backward compatibility
- Follow existing code style and conventions