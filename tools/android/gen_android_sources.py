#!/usr/bin/env python3
"""Generate CMake/android_sources.cmake for the Android cross-build.

The Windows build compiles 177 of the 231 <ClCompile> entries kept for the
ReleaseGOTY|Win32 configuration: most low-level SexyAppFramework sources are
glued together by "unity" wrappers (GraphicsBuild.cpp, MiscBuildBase.cpp,
SoundBuild.cpp, WidgetBuildBase.cpp, SWTri.cpp), and the DirectX/BASS/FMod
sources are pulled in by those wrappers.

Android cannot use the Windows-specific members at all, so this script:
  1. keeps the Windows KEEP list minus the platform-specific units,
  2. replaces three unity wrappers with the list of their *portable* members,
  3. appends the Android platform layer sources.

The output is consumed by the root CMakeLists.txt (see PVZ_GAME_SOURCES).
Run after changing SexyAppBase.vcxproj:  python tools/android/gen_android_sources.py
"""
import io
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VCXPROJ = os.path.join(ROOT, "SexyAppFramework", "SexyAppBase.vcxproj")
OUT = os.path.join(ROOT, "CMake", "android_sources.cmake")

CONFIG = "ReleaseGOTY|Win32"

# Units that only exist for Windows and are replaced by the Android platform layer.
WINDOWS_ONLY = {
    "main.cpp",  # WinMain -> SexyAppFramework/platform/android/AndroidEntry.cpp
    "Editor/ParticleScreen.cpp",
    "Lawn/System/PopDRMComm.cpp",
    "SexyAppFramework/GraphicsBuild.cpp",
    "SexyAppFramework/MiscBuild.cpp",
    "SexyAppFramework/MiscBuildBase.cpp",
    "SexyAppFramework/SoundBuild.cpp",
    # GDI-based system font rasterizer -> replaced by platform/android/SysFont_portable.cpp
    "SexyAppFramework/SysFont.cpp",
}

# Portable members of the dropped unity wrappers, compiled individually instead.
UNITY_MEMBERS = {
    "SexyAppFramework/GraphicsBuild.cpp": [
        "SexyAppFramework/Color.cpp",
        "SexyAppFramework/Font.cpp",
        "SexyAppFramework/Graphics.cpp",
        "SexyAppFramework/Image.cpp",
        "SexyAppFramework/ImageFont.cpp",
        "include/ImageLib/ImageLib.cpp",
        "SexyAppFramework/MemoryImage.cpp",
        "SexyAppFramework/NativeDisplay.cpp",
        "SexyAppFramework/Quantize.cpp",
        "SexyAppFramework/SharedImage.cpp",
    ],
    "SexyAppFramework/MiscBuildBase.cpp": [
        "SexyAppFramework/Buffer.cpp",
        "SexyAppFramework/Common.cpp",
        "SexyAppFramework/CritSect.cpp",
        "SexyAppFramework/Debug.cpp",
        "SexyAppFramework/DescParser.cpp",
        "SexyAppFramework/Flags.cpp",
        "SexyAppFramework/KeyCodes.cpp",
        "SexyAppFramework/MTRand.cpp",
        "SexyAppFramework/PerfTimer.cpp",
        "SexyAppFramework/PropertiesParser.cpp",
        "SexyAppFramework/Ratio.cpp",
        "SexyAppFramework/ResourceManager.cpp",
        "SexyAppFramework/SexyMatrix.cpp",
        "SexyAppFramework/XMLParser.cpp",
    ],
    "SexyAppFramework/SoundBuild.cpp": [
        "SexyAppFramework/MusicInterface.cpp",
    ],
}

# Android platform layer (new files, not part of the Windows build).
ANDROID_PLATFORM = [
    "SexyAppFramework/platform/android/AndroidEntry.cpp",
    "SexyAppFramework/platform/android/AndroidDebug.cpp",
    "SexyAppFramework/platform/android/PortableWin32.cpp",
    # M3.5 audio: SDL3_mixer engine + real SoundManager (SFX) and the
    # BASS-compatible music engine (libopenmpt for MO3, SDL3_mixer for OGG).
    # PortableAudio.cpp only keeps the PortAudio stubs (microphone mini-games).
    "SexyAppFramework/platform/android/AndroidAudio.cpp",
    "SexyAppFramework/platform/android/AndroidBass.cpp",
    "SexyAppFramework/platform/android/PortableAudio.cpp",
    # The real BASS music interface (Windows builds it through SoundBuild.cpp).
    # Only the MCI mixer calls in the constructor are #ifdef'd out on Android.
    "SexyAppFramework/BassMusicInterface.cpp",
    "SexyAppFramework/platform/android/DDInterface_portable.cpp",
    "SexyAppFramework/platform/android/DDImage_portable.cpp",
    "SexyAppFramework/platform/android/SEHCatcher_stub.cpp",
    "SexyAppFramework/platform/android/HTTPTransfer_stub.cpp",
    "SexyAppFramework/platform/android/ModVal_stub.cpp",
    "SexyAppFramework/platform/android/SysFont_portable.cpp",
    "SexyAppFramework/platform/android/SDL3TTF_stub.cpp",
    # In-game ImGui trainer overlay is Android-only (the PC build keeps using the separate PvZToolkit.exe).
    "SexyAppFramework/ToolkitOverlay.cpp",
]


# Sources that are in the Windows project but must not be compiled into the
# Android library.
#  * SexyAppFramework/ogg/* is the vendored Tremor Vorbis decoder used only by
#    DSoundManager.cpp (Windows).  On Android OGG playback goes through
#    SDL3_mixer, and the real libvorbis pulled in by libopenmpt would collide
#    with these global symbols (duplicate symbol at link time).
ANDROID_EXCLUDE_PREFIXES = [
    "SexyAppFramework/ogg/",
]


def keep_list():
    tree = io.open(VCXPROJ, encoding="utf-8", errors="replace").read()
    kept = []
    for m in re.finditer(r"<ClCompile\s+Include=\"([^\"]+)\"\s*(?:/>|>(.*?)</ClCompile>)", tree, re.S):
        inc, body = m.group(1), m.group(2) or ""
        excluded = re.search(
            r"<ExcludedFromBuild\s+Condition=\"[^\"]*" + re.escape(CONFIG) + r"[^\"]*\">\s*true", body)
        if excluded:
            continue
        # vcxproj lives in SexyAppFramework/, so resolve relative to that directory.
        p = os.path.normpath(os.path.join("SexyAppFramework", inc.replace("\\", "/"))).replace("\\", "/")
        while p.startswith("../"):
            p = p[3:]
        kept.append(p)
    return sorted(set(kept))


def main() -> int:
    kept = keep_list()
    sources = []
    for p in kept:
        if p in WINDOWS_ONLY:
            continue
        if any(p.startswith(prefix) for prefix in ANDROID_EXCLUDE_PREFIXES):
            continue
        sources.append(p)
    for members in UNITY_MEMBERS.values():
        for p in members:
            if p not in sources:
                sources.append(p)
    sources.extend(ANDROID_PLATFORM)

    lines = [
        "# Generated by tools/android/gen_android_sources.py - do not edit by hand.",
        "# Portable game sources compiled for Android (%d units)." % len(sources),
        "set(PVZ_GAME_SOURCES",
    ]
    for p in sorted(sources):
        lines.append("    ${PVZ_REPO_ROOT}/%s" % p)
    lines.append(")")
    text = "\n".join(lines) + "\n"
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    io.open(OUT, "w", encoding="utf-8", newline="\n").write(text)
    print("wrote %s (%d sources)" % (OUT, len(sources)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
