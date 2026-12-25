if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|amd64|x86_64)$")
    message(FATAL_ERROR "The foobar2000 DSP worker requires Windows x86-64.")
endif()

foreach(file IN ITEMS foo_dsp_host.exe shared.dll LICENSE sdk-license.txt)
    if(NOT EXISTS "${LOOBAR2000_FOOBAR_DSP_WORKER}/${file}")
        message(FATAL_ERROR "Missing foobar2000 DSP worker file: ${file}")
    endif()
    list(APPEND worker_files "${LOOBAR2000_FOOBAR_DSP_WORKER}/${file}")
endforeach()

create_fooyin_plugin_internal(
    foobardsp
    DEPENDS Fooyin::Core Fooyin::Gui
    SOURCES foobardspplugin.cpp foobardspplugin.h
)

file(COPY ${worker_files} DESTINATION "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/foobar-dsp-worker")
if(NOT CMAKE_SKIP_INSTALL_RULES)
    install(FILES ${worker_files} DESTINATION "${BIN_INSTALL_DIR}/foobar-dsp-worker" COMPONENT fooyin)
endif()

set(LOOBAR2000_FOOBAR_DSP_TEST_COMPONENT "" CACHE FILEPATH "Path to x64 foo_dsp_ref.dll for the integration test")
set(LOOBAR2000_FOOBAR_DSP_TEST_UTILITY "" CACHE FILEPATH "Path to x64 Utility DSP Array 1.3.2 for the integration test")
if(BUILD_TESTING AND LOOBAR2000_FOOBAR_DSP_TEST_COMPONENT)
    add_executable(test_foobardsp "${PROJECT_SOURCE_DIR}/tests/core/engine/foobardspintegration.cpp")
    target_compile_features(test_foobardsp PRIVATE ${FOOYIN_REQUIRED_CXX_FEATURES})
    target_link_libraries(test_foobardsp PRIVATE Fooyin::Core Fooyin::Utils Qt6::Core)
    add_dependencies(test_foobardsp foobardsp fooyin)
    set_target_properties(test_foobardsp PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    file(COPY ${worker_files} DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/foobar-dsp-worker")
    add_test(
        NAME FoobarDspIntegration
        COMMAND test_foobardsp "$<TARGET_FILE:foobardsp>" "${LOOBAR2000_FOOBAR_DSP_TEST_COMPONENT}"
    )
    set(dsp_tests FoobarDspIntegration)
    if(LOOBAR2000_FOOBAR_DSP_TEST_UTILITY)
        add_test(
            NAME FoobarDspUtility
            COMMAND test_foobardsp "$<TARGET_FILE:foobardsp>" "${LOOBAR2000_FOOBAR_DSP_TEST_UTILITY}" utility132
        )
        list(APPEND dsp_tests FoobarDspUtility)
    endif()
    set_tests_properties(
        ${dsp_tests} PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:fooyin>"
        TIMEOUT 20
    )
endif()
