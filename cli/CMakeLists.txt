add_executable(wmm_cli main.cpp)

target_link_libraries(wmm_cli PRIVATE wmm)

target_compile_definitions(wmm_cli PRIVATE
    WMM_DEFAULT_COEFF_DIR="${PROJECT_SOURCE_DIR}/data"
)