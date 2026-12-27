create_fooyin_plugin_internal(
    pcmlevel
    DEPENDS Fooyin::Core Fooyin::Gui
    SOURCES pcmlevelplugin.cpp pcmlevelplugin.h
)

if(BUILD_TESTING)
    add_executable(test_pcm_gain "../../../tests/core/engine/pcmgainintegration.cpp")
    target_compile_features(test_pcm_gain PRIVATE cxx_std_23)
    target_link_libraries(test_pcm_gain PRIVATE Fooyin::Core)
    add_dependencies(test_pcm_gain pcmlevel)
    add_test(NAME PcmGainIntegration COMMAND test_pcm_gain "$<TARGET_FILE:pcmlevel>")
    set_tests_properties(
        PcmGainIntegration PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:fooyin>"
        TIMEOUT 20
    )
endif()
