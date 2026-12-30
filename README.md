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
- C++20 static library with CMake package installation, `find_package`, and `FetchContent` support.
- Builds on Linux with GCC and Clang, and on Windows with MSVC.
- No external runtime dependencies beyond the C++ standard library.

## Requirements

- A C++20-compatible compiler (GCC, Clang, or MSVC).
- CMake **3.21** or newer.
- A CMake-supported build tool (for example, Ninja or Make).

The project's automated builds exercise GCC and Clang on Ubuntu and MSVC on Windows.

## Build and test

From the repository root:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

When built as the top-level project, the WMM tests and CLI are enabled by default. The tests require GoogleTest to be discoverable by CMake.

### Build options

| Option | Standalone default | Subproject / FetchContent default | Description |
| --- | --- | --- | --- |
| `WMM_BUILD_TESTS` | `ON` | `OFF` | Configure WMM tests when `BUILD_TESTING` is also `ON`. |
| `WMM_BUILD_CLI` | `ON` | `OFF` | Build the `wmm_cli` executable. |

For example, to build only the library:

```bash
cmake -S . -B build-lib -DWMM_BUILD_TESTS=OFF -DWMM_BUILD_CLI=OFF
cmake --build build-lib
```

The tests are included only when **both** `WMM_BUILD_TESTS` and `BUILD_TESTING` are enabled. As a subproject, `wmm-cpp` does not enable CTest for its parent project.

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

## Using wmm-cpp in another CMake project

Two integration methods are supported. Both expose the same CMake target, **`wmm::wmm`**.

### Option 1: FetchContent

`FetchContent` retrieves the source code and builds the library as part of the consuming project. No separate installation is necessary. Pin the dependency to a released tag for reproducible builds.

```cmake
cmake_minimum_required(VERSION 3.21)
project(my_application LANGUAGES CXX)

include(FetchContent)

FetchContent_Declare(
    wmm
    GIT_REPOSITORY https://github.com/axlorenz/wmm-cpp.git
    GIT_TAG v1.1.2
)

FetchContent_MakeAvailable(wmm)

add_executable(my_application src/main.cpp)
target_link_libraries(my_application PRIVATE wmm::wmm)

# Provide the source-tree coefficient directory to the application.
target_compile_definitions(my_application PRIVATE
    WMM_DEFAULT_COEFF_DIR="${wmm_SOURCE_DIR}/data"
)
```

Build the consuming project normally:

```bash
cmake -S . -B build
cmake --build build
```

When `wmm-cpp` is included via `FetchContent`, its tests and CLI are **disabled by default**, so only the library is built. You can explicitly enable either component by setting `WMM_BUILD_TESTS` or `WMM_BUILD_CLI` before `FetchContent_MakeAvailable(wmm)`. WMM tests additionally require `BUILD_TESTING=ON` and GoogleTest.

The `v1.1.2` tag must exist on GitHub before this example can retrieve it. For local development, `FetchContent_Declare(wmm SOURCE_DIR "/path/to/wmm-cpp")` can be used instead.

### Option 2: Install and use find_package

Install the library, public headers, CMake package configuration, and coefficient data to a chosen prefix:

```bash
cmake -S . -B build-release \
    -DCMAKE_BUILD_TYPE=Release \
    -DWMM_BUILD_TESTS=OFF \
    -DWMM_BUILD_CLI=OFF
cmake --build build-release
cmake --install build-release --prefix "$HOME/cpp-libs"
```

A typical installation includes:

```text
cpp-libs/
├── include/wmm/          # Public C++ headers
├── lib/libwmm.a          # Static library (platform-dependent filename)
├── lib/cmake/wmm/        # CMake package files
└── share/wmm/WMM2025.COF
```

The exact library filename and install directories can vary by platform and CMake configuration.

In the consuming project's `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.21)
project(my_application LANGUAGES CXX)

find_package(wmm 1.1.2 CONFIG REQUIRED)

add_executable(my_application src/main.cpp)
target_link_libraries(my_application PRIVATE wmm::wmm)

# Pass the installed coefficient directory to the application.
target_compile_definitions(my_application PRIVATE
    WMM_DEFAULT_COEFF_DIR="${WMM_COEFF_DIR}"
)
```

Configure the consumer with the installation prefix:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$HOME/cpp-libs"
cmake --build build
```

`WMM_COEFF_DIR` is provided by the installed CMake package. The library's `resolveCoefficientPath` helper also supports a runtime environment-variable override named `WMM_COEFF_DIR`.

## C++ usage

The following `src/main.cpp` works with **either** integration method above, because both define `WMM_DEFAULT_COEFF_DIR`:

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

Alternatively, pass a coefficient directory or file path explicitly from your application's configuration. For deployed applications, package the coefficient file alongside the application rather than relying on a development source-tree path.

### Deploying a FetchContent consumer with the coefficient file

The `FetchContent` example above is intended for development: `WMM_DEFAULT_COEFF_DIR` points into CMake's dependency source directory. **Do not rely on that absolute path after distributing or installing your application.** The application, not `wmm-cpp`, is responsible for deploying and locating the coefficient file.

One simple cross-platform installation layout is to put the data file **next to the executable**:

```text
my-app-install/
└── bin/
    ├── my_application
    └── WMM2025.COF
```

For a consumer using `FetchContent`, the following complete `CMakeLists.txt` builds the application, copies the coefficient file next to the executable for local runs, and installs both together:

```cmake
cmake_minimum_required(VERSION 3.21)
project(my_application LANGUAGES CXX)

include(GNUInstallDirs)
include(FetchContent)

FetchContent_Declare(
    wmm
    GIT_REPOSITORY https://github.com/axlorenz/wmm-cpp.git
    GIT_TAG v1.1.2
)
FetchContent_MakeAvailable(wmm)

add_executable(my_application src/main.cpp)
target_link_libraries(my_application PRIVATE wmm::wmm)

# Make the coefficient file available next to the executable during development.
add_custom_command(TARGET my_application POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${wmm_SOURCE_DIR}/data/WMM2025.COF"
        "$<TARGET_FILE_DIR:my_application>/WMM2025.COF"
    VERBATIM
)

# Install the executable and its runtime data into the same directory.
install(TARGETS my_application
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES "${wmm_SOURCE_DIR}/data/WMM2025.COF"
    DESTINATION ${CMAKE_INSTALL_BINDIR}
)
```

For this layout, the application can resolve the coefficient file relative to its executable path. A minimal `src/main.cpp` example is:

```cpp
#include <filesystem>
#include <iostream>

#include <wmm/coordinates.hpp>
#include <wmm/magnetic_field.hpp>
#include <wmm/wmm_model.hpp>

int main(int argc, char* argv[])
{
    namespace fs = std::filesystem;
    (void)argc;

    // This simple example assumes argv[0] contains a path to the executable.
    const fs::path executable_dir = fs::absolute(argv[0]).parent_path();
    const fs::path coefficient_file = executable_dir / "WMM2025.COF";

    const wmm::WmmModel model{coefficient_file};
    const wmm::GeodeticCoordinates position{0.0, 21.0, 18000.0};
    const auto field = wmm::computeMagneticField(model, position, 2025.0);

    std::cout << "North: " << field.north_t << " T\n";
}
```

Build and install the consumer with:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix "$PWD/my-app-install"
./my-app-install/bin/my_application
```

**Executable-path caveat:** `argv[0]` is not guaranteed to contain the executable's full path (for example, when launched by name via `PATH`), and symlinks may complicate lookup. For a production application, use an OS-specific executable-location API or an explicit application data-directory setting. The existing `wmm::resolveCoefficientPath()` helper can also be used with a user-configured default directory and its `WMM_COEFF_DIR` environment-variable override. The key requirement is that the installed application must not depend on the original FetchContent build directory.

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