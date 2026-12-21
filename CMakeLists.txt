# 1. Minimale CMake-Version festlegen
cmake_minimum_required(VERSION 3.20)

# 2. Name des Projekts und unterstützte Programmiersprachen
project(wmm VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

include(CMakePackageConfigHelpers)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/wmmConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/wmmConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/wmm
    PATH_VARS CMAKE_INSTALL_DATADIR
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/wmmConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

# 3. Add static library wmm
add_library(wmm STATIC 
    src/magnetic_field.cpp
    src/wmm_model.cpp
    src/coordinate_transformations.cpp
    src/date_utils.cpp
    src/legendre.cpp
    src/coefficient_path.cpp
)

# 4. Make target c++20
target_compile_features(wmm PUBLIC cxx_std_20)

# 5. Include directories
target_include_directories(wmm
    PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# 6. add cli-executable
add_executable(wmm_cli examples/wmm_cli.cpp)

# 7. link executable against lib
target_link_libraries(wmm_cli PRIVATE wmm)

# 8. disable extensions
set_target_properties(wmm PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)

if(BUILD_TESTING)

    find_package(GTest CONFIG REQUIRED)

    add_executable(wmm_tests
        tests/wmm_tests.cpp
    )

    target_compile_definitions(wmm_tests PRIVATE 
    WMM_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    WMM_INVALID_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data"
    )

    target_link_libraries(wmm_tests
        PRIVATE
        wmm
        GTest::gtest_main
    )

    target_include_directories(wmm_tests
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
    )


    include(GoogleTest)
    gtest_discover_tests(wmm_tests)
endif()


install(TARGETS wmm
    EXPORT wmmTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(EXPORT wmmTargets
    FILE wmmTargets.cmake
    NAMESPACE wmm::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/wmm
)

install(DIRECTORY include/wmm
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/wmmConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/wmmConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/wmm
)

install(
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/data/WMM2025.COF"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/wmm"
)