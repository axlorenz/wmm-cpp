# wmm-consumer

Minimal independent CMake consumer used to verify installation and integration of the `wmm-cpp` library.

## Prerequisites

Build and install `wmm-cpp` first. The installed CMake package provides:

- `wmm::wmm` — the library target.
- `WMM_COEFF_DIR` — the installed directory containing `WMM2025.COF`.

## Build and run

From the `wmm-cpp` repository root:

```sh
cmake --build build
cmake --install build --prefix "$PWD/install-test"

cmake -S tests/consumer -B build-consumer \
    -DCMAKE_PREFIX_PATH="$PWD/install-test"

cmake --build build-consumer
./build-consumer/wmm_consumer
```

The executable returns `0` if it successfully resolves the coefficient file and validates the loaded model's coefficient count. An error results in a nonzero exit status.

## Coefficient file resolution

At **CMake configure time**, `find_package(wmm CONFIG REQUIRED)` exposes `WMM_COEFF_DIR`. The consumer passes this path into C++ through the `WMM_DEFAULT_COEFF_DIR` compile definition.

At **runtime**, `wmm::resolveCoefficientPath()` chooses the directory:

1. If the `WMM_COEFF_DIR` environment variable is set and nonempty, use it as an override.
2. Otherwise, use the installed default directory provided by CMake.

The resulting path to `WMM2025.COF` is passed to the `wmm::WmmModel` constructor.

To try the runtime override:

```sh
WMM_COEFF_DIR="$PWD/data" ./build-consumer/wmm_consumer
```

## Purpose

This consumer checks that a separate CMake project can find and link the installed `wmm` package, locate the coefficient file, and load the model. It is intended to run locally and in CI.