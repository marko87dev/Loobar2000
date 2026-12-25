get_filename_component(source_parent "${CMAKE_CURRENT_BINARY_DIR}" DIRECTORY)
set(ENV{GIT_CEILING_DIRECTORIES} "${source_parent}")
execute_process(COMMAND "${GIT_EXECUTABLE}" apply --reverse --check "${PATCH_FILE}"
                RESULT_VARIABLE already_applied OUTPUT_QUIET ERROR_QUIET)
if(already_applied)
    execute_process(COMMAND "${GIT_EXECUTABLE}" apply "${PATCH_FILE}"
                    COMMAND_ERROR_IS_FATAL ANY)
endif()
