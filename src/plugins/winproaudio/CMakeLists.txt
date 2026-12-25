if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM64|arm64|aarch64)$"
   OR VCPKG_TARGET_TRIPLET MATCHES "^arm64")
    message(FATAL_ERROR "The ASIO and Kernel Streaming plugin requires Windows x86-64.")
endif()

include(FetchContent)
find_package(Git REQUIRED)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(
    loobar_asio_sdk
    URL https://codeload.github.com/audiosdk/asio/tar.gz/496a0765b8bb9c26f764f22f9a9712a937177db2
    URL_HASH SHA256=C64C3401764A85CDC7395ED258A094E18F2EADCA0CD446ACBF7BA2609F0B822C
)
FetchContent_MakeAvailable(loobar_asio_sdk)

# Use the GPLv3 option of the ASIO SDK. PortAudio only needs the host sources.
add_library(ASIO::host INTERFACE IMPORTED)
target_sources(
    ASIO::host INTERFACE
    "${loobar_asio_sdk_SOURCE_DIR}/common/asio.cpp"
    "${loobar_asio_sdk_SOURCE_DIR}/host/asiodrivers.cpp"
    "${loobar_asio_sdk_SOURCE_DIR}/host/pc/asiolist.cpp"
)
target_include_directories(
    ASIO::host INTERFACE
    "${loobar_asio_sdk_SOURCE_DIR}/common"
    "${loobar_asio_sdk_SOURCE_DIR}/host"
    "${loobar_asio_sdk_SOURCE_DIR}/host/pc"
)
target_link_libraries(ASIO::host INTERFACE ole32 uuid)

set(PA_BUILD_SHARED_LIBS OFF)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(PA_BUILD_TESTS OFF)
set(PA_BUILD_EXAMPLES OFF)
set(PA_USE_ASIO ON)
set(PA_USE_WDMKS ON)
set(PA_USE_WASAPI OFF)
set(PA_USE_WMME OFF)
set(PA_USE_DS OFF)
set(PA_USE_JACK OFF)
set(CMAKE_DISABLE_FIND_PACKAGE_JACK ON)

FetchContent_Declare(
    loobar_portaudio
    URL https://codeload.github.com/PortAudio/portaudio/tar.gz/628552cae0e9fefc3d035cc86ad93fa7574928cf
    URL_HASH SHA256=B1E9C9E1E1DD34095CB32947390EA93A02EB982C39C8A84F8E1C83D1FFD9EDE3
    PATCH_COMMAND "${CMAKE_COMMAND}" "-DGIT_EXECUTABLE=${GIT_EXECUTABLE}"
                  "-DPATCH_FILE=${CMAKE_CURRENT_SOURCE_DIR}/portaudio-pcm.patch"
                  -P "${CMAKE_CURRENT_SOURCE_DIR}/patch-portaudio.cmake"
    SOURCE_SUBDIR loobar-no-auto-add
)
FetchContent_MakeAvailable(loobar_portaudio)
add_subdirectory("${loobar_portaudio_SOURCE_DIR}" "${loobar_portaudio_BINARY_DIR}" EXCLUDE_FROM_ALL)

create_fooyin_plugin_internal(
    winproaudio
    NO_PCH
    DEPENDS Fooyin::Core portaudio
    SOURCES winproaudioplugin.cpp winproaudioplugin.h
)

install(FILES "${loobar_portaudio_SOURCE_DIR}/LICENSE.txt" DESTINATION licenses
        RENAME PortAudio.txt COMPONENT fooyin)
install(FILES "${loobar_asio_sdk_SOURCE_DIR}/LICENSE.txt" DESTINATION licenses
        RENAME Steinberg-ASIO.txt COMPONENT fooyin)

if(BUILD_TESTING AND TARGET wasapi)
    add_executable(test_windows_direct_output "${PROJECT_SOURCE_DIR}/tests/core/engine/windowsdirectoutputintegration.cpp")
    target_compile_features(test_windows_direct_output PRIVATE ${FOOYIN_REQUIRED_CXX_FEATURES})
    target_link_libraries(test_windows_direct_output PRIVATE Fooyin::Core)
    add_dependencies(test_windows_direct_output winproaudio wasapi)
    add_test(NAME WindowsDirectOutputSelection
             COMMAND test_windows_direct_output "$<TARGET_FILE:winproaudio>" "$<TARGET_FILE:wasapi>")
    set_tests_properties(WindowsDirectOutputSelection PROPERTIES TIMEOUT 20)
endif()
