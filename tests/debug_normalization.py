#!/usr/bin/env python3
"""
Debug normalization issues with extreme predictions
"""

import numpy as np
import json

def analyze_normalization():
    """Analyze how different feature values get normalized"""
    
    # Load scaler parameters
    with open('/Users/vaclis./Documents/project/VTR-plugin/vtr-model/exported_model/scaler_params.json', 'r') as f:
        scaler = json.load(f)
    
    mean = np.array(scaler['mean'])
    std = np.array(scaler['std'])
    
    # Load Python reference features
    with open('python_prediction_results.json', 'r') as f:
        python_results = json.load(f)
    
    features = np.array(python_results['raw_features'])
    
    print("=== Feature Statistics ===")
    print(f"{'Feature':<20} {'Value':<12} {'Mean':<12} {'Std':<12} {'Normalized':<12}")
    print("-" * 80)
    
    feature_names = python_results['feature_names']
    for i, name in enumerate(feature_names):
        normalized = (features[i] - mean[i]) / std[i]
        print(f"{name:<20} {features[i]:>11.6f} {mean[i]:>11.6f} {std[i]:>11.6f} {normalized:>11.6f}")
    
    print("\n=== RMS Energy Analysis ===")
    rms_idx = 16
    rms_mean = mean[rms_idx]
    rms_std = std[rms_idx]
    
    print(f"Training data RMS mean: {rms_mean:.6f}")
    print(f"Training data RMS std: {rms_std:.6f}")
    print(f"Current RMS value: {features[rms_idx]:.6f}")
    
    # Test different RMS values to see normalized results
    print("\nRMS value -> Normalized value:")
    test_rms_values = [0.001, 0.005, 0.01, 0.02, 0.05, 0.1, 0.35]
    for rms in test_rms_values:
        normalized_rms = (rms - rms_mean) / rms_std
        clamped_rms = max(-3.0, min(3.0, normalized_rms))
        print(f"  {rms:6.3f} -> {normalized_rms:8.3f} (clamped: {clamped_rms:6.3f})")
    
    print("\n=== What RMS value causes extreme normalization? ===")
    # Find RMS values that would normalize to ±3 (clamping threshold)
    rms_for_plus3 = rms_mean + 3 * rms_std
    rms_for_minus3 = rms_mean - 3 * rms_std
    print(f"RMS > {rms_for_plus3:.6f} will be clamped to +3")
    print(f"RMS < {rms_for_minus3:.6f} will be clamped to -3")
    
    print("\n=== Effect of wrong RMS on predictions ===")
    # Test with different RMS values
    test_cases = [
        ("Correct RMS (0.0197)", features[rms_idx]),
        ("Too small RMS (0.001)", 0.001),
        ("Typical JUCE RMS (0.35)", 0.35),
        ("JUCE RMS with 0.028 scale (0.0098)", 0.35 * 0.028)
    ]
    
    for desc, test_rms in test_cases:
        test_features = features.copy()
        test_features[rms_idx] = test_rms
        normalized_test = (test_features - mean) / std
        # Clamp
        normalized_test = np.maximum(-3.0, np.minimum(3.0, normalized_test))
        
        print(f"\n{desc}:")
        print(f"  Raw RMS: {test_rms:.6f}")
        print(f"  Normalized RMS: {normalized_test[rms_idx]:.3f}")
        
        # Quick prediction to show impact
        # This is a simplified version - just to show the effect
        if abs(normalized_test[rms_idx]) > 2:
            print(f"  ⚠️  Extreme normalized value will likely cause extreme predictions!")

if __name__ == "__main__":
    analyze_normalization()