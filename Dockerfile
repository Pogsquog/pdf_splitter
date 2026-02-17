# PDF Splitter Docker Build Environment
# Provides a reproducible build environment with MuPDF and all dependencies

FROM ubuntu:22.04

# Prevent interactive prompts during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Install build dependencies
RUN apt-get update && apt-get install -y \
    # Build tools
    build-essential \
    cmake \
    cmake-data \
    pkg-config \
    git \
    # MuPDF and dependencies
    libmupdf-dev \
    libfreetype6-dev \
    libjpeg-dev \
    libpng-dev \
    zlib1g-dev \
    # Additional MuPDF dependencies
    libopenjp2-7-dev \
    libjbig2dec0-dev \
    libharfbuzz-dev \
    libfontconfig1-dev \
    libmujs-dev \
    libgumbo-dev \
    libextractor-dev \
    # Testing tools (gcov is included with build-essential)
    lcov \
    # Cleanup
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /workspace

# Default command
CMD ["/bin/bash"]
