#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# The Dockerized Ubuntu+muPDF stack is stable with ASan/UBSan.
# TSan is intentionally not included due a known runtime mapping failure.
BUILD_DIR="${BUILD_DIR:-build-asan-ubsan}" \
ENABLE_ASAN=ON \
ENABLE_UBSAN=ON \
ENABLE_TSAN=OFF \
ENABLE_TESTS=ON \
"${ROOT_DIR}/scripts/build.sh" "$@"
