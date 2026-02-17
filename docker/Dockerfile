FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libfreetype6-dev \
    libmupdf-dev \
    mupdf-tools \
    lcov \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build

ENTRYPOINT ["/bin/bash"]
