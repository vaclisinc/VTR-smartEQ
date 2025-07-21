#!/bin/bash

# Build script for creating platform-specific feature extractor executables
# This script uses PyInstaller to create standalone executables

set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_ROOT/build_executables"
OUTPUT_DIR="$PROJECT_ROOT/Resources/FeatureExtractors"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}Building Feature Extractor Executables${NC}"

# Detect platform
PLATFORM="unknown"
ARCH="unknown"

if [[ "$OSTYPE" == "darwin"* ]]; then
    PLATFORM="macos"
    if [[ $(uname -m) == "arm64" ]]; then
        ARCH="arm64"
    else
        ARCH="x64"
    fi
elif [[ "$OSTYPE" == "msys" ]] || [[ "$OSTYPE" == "win32" ]]; then
    PLATFORM="windows"
    ARCH="x64"
else
    echo -e "${RED}Unsupported platform: $OSTYPE${NC}"
    exit 1
fi

echo -e "Platform: ${YELLOW}$PLATFORM-$ARCH${NC}"

# Clean previous builds
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR"
mkdir -p "$OUTPUT_DIR"

cd "$BUILD_DIR"

# Create virtual environment for building
echo -e "${GREEN}Creating build environment...${NC}"
python3 -m venv build_env
source build_env/bin/activate

# Install required packages
echo -e "${GREEN}Installing dependencies...${NC}"
pip install --upgrade pip

# Check Python version and install compatible versions
PYTHON_VERSION=$(python3 -c "import sys; print(f'{sys.version_info.major}.{sys.version_info.minor}')")
echo -e "${YELLOW}Python version: $PYTHON_VERSION${NC}"

if [[ "$PYTHON_VERSION" == "3.13" ]]; then
    # Python 3.13 support
    pip install pyinstaller>=6.10.0
    pip install numpy>=1.26.0
    pip install scipy>=1.11.0
    pip install librosa>=0.10.0
    pip install numba>=0.58.0
elif [[ "$PYTHON_VERSION" == "3.12" ]]; then
    # Python 3.12 support
    pip install pyinstaller>=6.0.0
    pip install numpy>=1.24.0
    pip install scipy>=1.10.0
    pip install librosa>=0.10.0
    pip install numba>=0.57.0
elif [[ "$PYTHON_VERSION" == "3.11" ]]; then
    # Python 3.11 support
    pip install pyinstaller==5.13.2
    pip install numpy==1.24.3
    pip install scipy==1.10.1
    pip install librosa==0.10.0
    pip install numba==0.57.0
elif [[ "$PYTHON_VERSION" == "3.10" ]] || [[ "$PYTHON_VERSION" == "3.9" ]]; then
    # Python 3.9/3.10 support (original versions)
    pip install pyinstaller==5.13.2
    pip install numpy==1.21.6
    pip install scipy==1.7.3
    pip install librosa==0.9.2
    pip install numba==0.56.4
else
    echo -e "${RED}Unsupported Python version: $PYTHON_VERSION${NC}"
    echo "Please use Python 3.9 or newer"
    exit 1
fi

# Copy the feature extractor script
cp "$PROJECT_ROOT/feature_extractor_service.py" .

# Create PyInstaller spec file with optimizations
cat > feature_extractor.spec << 'EOF'
# -*- mode: python ; coding: utf-8 -*-

a = Analysis(
    ['feature_extractor_service.py'],
    pathex=[],
    binaries=[],
    datas=[],
    hiddenimports=['librosa', 'numba', 'scipy', 'sklearn'],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=[
        'matplotlib',
        'IPython',
        'jupyter',
        'notebook',
        'pandas',
        'PIL',
        'tkinter',
        'PyQt5',
        'PyQt6',
        'PySide2',
        'PySide6',
        'cv2',
        'tensorflow',
        'torch',
        'pytest',
    ],
    noarchive=False,
)

pyz = PYZ(a.pure)

exe = EXE(
    pyz,
    a.scripts,
    a.binaries,
    a.datas,
    [],
    name='feature_extractor',
    debug=False,
    bootloader_ignore_signals=False,
    strip=True,
    upx=True,
    upx_exclude=[],
    runtime_tmpdir=None,
    console=True,
    disable_windowed_traceback=False,
    argv_emulation=False,
    target_arch=None,
    codesign_identity=None,
    entitlements_file=None,
)
EOF

# Build the executable
echo -e "${GREEN}Building executable...${NC}"
pyinstaller feature_extractor.spec --clean

# Determine output name based on platform
if [[ "$PLATFORM" == "macos" ]]; then
    if [[ "$ARCH" == "arm64" ]]; then
        OUTPUT_NAME="feature_extractor_macos_arm64"
    else
        OUTPUT_NAME="feature_extractor_macos_x64"
    fi
elif [[ "$PLATFORM" == "windows" ]]; then
    OUTPUT_NAME="feature_extractor_windows.exe"
fi

# Copy to resources directory
echo -e "${GREEN}Copying executable to Resources...${NC}"
cp "dist/feature_extractor" "$OUTPUT_DIR/$OUTPUT_NAME" 2>/dev/null || \
cp "dist/feature_extractor.exe" "$OUTPUT_DIR/$OUTPUT_NAME" 2>/dev/null

# Make executable (for macOS/Linux)
if [[ "$PLATFORM" == "macos" ]]; then
    chmod +x "$OUTPUT_DIR/$OUTPUT_NAME"
fi

# Get file size
SIZE=$(du -h "$OUTPUT_DIR/$OUTPUT_NAME" | cut -f1)

echo -e "${GREEN}Build complete!${NC}"
echo -e "Executable: ${YELLOW}$OUTPUT_DIR/$OUTPUT_NAME${NC}"
echo -e "Size: ${YELLOW}$SIZE${NC}"

# Test the executable
echo -e "\n${GREEN}Testing executable...${NC}"
cd "$PROJECT_ROOT"
"$OUTPUT_DIR/$OUTPUT_NAME" &
EXTRACTOR_PID=$!

# Wait longer for the service to fully start
echo "Waiting for service to start..."
sleep 5

# Run a simple test with retry logic
python3 -c "
import socket, json, struct
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
try:
    s.connect(('localhost', 45678))
    req = json.dumps({'cmd': 'ping'}).encode('utf-8')
    s.sendall(struct.pack('!I', len(req)))
    s.sendall(req)
    length_data = s.recv(4)
    msg_length = struct.unpack('!I', length_data)[0]
    response = s.recv(msg_length)
    result = json.loads(response.decode('utf-8'))
    if result.get('message') == 'pong':
        print('✅ Executable test passed!')
    else:
        print('❌ Test failed:', result)
except Exception as e:
    print('❌ Connection failed:', e)
finally:
    s.close()
"

# Kill the test process
kill $EXTRACTOR_PID 2>/dev/null

echo -e "\n${YELLOW}Notes:${NC}"
echo "1. This built executable for $PLATFORM-$ARCH only"
echo "2. Build on each target platform for complete support"
echo "3. Consider using GitHub Actions for automated cross-platform builds"

# Deactivate virtual environment
deactivate

# Optional: Create info file
cat > "$OUTPUT_DIR/build_info.json" << EOF
{
    "platform": "$PLATFORM",
    "architecture": "$ARCH",
    "build_date": "$(date -u +"%Y-%m-%d %H:%M:%S UTC")",
    "file_size": "$SIZE",
    "python_version": "$(python3 --version | cut -d' ' -f2)",
    "executable": "$OUTPUT_NAME"
}
EOF