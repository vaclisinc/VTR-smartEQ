#!/usr/bin/env python3
import sys
sys.path.insert(0, './build/VTR-smartEQ_artefacts/VST3/VTR-smartEQ.vst3/Contents/Resources/python_runtime/lib/python3.9/site-packages')

try:
    import numpy as np
    print(f"NumPy imported successfully")
    print(f"NumPy version: {np.__version__}")
    print(f"NumPy has array: {hasattr(np, 'array')}")
    print(f"NumPy file: {np.__file__}")
    
    # Test creating array
    test_data = [1.0, 2.0, 3.0]
    arr = np.array(test_data)
    print(f"Created array: {arr}")
    print(f"Array shape: {arr.shape}")
    
except Exception as e:
    print(f"Error: {type(e).__name__}: {e}")
    import traceback
    traceback.print_exc()