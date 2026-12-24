find_package(projectM4 QUIET COMPONENTS Playlist)

if(TARGET libprojectM::projectM AND TARGET libprojectM::playlist)
    message(STATUS "Using system projectM")
    return()
endif()

if(NOT FETCH_PROJECTM)
    message(STATUS "System projectM not found and FETCH_PROJECTM=OFF; not fetching projectM")
    return()
endif()

message(STATUS "Using 3rd-party projectM")

function(setup_projectm)
    include(FetchContent)

    set(fooyin_build_shared_libs ${BUILD_SHARED_LIBS})

    set(BUILD_SHARED_LIBS OFF)
    set(BUILD_TESTING OFF)
    set(BUILD_DOCS OFF)
    set(ENABLE_INSTALL OFF)
    set(ENABLE_PLAYLIST ON)
    set(ENABLE_SDL_UI OFF)
    set(ENABLE_SYSTEM_PROJECTM_EVAL OFF)

    set(projectm_version 4.1.7)
    # The projectM version header reads the top-level CMake version variables.
    set(CMAKE_PROJECT_VERSION "${projectm_version}")
    string(REPLACE "." ";" projectm_version_parts "${projectm_version}")
    list(POP_FRONT projectm_version_parts CMAKE_PROJECT_VERSION_MAJOR CMAKE_PROJECT_VERSION_MINOR
         CMAKE_PROJECT_VERSION_PATCH)

    FetchContent_Declare(
        projectm
        GIT_REPOSITORY https://github.com/projectM-visualizer/projectm.git
        GIT_TAG v${projectm_version}
        GIT_SHALLOW TRUE
        GIT_SUBMODULES_RECURSE TRUE EXCLUDE_FROM_ALL
    )

    FetchContent_MakeAvailable(projectm)

    set(BUILD_SHARED_LIBS
        ${fooyin_build_shared_libs}
        CACHE BOOL "Build fooyin libraries as shared" FORCE
    )
endfunction()

setup_projectm()
