find_package(ALSA QUIET)

if(NOT ALSA_FOUND)
    return()
endif()

create_fooyin_plugin_internal(
    alsa
    DEPENDS #
        Fooyin::Core
        Fooyin::Gui
        ${ALSA_LIBRARIES}
    SOURCES #
        alsaoutput.cpp
        alsaoutput.h
        alsaplugin.cpp
        alsaplugin.h
        alsasettings.cpp
        alsasettings.h
)

target_include_directories(alsa PRIVATE ${ALSA_INCLUDE_DIRS})

if(BUILD_TESTING AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(test_alsa_pcm "${PROJECT_SOURCE_DIR}/tests/core/engine/alsapcmintegration.cpp")
    target_compile_features(test_alsa_pcm PRIVATE ${FOOYIN_REQUIRED_CXX_FEATURES})
    target_link_libraries(test_alsa_pcm PRIVATE Fooyin::Core Fooyin::Gui Qt6::Widgets ${ALSA_LIBRARIES})
    target_include_directories(test_alsa_pcm PRIVATE ${ALSA_INCLUDE_DIRS})
    add_dependencies(test_alsa_pcm alsa)
    add_test(NAME AlsaNativePcm24 COMMAND test_alsa_pcm "$<TARGET_FILE:alsa>")
    set_tests_properties(AlsaNativePcm24 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
endif()
