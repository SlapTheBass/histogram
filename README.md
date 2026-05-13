# histogram_project

Sky-map histogramming for a particle-detection instrument. Detectors record events (timestamp + energy) into a circular buffer; the histogramming code bins the events from a single rotation either by angular position (proxied by time) or by energy.

## The problem

The instrument scans the sky in continuous rotation (one rotation lasts 6–8 seconds). Each event is a 64-bit timestamp plus a 16-bit energy value. The on-board computer provides the current angle at 1 Hz, but the histogramming function is given the rotation's `[start, end)` timestamps and assumes the angle is linear in time within that window, so each time-bin corresponds to an angular bin.

**Time format:** the 64-bit timestamp is `seconds << 32 | fraction`, where one fraction unit equals `1 / 2^32` of a second.

## Layout

```
.
├── CMakeLists.txt          top-level build
├── lib/
│   ├── ringBuffer/         thread-safe ring buffer (template + typed C API)
│   └── histogram/          science_make_histogram + science_make_energy_histogram
├── app/                    demo executable
└── tests/                  GoogleTest suites for both libraries
```

See [lib/ringBuffer/README.md](lib/ringBuffer/README.md) and [lib/histogram/README.md](lib/histogram/README.md) for the per-library API references.

## Build

Requires CMake ≥ 3.16, a C11 / C++17 toolchain, and an internet connection on the first configure (GoogleTest is fetched via `FetchContent`).

```bash
cmake -S . -B build
cmake --build build --config Debug
```

CMake options:

| Option | Default | Effect |
|---|---|---|
| `HISTOGRAM_BUILD_APP` | `ON` | Build the demo executable in `app/` |
| `HISTOGRAM_BUILD_TESTS` | `ON` | Build the GoogleTest suites |

## Run tests

```bash
ctest --test-dir build --output-on-failure -C Debug
```

23 tests are registered: 11 for the histogram code (including a 2.1 M-event, 3-rotation continuous-operation case) and 12 typed ring-buffer tests covering all four primitive element types.

## Optional tooling

If `clang-format` and `clang-tidy` are on `PATH`, the configure step adds these targets:

```bash
cmake --build build --target format        # apply clang-format in place
cmake --build build --target formatCheck   # CI-style format check
cmake --build build --target tidy          # clang-tidy on all sources
cmake --build build --target check         # build + lint + run tests
```

## Demo application

After a successful build, `build/app/Debug/histogramApp` (or the platform-equivalent path) pushes a handful of events through the typed ring buffers, snapshots them into an `EventRecord` array, and prints the resulting histogram.
