# Android vcpkg wrapper: choose the vcpkg triplet that matches the ABI Gradle is
# currently building (ANDROID_ABI is passed by AGP's CMake integration), then
# delegate to the real vcpkg toolchain.
#
# Why: AGP runs one CMake configure per ABI, but a single vcpkg triplet is fixed
# per configure. This wrapper keeps `-PabiFilters=arm64-v8a,x86_64` working.

if(NOT DEFINED ANDROID_ABI)
    set(ANDROID_ABI "arm64-v8a")
endif()

if(ANDROID_ABI STREQUAL "arm64-v8a")
    set(VCPKG_TARGET_TRIPLET "arm64-android")
elseif(ANDROID_ABI STREQUAL "x86_64")
    # vcpkg's Android x86_64 triplet is named x64-android (underscores are not allowed).
    set(VCPKG_TARGET_TRIPLET "x64-android")
elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
    set(VCPKG_TARGET_TRIPLET "arm-neon-android")
elseif(ANDROID_ABI STREQUAL "x86")
    set(VCPKG_TARGET_TRIPLET "x86-android")
else()
    message(FATAL_ERROR "Unsupported ANDROID_ABI: ${ANDROID_ABI}")
endif()
message(STATUS "vcpkg-android: ANDROID_ABI=${ANDROID_ABI} -> VCPKG_TARGET_TRIPLET=${VCPKG_TARGET_TRIPLET}")

if(NOT VCPKG_ROOT)
    if(DEFINED ENV{VCPKG_ROOT})
        set(VCPKG_ROOT "$ENV{VCPKG_ROOT}")
    else()
        message(FATAL_ERROR "VCPKG_ROOT is not set")
    endif()
endif()

include("${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
