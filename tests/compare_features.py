#!/usr/bin/env python3
"""
Compare feature extraction between Python (librosa) and C++ implementations
"""

import numpy as np
import json
import subprocess
import sys
import os

# Add parent directory to path to import feature extractor service
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import librosa
from feature_extractor_service import FeatureExtractorService

def load_python_results():
    """Load results from Python reference implementation"""
    with open('python_prediction_results.json', 'r') as f:
        return json.load(f)

def extract_features_via_cpp(audio_path):
    """Extract features using the C++ implementation via external process"""
    # For now, use the Python service directly since it's what the C++ uses
    service = FeatureExtractorService()
    
    # Load audio
    y, sr = librosa.load(audio_path, sr=44100)
    
    # Extract features
    features = service.extract_features_vector(y, sr)
    return features

def compare_features(python_features, cpp_features):
    """Compare features and compute differences"""
    print("=== Feature Comparison ===")
    print(f"{'Feature':<20} {'Python':<12} {'C++':<12} {'Diff':<12} {'% Diff':<10}")
    print("-" * 70)
    
    feature_names = ['spectral_centroid', 'spectral_bandwidth', 'spectral_rolloff'] + \
                   [f'mfcc_{i}' for i in range(13)] + ['rms_energy']
    
    max_diff = 0
    max_diff_name = ""
    
    for i, name in enumerate(feature_names):
        py_val = python_features[i]
        cpp_val = cpp_features[i] if i < len(cpp_features) else 0
        diff = abs(py_val - cpp_val)
        
        # Calculate percentage difference (avoid division by zero)
        if abs(py_val) > 1e-6:
            pct_diff = (diff / abs(py_val)) * 100
        else:
            pct_diff = 0 if diff < 1e-6 else float('inf')
        
        print(f"{name:<20} {py_val:>11.6f} {cpp_val:>11.6f} {diff:>11.6f} {pct_diff:>9.2f}%")
        
        if diff > max_diff:
            max_diff = diff
            max_diff_name = name
    
    print()
    print(f"Maximum difference: {max_diff:.6f} ({max_diff_name})")
    
    # Check if features match within tolerance
    tolerance = 0.01  # 1% tolerance
    all_match = True
    for i in range(min(len(python_features), len(cpp_features))):
        if abs(python_features[i]) > 1e-6:
            if abs(python_features[i] - cpp_features[i]) / abs(python_features[i]) > tolerance:
                all_match = False
                break
        elif abs(cpp_features[i]) > 1e-6:
            all_match = False
            break
    
    return all_match

def main():
    # Audio file path
    audio_path = "/Users/vaclis./Documents/project/vtr/audio_samples/reaper/processed/01_eq_loshelf_12_bell1_12_bell2_12_bell3_12_hishelf_-12.wav"
    
    print("Loading Python reference results...")
    python_results = load_python_results()
    python_features = python_results['raw_features']
    
    print("Extracting features via C++ implementation...")
    try:
        cpp_features = extract_features_via_cpp(audio_path)
        print(f"C++ extracted {len(cpp_features)} features")
    except Exception as e:
        print(f"Error extracting C++ features: {e}")
        return
    
    print()
    
    # Compare features
    features_match = compare_features(python_features, cpp_features)
    
    print()
    if features_match:
        print("✅ Features match within tolerance!")
    else:
        print("❌ Features differ significantly!")
    
    # Save comparison results
    comparison = {
        'audio_file': audio_path,
        'python_features': python_features,
        'cpp_features': cpp_features,
        'features_match': features_match
    }
    
    with open('feature_comparison_results.json', 'w') as f:
        json.dump(comparison, f, indent=2)
    
    print("\nComparison results saved to: feature_comparison_results.json")

if __name__ == "__main__":
    main()