
    find_package(GTest CONFIG REQUIRED)

    add_executable(wmm_tests
        wmm_tests.cpp
    )

    target_compile_definitions(wmm_tests PRIVATE 
    WMM_TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/data"
    WMM_INVALID_TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data"
    )

    target_link_libraries(wmm_tests
        PRIVATE
        wmm
        GTest::gtest_main
    )

    target_include_directories(wmm_tests
    PRIVATE ${PROJECT_SOURCE_DIR}/src
    )


    include(GoogleTest)
    gtest_discover_tests(wmm_tests)