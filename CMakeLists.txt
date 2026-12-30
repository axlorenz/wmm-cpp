cmake_minimum_required(VERSION 3.21)

project(wmm VERSION 1.1.2 LANGUAGES CXX)

option(WMM_BUILD_TESTS "Build WMM tests" ${PROJECT_IS_TOP_LEVEL})
option(WMM_BUILD_CLI "Build WMM CLI" ${PROJECT_IS_TOP_LEVEL})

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

add_library(wmm STATIC 
    src/magnetic_field.cpp
    src/wmm_model.cpp
    src/coordinate_transformations.cpp
    src/date_utils.cpp
    src/legendre.cpp
    src/coefficient_path.cpp
)

add_library(wmm::wmm ALIAS wmm)

target_compile_features(wmm PUBLIC cxx_std_20)

target_include_directories(wmm
    PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(WMM_BUILD_CLI)
    add_subdirectory(cli)
endif()

set_target_properties(wmm PROPERTIES CXX_EXTENSIONS OFF)

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()

if(WMM_BUILD_TESTS AND BUILD_TESTING)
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