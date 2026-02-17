# pdf_splitter

A C++ command-line application for splitting PDF files by page range, producing new PDFs containing just the selected pages.

Built using [MuPDF](https://github.com/ArtifexSoftware/mupdf) for high-quality PDF processing.

## Features

- Extract page ranges from PDF documents
- 1-based page indexing (user-friendly)
- Automatic output naming: `<original>_split_<start>-<end>.pdf`
- Dockerized builds for reproducibility
- Comprehensive test suite with sanitizer support
- GitHub Actions CI/CD integration

## Quick Start

### Example Usage

Extract pages 6 to 8 (inclusive) from `my.pdf`:

```bash
pdf_splitter my.pdf 6 8
```

This creates: `my_split_6-8.pdf`

### Building

#### Local Build (requires MuPDF)

```bash
# Debug build
./build.sh debug

# Release build
./build.sh release

# Build with sanitizers (ASAN + UBSAN)
./build.sh sanitize

# Run tests with sanitizers
./build.sh test-sanitize

# Clean build artifacts
./build.sh clean
```

#### Docker Build (recommended)

```bash
# Build using Docker container
./build.sh docker release

# Build debug version in Docker
./build.sh docker debug
```

### Dependencies

**Runtime:**
- MuPDF 1.19+ (libmupdf, libmupdf-third)

**Build:**
- CMake 3.16+
- C++17 compatible compiler (GCC 11+, Clang 12+)
- pkg-config

**Docker Build:**
- Docker

**Development (optional):**
- Catch2 (automatically downloaded for tests)
- lcov, gcov (for coverage reports)

#### Installing Dependencies

**Ubuntu/Debian:**
```bash
sudo apt-get install \
    build-essential cmake pkg-config \
    libmupdf-dev libmupdf-third \
    libfreetype6-dev libjpeg-dev libpng-dev zlib1g-dev \
    libopenjp2-7-dev libjbig2dec0-dev \
    libharfbuzz-dev libfontconfig1-dev \
    libmujs-dev libgumbo-dev libextractor-dev
```

**macOS (Homebrew):**
```bash
brew install cmake mupdf
```

## Command Line Reference

```
Usage: pdf_splitter <input.pdf> <start_page> <end_page>

Extracts pages from start_page to end_page (inclusive, 1-based indexing)
and creates a new PDF file with the extracted pages.

Arguments:
  input.pdf    Path to the input PDF file
  start_page   Starting page number (1-based, must be >= 1)
  end_page     Ending page number (1-based, must be >= start_page)

Output:
  Creates <stem>_split_<start>-<end>.pdf in the same directory as input

Examples:
  pdf_splitter document.pdf 1 5      # Extract pages 1-5
  pdf_splitter report.pdf 10 10     # Extract single page 10
  pdf_splitter manual.pdf 3 7       # Extract pages 3-7
```

## Build Options

CMake configuration options:

| Option | Default | Description |
|--------|---------|-------------|
| `BUILD_TESTS` | ON | Build unit tests |
| `ENABLE_ASAN` | OFF | Enable Address Sanitizer |
| `ENABLE_UBSAN` | OFF | Enable Undefined Behavior Sanitizer |
| `ENABLE_TSAN` | OFF | Enable Thread Sanitizer |
| `ENABLE_COVERAGE` | OFF | Enable code coverage |

Example with sanitizers:
```bash
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Debug \
    -DENABLE_ASAN=ON \
    -DENABLE_UBSAN=ON \
    -DBUILD_TESTS=ON
cmake --build build
```

## Testing

Run all tests:
```bash
./build.sh test
```

Run tests with sanitizers:
```bash
./build.sh test-sanitize
```

Generate coverage report:
```bash
./build.sh test
./build.sh coverage
# Opens coverage_report/index.html in browser
```

## Project Structure

```
pdf_splitter/
├── src/
│   └── pdf_splitter.cpp      # Main application
├── tests/
│   └── test_pdf_splitter.cpp # Unit tests
├── .github/
│   └── workflows/
│       └── ci.yml            # GitHub Actions CI/CD
├── build.sh                  # Build helper script
├── CMakeLists.txt            # CMake configuration
├── Dockerfile                # Docker build environment
├── .gitignore                # Git ignore rules
├── .dockerignore             # Docker ignore rules
└── README.md                 # This file
```

## CI/CD

GitHub Actions workflow (`.github/workflows/ci.yml`) provides:

- Automated builds on push/PR
- Test execution with coverage
- Sanitizer builds (ASAN, UBSAN)
- Docker build verification
- Release artifact generation

## License

This project uses MuPDF which is available under:
- GNU Affero General Public License (AGPL) v3
- Commercial licensing available from [Artifex Software](https://artifex.com/)

## Acknowledgments

- [MuPDF](https://mupdf.com/) - PDF processing library by Artifex Software
- [Catch2](https://github.com/catchorg/Catch2) - C++ testing framework
