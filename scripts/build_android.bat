@echo off
REM ---------------------------------------------------------------------------
REM Build the PvZ GOTY Android APK.
REM
REM Usage:
REM   scripts\build_android.bat                 -> fat APK: arm64-v8a + x86_64
REM   scripts\build_android.bat arm64-v8a       -> real-device APK
REM   scripts\build_android.bat x86_64          -> MuMu emulator APK
REM   scripts\build_android.bat x86_64 m1       -> full game sources (PVZ_ANDROID_M1)
REM
REM The game payload (main.pak, dependency.pak, properties/, extension/,
REM dependency/) is staged into android/app/src/main/assets/pvz by
REM scripts\stage_android_assets.ps1 before Gradle runs; the APK carries it and
REM the first launch copies it into the app's external files directory.
REM ---------------------------------------------------------------------------
setlocal EnableExtensions

if "%~1"=="" (set "ABIS=arm64-v8a,x86_64") else (set "ABIS=%~1")
set "M1_ARG="
if /i "%~2"=="m1" set "M1_ARG=-PpvzM1"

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

echo === Staging game payload assets ===
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%REPO_ROOT%\scripts\stage_android_assets.ps1"
if errorlevel 1 (
    echo === ASSET STAGING FAILED ===
    exit /b 1
)

echo === Building PvZ GOTY Android APK (abis: %ABIS% m1: %M1_ARG%) ===
cd /d "%REPO_ROOT%\android"
call gradle.bat --no-daemon --console=plain assembleRelease -PabiFilters=%ABIS% %M1_ARG%
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" (
    echo === BUILD FAILED rc=%RC% ===
    exit /b %RC%
)

set "APK_SRC=%REPO_ROOT%\android\app\build\outputs\apk\release\app-release.apk"
set "OUT_DIR=%PVZ_ANDROID_HOME%\out"
if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"
if /i "%ABIS%"=="arm64-v8a" set "APK_NAME=pvz-goty-android-arm64-v8a.apk"
if /i "%ABIS%"=="x86_64" set "APK_NAME=pvz-goty-android-x86_64.apk"
if not defined APK_NAME set "APK_NAME=pvz-goty-android-fat.apk"
copy /y "%APK_SRC%" "%OUT_DIR%\%APK_NAME%" >nul
echo === BUILD OK ===
echo APK: %OUT_DIR%\%APK_NAME%
for %%F in ("%OUT_DIR%\%APK_NAME%") do echo Size: %%~zF bytes
exit /b 0
