# PvZ GOTY 改版 —— Android 移植 M0 / M1 进度报告

分支：`android-port`（worktree `D:\data\code\pvz\wt-android`，基线 `75ded38`）
范围：**M0 已完成**；**M1 完成脚手架与源码清单，平台垫片尚未落地**（详见第 3 节）。
所有命令都在本机（Android SDK `E:\tools\android-sdk`、NDK r29、JDK17、Gradle 9.9.1、vcpkg + sdl3）实测。

---

## 1. M0 —— 工具链与双 ABI 空壳 APK（已完成 ✅）

### 1.1 新增内容

| 文件/目录 | 用途 |
|---|---|
| `CMakeLists.txt` | Android-only CMake：`add_library(main SHARED ...)` → `libmain.so`，链接 SDL3(static)/GLESv2/EGL/log |
| `CMake/vcpkg-android.cmake`、`CMake/triplets/{arm64,x64}-android.cmake` | 按 `ANDROID_ABI` 选 vcpkg triplet（arm64-android / x64-android），复用 android-port 已打好的补丁 |
| `vcpkg.json` / `vcpkg-configuration.json` | manifest（当前仅 `sdl3`；M3.5 加 `sdl3-mixer`/`sdl3-ttf`/`libopenmpt`）+ 固定 baseline |
| `android/` | Gradle 9.9.1 + AGP 9.5.1 工程：包名 `io.github.vmware001.pvzgodyt`，`compileSdk 37 / minSdk 24 / targetSdk 37`，`userLandscape`、`extractNativeLibs=false`，SDL3 官方 `org.libsdl.app` Java 层已 vendored 进仓库（不再依赖 gradle 联网下载） |
| `android/app/src/main/java/io/github/vmware001/pvzgodyt/PvzActivity.java` | SDLActivity 子类：`getLibraries()={"main"}`、隐藏系统栏、返回键转 SDL、IME 调整、`SENSOR_LANDSCAPE→USER_LANDSCAPE` |
| `SexyAppFramework/platform/android/AndroidEntry.cpp` | Android `SDL_main`；M0 阶段为 SDL3 + 渲染器 + 触摸日志的冒烟入口（M1 将替换为真实 LawnApp 启动） |
| `scripts/build_android.bat` | 一键构建；复刻参考构建的沙箱环境重定向（`LOCALAPPDATA`/`TEMP` 指向 `android-port\`）与 `VCPKG_ROOT`/NDK 环境；`build_android.bat arm64-v8a` 可控 ABI |
| `tools/android/*.py` | vcxproj 解析/排除表/源清单生成工具（M1 用） |
| `.gitignore` | 忽略 `.cxx/`、`build/`、`local.properties`、`*.apk`、`logs/` |

### 1.2 构建与验证（实测）

```bat
cd D:\data\code\pvz\wt-android
scripts\build_android.bat            :: arm64-v8a + x86_64 fat APK
```

- 构建结果：`BUILD SUCCESSFUL`，产物 `android/app/build/outputs/apk/release/app-release.apk`（5.2 MB）
- `aapt dump badging`：`package=io.github.vmware001.pvzgodyt`，`sdkVersion 24`，`targetSdk 37`，
  **`native-code: 'arm64-v8a' 'x86_64'`**，launchable `io.github.vmware001.pvzgodyt.PvzActivity`
- APK 内原生库：`lib/arm64-v8a/libmain.so`（2.12 MB）、`lib/x86_64/libmain.so`（2.39 MB）
- 在 MuMu Player 12（Android 15，x86_64）`adb -s 127.0.0.1:16384 install -r` 成功，启动不崩：
  ```
  V SDL : Running main function SDL_main from library .../lib/x86_64/libmain.so
  I PvZAndroid: === PvZ GOTY Android entry (M0 smoke) ===
  I PvZAndroid: SDL version: 3.4.10 (compiled), 3.4.10 (linked)
  I PvZAndroid: Renderer: opengles2      Render output size: 2560x1440
  I PvZAndroid: M0 smoke loop alive: frame=300 elapsed=6000 ms
  ```
  截图：`android-port/out/impl_m0_window.png`（MuMu 窗口内全屏渐变画面，无黑屏）

M0 验收（双 ABI `.so` 在 APK 内 / 安装成功 / SDL 日志 / 渲染器名 / 存活 ≥10s / 截图非黑屏）**全部通过**。

---

## 2. M1 —— 源码清单与构建开关（脚手架完成，垫片未落地 ⚠️）

### 2.1 已完成

- **231 个编译单元的真实结构已摸清**：Windows 构建不是逐个编译，而是
  `GraphicsBuild.cpp` / `MiscBuildBase.cpp` / `SoundBuild.cpp` / `WidgetBuildBase.cpp` / `SWTri.cpp` 等
  unity 包装文件 + 54 个 `ExcludedFromBuild` 成员。因此 Android 端不能照抄文件清单。
- **`tools/android/gen_android_sources.py` 已生成 `CMake/android_sources.cmake`（208 个单元）**，规则：
  - 取 `ReleaseGOTY|Win32` 的 177 个 KEEP 单元；
  - 去掉 `main.cpp`（改 `AndroidEntry.cpp`）、`Editor/ParticleScreen.cpp`、`Lawn/System/PopDRMComm.cpp`
    与 3 个含 DirectX/BASS/FMod 的 unity 包装；
  - 用三个包装的**可移植成员**逐个编译（Graphics 11 个、Misc 14 个、Sound 1 个）；
  - 追加 Android 平台层源文件（`PortableWin32.cpp`、`PortableAudio.cpp`、`DDInterface_portable.cpp`、
    `DDImage_portable.cpp`、`SEH/HTTP/ModVal` 桩）。
- **CMake 增加 `PVZ_ANDROID_M1` 开关**（默认 OFF，分支默认仍产出可用的 M0 APK）：
  `-PcmakeArgs=-DPVZ_ANDROID_M1=ON` 时引入全量源清单 + `win_compat` 头目录 + `-include AndroidPrefix.h`。

### 2.2 尚未完成（M1 剩余工作，已定位到具体文件）

按下述顺序实现即可进入"全量编译"阶段（实测错误会驱动细节）：

1. `SexyAppFramework/platform/android/AndroidPrefix.h` + `win_compat/` 桩头
   （`windows.h/direct.h/io.h/process.h/ddraw.h/dsound.h/d3d.h/winsocks.h/shlobj.h/...`）：
   提供 `HWND/HDC/HINSTANCE/HANDLE/DWORD/BOOL/BYTE/RECT/POINT/...` 与
   `MessageBox/Sleep/GetTickCount/timeGetTime/GetModuleFileName/SHGetFolderPath/Reg*/FindFirstFile*/CreateFile*/Interlocked*` 等声明。
2. `PortableWin32.cpp`：用 POSIX/SDL 实现上述函数（文件 API → `fopen/stat/opendir`，时间 → `SDL_GetTicks`，
   注册表/对话框/dll → no-op 或打印日志，`_beginthread/CreateThread` → `std::thread`，`CRITICAL_SECTION` → `std::recursive_mutex`）。
3. `DDImage_portable.cpp` / `DDInterface_portable.cpp`：跳过 DirectDraw，`Redraw()` 走 `SDL_RenderPresent`，
   `GetScreenImage()` 返回软件 surface；这是 M2（标题画面）之前必须替换的关键垫片
   （M1 先提供能编译链接的最小实现即可）。
4. `PortableAudio.cpp`：静音版 `SoundManager`/`MusicInterface`（M3.5 换成 SDL3 + libopenmpt）。
5. `SEHCatcher_stub.cpp` / `HTTPTransfer_stub.cpp` / `ModVal_stub.cpp`：被 SexyApp.cpp/SexyAppBase.cpp 引用但
   Android 不编译的类，提供空实现。
6. 对 `SexyAppBase.cpp` / `LawnApp.cpp` / `www` 段加 `#ifdef __ANDROID__`（WinHTTP 更新/崩溃上报/修改器桥接/
   ffmpeg 视频/portaudio 直接禁用）；`TodDebug.cpp` 的 `__try/__except` 加 ifdef。

预估：M1 剩余 **2–3 人日**（与我给 lead 的 9–16 人日"M3 能玩"总估一致）。

---

## 3. 已知坑（M0 阶段遇到并解决）

1. `if(NOT ANDROID)` 写在 `project()` 之前会误判 —— `ANDROID` 由 `Modules/Platform/Android.cmake` 在
   `project()` 阶段才定义，检查必须放到 `project()` 之后。
2. SDL3 改名：`SDL_GetCPUCount→SDL_GetNumLogicalCPUCores`、`SDL_GetCPUType` 在 3.4.10 已不存在。
3. vcpkg/clang 在 DSH 沙箱下写 `%LOCALAPPDATA%`/`%TEMP%` 被拒 → 构建脚本重定向（照抄参考构建）。
4. AGP 需要 `platforms;android-37.0`（不是 `android-37`）；本机已装。
5. MuMu 每次 `am start` 新建虚拟 display，`adb screencap` 默认截到 launcher；
   证据截图用 MuMu 窗口置顶 + 宿主截图（`MuMuManager.exe control -v 0 tool func -n top_most`）。

## 4. 复现命令

```bat
:: 构建（M0 默认，双 ABI）
D:\data\code\pvz\wt-android\scripts\build_android.bat

:: 只出真机 arm64
D:\data\code\pvz\wt-android\scripts\build_android.bat arm64-v8a

:: 安装到 MuMu 并看日志
C:\app\adb.exe -s 127.0.0.1:16384 install -r android\app\build\outputs\apk\release\app-release.apk
C:\app\adb.exe -s 127.0.0.1:16384 shell am start -n io.github.vmware001.pvzgodyt/.PvzActivity
C:\app\adb.exe -s 127.0.0.1:16384 logcat -d | findstr /i "PvZAndroid SDL"
```

## 5. 提交

- `bf3d080` Android: add M0 toolchain scaffolding … (M0 全部内容)
- 本文件与 M1 脚手架（源清单生成器、`PVZ_ANDROID_M1` 开关）随后续提交。
