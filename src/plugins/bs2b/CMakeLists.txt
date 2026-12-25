find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(BS2B QUIET IMPORTED_TARGET libbs2b>=3.1)
endif()
if(NOT TARGET PkgConfig::BS2B)
    message(STATUS "libbs2b not found; skipping the Bauer crossfeed DSP.")
    return()
endif()

create_fooyin_plugin_internal(
    bs2b
    DEPENDS Fooyin::Core Fooyin::Gui PkgConfig::BS2B
    SOURCES bs2bplugin.cpp bs2bplugin.h
)

if(UNIX AND NOT APPLE AND NOT CMAKE_SKIP_INSTALL_RULES)
    install(FILES COPYING.libbs2b DESTINATION "${DOC_INSTALL_DIR}" COMPONENT fooyin)
endif()

if(BUILD_TESTING)
    add_executable(test_bs2b "${PROJECT_SOURCE_DIR}/tests/core/engine/bs2bintegration.cpp")
    target_compile_features(test_bs2b PRIVATE ${FOOYIN_REQUIRED_CXX_FEATURES})
    target_link_libraries(test_bs2b PRIVATE Fooyin::Core Fooyin::Gui Qt6::Widgets PkgConfig::BS2B)
    add_dependencies(test_bs2b bs2b)
    set_target_properties(test_bs2b PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    add_test(NAME BauerCrossfeedIntegration COMMAND test_bs2b "$<TARGET_FILE:bs2b>")
    set_tests_properties(
        BauerCrossfeedIntegration PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:fooyin>"
        TIMEOUT 20
    )
endif()
