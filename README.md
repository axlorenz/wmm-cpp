# wmm-cpp

[![CI](https://github.com/axlorenz/wmm-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/axlorenz/wmm-cpp/actions/workflows/ci.yml)

A lightweight, portable **C++20** library for evaluating the Earth's main magnetic field using the **World Magnetic Model 2025 (WMM2025)**.

The library evaluates the magnetic field at a specified WGS84 geodetic position and decimal year, returning the field components in the local **North-East-Down (NED)** coordinate system in **tesla**. The accompanying CLI prints these components in **nanotesla**.

## Features

- WMM2025 spherical-harmonic magnetic-field evaluation.
- WGS84 geodetic latitude, longitude, and ellipsoidal height inputs.
- Local North-East-Down (NED) magnetic-field components in tesla.
- Command-line interface for magnetic-field evaluation in nanotesla.
- Decimal-year date input, with a helper for converting calendar dates.
- Official WMM2025 coefficient file distributed with the project.
- Numerical tests against WMM reference data.
- C++20 static library with CMake package installation and `find_package` support.
- Builds on Linux with GCC and Clang, and on Windows with MSVC.
- No external runtime dependencies beyond the C++ standard library.

## Requirements

- A C++20-compatible compiler (GCC, Clang, or MSVC).
- CMake **3.20** or newer.
- A CMake-supported build tool (for example, Ninja or Make).

The project's automated builds exercise GCC and Clang on Ubuntu and MSVC on Windows.

## Build and test

From the repository root:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Command-line interface

The project includes `wmm_cli`, a command-line application for evaluating the WMM2025 magnetic field.

Usage:

```text
wmm_cli <latitude> <longitude> <height_m> <decimal_year>
```

For example, on a typical single-configuration Linux build:

```bash
./build/cli/wmm_cli 47.7 9.2 400 2025.5
```

Arguments:

- `latitude`: WGS84 geodetic latitude in degrees, from −90 to +90.
- `longitude`: Longitude in degrees, from −180 to +180.
- `height_m`: Height above the WGS84 reference ellipsoid in metres (model range: −1,000 to 850,000 m).
- `decimal_year`: Decimal year in the WMM2025 model validity interval, 2025.0 to before 2030.0.

The CLI reports the **North**, **East**, and **Down** magnetic-field components in **nanotesla (nT)**. In contrast, the C++ library API returns these components in tesla.

The source-build executable uses `data/WMM2025.COF` in the repository by default. You can override the coefficient directory using the `WMM_COEFF_DIR` environment variable:

```bash
WMM_COEFF_DIR=/path/to/data ./build/cli/wmm_cli 47.7 9.2 400 2025.5
```

Invalid arguments or model evaluation errors produce a nonzero exit status and an error message on standard error. Executable paths may differ by generator and platform (for example, Visual Studio multi-configuration builds).

**Note:** The CLI's compile-time default coefficient directory currently points to the source tree. The CLI is intended for use from a source build; the installation rules below install the library and data, not the CLI executable.

## Install

Install the library, public headers, CMake package configuration, and coefficient data to a chosen prefix:

```bash
cmake -S . -B build
cmake --build build
cmake --install build --prefix "$PWD/install"
```

A typical installation includes:

```text
install/
├── include/wmm/          # Public C++ headers
├── lib/libwmm.a          # Static library (platform-dependent filename)
├── lib/cmake/wmm/        # CMake package files
└── share/wmm/WMM2025.COF
```

The exact library filename and install directories can vary by platform and CMake configuration.

### Use from another CMake project

In the consuming project's `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.20)
project(wmm_example LANGUAGES CXX)

add_executable(wmm_example main.cpp)
find_package(wmm CONFIG REQUIRED)
target_link_libraries(wmm_example PRIVATE wmm::wmm)

# Pass the installed coefficient directory to the application.
target_compile_definitions(wmm_example PRIVATE
    WMM_DEFAULT_COEFF_DIR="${WMM_COEFF_DIR}"
)
```

Configure the consumer with the installation prefix:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/wmm/install
cmake --build build
```

`WMM_COEFF_DIR` is provided by the installed CMake package. The library's `resolveCoefficientPath` helper also supports a runtime environment-variable override named `WMM_COEFF_DIR`.

## C++ usage

```cpp
#include <iostream>

#include <wmm/coefficient_path.hpp>
#include <wmm/coordinates.hpp>
#include <wmm/magnetic_field.hpp>
#include <wmm/wmm_model.hpp>

int main()
{
    const auto coefficient_file =
        wmm::resolveCoefficientPath(WMM_DEFAULT_COEFF_DIR, "WMM2025.COF");

    const wmm::WmmModel model{coefficient_file};

    // Latitude [deg], longitude [deg], WGS84 ellipsoidal height [m].
    const wmm::GeodeticCoordinates position{0.0, 21.0, 18000.0};

    // Decimal year (WMM2025 epoch).
    const auto field = wmm::computeMagneticField(model, position, 2025.0);

    std::cout << "North: " << field.north_t << " T\n"
              << "East:  " << field.east_t << " T\n"
              << "Down:  " << field.down_t << " T\n";
}
```

This example assumes the `WMM_DEFAULT_COEFF_DIR` definition from the preceding CMake snippet. Alternatively, pass a coefficient directory or file path explicitly from your application's configuration.

### Inputs and outputs

| Quantity | Unit | Description |
| --- | --- | --- |
| `lat_deg` | degrees | Geodetic latitude, −90 to +90 |
| `lon_deg` | degrees | Geodetic longitude, −180 to +180 |
| `height_ell_m` | metres | Height above the WGS84 reference ellipsoid |
| `decimal_year` | years | Evaluation date, e.g. `2025.0` |
| `north_t` | tesla | Magnetic-field component toward geographic north |
| `east_t` | tesla | Magnetic-field component toward geographic east |
| `down_t` | tesla | Magnetic-field component vertically downward |

The NED frame is right-handed. Input heights are **ellipsoidal**, not heights above mean sea level. The WMM2025 model's supported height interval in this implementation is **−1,000 m to 850,000 m**.

To convert a calendar date to a decimal year, use `wmm::toDecimalYear` from `<wmm/date_utils.hpp>` with a valid `std::chrono::year_month_day`.

## Model and coefficient data

The project uses the official WMM2025 Gauss coefficients from NOAA/NCEI and the British Geological Survey (BGS), stored in `data/WMM2025.COF` and installed under `share/wmm/`.

| Property | Value |
| --- | --- |
| Model | WMM2025 |
| Epoch | 2025.0 |
| Maximum spherical-harmonic degree | 12 |
| Coefficient records | 90 |
| Nominal model period | 2025.0–2030.0 (end excluded) |
| Reference spherical radius | 6,371,200 m |

The library implements the field evaluation independently, using the official coefficient data. It reports magnetic-field components in **tesla**, while the source Gauss coefficients are specified in **nanotesla**.

## Validation

The project includes unit tests for the model, coordinate handling, and magnetic-field evaluation, including comparisons with official WMM reference values. CLI integration tests verify reference-field output and error handling. It also includes a standalone consumer under `tests/consumer/` that verifies the installed CMake package, coefficient-file loading, and a WMM2025 reference-field calculation without depending on the project's test framework.

Continuous integration builds and tests the project with GCC, Clang, and MSVC.

## Limitations

The WMM describes the Earth's **large-scale main magnetic field**. It does not account for local magnetic disturbances caused by nearby ferromagnetic objects, vehicles, electrical equipment, or other local sources.

**Model accuracy** (how closely WMM represents the actual geomagnetic field) and **numerical implementation accuracy** (how closely the code reproduces WMM reference calculations) are different concepts.

Magnetometer calibration, attitude estimation, and sensor fusion are outside the scope of this library.

## References

- NOAA/NCEI: [World Magnetic Model](https://www.ncei.noaa.gov/products/world-magnetic-model)
- NOAA/NCEI: [WMM2025 Technical Report](https://doi.org/10.25923/prbc-s094)

## License

The original C++ source code is licensed under the **MIT License**. See [`LICENSE`](LICENSE).

Official WMM coefficient data and reference materials may have separate distribution or attribution terms; consult their original sources.
