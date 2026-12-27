#!/usr/bin/env python3
"""
Fix NumPy installation by copying from system installation
"""

import os
import shutil
from pathlib import Path
import site

# Find system numpy
import numpy as np
system_numpy_path = Path(np.__file__).parent
print(f"System NumPy path: {system_numpy_path}")

# Target path
target_path = Path("../Resources/python_runtime/lib/python3.9/site-packages/numpy")
target_path.parent.mkdir(parents=True, exist_ok=True)

# Remove old installation if exists
if target_path.exists():
    shutil.rmtree(target_path)

# Copy numpy
print(f"Copying NumPy to: {target_path}")
shutil.copytree(system_numpy_path, target_path)

# Also install lazy_loader for librosa
import subprocess
subprocess.run([
    "pip", "install", 
    "--target", "../Resources/python_runtime/lib/python3.9/site-packages",
    "--no-deps",
    "lazy_loader"
])

print("Done!")