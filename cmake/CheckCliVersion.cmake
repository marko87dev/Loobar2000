execute_process(
    COMMAND "${EXECUTABLE}" --version
    RESULT_VARIABLE result
    OUTPUT_VARIABLE version
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT result STREQUAL "0" OR NOT version STREQUAL EXPECTED)
    message(FATAL_ERROR "Expected '${EXPECTED}' but got '${version}' (exit code ${result})")
endif()
