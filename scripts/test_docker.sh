#!/bin/bash
set -e
echo "Running tests in Docker..."
# Ensure build is fresh
./scripts/build_docker.sh

echo "Executing tests..."
USER_ID=$(id -u)
GROUP_ID=$(id -g)
docker run --rm -u $USER_ID:$GROUP_ID -v $(pwd):/app pdf_splitter_build /bin/bash -c "cd build && ctest --output-on-failure"
