# C++ Image Toolkit

[![C++ CI](https://github.com/omkhairate/cpp-image-toolkit/actions/workflows/ci.yml/badge.svg)](https://github.com/omkhairate/cpp-image-toolkit/actions/workflows/ci.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)](CMakeLists.txt)
[![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C?logo=cmake&logoColor=white)](CMakeLists.txt)
[![Sanitizers](https://img.shields.io/badge/ASan%20%2B%20UBSan-tested-success)](.github/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

**A dependency-light image-processing library and composable CLI written in modern C++20.**

The toolkit emphasizes the engineering behind image software: safe ownership, clear APIs, cache-friendly storage, parallel execution, portable builds, sanitizer coverage, and measurable performance.

## At a glance

```text
Netpbm image ──> Image buffer ──> Filter pipeline ──> PGM/PPM output
                       │                 │
                       └── contiguous    ├── grayscale / threshold
                           uint8_t data  ├── Gaussian blur / Sobel
                                         └── bilinear resize / histogram
```

## Features

- Owned, bounds-checked grayscale/RGB image type
- Luminance grayscale conversion
- Separable Gaussian blur
- Sobel edge detection
- Binary thresholding
- Bilinear resize
- Grayscale histograms
- Parallel row processing with configurable thread counts
- Binary PGM/PPM input and output
- Composable command-line operations
- CMake install targets, CTest, sanitizer builds, and microbenchmarks

The core library has no third-party runtime dependencies. Netpbm support keeps the I/O layer small and inspectable; adapters for PNG/JPEG or OpenCV can be added without changing filter APIs.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

For an AddressSanitizer and UndefinedBehaviorSanitizer build:

```bash
cmake -S . -B build-asan \
  -DCMAKE_BUILD_TYPE=Debug \
  -DIMGTOOL_ENABLE_SANITIZERS=ON
cmake --build build-asan --parallel
ctest --test-dir build-asan --output-on-failure
```

## CLI

Operations are applied from left to right:

```bash
./build/imgtool input.ppm \
  --grayscale \
  --blur 2 1.2 \
  --sobel \
  --threshold 80 \
  --output edges.pgm
```

Resize with an explicit worker count:

```bash
./build/imgtool input.ppm --threads 4 --resize 1280 720 --output resized.ppm
```

Print non-empty histogram bins as CSV:

```bash
./build/imgtool input.pgm --histogram
```

## Library usage

```cpp
#include <imgtool/filters.hpp>
#include <imgtool/io.hpp>

auto image = imgtool::read_netpbm("input.ppm");
auto edges = imgtool::sobel_edges(imgtool::gaussian_blur(image, 2, 1.2));
imgtool::write_netpbm(edges, "edges.pgm");
```

## Benchmarks

```bash
./build/imgtool_bench
```

The benchmark runs grayscale, Gaussian blur, Sobel, and resize on a deterministic 1920×1080 RGB image. Results are reported in milliseconds per operation and should be recorded with CPU, compiler, build type, and thread count when comparing changes.

See [`docs/BENCHMARKS.md`](docs/BENCHMARKS.md) for the checked-in baseline and interpretation notes.

| 1920×1080 operation | Baseline latency |
| --- | ---: |
| Grayscale | 8.81 ms |
| Gaussian blur, radius 3 | 97.10 ms |
| Sobel edges | 25.58 ms |
| Resize to 1280×720 | 6.75 ms |

These are local regression measurements, not universal performance claims. The benchmark notes record the compiler, build type, and interpretation guidance.

## Design notes

- `Image` owns a contiguous `std::vector<std::uint8_t>` and validates public pixel access.
- Gaussian blur is separable, reducing work from a 2D kernel to horizontal and vertical passes.
- Boundary reads use clamped coordinates, giving deterministic behavior at image edges.
- Independent output rows are divided across `std::thread` workers; small images stay single-threaded to avoid scheduling overhead.
- Filter functions return new images, making CLI composition straightforward and preventing aliasing bugs.

## Roadmap

- PNG/JPEG adapter using stb_image or OpenCV
- SIMD kernels with portable scalar fallbacks
- `std::span`-based non-owning image views
- pybind11 Python bindings
- Criterion or Google Benchmark comparison reports

## Repository layout

```text
cpp-image-toolkit/
├── include/imgtool/      # Public API
├── src/                  # Filter and I/O implementations
├── apps/                 # Composable CLI
├── tests/                # Unit and round-trip tests
├── benchmarks/           # Deterministic 1080p benchmark
└── .github/workflows/    # Linux/macOS build matrix
```

## Resume-ready summary

> Developed a dependency-light C++20 image-processing library and CLI with separable Gaussian blur, Sobel edges, bilinear resize, multithreaded row processing, CMake/CTest integration, sanitizer-enabled CI, and reproducible 1080p latency benchmarks.

## License

[MIT](LICENSE)
