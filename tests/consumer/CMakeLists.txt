cmake_minimum_required(VERSION 3.21)
project(wmm_consumer LANGUAGES CXX)

find_package(wmm 1.1.2 CONFIG REQUIRED)
message(STATUS "WMM_COEFF_DIR = ${WMM_COEFF_DIR}")

if(NOT DEFINED WMM_COEFF_DIR OR WMM_COEFF_DIR STREQUAL "")
    message(FATAL_ERROR "Installed wmm package does not export WMM_COEFF_DIR yet. Complete Step 2 in wmm-cpp first.")
endif()

add_executable(wmm_consumer main.cpp)
target_compile_features(wmm_consumer PRIVATE cxx_std_20)
target_link_libraries(wmm_consumer PRIVATE wmm::wmm)
target_compile_definitions(wmm_consumer PRIVATE WMM_DEFAULT_COEFF_DIR="${WMM_COEFF_DIR}")
