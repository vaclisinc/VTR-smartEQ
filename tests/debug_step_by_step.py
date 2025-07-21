#!/usr/bin/env python3
"""
Debug step-by-step comparison of Python model prediction
Shows EVERY intermediate value to compare with C++
"""

import numpy as np
import json
import torch
import torch.nn as nn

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
    
    normalized = (features - mean) / std
    
    # Clamp to ±3 (as C++ does)
    normalized_clamped = np.clip(normalized, -3.0, 3.0)
    
    if verbose:
        print(f"\nNormalized features (first 5): {normalized[:5]}")
        print(f"Normalized features (last 5): {normalized[-5:]}")
        
        # Check for clamping
        clamped_count = np.sum(normalized != normalized_clamped)
        if clamped_count > 0:
            print(f"WARNING: {clamped_count} features were clamped!")
    
    # Step 2: Layer 0 (17 -> 64)
    layer0 = model_data['layer_0']
    w0 = np.array(layer0['weight'])  # Shape: [64, 17]
    b0 = np.array(layer0['bias'])    # Shape: [64]
    
    if verbose:
        print(f"\n=== Step 2: Layer 0 ===")
        print(f"Weight shape: {w0.shape} (should be [64, 17])")
        print(f"Bias shape: {b0.shape} (should be [64])")
        print(f"Input shape: {normalized_clamped.shape}")
    
    # Matrix multiply: output = W @ input + b
    z0 = np.dot(w0, normalized_clamped) + b0
    a0 = np.maximum(0, z0)  # ReLU
    
    if verbose:
        print(f"Pre-activation (z0) shape: {z0.shape}")
        print(f"Pre-activation min/max: {z0.min():.6f} / {z0.max():.6f}")
        print(f"Post-ReLU (a0) shape: {a0.shape}")
        print(f"Post-ReLU min/max: {a0.min():.6f} / {a0.max():.6f}")
        print(f"First 5 activations: {a0[:5]}")
    
    # Step 3: Layer 1 (64 -> 64)
    layer1 = model_data['layer_1']
    w1 = np.array(layer1['weight'])  # Shape: [64, 64]
    b1 = np.array(layer1['bias'])    # Shape: [64]
    
    if verbose:
        print(f"\n=== Step 3: Layer 1 ===")
        print(f"Weight shape: {w1.shape} (should be [64, 64])")
        print(f"Bias shape: {b1.shape} (should be [64])")
        print(f"Input shape: {a0.shape}")
    
    z1 = np.dot(w1, a0) + b1
    a1 = np.maximum(0, z1)  # ReLU
    
    if verbose:
        print(f"Pre-activation (z1) min/max: {z1.min():.6f} / {z1.max():.6f}")
        print(f"Post-ReLU (a1) min/max: {a1.min():.6f} / {a1.max():.6f}")
        print(f"First 5 activations: {a1[:5]}")
    
    # Step 4: Layer 2 (64 -> 5) - Output layer, no ReLU
    layer2 = model_data['layer_2']
    w2 = np.array(layer2['weight'])  # Shape: [5, 64]
    b2 = np.array(layer2['bias'])    # Shape: [5]
    
    if verbose:
        print(f"\n=== Step 4: Layer 2 (Output) ===")
        print(f"Weight shape: {w2.shape} (should be [5, 64])")
        print(f"Bias shape: {b2.shape} (should be [5])")
        print(f"Input shape: {a1.shape}")
    
    output = np.dot(w2, a1) + b2
    
    if verbose:
        print(f"Output shape: {output.shape}")
        print(f"Raw predictions: {output}")
    
    # Clamp to [-20, 20] as C++ does
    output_clamped = np.clip(output, -20.0, 20.0)
    
    if verbose:
        if np.any(output != output_clamped):
            print(f"Output was clamped!")
        print(f"Final predictions: {output_clamped}")
    
    return {
        'normalized': normalized_clamped,
        'layer0_pre': z0,
        'layer0_post': a0,
        'layer1_pre': z1,
        'layer1_post': a1,
        'output_raw': output,
        'output_clamped': output_clamped
    }

def verify_with_pytorch(features, model_data, scaler_data):
    """Verify using PyTorch model to ensure our manual computation is correct"""
    
    # Create PyTorch model
    class SimpleMLP(nn.Module):
        def __init__(self):
            super().__init__()
            self.net = nn.Sequential(
                nn.Linear(17, 64),
                nn.ReLU(),
                nn.Linear(64, 64),
                nn.ReLU(),
                nn.Linear(64, 5)
            )
    
    model = SimpleMLP()
    
    # Load weights into PyTorch model
    with torch.no_grad():
        # Layer 0
        model.net[0].weight.data = torch.tensor(model_data['layer_0']['weight'], dtype=torch.float32)
        model.net[0].bias.data = torch.tensor(model_data['layer_0']['bias'], dtype=torch.float32)
        
        # Layer 1
        model.net[2].weight.data = torch.tensor(model_data['layer_1']['weight'], dtype=torch.float32)
        model.net[2].bias.data = torch.tensor(model_data['layer_1']['bias'], dtype=torch.float32)
        
        # Layer 2
        model.net[4].weight.data = torch.tensor(model_data['layer_2']['weight'], dtype=torch.float32)
        model.net[4].bias.data = torch.tensor(model_data['layer_2']['bias'], dtype=torch.float32)
    
    # Normalize features
    mean = np.array(scaler_data['mean'])
    std = np.array(scaler_data['std'])
    normalized = (features - mean) / std
    normalized = np.clip(normalized, -3.0, 3.0)
    
    # Forward pass
    model.eval()
    with torch.no_grad():
        input_tensor = torch.tensor(normalized, dtype=torch.float32).unsqueeze(0)
        output = model(input_tensor).squeeze(0).numpy()
    
    return output

def main():
    # Load test features from previous run
    with open('python_prediction_results.json', 'r') as f:
        prev_results = json.load(f)
    
    features = np.array(prev_results['raw_features'])
    
    print("=== VTR Model Debug - Step by Step ===")
    print(f"Test audio: {prev_results['audio_file']}")
    
    # Load model
    model_dir = "/Users/vaclis./Documents/project/VTR-plugin/vtr-model/exported_model"
    model_data, scaler_data = load_model_from_json(model_dir)
    
    # Run manual forward pass
    print("\n" + "="*50)
    print("MANUAL FORWARD PASS (matching C++ implementation)")
    print("="*50)
    
    results = manual_forward_pass(features, model_data, scaler_data, verbose=True)
    
    # Verify with PyTorch
    print("\n" + "="*50)
    print("PYTORCH VERIFICATION")
    print("="*50)
    
    pytorch_output = verify_with_pytorch(features, model_data, scaler_data)
    print(f"PyTorch predictions: {pytorch_output}")
    
    # Compare
    manual_output = results['output_clamped']
    diff = np.abs(manual_output - pytorch_output)
    print(f"\nDifference between manual and PyTorch: {diff}")
    print(f"Max difference: {diff.max():.6f}")
    
    # Save detailed results for C++ comparison
    detailed_results = {
        'raw_features': features.tolist(),
        'normalized_features': results['normalized'].tolist(),
        'layer0_output': results['layer0_post'].tolist(),
        'layer1_output': results['layer1_post'].tolist(),
        'final_output': results['output_clamped'].tolist(),
        'expected_output': prev_results['predictions']
    }
    
    with open('debug_intermediate_values.json', 'w') as f:
        json.dump(detailed_results, f, indent=2)
    
    print("\nIntermediate values saved to: debug_intermediate_values.json")
    print("\nUse this file to compare with C++ implementation!")

if __name__ == "__main__":
    main()