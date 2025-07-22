# VTR-Plugin Python Integration Guide

## Overview

This guide describes the new PyInstaller-based external process approach for Python feature extraction in the VTR-plugin, which solves the portability issues with embedded Python.

## Architecture

### External Process Approach
- Python feature extraction runs as a separate executable
- Communication via socket-based IPC with shared memory optimization
- Platform-specific executables built with PyInstaller
- Automatic fallback to embedded Python if executables not found

### Benefits
1. **Smaller Plugin Size**: Plugin itself is much smaller without embedded Python
2. **Process Isolation**: Python crashes won't affect the plugin
3. **Easier Updates**: Can update feature extractor without rebuilding plugin
4. **No GIL Issues**: Python runs in separate process
5. **Better Security**: Process sandboxing, clearer permissions

## Building the Feature Extractor Executables

### Prerequisites
```bash
# Install Python 3.9+ and pip
python3 --version  # Should be 3.9 or higher
pip install virtualenv
```

### Build for Current Platform
```bash
cd /path/to/VTR-plugin
chmod +x scripts/build_feature_extractor.sh
./scripts/build_feature_extractor.sh
```

This creates platform-specific executable in `Resources/FeatureExtractors/`

### Cross-Platform Building
You need to build on each target platform:

1. **macOS Intel**: Build on Intel Mac → `feature_extractor_macos_x64`
2. **macOS ARM**: Build on M1/M2 Mac → `feature_extractor_macos_arm64`
3. **Windows**: Build on Windows → `feature_extractor_windows.exe`

## Testing

### 1. Test IPC Communication
```bash
# Test the feature extractor service
python test_feature_extractor_ipc.py

# Run latency benchmark
python test_feature_extractor_ipc.py --benchmark
```

### 2. Compare Performance
```bash
# Compare embedded vs external process performance
python test_performance_comparison.py
```

Expected results:
- External process adds ~1-3ms latency
- Still real-time capable for buffer sizes ≥256 samples
- Shared memory significantly faster than JSON transfer

## Integration with Plugin

### Using in Your Code

The plugin automatically detects and uses the best available method:

```cpp
// In your processor or where you need feature extraction
#include "VTR/FeatureExtractorBase.h"

// Create extractor (auto-detects best method)
auto extractor = FeatureExtractorBase::create();

// Initialize
if (!extractor->initialize()) {
    // Handle error
}

// Extract features
std::vector<float> audioData = // your audio buffer
std::vector<float> features = extractor->extractFeatures(audioData, sampleRate);

// Check implementation being used
DBG("Using: " << extractor->getImplementationName());
```

### Force Specific Implementation
```cpp
// Force external process
auto extractor = FeatureExtractorBase::create(
    FeatureExtractorBase::Mode::ExternalProcess
);

// Force embedded Python
auto extractor = FeatureExtractorBase::create(
    FeatureExtractorBase::Mode::EmbeddedPython
);
```

## Deployment

### Plugin Bundle Structure
```
VTR-smartEQ.vst3/
├── Contents/
│   ├── MacOS/
│   │   └── VTR-smartEQ
│   └── Resources/
│       ├── FeatureExtractors/
│       │   ├── feature_extractor_macos_x64
│       │   └── feature_extractor_macos_arm64
│       └── python_runtime/  (optional, for embedded fallback)
```

### Building the Plugin
```bash
# Clean build directory
rm -rf build
mkdir build
cd build

# Configure and build
cmake ..
cmake --build . --config Release

# The plugin will automatically bundle the executables if found
```

## Troubleshooting

### Common Issues

1. **"Feature extractor executable not found"**
   - Run `scripts/build_feature_extractor.sh` first
   - Check `Resources/FeatureExtractors/` exists
   - Ensure correct platform executable is present

2. **"Failed to start feature extractor process"**
   - Check executable permissions: `chmod +x feature_extractor_*`
   - Check antivirus isn't blocking the executable
   - Look at `/tmp/vtr_feature_extractor.log` for errors

3. **High latency on first call**
   - Normal - process startup takes 100-500ms
   - Subsequent calls should be <5ms
   - Process stays running between calls

4. **Process dies unexpectedly**
   - Check system resources (memory)
   - Look for Python errors in log file
   - Process auto-restarts on next feature request

### Debug Mode
Set environment variable for detailed logging:
```bash
export VTR_DEBUG=1
# Then run your DAW
```

## Performance Optimization

### Recommended Settings
- Use shared memory (automatic on macOS/Linux)
- Keep buffer sizes ≥256 samples for best performance
- Cache feature extraction results when possible

### Latency Expectations
- Process startup: 100-500ms (one-time)
- Per-request overhead: 1-3ms
- Suitable for real-time at common buffer sizes

## Future Improvements

1. **Windows Shared Memory**: Currently uses JSON fallback
2. **Multi-instance Optimization**: Share process across plugin instances
3. **GPU Acceleration**: Could add GPU support in Python
4. **Remote Processing**: Could run on different machine

## Summary

The PyInstaller executable approach provides a robust solution for Python integration in audio plugins:
- ✅ No Python installation required by users
- ✅ Cross-platform with platform-specific builds
- ✅ Real-time capable with minimal latency
- ✅ Smaller plugin size
- ✅ Easier to maintain and update

Choose this approach when:
- You need Python libraries that can't be ported to C++
- Plugin size is a concern
- You want process isolation
- You need to update feature extraction independently