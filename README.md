# pdf_splitter

A C++ command-line tool for splitting PDF files by page range using MuPDF.

## Usage

Split pages 6 to 8 (inclusive) from `document.pdf`:
```bash
pdf_splitter document.pdf 6 8
```

Output: `document_split_6-8.pdf` containing pages 6, 7, and 8.

Split with custom output path:
```bash
pdf_splitter input.pdf output.pdf 0 2
```

## Building

### Docker (Recommended)

```bash
./docker/build.sh [Release|Debug] [none|asan|ubsan|tsan]
```

Examples:
```bash
./docker/build.sh Release none    # Release build, no sanitizers
./docker/build.sh Debug asan      # Debug build with AddressSanitizer
```

### Manual Build

Requires: CMake 3.16+, C++17 compiler, MuPDF development libraries

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

### Build Options

| Option | Description |
|--------|-------------|
| `BUILD_TESTS` | Build test suite (default: ON) |
| `ENABLE_ASAN` | Enable AddressSanitizer |
| `ENABLE_UBSAN` | Enable UndefinedBehaviorSanitizer |
| `ENABLE_TSAN` | Enable ThreadSanitizer |
| `ENABLE_COVERAGE` | Enable code coverage |

## Testing

```bash
cd build && ctest --output-on-failure
```

## Dependencies

- [MuPDF](https://mupdf.com/) - PDF rendering library
- [Catch2](https://github.com/catchorg/Catch2) - Testing framework (fetched via CMake)

## CI/CD

GitHub Actions workflow runs automated builds and tests on push/PR to main branch.

## License

MIT
