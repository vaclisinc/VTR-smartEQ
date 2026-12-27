#!/usr/bin/env python3
"""
Generate reference features for test audio using the same method as extract_features.py
This helps verify that C++ implementation matches Python implementation
"""

import numpy as np
import librosa
import json
import sys

def generate_test_audio(frequency=440.0, duration=1.0, sr=44100, amplitude=0.5):
    """Generate a sine wave test signal"""
    t = np.linspace(0, duration, int(sr * duration), False)
    audio = amplitude * np.sin(2 * np.pi * frequency * t)
    return audio.astype(np.float32)

def extract_features(y, sr=44100):
    """Extract features exactly like extract_features.py"""
    features = {}
    features["spectral_centroid"] = np.mean(librosa.feature.spectral_centroid(y=y, sr=sr))
    features["spectral_bandwidth"] = np.mean(librosa.feature.spectral_bandwidth(y=y, sr=sr))
    features["spectral_rolloff"] = np.mean(librosa.feature.spectral_rolloff(y=y, sr=sr))
    
    mfccs = librosa.feature.mfcc(y=y, sr=sr, n_mfcc=13)
    for i in range(mfccs.shape[0]):
        features[f"mfcc_{i+1}"] = np.mean(mfccs[i])
    
    features["rms_energy"] = np.mean(librosa.feature.rms(y=y))
    
    # Return as ordered list matching C++ implementation
    feature_list = [
        features["spectral_centroid"],
        features["spectral_bandwidth"],
        features["spectral_rolloff"]
    ]
    for i in range(1, 14):
        feature_list.append(features[f"mfcc_{i}"])
    feature_list.append(features["rms_energy"])
    
    return feature_list, features

def main():
    print("Generating reference features for test audio...")
    
    # Test case 1: 440Hz sine wave
    audio_440 = generate_test_audio(440.0, 1.0)
    features_440, features_dict_440 = extract_features(audio_440)
    
    print("\n440Hz Sine Wave (1 second, 0.5 amplitude):")
    print("-" * 50)
    for i, (name, value) in enumerate([
        ("spectral_centroid", features_440[0]),
        ("spectral_bandwidth", features_440[1]),
        ("spectral_rolloff", features_440[2]),
    ] + [(f"mfcc_{i}", features_440[2+i]) for i in range(1, 14)] + [
        ("rms_energy", features_440[16])
    ]):
        print(f"[{i:2d}] {name:20s}: {value:12.6f}")
    
    # Test case 2: 880Hz sine wave
    audio_880 = generate_test_audio(880.0, 1.0)
    features_880, _ = extract_features(audio_880)
    
    print("\n880Hz Sine Wave (1 second, 0.5 amplitude):")
    print("-" * 50)
    print(f"spectral_centroid: {features_880[0]:.6f}")
    print(f"spectral_bandwidth: {features_880[1]:.6f}")
    print(f"spectral_rolloff: {features_880[2]:.6f}")
    print(f"rms_energy: {features_880[16]:.6f}")
    
    # Save reference values to JSON
    reference_data = {
        "test_cases": {
            "440hz_sine": {
                "frequency": 440.0,
                "duration": 1.0,
                "amplitude": 0.5,
                "sample_rate": 44100,
                "features": [float(x) for x in features_440],
                "feature_names": [
                    "spectral_centroid", "spectral_bandwidth", "spectral_rolloff",
                    "mfcc_1", "mfcc_2", "mfcc_3", "mfcc_4", "mfcc_5", "mfcc_6",
                    "mfcc_7", "mfcc_8", "mfcc_9", "mfcc_10", "mfcc_11", "mfcc_12",
                    "mfcc_13", "rms_energy"
                ]
            },
            "880hz_sine": {
                "frequency": 880.0,
                "duration": 1.0,
                "amplitude": 0.5,
                "sample_rate": 44100,
                "features": [float(x) for x in features_880]
            }
        }
    }
    
    with open("reference_features.json", "w") as f:
        json.dump(reference_data, f, indent=2)
    
    print("\nReference features saved to reference_features.json")
    
    # Generate C++ test code snippet
    print("\nC++ test values (copy to test):")
    print("-" * 50)
    print("std::vector<float> expected_440hz = {")
    for i, val in enumerate(features_440):
        print(f"    {val:.6f}f,  // [{i}]")
    print("};")

if __name__ == "__main__":
    main()