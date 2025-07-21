#!/usr/bin/env python3
"""
Debug step-by-step comparison of model prediction
Shows EVERY intermediate value to compare with C++
"""

import numpy as np
import json

def load_model_from_json(model_dir):
    """Load model weights exactly as C++ would"""
    # Load weights
    with open(f"{model_dir}/model_weights.json", 'r') as f:
        model_data = json.load(f)
    
    # Load scaler
    with open(f"{model_dir}/scaler_params.json", 'r') as f:
        scaler_data = json.load(f)
    
    return model_data, scaler_data

def manual_forward_pass(features, model_data, scaler_data, verbose=True):
    """Manually compute forward pass to match C++ exactly"""
    
    # Step 1: Normalize features
    mean = np.array(scaler_data['mean'])
    std = np.array(scaler_data['std'])
    
    if verbose:
        print("\n=== Step 1: Normalization ===")
        print(f"Input features shape: {features.shape}")
        print(f"Mean shape: {mean.shape}")
        print(f"Std shape: {std.shape}")
        
        # Show feature values
        print("\nRaw features:")
        for i, val in enumerate(features):
            print(f"  [{i:2d}] {val:12.6f}")
    
    normalized = (features - mean) / std
    
    # Clamp to ±3 (as C++ does)
    normalized_clamped = np.clip(normalized, -3.0, 3.0)
    
    if verbose:
        print("\nNormalized features:")
        for i, val in enumerate(normalized_clamped):
            print(f"  [{i:2d}] {val:12.6f}")
        
        # Check for clamping
        clamped_count = np.sum(normalized != normalized_clamped)
        if clamped_count > 0:
            print(f"\nWARNING: {clamped_count} features were clamped!")
    
    # Step 2: Layer 0 (17 -> 64)
    layer0 = model_data['layer_0']
    w0 = np.array(layer0['weight'])  # Shape: [64, 17]
    b0 = np.array(layer0['bias'])    # Shape: [64]
    
    if verbose:
        print(f"\n=== Step 2: Layer 0 (17 -> 64) ===")
        print(f"Weight shape: {w0.shape} (should be [64, 17])")
        print(f"Bias shape: {b0.shape} (should be [64])")
        print(f"Input shape: {normalized_clamped.shape}")
    
    # Matrix multiply: output = W @ input + b
    # For each output neuron i: output[i] = sum(w[i,j] * input[j]) + bias[i]
    z0 = np.zeros(64)
    for i in range(64):
        sum_val = 0.0
        for j in range(17):
            sum_val += w0[i, j] * normalized_clamped[j]
        z0[i] = sum_val + b0[i]
    
    # ReLU activation
    a0 = np.maximum(0, z0)
    
    if verbose:
        print(f"\nPre-activation (z0) stats:")
        print(f"  Min: {z0.min():.6f}, Max: {z0.max():.6f}, Mean: {z0.mean():.6f}")
        print(f"  First 5 values: {z0[:5]}")
        
        print(f"\nPost-ReLU (a0) stats:")
        print(f"  Min: {a0.min():.6f}, Max: {a0.max():.6f}, Mean: {a0.mean():.6f}")
        print(f"  First 5 values: {a0[:5]}")
        print(f"  Number of zeros: {np.sum(a0 == 0)}")
    
    # Step 3: Layer 1 (64 -> 64)
    layer1 = model_data['layer_1']
    w1 = np.array(layer1['weight'])  # Shape: [64, 64]
    b1 = np.array(layer1['bias'])    # Shape: [64]
    
    if verbose:
        print(f"\n=== Step 3: Layer 1 (64 -> 64) ===")
        print(f"Weight shape: {w1.shape} (should be [64, 64])")
        print(f"Bias shape: {b1.shape} (should be [64])")
    
    # Matrix multiply
    z1 = np.zeros(64)
    for i in range(64):
        sum_val = 0.0
        for j in range(64):
            sum_val += w1[i, j] * a0[j]
        z1[i] = sum_val + b1[i]
    
    # ReLU activation
    a1 = np.maximum(0, z1)
    
    if verbose:
        print(f"\nPre-activation (z1) stats:")
        print(f"  Min: {z1.min():.6f}, Max: {z1.max():.6f}, Mean: {z1.mean():.6f}")
        print(f"  First 5 values: {z1[:5]}")
        
        print(f"\nPost-ReLU (a1) stats:")
        print(f"  Min: {a1.min():.6f}, Max: {a1.max():.6f}, Mean: {a1.mean():.6f}")
        print(f"  First 5 values: {a1[:5]}")
        print(f"  Number of zeros: {np.sum(a1 == 0)}")
    
    # Step 4: Layer 2 (64 -> 5) - Output layer, no ReLU
    layer2 = model_data['layer_2']
    w2 = np.array(layer2['weight'])  # Shape: [5, 64]
    b2 = np.array(layer2['bias'])    # Shape: [5]
    
    if verbose:
        print(f"\n=== Step 4: Layer 2 (64 -> 5) Output ===")
        print(f"Weight shape: {w2.shape} (should be [5, 64])")
        print(f"Bias shape: {b2.shape} (should be [5])")
    
    # Matrix multiply
    output = np.zeros(5)
    for i in range(5):
        sum_val = 0.0
        for j in range(64):
            sum_val += w2[i, j] * a1[j]
        output[i] = sum_val + b2[i]
    
    if verbose:
        print(f"\nRaw output (before clamping):")
        bands = ['80Hz', '240Hz', '2500Hz', '4000Hz', '10000Hz']
        for i, (band, val) in enumerate(zip(bands, output)):
            print(f"  [{i}] {band:8s}: {val:8.3f} dB")
    
    # Clamp to [-20, 20] as C++ does
    output_clamped = np.clip(output, -20.0, 20.0)
    
    if verbose:
        if np.any(output != output_clamped):
            print(f"\nWARNING: Output was clamped!")
        print(f"\nFinal predictions (after clamping):")
        for i, (band, val) in enumerate(zip(bands, output_clamped)):
            print(f"  [{i}] {band:8s}: {val:8.3f} dB")
    
    return {
        'normalized': normalized_clamped,
        'layer0_pre': z0,
        'layer0_post': a0,
        'layer1_pre': z1,
        'layer1_post': a1,
        'output_raw': output,
        'output_clamped': output_clamped
    }

def main():
    # Load test features from previous run
    with open('python_prediction_results.json', 'r') as f:
        prev_results = json.load(f)
    
    features = np.array(prev_results['raw_features'])
    
    print("=== VTR Model Debug - Step by Step ===")
    print(f"Test audio: {prev_results['audio_file'].split('/')[-1]}")
    
    # Load model
    model_dir = "/Users/vaclis./Documents/project/VTR-plugin/vtr-model/exported_model"
    model_data, scaler_data = load_model_from_json(model_dir)
    
    # Show model structure
    print(f"\n=== Model Structure ===")
    print(f"Architecture: {model_data['metadata']['architecture']}")
    print(f"Layers: {model_data['metadata']['num_layers']}")
    print(f"Input: {model_data['metadata']['input_dim']} -> Hidden: {model_data['metadata']['hidden_dim']} -> Output: {model_data['metadata']['output_dim']}")
    
    # Run manual forward pass
    print("\n" + "="*50)
    print("MANUAL FORWARD PASS (C++ style computation)")
    print("="*50)
    
    results = manual_forward_pass(features, model_data, scaler_data, verbose=True)
    
    # Compare with expected
    print("\n" + "="*50)
    print("COMPARISON WITH EXPECTED")
    print("="*50)
    
    expected = prev_results['predictions']
    actual = results['output_clamped']
    
    print("\nExpected vs Actual:")
    bands = ['80Hz', '240Hz', '2500Hz', '4000Hz', '10000Hz']
    for i, band in enumerate(bands):
        diff = abs(expected[i] - actual[i])
        print(f"  {band:8s}: Expected {expected[i]:8.3f}, Got {actual[i]:8.3f}, Diff: {diff:8.6f}")
    
    # Save detailed results for C++ comparison
    detailed_results = {
        'raw_features': features.tolist(),
        'normalized_features': results['normalized'].tolist(),
        'layer0_output_first10': results['layer0_post'][:10].tolist(),
        'layer1_output_first10': results['layer1_post'][:10].tolist(),
        'final_output': results['output_clamped'].tolist(),
        'expected_output': expected
    }
    
    with open('debug_intermediate_values.json', 'w') as f:
        json.dump(detailed_results, f, indent=2)
    
    print("\n\nDetailed results saved to: debug_intermediate_values.json")
    print("Compare these values with C++ implementation to find discrepancies!")

if __name__ == "__main__":
    main()