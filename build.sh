#!/bin/bash
#
# build.sh - Build helper script for pdf_splitter
#
# Usage:
#   ./build.sh debug      - Debug build
#   ./build.sh release    - Release build
#   ./build.sh sanitize   - Build with sanitizers (ASAN + UBSAN)
#   ./build.sh test       - Run tests with coverage
#   ./build.sh coverage   - Generate coverage report
#   ./build.sh clean      - Clean build artifacts
#   ./build.sh docker     - Build using Docker container
#   ./build.sh help       - Show this help message
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
DOCKER_IMAGE="pdf_splitter_build:latest"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

print_status() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARN]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

show_help() {
    cat << EOF
Build helper script for pdf_splitter

Usage:
  ./build.sh <command> [options]

Commands:
  debug       Debug build with symbols and no optimization
  release     Release build with optimizations
  sanitize    Build with Address and Undefined Behavior sanitizers
  test        Build and run tests
  test-sanitize  Build and run tests with sanitizers enabled
  coverage    Generate code coverage report (requires test run first)
  clean       Remove build artifacts
  docker      Build using Docker container for reproducibility
  help        Show this help message

Examples:
  ./build.sh debug
  ./build.sh sanitize
  ./build.sh test
  ./build.sh docker release

EOF
}

build() {
    local build_type="$1"
    local cmake_args="$2"
    
    print_status "Configuring build (${build_type})..."
    
    mkdir -p "${BUILD_DIR}"
    cd "${BUILD_DIR}"
    
    cmake .. \
        -DCMAKE_BUILD_TYPE="${build_type}" \
        ${cmake_args}
    
    print_status "Building..."
    cmake --build . --parallel "$(nproc)"
    
    print_status "Build complete!"
    echo ""
    echo "Binary location: ${BUILD_DIR}/pdf_splitter"
    
    if [[ -f "${BUILD_DIR}/test_pdf_splitter" ]]; then
        echo "Test binary location: ${BUILD_DIR}/test_pdf_splitter"
    fi
}

cmd_debug() {
    build "Debug" "-DBUILD_TESTS=ON"
}

cmd_release() {
    build "Release" "-DBUILD_TESTS=ON"
}

cmd_sanitize() {
    build "Debug" "-DBUILD_TESTS=ON -DENABLE_ASAN=ON -DENABLE_UBSAN=ON"
}

cmd_test() {
    print_status "Building and running tests..."
    
    mkdir -p "${BUILD_DIR}"
    cd "${BUILD_DIR}"
    
    cmake .. \
        -DCMAKE_BUILD_TYPE="Debug" \
        -DBUILD_TESTS=ON \
        -DENABLE_COVERAGE=ON
    
    cmake --build . --parallel "$(nproc)"
    
    print_status "Running tests..."
    ctest --output-on-failure
    
    print_status "Tests complete!"
}

cmd_test_sanitize() {
    print_status "Building and running tests with sanitizers..."
    
    mkdir -p "${BUILD_DIR}"
    cd "${BUILD_DIR}"
    
    cmake .. \
        -DCMAKE_BUILD_TYPE="Debug" \
        -DBUILD_TESTS=ON \
        -DENABLE_ASAN=ON \
        -DENABLE_UBSAN=ON
    
    cmake --build . --parallel "$(nproc)"
    
    print_status "Running tests with sanitizers..."
    ASAN_OPTIONS=detect_leaks=1:halt_on_error=0 \
    UBSAN_OPTIONS=halt_on_error=0:print_stacktrace=1 \
    ctest --output-on-failure
    
    print_status "Sanitizer tests complete!"
}

cmd_coverage() {
    if [[ ! -f "${BUILD_DIR}/coverage_report/index.html" ]]; then
        print_error "Coverage data not found. Run './build.sh test' first."
        exit 1
    fi
    
    print_status "Coverage report available at: ${BUILD_DIR}/coverage_report/index.html"
    
    # Try to open in browser if possible
    if command -v xdg-open &> /dev/null; then
        xdg-open "${BUILD_DIR}/coverage_report/index.html"
    elif command -v open &> /dev/null; then
        open "${BUILD_DIR}/coverage_report/index.html"
    fi
}

cmd_clean() {
    print_status "Cleaning build artifacts..."
    rm -rf "${BUILD_DIR}"
    print_status "Clean complete!"
}

cmd_docker() {
    local build_cmd="${1:-debug}"
    
    print_status "Building Docker image..."
    docker build -t "${DOCKER_IMAGE}" "${SCRIPT_DIR}"
    
    print_status "Running build in Docker container..."
    docker run --rm \
        -v "${SCRIPT_DIR}:/workspace" \
        -w /workspace \
        "${DOCKER_IMAGE}" \
        ./build.sh "${build_cmd}"
    
    print_status "Docker build complete!"
}

# Main command handling
case "${1:-}" in
    debug)
        cmd_debug
        ;;
    release)
        cmd_release
        ;;
    sanitize)
        cmd_sanitize
        ;;
    test)
        cmd_test
        ;;
    test-sanitize|test_sanitize)
        cmd_test_sanitize
        ;;
    coverage)
        cmd_coverage
        ;;
    clean)
        cmd_clean
        ;;
    docker)
        cmd_docker "${2:-debug}"
        ;;
    help|--help|-h)
        show_help
        ;;
    "")
        print_error "No command specified."
        echo ""
        show_help
        exit 1
        ;;
    *)
        print_error "Unknown command: $1"
        echo ""
        show_help
        exit 1
        ;;
esac
