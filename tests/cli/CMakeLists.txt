add_test(
    NAME wmm_cli_reference
    COMMAND $<TARGET_FILE:wmm_cli> 0 21 18000 2025
)

set_tests_properties(wmm_cli_reference PROPERTIES
    PASS_REGULAR_EXPRESSION "North: 29274\\.8"
)

add_test(
    NAME wmm_cli_invalid_latitude
    COMMAND $<TARGET_FILE:wmm_cli> 91 21 18000 2025
)

set_tests_properties(wmm_cli_invalid_latitude PROPERTIES
    WILL_FAIL TRUE
)

add_test(
    NAME wmm_cli_missing_arguments
    COMMAND $<TARGET_FILE:wmm_cli>
)

set_tests_properties(wmm_cli_missing_arguments PROPERTIES
    WILL_FAIL TRUE
)

add_subdirectory(cli)