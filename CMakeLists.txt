# Android-only CMake build for the PvZ GOTY mod (stabledecompile code base).
#
# The Windows build keeps using MSBuild (SexyAppFramework/SexyAppBase.vcxproj);
# this file exists so the exact same game sources can be cross-compiled for
# Android (arm64-v8a for devices, x86_64 for the MuMu emulator).
#
# Usage: driven by Gradle (android/app/build.gradle) which passes the vcpkg
# wrapper toolchain (CMake/vcpkg-android.cmake) and the NDK chainload toolchain.

cmake_minimum_required(VERSION 3.22)

project(PvZ_GOTY_Android LANGUAGES C CXX)

# ANDROID is only defined after project() (it comes from Modules/Platform/Android.cmake).
if(NOT ANDROID)
    message(FATAL_ERROR "CMakeLists.txt in this repository is Android-only; "
                        "build Windows with SexyAppFramework/SexyAppBase.vcxproj")
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(PVZ_REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

find_package(SDL3 CONFIG REQUIRED)
# M3.5 audio: SDL3_mixer (sound manager + OGG/MP3 music streams) and
# libopenmpt (MO3 module music, see platform/android/AndroidBass.cpp).
find_package(SDL3_mixer CONFIG REQUIRED)
find_package(libopenmpt CONFIG REQUIRED)
# The vendored libpng 1.0.5 (include/ImageLib/png) needs zlib; take the one
# already available through vcpkg instead of vendoring another copy.
# MODULE mode is explicit: SDL3_mixer's package config sets
# CMAKE_FIND_PACKAGE_PREFER_CONFIG, which would otherwise pick zlib's own
# ZLIBConfig.cmake (component targets, no ZLIB::ZLIB) over CMake's FindZLIB.
find_package(ZLIB REQUIRED MODULE)
# SDL3_ttf is NOT linked on Android: its freetype/libpng16 dependency collides
# with the vendored libpng 1.0.5 ImageLib.cpp requires.  A no-op TTF_* stub is
# compiled instead (platform/android/SDL3TTF_stub.cpp) - only debug fonts use it.

# ---------------------------------------------------------------------------
# M0: toolchain smoke test. Only the Android entry point + SDL3.
# M1 replaces PVZ_ANDROID_SOURCES with the full game source list.
# ---------------------------------------------------------------------------
set(PVZ_ANDROID_SOURCES
    ${PVZ_REPO_ROOT}/SexyAppFramework/platform/android/AndroidEntry.cpp
)

# M1: full game sources. Off by default so the branch always produces a working
# M0 APK; enable with -DPVZ_ANDROID_M1=ON once the Android platform layer
# (win_compat headers + stubs) is in place.
if(PVZ_ANDROID_M1)
    include(${PVZ_REPO_ROOT}/CMake/android_sources.cmake)
    list(APPEND PVZ_ANDROID_SOURCES ${PVZ_GAME_SOURCES})
endif()

add_library(main SHARED ${PVZ_ANDROID_SOURCES})

# SDLActivity loads "libmain.so" (getLibraries() -> {"main"}).
set_target_properties(main PROPERTIES
    OUTPUT_NAME "main"
    C_VISIBILITY_PRESET default
    CXX_VISIBILITY_PRESET default
)

target_compile_definitions(main PRIVATE
    _LIB
    _JPEGLIB_
    OPTIMIZE_SOFTWARE_DRAWING
    DO_FIX_BUGS
    _GOTY
    GOTY
    _CRT_SECURE_NO_WARNINGS
    # The vendored IJG jpeg headers hard-require the MSVC toolchain define;
    # the Windows build passes it too, the C++ in jmorecfg.h is portable.
    _VISUALC_
)

target_include_directories(main PRIVATE
    ${PVZ_REPO_ROOT}
    ${PVZ_REPO_ROOT}/include
    ${PVZ_REPO_ROOT}/include/imgui
    ${PVZ_REPO_ROOT}/include/ImageLib
    ${PVZ_REPO_ROOT}/include/zlib
    ${PVZ_REPO_ROOT}/SexyAppFramework/platform/android
)

# Audio first: SDL3_mixer references SDL3 symbols and libopenmpt pulls in
# ogg/vorbis/mpg123/zlib, so the dependents must precede SDL3 on the static
# link line.
if(TARGET SDL3_mixer::SDL3_mixer-static)
    target_link_libraries(main PRIVATE SDL3_mixer::SDL3_mixer-static)
elseif(TARGET SDL3_mixer::SDL3_mixer)
    target_link_libraries(main PRIVATE SDL3_mixer::SDL3_mixer)
else()
    message(FATAL_ERROR "SDL3_mixer target not found (vcpkg: sdl3-mixer)")
endif()
target_link_libraries(main PRIVATE libopenmpt::libopenmpt)

if(TARGET SDL3::SDL3-static)
    target_link_libraries(main PRIVATE SDL3::SDL3-static)
else()
    target_link_libraries(main PRIVATE SDL3::SDL3)
endif()


target_link_libraries(main PRIVATE
    ZLIB::ZLIB
    android log GLESv2 EGL dl
)

# Keep the exported symbol surface small but make sure SDL_main is visible.
target_compile_options(main PRIVATE -fno-common)

if(PVZ_ANDROID_M1)
    target_include_directories(main PRIVATE
        ${PVZ_REPO_ROOT}/SexyAppFramework/platform/android/win_compat
        # The Windows build adds these two third-party include roots; the game
        # sources include <bass.h> and <portaudio.h> directly (portaudio is only
        # used for the microphone mini-game, BASS is stubbed silent for M1).
        ${PVZ_REPO_ROOT}/include/bass
        ${PVZ_REPO_ROOT}/include/portaudio
    )
    target_compile_options(main PRIVATE
        # Win32 compatibility is C++-only: the vendored jpeg/png/ogg C sources
        # are plain ANSI C and must not see the C++-heavy win_compat header.
        "$<$<COMPILE_LANGUAGE:CXX>:-include>"
        "$<$<COMPILE_LANGUAGE:CXX>:${PVZ_REPO_ROOT}/SexyAppFramework/platform/android/AndroidPrefix.h>"
        # The sources are MSVC-oriented: unsuffixed integer literals need
        # -fms-extensions; `register` and brace narrowing are only warnings on
        # MSVC and must not be hard errors here.
        $<$<COMPILE_LANGUAGE:CXX>:-fms-extensions>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-register>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-c++11-narrowing>
        -Wno-error=format-security
        -Wno-format-security
    )
endif()

