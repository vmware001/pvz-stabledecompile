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
)

target_include_directories(main PRIVATE
    ${PVZ_REPO_ROOT}
    ${PVZ_REPO_ROOT}/include
    ${PVZ_REPO_ROOT}/include/imgui
    ${PVZ_REPO_ROOT}/include/ImageLib
    ${PVZ_REPO_ROOT}/include/zlib
    ${PVZ_REPO_ROOT}/SexyAppFramework/platform/android
)

if(TARGET SDL3::SDL3-static)
    target_link_libraries(main PRIVATE SDL3::SDL3-static)
else()
    target_link_libraries(main PRIVATE SDL3::SDL3)
endif()

target_link_libraries(main PRIVATE
    android log GLESv2 EGL dl
)

# Keep the exported symbol surface small but make sure SDL_main is visible.
target_compile_options(main PRIVATE -fno-common)

if(PVZ_ANDROID_M1)
    target_include_directories(main PRIVATE
        ${PVZ_REPO_ROOT}/SexyAppFramework/platform/android/win_compat
    )
    target_compile_options(main PRIVATE
        -include ${PVZ_REPO_ROOT}/SexyAppFramework/platform/android/AndroidPrefix.h
    )
endif()

