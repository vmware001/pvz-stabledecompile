@echo off
REM ---------------------------------------------------------------------------
REM Build the PvZ GOTY Android APK (M0/M1 bring-up).
REM
REM Usage:
REM   scripts\build_android.bat                     -> fat APK: arm64-v8a + x86_64
REM   scripts\build_android.bat arm64-v8a           -> real-device APK
REM   scripts\build_android.bat x86_64              -> MuMu emulator APK
REM
REM Mirrors android-port\build-apk.bat (reference PvZ-Portable build):
REM redirects LOCALAPPDATA/TEMP into the project because the DSH sandbox denies
REM grandchild processes write access to the real ones (vcpkg registry cache and
REM clang temp files fail otherwise).
REM ---------------------------------------------------------------------------
setlocal EnableExtensions

if "%~1"=="" (set "ABIS=arm64-v8a,x86_64") else (set "ABIS=%~1")

set "PVZ_ANDROID_HOME=D:\data\code\pvz\android-port"
set "REPO_ROOT=%~dp0.."
for %%I in ("%REPO_ROOT%") do set "REPO_ROOT=%%~fI"

set "JAVA_HOME=C:\Program Files\Amazon Corretto\jdk17.0.20_8"
set "ANDROID_HOME=E:\tools\android-sdk"
set "ANDROID_SDK_ROOT=%ANDROID_HOME%"
set "ANDROID_NDK=%ANDROID_HOME%\ndk\29.0.14206865"
set "ANDROID_NDK_HOME=%ANDROID_NDK%"
set "ANDROID_NDK_ROOT=%ANDROID_NDK%"
set "VCPKG_ROOT=%PVZ_ANDROID_HOME%\third_party\vcpkg"
set "GRADLE_USER_HOME=%PVZ_ANDROID_HOME%\gradle-home"
set "LOCALAPPDATA=%PVZ_ANDROID_HOME%\localappdata"
set "TEMP=%PVZ_ANDROID_HOME%\temp"
set "TMP=%PVZ_ANDROID_HOME%\temp"
set "PATH=%JAVA_HOME%\bin;%PVZ_ANDROID_HOME%\third_party\gradle-9.9.1\bin;E:\tools\cmake-3.31.0-windows-x86_64\bin;E:\tools\mingw64\bin;%PATH%"

if not exist "%REPO_ROOT%\android\local.properties" (
    echo sdk.dir=E:\\tools\\android-sdk> "%REPO_ROOT%\android\local.properties"
)

echo === Building PvZ GOTY Android APK (abis: %ABIS%) ===
cd /d "%REPO_ROOT%\android"
call gradle.bat --no-daemon --console=plain assembleRelease -PabiFilters=%ABIS% %2 %3 %4 %5
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" (
    echo === BUILD FAILED rc=%RC% ===
    exit /b %RC%
)
echo === BUILD OK: %REPO_ROOT%\android\app\build\outputs\apk\release ===
dir /b "%REPO_ROOT%\android\app\build\outputs\apk\release"
exit /b 0
