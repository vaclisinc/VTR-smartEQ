#!/usr/bin/env python3
"""
Script to properly install Python packages for portable runtime.
Ensures all Python source files are included, not just compiled binaries.
"""

import os
import sys
import subprocess
import shutil
from pathlib import Path

def install_packages(runtime_dir):
    """Install Python packages with all source files."""
    
    python_version = f"{sys.version_info.major}.{sys.version_info.minor}"
    site_packages = Path(runtime_dir) / "lib" / f"python{python_version}" / "site-packages"
    
    # Create directory if it doesn't exist
    site_packages.mkdir(parents=True, exist_ok=True)
    
    # Remove existing incomplete installations
    for pkg in ['numpy', 'librosa']:
        pkg_dir = site_packages / pkg
        if pkg_dir.exists():
            print(f"Removing incomplete {pkg} installation...")
            shutil.rmtree(pkg_dir)
    
    # Install packages with pip, ensuring we get source files
    packages = [
        'numpy==2.0.2',
        'scipy',  # Required by librosa
        'scikit-learn',  # Required by librosa
        'librosa==0.10.2.post1'
    ]
    
    for package in packages:
        print(f"\nInstalling {package}...")
        cmd = [
            sys.executable, '-m', 'pip', 'install',
            '--target', str(site_packages),
            '--no-deps',  # We'll handle dependencies manually
            '--force-reinstall',
            package
        ]
        
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode != 0:
            print(f"Error installing {package}:")
            print(result.stderr)
            return False
        else:
            print(f"Successfully installed {package}")
    
    # Verify installations
    print("\nVerifying installations...")
    for pkg in ['numpy', 'librosa']:
        init_file = site_packages / pkg / '__init__.py'
        if init_file.exists():
            print(f"✓ {pkg}/__init__.py exists")
        else:
            print(f"✗ {pkg}/__init__.py missing!")
            return False
    
    # Test imports
    print("\nTesting imports...")
    old_path = sys.path.copy()
    sys.path.insert(0, str(site_packages))
    
    try:
        import numpy as np
        print(f"✓ NumPy {np.__version__} imported successfully")
        print(f"  NumPy has array: {hasattr(np, 'array')}")
        
        import librosa
        print(f"✓ Librosa {librosa.__version__} imported successfully")
        
        # Test basic functionality
        test_data = [1.0, 2.0, 3.0]
        arr = np.array(test_data)
        print(f"✓ Created NumPy array: {arr}")
        
    except Exception as e:
        print(f"✗ Import test failed: {e}")
        return False
    finally:
        sys.path = old_path
    
    return True

def main():
    # Determine runtime directory
    script_dir = Path(__file__).parent.parent
    runtime_dir = script_dir / "Resources" / "python_runtime"
    
    print(f"Installing Python packages to: {runtime_dir}")
    
    if not runtime_dir.exists():
        print(f"Creating runtime directory: {runtime_dir}")
        runtime_dir.mkdir(parents=True)
    
    # Install packages
    success = install_packages(runtime_dir)
    
    if success:
        print("\n✅ All packages installed successfully!")
        print(f"Runtime directory: {runtime_dir}")
    else:
        print("\n❌ Package installation failed!")
        sys.exit(1)

if __name__ == "__main__":
    main()