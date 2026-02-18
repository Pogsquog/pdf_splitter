# pdf_splitter

A C++ command line application to split PDFs based on page number range.

## Dependencies

- **MuPDF**: Used for PDF processing (tested with version 1.23+).
- **CMake**: Build system (3.14+).
- **Docker**: For reproducible builds and testing.

## Build

### Using Docker (Recommended)

To build the project in a Docker container:

```bash
./scripts/build_docker.sh
```

The executable will be located in `build/src/pdf_split`.

### Manual Build

Requires `libmupdf-dev`, `pkg-config`, `cmake`, `build-essential`, and mupdf dependencies (freetype, jbig2dec, openjpeg, etc.).

```bash
mkdir build && cd build
cmake ..
make
```

## Usage

Split pages 6 to 8 inclusive from `my.pdf`:

```bash
./build/src/pdf_split my.pdf 6 8
```

This will create `my_6-8.pdf` in the same directory as the input file.

## Testing

Run tests using Docker:

```bash
./scripts/test_docker.sh
```

## CI/CD

GitHub Actions workflow is configured in `.github/workflows/ci.yml`.
