#!/usr/bin/env python3
"""
Setup a complete, self-contained Python runtime for the VTR plugin.
This creates a minimal Python installation with only the required packages.
"""

import os
import sys
import shutil
import subprocess
from pathlib import Path
import site

def setup_python_runtime():
    """Create a complete Python runtime with all dependencies."""
    
    # Paths
    project_root = Path(__file__).parent.parent
    runtime_dir = project_root / "Resources" / "python_runtime"
    
    print(f"Setting up Python runtime at: {runtime_dir}")
    
    # Step 1: Clean existing runtime
    if runtime_dir.exists():
        print("Removing existing runtime...")
        shutil.rmtree(runtime_dir)
    
    # Step 2: Create directory structure
    print("Creating directory structure...")
    python_version = f"python{sys.version_info.major}.{sys.version_info.minor}"
    lib_dir = runtime_dir / "lib" / python_version
    site_packages = lib_dir / "site-packages"
    site_packages.mkdir(parents=True, exist_ok=True)
    
    # Step 3: Copy Python standard library (minimal required modules)
    print("Copying Python standard library...")
    system_python = Path(sys.prefix)
    system_lib = system_python / "lib" / python_version
    
    # Essential modules for Python initialization
    essential_modules = [
        # Core modules
        "__future__.py", "ast.py", "_ast.py",  # Added missing modules
        "site.py", "_sitebuiltins.py", "os.py", "posixpath.py", "stat.py",
        "genericpath.py", "_collections_abc.py", "io.py", "abc.py",
        "codecs.py", "warnings.py", "types.py", "functools.py",
        "_weakrefset.py", "copyreg.py", "operator.py", "keyword.py",
        "heapq.py", "reprlib.py", "weakref.py", "_bootlocale.py",
        "re.py", "sre_compile.py", "sre_parse.py", "sre_constants.py",
        "enum.py", "sysconfig.py", "_sysconfigdata__darwin_darwin.py",
        
        # Required for imports
        "importlib/__init__.py", "importlib/abc.py", "importlib/machinery.py",
        "importlib/util.py", "importlib/_bootstrap.py", "importlib/_bootstrap_external.py",
        
        # Collections module
        "collections/__init__.py", "collections/abc.py",
        
        # Encodings (required for Python initialization)
        "encodings/__init__.py", "encodings/aliases.py", "encodings/utf_8.py",
        "encodings/latin_1.py", "encodings/ascii.py", "encodings/cp437.py",
        
        # Additional modules needed by numpy/scipy
        "contextlib.py", "threading.py", "queue.py", "traceback.py",
        "linecache.py", "tokenize.py", "token.py", "inspect.py",
        "dis.py", "opcode.py", "copy.py", "struct.py", "string.py",
        "textwrap.py", "random.py", "hashlib.py", "bisect.py",
        "subprocess.py", "signal.py", "errno.py", "platform.py",
        "locale.py", "_strptime.py", "calendar.py", "datetime.py",
        "pickle.py", "_compat_pickle.py", "numbers.py", "decimal.py",
        "_pydecimal.py", "fractions.py", "json/__init__.py",
        "json/decoder.py", "json/encoder.py", "json/scanner.py",
        "urllib/__init__.py", "urllib/parse.py", "tempfile.py",
        "shutil.py", "zipfile.py", "gzip.py", "tarfile.py",
    ]
    
    for module in essential_modules:
        src = system_lib / module
        dst = lib_dir / module
        
        if src.exists():
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dst)
            print(f"  Copied: {module}")
        else:
            print(f"  Warning: {module} not found")
    
    # Copy entire directories
    for dir_name in ["encodings", "collections", "importlib", "json", "urllib", "email", "ctypes"]:
        src_dir = system_lib / dir_name
        dst_dir = lib_dir / dir_name
        if src_dir.exists() and src_dir.is_dir():
            if dst_dir.exists():
                shutil.rmtree(dst_dir)
            shutil.copytree(src_dir, dst_dir)
            print(f"  Copied directory: {dir_name}/")
    
    # Step 4: Copy lib-dynload (binary extensions)
    lib_dynload_src = system_lib / "lib-dynload"
    lib_dynload_dst = lib_dir / "lib-dynload"
    if lib_dynload_src.exists():
        shutil.copytree(lib_dynload_src, lib_dynload_dst)
        print("Copied lib-dynload modules")
    
    # Step 5: Install packages using pip with --target
    print("\nInstalling required packages...")
    # Use NumPy 1.x for compatibility with scipy and librosa
    packages = [
        "numpy==1.24.4",  # Last 1.x version
        "scipy==1.11.4",
        "scikit-learn==1.3.2",
        "lazy_loader==0.3",
        "librosa==0.10.2.post1",
        "audioread==3.0.1",
        "soundfile==0.12.1",
        "joblib==1.3.2",
        "numba==0.59.1",  # Compatible with numpy 1.24
        "llvmlite==0.42.0",  # Compatible with numba 0.59
    ]
    
    for package in packages:
        print(f"\nInstalling {package}...")
        result = subprocess.run([
            sys.executable, "-m", "pip", "install",
            "--target", str(site_packages),
            "--no-deps",  # We'll manage dependencies manually
            "--force-reinstall",
            package
        ], capture_output=True, text=True)
        
        if result.returncode != 0:
            print(f"Error installing {package}:")
            print(result.stderr)
        else:
            print(f"Successfully installed {package}")
    
    # Step 6: Test the installation
    print("\n" + "="*50)
    print("Testing installation...")
    print("="*50)
    
    # Add our runtime to Python path for testing
    old_path = sys.path.copy()
    sys.path.insert(0, str(site_packages))
    
    try:
        # Test numpy
        import numpy as np
        print(f"✓ NumPy {np.__version__} imported successfully")
        test_array = np.array([1, 2, 3])
        print(f"✓ NumPy array creation works: {test_array}")
        
        # Test librosa
        import librosa
        print(f"✓ Librosa {librosa.__version__} imported successfully")
        
        # Test feature extraction
        test_signal = np.sin(2 * np.pi * 440 * np.linspace(0, 1, 44100))
        centroid = librosa.feature.spectral_centroid(y=test_signal, sr=44100)
        print(f"✓ Librosa feature extraction works: centroid shape = {centroid.shape}")
        
        print("\n✅ All tests passed! Python runtime is ready.")
        
    except Exception as e:
        print(f"\n❌ Test failed: {e}")
        import traceback
        traceback.print_exc()
    finally:
        sys.path = old_path
    
    print(f"\nPython runtime created at: {runtime_dir}")
    return runtime_dir

if __name__ == "__main__":
    setup_python_runtime()