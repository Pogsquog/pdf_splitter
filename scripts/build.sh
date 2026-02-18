#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE_NAME="pdf_splitter-build"
BUILD_DIR="${BUILD_DIR:-build}"

ENABLE_TESTS="${ENABLE_TESTS:-ON}"
ENABLE_COVERAGE="${ENABLE_COVERAGE:-OFF}"
ENABLE_ASAN="${ENABLE_ASAN:-OFF}"
ENABLE_UBSAN="${ENABLE_UBSAN:-OFF}"
ENABLE_TSAN="${ENABLE_TSAN:-OFF}"

if [[ "${1:-}" == "--no-docker-build" ]]; then
  shift
else
  docker build -t "${IMAGE_NAME}" "${ROOT_DIR}"
fi

docker run --rm \
  -v "${ROOT_DIR}:/workspace" \
  -w /workspace \
  "${IMAGE_NAME}" \
  bash -lc "
    set -euo pipefail
    cmake -S . -B ${BUILD_DIR} -G Ninja \\
      -DBUILD_TESTING=${ENABLE_TESTS} \\
      -DPDF_SPLIT_ENABLE_COVERAGE=${ENABLE_COVERAGE} \\
      -DPDF_SPLIT_ENABLE_ASAN=${ENABLE_ASAN} \\
      -DPDF_SPLIT_ENABLE_UBSAN=${ENABLE_UBSAN} \\
      -DPDF_SPLIT_ENABLE_TSAN=${ENABLE_TSAN} && \\
    cmake --build ${BUILD_DIR}

    if [[ '${ENABLE_TESTS}' == 'ON' ]]; then
      ctest --test-dir ${BUILD_DIR} --output-on-failure
    fi

    if [[ '${ENABLE_COVERAGE}' == 'ON' ]]; then
      rm -rf ${BUILD_DIR}/coverage
      mkdir -p ${BUILD_DIR}/coverage
      gcovr --root . --object-directory ${BUILD_DIR} --xml-pretty --output ${BUILD_DIR}/coverage/coverage.xml
      gcovr --root . --object-directory ${BUILD_DIR} --html-details --output ${BUILD_DIR}/coverage/index.html
    fi
  "

if [[ "${ENABLE_TESTS}" == "ON" ]]; then
  echo "Build and tests completed successfully."
else
  echo "Build completed successfully."
fi
