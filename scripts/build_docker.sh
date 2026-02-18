#!/bin/bash
set -e
echo "Building Docker image..."
docker build -t pdf_splitter_build .

echo "Running build inside Docker..."
# Run build commands inside container
# Use user's UID to avoid permission issues with mounted volume
USER_ID=$(id -u)
GROUP_ID=$(id -g)

docker run --rm -u $USER_ID:$GROUP_ID -v $(pwd):/app pdf_splitter_build /bin/bash -c "mkdir -p build && cd build && cmake .. && make"
