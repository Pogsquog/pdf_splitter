#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
IMAGE_NAME="pdf_splitter_builder"

build_type="${1:-Release}"
sanitizer="${2:-none}"

echo "Building pdf_splitter (type=$build_type, sanitizer=$sanitizer)"

docker build -t "$IMAGE_NAME" -f "$SCRIPT_DIR/Dockerfile" "$SCRIPT_DIR"

docker run --rm \
    -v "$PROJECT_DIR:/src:ro" \
    -v "$PROJECT_DIR/build:/build" \
    "$IMAGE_NAME" \
    -c "
        set -e
        cp -r /src/* /build/
        cd /build
        
        cmake_args="-DCMAKE_BUILD_TYPE=$build_type"
        
        if [ "$sanitizer" = "asan" ]; then
            cmake_args="\$cmake_args -DENABLE_ASAN=ON"
        elif [ "$sanitizer" = "ubsan" ]; then
            cmake_args="\$cmake_args -DENABLE_UBSAN=ON"
        elif [ "$sanitizer" = "tsan" ]; then
            cmake_args="\$cmake_args -DENABLE_TSAN=ON"
        fi
        
        cmake -B build \$cmake_args
        cmake --build build -j\$(nproc)
        
        if [ -f build/tests/pdf_splitter_tests ]; then
            cd build
            ctest --output-on-failure
        fi
    "

echo "Build complete. Binary at: $PROJECT_DIR/build/build/pdf_splitter"
