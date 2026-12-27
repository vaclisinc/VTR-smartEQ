#!/bin/bash
# Copy minimal Python standard library for embedded Python

PYTHON_SRC="/Library/Developer/CommandLineTools/Library/Frameworks/Python3.framework/Versions/3.9/lib/python3.9"
PYTHON_DST="$1"

if [ -z "$1" ]; then
    echo "Usage: $0 <destination_python_lib_dir>"
    exit 1
fi

mkdir -p "$PYTHON_DST"

# Core modules needed for Python initialization
CORE_MODULES=(
    "abc.py"
    "site.py"
    "os.py"
    "posixpath.py"
    "stat.py"
    "genericpath.py"
    "_collections_abc.py"
    "io.py"
    "codecs.py"
    "encodings/__init__.py"
    "warnings.py"
    "functools.py"
    "types.py"
    "keyword.py"
    "operator.py"
    "reprlib.py"
    "weakref.py"
    "copyreg.py"
    "_weakrefset.py"
    "_bootlocale.py"
    "_sitebuiltins.py"
    "sysconfig.py"
    "_sysconfigdata__darwin_darwin.py"
    "enum.py"
    "re.py"
    "sre_compile.py"
    "sre_parse.py"
    "sre_constants.py"
    "collections/__init__.py"
    "collections/abc.py"
    "heapq.py"
    "bisect.py"
    "itertools.py"
)

echo "Copying core Python modules..."
for module in "${CORE_MODULES[@]}"; do
    src="$PYTHON_SRC/$module"
    dst="$PYTHON_DST/$module"
    
    # Create directory if module is in a subdirectory
    dst_dir=$(dirname "$dst")
    mkdir -p "$dst_dir"
    
    if [ -f "$src" ]; then
        cp "$src" "$dst"
        echo "Copied: $module"
    else
        echo "Warning: $module not found"
    fi
done

echo "Done copying Python standard library modules"