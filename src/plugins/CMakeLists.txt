include(FooyinPluginSelection)

set(LOOBAR2000_FOOBAR_DSP_WORKER "" CACHE PATH "Directory containing the Windows x64 foobar2000 DSP worker")

set(FOOYIN_KNOWN_PLUGINS
    alsa
    bs2b
    cdda
    coreaudio
    discord
    equaliser
    fileops
    flac
    foobardsp
    gme
    globalhotkeys
    jack
    libarchive
    lyrics
    mediacontrol
    mpris
    mpg123
    notify
    opus
    pcmlevel
    oscilloscope
    nowplaying
    openmpt
    pipewire
    pulseaudio
    quicktagger
    projectm
    rawaudio
    radiobrowser
    runservices
    rgscanner
    scrobbler
    sdl
    sleepinhibitor
    sndfile
    spectrum
    soundtouch
    spectrogram
    soxresampler
    tageditor
    thumbnailtoolbar
    vorbis
    vumeter
    wasapi
    wavebar
    winproaudio
)

set(FOOYIN_DEFAULT_PLUGINS
    bs2b
    discord
    equaliser
    fileops
    flac
    gme
    globalhotkeys
    libarchive
    lyrics
    mpg123
    opus
    pcmlevel
    oscilloscope
    openmpt
    pipewire
    quicktagger
    projectm
    rawaudio
    radiobrowser
    runservices
    rgscanner
    scrobbler
    sdl
    sleepinhibitor
    sndfile
    spectrogram
    spectrum
    soundtouch
    soxresampler
    tageditor
    vorbis
    vumeter
    wavebar
)

if(BUILD_ALSA)
    list(APPEND FOOYIN_DEFAULT_PLUGINS alsa)
endif()

if(UNIX AND NOT APPLE)
    list(
        APPEND FOOYIN_DEFAULT_PLUGINS
        cdda
        jack
        mpris
        notify
        pulseaudio
    )
endif()

if(WIN32)
    list(APPEND FOOYIN_DEFAULT_PLUGINS wasapi mediacontrol thumbnailtoolbar)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM64|arm64|aarch64)$"
       AND NOT VCPKG_TARGET_TRIPLET MATCHES "^arm64")
        list(APPEND FOOYIN_DEFAULT_PLUGINS winproaudio)
    endif()
    if(LOOBAR2000_FOOBAR_DSP_WORKER)
        list(APPEND FOOYIN_DEFAULT_PLUGINS foobardsp)
    endif()
endif()

if(APPLE)
    list(APPEND FOOYIN_DEFAULT_PLUGINS coreaudio nowplaying)
endif()

fooyin_resolve_plugin_selection(
    OUT_VAR FOOYIN_RESOLVED_PLUGINS
    SELECTION "${PLUGIN_SELECTION}"
    KNOWN ${FOOYIN_KNOWN_PLUGINS}
    DEFAULT ${FOOYIN_DEFAULT_PLUGINS}
)

if(BUILD_ALSA)
    fooyin_add_selected_plugin(alsa)
elseif("alsa" IN_LIST FOOYIN_RESOLVED_PLUGINS)
    message(STATUS "BUILD_ALSA=OFF; skipping alsa plugin.")
endif()

if(UNIX AND NOT APPLE)
    fooyin_add_selected_plugin(cdda)
    fooyin_add_selected_plugin(jack)
    fooyin_add_selected_plugin(mpris)
    fooyin_add_selected_plugin(notify)
else()
    if("cdda" IN_LIST FOOYIN_RESOLVED_PLUGINS)
        message(STATUS "cdda plugin is only available on Unix platforms other than macOS; skipping.")
    endif()
    if("jack" IN_LIST FOOYIN_RESOLVED_PLUGINS)
        message(STATUS "jack plugin is only available on Unix platforms other than macOS; skipping.")
    endif()
    if("mpris" IN_LIST FOOYIN_RESOLVED_PLUGINS)
        message(STATUS "mpris plugin is only available on Unix platforms other than macOS; skipping.")
    endif()
    if("notify" IN_LIST FOOYIN_RESOLVED_PLUGINS)
        message(STATUS "notify plugin is only available on Unix platforms other than macOS; skipping.")
    endif()
endif()

fooyin_add_selected_plugin(bs2b)
fooyin_add_selected_plugin(discord)
fooyin_add_selected_plugin(equaliser)
fooyin_add_selected_plugin(fileops)
fooyin_add_selected_plugin(flac)
fooyin_add_selected_plugin(gme)
fooyin_add_selected_plugin(globalhotkeys)
fooyin_add_selected_plugin(libarchive)
fooyin_add_selected_plugin(lyrics)
fooyin_add_selected_plugin(mpg123)
fooyin_add_selected_plugin(opus)
fooyin_add_selected_plugin(pcmlevel)
fooyin_add_selected_plugin(oscilloscope)
fooyin_add_selected_plugin(openmpt)
fooyin_add_selected_plugin(pipewire)
fooyin_add_selected_plugin(pulseaudio)
fooyin_add_selected_plugin(quicktagger)
fooyin_add_selected_plugin(projectm)
fooyin_add_selected_plugin(rawaudio)
fooyin_add_selected_plugin(radiobrowser)
fooyin_add_selected_plugin(runservices)
fooyin_add_selected_plugin(rgscanner)
fooyin_add_selected_plugin(scrobbler)
fooyin_add_selected_plugin(sdl)
fooyin_add_selected_plugin(sleepinhibitor)
fooyin_add_selected_plugin(sndfile)
fooyin_add_selected_plugin(spectrum)
fooyin_add_selected_plugin(spectrogram)
fooyin_add_selected_plugin(soundtouch)
fooyin_add_selected_plugin(soxresampler)
fooyin_add_selected_plugin(tageditor)
fooyin_add_selected_plugin(vorbis)
fooyin_add_selected_plugin(vumeter)
fooyin_add_selected_plugin(wavebar)

if(WIN32)
    fooyin_add_selected_plugin(wasapi)
    fooyin_add_selected_plugin(winproaudio)
    fooyin_add_selected_plugin(mediacontrol)
    fooyin_add_selected_plugin(thumbnailtoolbar)
    fooyin_add_selected_plugin(foobardsp)
else()
    if("wasapi" IN_LIST FOOYIN_RESOLVED_PLUGINS)
        message(STATUS "wasapi plugin is only available on Windows; skipping.")
    endif()
    if("mediacontrol" IN_LIST FOOYIN_RESOLVED_PLUGINS)
        message(STATUS "mediacontrol plugin is only available on Windows; skipping.")
    endif()
    if("thumbnailtoolbar" IN_LIST FOOYIN_RESOLVED_PLUGINS)
        message(STATUS "thumbnailtoolbar plugin is only available on Windows; skipping.")
    endif()
endif()

if(APPLE)
    fooyin_add_selected_plugin(coreaudio)
    fooyin_add_selected_plugin(nowplaying)
else()
    if("coreaudio" IN_LIST FOOYIN_RESOLVED_PLUGINS)
        message(STATUS "coreaudio plugin is only available on macOS; skipping.")
    endif()
    if("nowplaying" IN_LIST FOOYIN_RESOLVED_PLUGINS)
        message(STATUS "nowplaying plugin is only available on macOS; skipping.")
    endif()
endif()
