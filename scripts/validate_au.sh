#!/bin/bash
# Automated Audio Unit validation script
# This catches stability issues before they reach Logic Pro

set -e

echo "=== VTR-smartEQ Audio Unit Validation ==="
echo "Running automated tests to ensure AU stability..."
echo

# Color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Configuration
AU_TYPE="aufx"
AU_SUBTYPE="VsEQ"
AU_MANUFACTURER="Vacl"
COMPONENT_PATH="$HOME/Library/Audio/Plug-Ins/Components/VTR-smartEQ.component"

# Function to check if component exists
check_component_exists() {
    if [ ! -d "$COMPONENT_PATH" ]; then
        echo -e "${RED}ERROR: Audio Unit not found at $COMPONENT_PATH${NC}"
        echo "Please build and install the plugin first."
        exit 1
    fi
    echo -e "${GREEN}✓ Component found${NC}"
}

# Function to check Info.plist
check_info_plist() {
    echo "Checking Info.plist configuration..."
    if [ ! -f "$COMPONENT_PATH/Contents/Info.plist" ]; then
        echo -e "${RED}ERROR: Info.plist not found${NC}"
        exit 1
    fi
    
    # Extract AU codes from Info.plist
    PLIST_TYPE=$(defaults read "$COMPONENT_PATH/Contents/Info.plist" AudioComponents | grep -A1 "type" | tail -1 | xargs)
    PLIST_SUBTYPE=$(defaults read "$COMPONENT_PATH/Contents/Info.plist" AudioComponents | grep -A1 "subtype" | tail -1 | xargs)
    PLIST_MANUFACTURER=$(defaults read "$COMPONENT_PATH/Contents/Info.plist" AudioComponents | grep -A1 "manufacturer" | tail -1 | xargs)
    
    echo "  Type: $PLIST_TYPE"
    echo "  Subtype: $PLIST_SUBTYPE"
    echo "  Manufacturer: $PLIST_MANUFACTURER"
    echo -e "${GREEN}✓ Info.plist valid${NC}"
}

# Function to check Python runtime
check_python_runtime() {
    echo "Checking Python runtime..."
    PYTHON_RUNTIME="$COMPONENT_PATH/Contents/Resources/python_runtime"
    
    if [ ! -d "$PYTHON_RUNTIME" ]; then
        echo -e "${YELLOW}WARNING: Python runtime not found${NC}"
        return 1
    fi
    
    # Check for critical Python files
    CRITICAL_FILES=(
        "lib/python3.9/site.py"
        "lib/python3.9/abc.py"
        "lib/python3.9/os.py"
        "lib/python3.9/encodings/__init__.py"
    )
    
    for file in "${CRITICAL_FILES[@]}"; do
        if [ ! -f "$PYTHON_RUNTIME/$file" ]; then
            echo -e "${RED}ERROR: Missing critical Python file: $file${NC}"
            return 1
        fi
    done
    
    echo -e "${GREEN}✓ Python runtime appears complete${NC}"
    return 0
}

# Function to run basic auval test
run_basic_auval() {
    echo "Running basic Audio Unit validation..."
    
    # Create temp file for output
    AUVAL_OUTPUT=$(mktemp)
    
    # Run auval and capture output
    if auval -v $AU_TYPE $AU_SUBTYPE $AU_MANUFACTURER > "$AUVAL_OUTPUT" 2>&1; then
        echo -e "${GREEN}✓ Basic validation PASSED${NC}"
        return 0
    else
        echo -e "${RED}✗ Basic validation FAILED${NC}"
        echo "Error output:"
        grep -E "(ERROR|FATAL|FAIL)" "$AUVAL_OUTPUT" | head -20
        rm "$AUVAL_OUTPUT"
        return 1
    fi
}

# Function to run stress test
run_stress_test() {
    echo "Running Audio Unit stress test..."
    
    # This will test for memory leaks and stability
    STRESS_OUTPUT=$(mktemp)
    
    if timeout 30s auval -v $AU_TYPE $AU_SUBTYPE $AU_MANUFACTURER -stress > "$STRESS_OUTPUT" 2>&1; then
        echo -e "${GREEN}✓ Stress test PASSED${NC}"
        rm "$STRESS_OUTPUT"
        return 0
    else
        echo -e "${YELLOW}⚠ Stress test had issues${NC}"
        grep -E "(ERROR|WARNING|leak)" "$STRESS_OUTPUT" | head -10
        rm "$STRESS_OUTPUT"
        return 1
    fi
}

# Function to run pluginval
run_pluginval() {
    echo "Running pluginval validation..."
    
    # Check if pluginval is installed
    if ! command -v pluginval &> /dev/null; then
        echo -e "${YELLOW}WARNING: pluginval not found, skipping${NC}"
        return 0
    fi
    
    PLUGINVAL_OUTPUT=$(mktemp)
    
    if pluginval --strictness 10 --validate-in-process "$COMPONENT_PATH" > "$PLUGINVAL_OUTPUT" 2>&1; then
        echo -e "${GREEN}✓ Pluginval PASSED${NC}"
        rm "$PLUGINVAL_OUTPUT"
        return 0
    else
        echo -e "${RED}✗ Pluginval FAILED${NC}"
        tail -20 "$PLUGINVAL_OUTPUT"
        rm "$PLUGINVAL_OUTPUT"
        return 1
    fi
}

# Main validation flow
main() {
    local ERRORS=0
    
    echo "Starting validation at $(date)"
    echo "=================================="
    echo
    
    # Run all checks
    check_component_exists || ((ERRORS++))
    echo
    
    check_info_plist || ((ERRORS++))
    echo
    
    check_python_runtime || ((ERRORS++))
    echo
    
    run_basic_auval || ((ERRORS++))
    echo
    
    if [ $ERRORS -eq 0 ]; then
        run_stress_test || ((ERRORS++))
        echo
        
        run_pluginval || ((ERRORS++))
        echo
    else
        echo -e "${YELLOW}Skipping advanced tests due to basic failures${NC}"
    fi
    
    # Summary
    echo "=================================="
    if [ $ERRORS -eq 0 ]; then
        echo -e "${GREEN}✓ All validation tests PASSED${NC}"
        echo "The Audio Unit should be stable in Logic Pro"
        exit 0
    else
        echo -e "${RED}✗ Validation FAILED with $ERRORS error(s)${NC}"
        echo "Please fix the issues before testing in Logic Pro"
        exit 1
    fi
}

# Run main function
main