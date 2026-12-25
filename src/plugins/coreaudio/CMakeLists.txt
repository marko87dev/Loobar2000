find_library(CORE_AUDIO_FRAMEWORK CoreAudio REQUIRED)
find_library(CORE_FOUNDATION_FRAMEWORK CoreFoundation REQUIRED)

create_fooyin_plugin_internal(
    coreaudio
    NO_PCH
    DEPENDS Fooyin::Core ${CORE_AUDIO_FRAMEWORK} ${CORE_FOUNDATION_FRAMEWORK}
    SOURCES coreaudioplugin.cpp coreaudioplugin.h
)

if(BUILD_TESTING)
    add_executable(test_coreaudio_output "${PROJECT_SOURCE_DIR}/tests/core/engine/coreaudiooutputintegration.cpp")
    target_compile_features(test_coreaudio_output PRIVATE ${FOOYIN_REQUIRED_CXX_FEATURES})
    target_link_libraries(test_coreaudio_output PRIVATE Fooyin::Core)
    add_dependencies(test_coreaudio_output coreaudio)
    add_test(NAME CoreAudioExclusiveSelection COMMAND test_coreaudio_output "$<TARGET_FILE:coreaudio>")
    set_tests_properties(CoreAudioExclusiveSelection PROPERTIES TIMEOUT 15)
endif()
