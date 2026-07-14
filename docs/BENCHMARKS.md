# Benchmark baseline

Baseline captured on 2026-07-14 using Apple Clang 21, a Release build, and the default hardware thread count. Each operation processed the same deterministic 1920×1080 RGB input.

| Operation | Mean latency |
| --- | ---: |
| Grayscale | 8.81 ms |
| Gaussian blur, radius 3 | 97.10 ms |
| Sobel edges | 25.58 ms |
| Resize to 1280×720 | 6.75 ms |

These figures are a local regression baseline, not cross-machine performance claims. Re-run `imgtool_bench` on the target machine and record CPU model, compiler, build type, and thread count before comparing implementations.
