# 1. Minimale CMake-Version festlegen
cmake_minimum_required(VERSION 3.20)

# 2. Name des Projekts und unterstützte Programmiersprachen
project(wmm VERSION 1.1.0 LANGUAGES CXX)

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
# 7. link executable against lib
add_subdirectory(cli)

# 8. disable extensions
set_target_properties(wmm PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)

if(BUILD_TESTING)

add_subdirectory(tests)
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