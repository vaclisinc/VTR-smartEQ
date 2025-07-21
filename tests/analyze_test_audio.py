#!/usr/bin/env python3
"""
Analyze the test audio file to understand why predictions are extreme
"""

import librosa
import numpy as np
import json

def analyze_audio():
    """Analyze the test audio file"""
    
    # Test audio file
    audio_path = "/Users/vaclis./Documents/project/vtr/audio_samples/reaper/processed/01_eq_loshelf_12_bell1_12_bell2_12_bell3_12_hishelf_-12.wav"
    
    print("=== Audio File Analysis ===")
    print(f"File: {audio_path.split('/')[-1]}")
    
    # Load audio
    y, sr = librosa.load(audio_path, sr=44100)
    
    print(f"Duration: {len(y)/sr:.2f} seconds")
    print(f"Sample rate: {sr} Hz")
    print(f"Samples: {len(y)}")
    print(f"Peak amplitude: {np.max(np.abs(y)):.6f}")
    print(f"RMS (direct): {np.sqrt(np.mean(y**2)):.6f}")
    
    # Compute RMS using librosa
    rms_librosa = librosa.feature.rms(y=y)[0]
    print(f"RMS (librosa mean): {np.mean(rms_librosa):.6f}")
    
    # Check what the file name suggests
    print("\n=== File Name Analysis ===")
    filename = audio_path.split('/')[-1]
    print(f"Filename: {filename}")
    print("EQ settings from filename:")
    print("  - Low shelf: +12 dB")
    print("  - Bell 1: +12 dB") 
    print("  - Bell 2: +12 dB")
    print("  - Bell 3: +12 dB")
    print("  - High shelf: -12 dB")
    print("\nThis is an extreme EQ setting with heavy boosts!")
    
    # Load scaler stats for comparison
    with open('/Users/vaclis./Documents/project/VTR-plugin/vtr-model/exported_model/scaler_params.json', 'r') as f:
        scaler = json.load(f)
    
    print("\n=== Training Data Statistics ===")
    print(f"RMS mean in training: {scaler['mean'][16]:.6f}")
    print(f"RMS std in training: {scaler['std'][16]:.6f}")
    print(f"RMS range (±3σ): {scaler['mean'][16] - 3*scaler['std'][16]:.6f} to {scaler['mean'][16] + 3*scaler['std'][16]:.6f}")
    
    # Check if this audio is an outlier
    current_rms = np.mean(rms_librosa)
    rms_z_score = (current_rms - scaler['mean'][16]) / scaler['std'][16]
    
    print(f"\nCurrent audio RMS z-score: {rms_z_score:.2f}")
    if abs(rms_z_score) > 2:
        print("⚠️  This audio file is an outlier in terms of RMS energy!")
        print("The model may not generalize well to this extreme case.")
    
    # Analyze what a more typical audio file might look like
    print("\n=== Recommendations ===")
    print("1. The test audio has extreme EQ settings (+12dB boosts)")
    print("2. This creates higher RMS than typical training data")
    print("3. The model's training data likely had more moderate EQ settings")
    print("4. Consider testing with audio that has more moderate EQ (e.g., ±6dB range)")

if __name__ == "__main__":
    analyze_audio()