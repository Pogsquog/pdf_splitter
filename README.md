# pdf_splitter

`pdf_splitter` is a C++ command-line tool that extracts an inclusive page range from a PDF into a new PDF.

## Usage

```bash
pdf_split <input_pdf> <start_page> <end_page>
```

Example:

```bash
pdf_split my.pdf 6 8
```

This creates `my_6_8.pdf` in the same directory as `my.pdf`.

## Behavior

- Page numbers are 1-based and inclusive.
- Invalid ranges fail with clear errors (no clamping).
- Exit code `0` on success, `1` on failure.

## Dependencies

- [muPDF](https://github.com/ArtifexSoftware/mupdf) (`libmupdf-dev`)
- CMake 3.16+
- C++17 compiler

## Local build

```bash
cmake -S . -B build -G Ninja -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Dockerized build helper

```bash
scripts/build.sh
```

Environment toggles:

- `ENABLE_TESTS=ON|OFF`
- `ENABLE_COVERAGE=ON|OFF`
- `ENABLE_ASAN=ON|OFF`
- `ENABLE_UBSAN=ON|OFF`
- `ENABLE_TSAN=ON|OFF`
- `BUILD_DIR=<dir>` (default: `build`)

Run tests with sanitizers in Docker:

```bash
scripts/run_sanitizers.sh --no-docker-build
# or explicitly:
BUILD_DIR=build-asan-ubsan ENABLE_ASAN=ON ENABLE_UBSAN=ON scripts/build.sh --no-docker-build
```

Note: ThreadSanitizer is not part of the default sanitizer run in this Dockerized environment due a known runtime incompatibility (`ThreadSanitizer: unexpected memory mapping`) with the current Ubuntu toolchain/runtime stack.

## Sanitizer options

CMake options:

- `-DPDF_SPLIT_ENABLE_ASAN=ON`
- `-DPDF_SPLIT_ENABLE_UBSAN=ON`
- `-DPDF_SPLIT_ENABLE_TSAN=ON`

## Coverage

Enable coverage flags:

```bash
cmake -S . -B build -G Ninja -DBUILD_TESTING=ON -DPDF_SPLIT_ENABLE_COVERAGE=ON
cmake --build build
ctest --test-dir build --output-on-failure
gcovr --root . --object-directory build --xml-pretty --output build/coverage/coverage.xml
gcovr --root . --object-directory build --html-details --output build/coverage/index.html
```

## CI/CD

GitHub Actions workflow (`.github/workflows/ci.yml`) provides:

- build + test matrix (GCC/Clang)
- coverage generation and artifact upload
- release build artifact upload on tags

## Verification with sample.pdf

`sample.pdf` has 21 pages. After building:

```bash
./build/pdf_split sample.pdf 6 8
pdfinfo sample_6_8.pdf | grep '^Pages:'
```

Expected output page count: `3`.
