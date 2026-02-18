FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    libmupdf-dev \
    libfreetype-dev \
    libmujs-dev \
    libgumbo-dev \
    libopenjp2-7-dev \
    libjbig2dec0-dev \
    libjpeg-dev \
    zlib1g-dev \
    libharfbuzz-dev \
    lcov \
    gcovr \
    poppler-utils \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
