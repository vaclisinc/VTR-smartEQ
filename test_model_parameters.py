#!/usr/bin/env python3
"""
Test to verify model parameter loading and naming convention
"""

import json
import os

def test_model_parameters():
    """Test model parameter loading"""
    print("\n=== Testing Model Parameter Loading ===")
    
    # Check if model files exist
    model_files = [
        "vtr-model/exported_model/model_weights.json",
        "vtr-model/exported_model/scaler_params.json"
    ]
    
    all_good = True
    
    for file in model_files:
        if os.path.exists(file):
            print(f"✅ Found: {file}")
            
            # Read and check JSON structure
            with open(file, 'r') as f:
                data = json.load(f)
            
            # Check indexing convention
            if 'model_weights.json' in file:
                # Check for layer naming
                if 'layer_0' in data:
                    print(f"  ✅ Contains layer_0 (0-based indexing)")
                    # Check all layers
                    layer_count = 0
                    while f'layer_{layer_count}' in data:
                        layer_count += 1
                    print(f"  ✅ Found {layer_count} layers (layer_0 to layer_{layer_count-1})")
                    
                    # Verify each layer has weight and bias
                    for i in range(layer_count):
                        layer = data[f'layer_{i}']
                        if 'weight' in layer and 'bias' in layer:
                            weight_shape = (len(layer['weight']), len(layer['weight'][0]) if layer['weight'] else 0)
                            bias_shape = len(layer['bias'])
                            print(f"  ✅ layer_{i}: weight shape {weight_shape}, bias shape {bias_shape}")
                        else:
                            print(f"  ❌ layer_{i}: missing weight or bias")
                            all_good = False
                            
                elif 'layer_1' in data:
                    print(f"  ❌ Contains layer_1 (1-based indexing) - This is incorrect!")
                    all_good = False
                elif 'parameter_0' in data:
                    print(f"  ❓ Contains parameter_0 (different naming convention)")
                elif 'parameter_1' in data:
                    print(f"  ❌ Contains parameter_1 (1-based indexing) - This is incorrect!")
                    all_good = False
                    
            elif 'scaler_params.json' in file:
                # Check scaler parameters
                required_keys = ['mean', 'std', 'min', 'max']
                missing_keys = [key for key in required_keys if key not in data]
                
                if missing_keys:
                    print(f"  ❌ Missing scaler parameters: {missing_keys}")
                    all_good = False
                else:
                    print(f"  ✅ All scaler parameters present: {required_keys}")
                    # Check dimensions
                    for key in required_keys:
                        if isinstance(data[key], list):
                            print(f"  ✅ {key}: {len(data[key])} features")
                        else:
                            print(f"  ❓ {key}: not a list")
        else:
            print(f"❌ Not found: {file}")
            all_good = False
    
    # Test if C++ code would correctly load these parameters
    print("\n=== C++ Loading Compatibility ===")
    
    # Simulate what the C++ code expects
    if os.path.exists("vtr-model/exported_model/model_weights.json"):
        with open("vtr-model/exported_model/model_weights.json", 'r') as f:
            weights = json.load(f)
            
        # Check if C++ can find layers with 0-based indexing
        print("C++ code expects:")
        for i in range(10):  # Check up to 10 layers
            layer_key = f"layer_{i}"
            if layer_key in weights:
                print(f"  ✅ Can load {layer_key}")
            else:
                if i == 0:
                    print(f"  ❌ Cannot find {layer_key} - Critical error!")
                    all_good = False
                else:
                    print(f"  ℹ️  No {layer_key} (expected if model has {i} layers)")
                break
    
    return all_good

def main():
    print("VTR Plugin Model Parameter Test")
    print("=" * 50)
    
    if test_model_parameters():
        print("\n✅ All model parameters are correctly formatted with 0-based indexing!")
    else:
        print("\n❌ Model parameter issues detected!")
        print("\nExpected format:")
        print("- Layers should use 0-based indexing: layer_0, layer_1, layer_2, ...")
        print("- Each layer should have 'weight' and 'bias' fields")
        print("- Scaler should have 'mean', 'std', 'min', 'max' fields")

if __name__ == "__main__":
    main()