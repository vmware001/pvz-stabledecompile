# PvZ GOTY 改版 —— Android 移植 M0 / M1 进度报告

分支：`android-port`（worktree `D:\data\code\pvz\wt-android`，基线 `75ded38` + `master@e889dcb` 已合并）
范围：**M0 完成 ✅**；**M1 完成 ✅**（204+ 个游戏单元全部编译、`libmain.so` 链接通过、APK 在 MuMu
上启动并跑通：标题画面 → 主菜单 → 冒险关卡 → 种植；游戏内 ImGui 修改器悬浮窗（TOOLKIT）可用）。
所有命令都在本机（Android SDK `E:\tools\android-sdk`、NDK r29、JDK17、Gradle 9.9.1、vcpkg + sdl3）实测。

验收环境：**MuMu Player 12 / Android 15 (SDK 35) / x86_64**，`adb -s 127.0.0.1:16384`，
上报机型 `V2284A`，显示 2560x1440（`ROTATION_90`，横屏）。

---

## 1. M0 —— 工具链与双 ABI 空壳 APK（已完成 ✅）

### 1.1 新增内容

| 文件/目录 | 用途 |
|---|---|
| `CMakeLists.txt` | Android-only CMake：`add_library(main SHARED ...)` → `libmain.so`，链接 SDL3(static)/GLESv2/EGL/log |
| `CMake/vcpkg-android.cmake`、`CMake/triplets/{arm64,x64}-android.cmake` | 按 `ANDROID_ABI` 选 vcpkg triplet，复用 android-port 已打好的补丁 |
| `vcpkg.json` / `vcpkg-configuration.json` | manifest（`sdl3`；`sdl3-ttf` 已移出，见 2.6）+ 固定 baseline |
| `android/` | Gradle 9.9.1 + AGP 9.5.1 工程：包名 `io.github.vmware001.pvzgodyt`，`compileSdk 37 / minSdk 24 / targetSdk 37`，`userLandscape`、`extractNativeLibs=false`，SDL3 官方 `org.libsdl.app` Java 层已 vendored |
| `SexyAppFramework/platform/android/AndroidEntry.cpp` | Android `SDL_main`；M1 起为真实 LawnApp 启动（M0 冒烟循环已替换） |
| `scripts/build_android.bat` | 一键构建；沙箱环境重定向（`LOCALAPPDATA`/`TEMP`）、`VCPKG_ROOT`/NDK；`build_android.bat <abi> m1` |
| `tools/android/*.py` | vcxproj 解析/排除表/源清单生成工具 |
| `.gitignore` | 忽略 `.cxx/`、`build/`、`local.properties`、`*.apk`、`logs/` |

M0 验收（双 ABI `.so` 在 APK 内 / 安装成功 / SDL 日志 / 渲染器名 / 存活 ≥10s / 截图非黑屏）全部通过。

---

## 2. M1 —— 全量编译、链接、启动到可玩（已完成 ✅，2026-11-29）

### 2.1 结果总览

| 项目 | 结果 |
|---|---|
| 编译单元 | **207** 个（`CMake/android_sources.cmake`，含 Android 平台层 + master 新增的 `ToolkitOverlay.cpp`） |
| 编译 | **0 error**（clang/libc++，`-fms-extensions -Wno-register -Wno-c++11-narrowing` 等，warning 不影响） |
| 链接 | `libmain.so` 链接成功。**未解析符号 385 个，全部是系统库**（libc/libm/liblog/libandroid/OpenSLES/EGL/GLESv2/libc++_shared 等）；`llvm-nm -D -u` 里没有任何游戏/Sexy/`PvZ` 符号（SDL3 静态链接，故游戏侧未解析符号为 0） |
| 产物 | x86_64：未剥离 `libmain.so` 45.79 MB，剥离后 8.64 MB；APK 9.5 MB。arm64-v8a：`libmain.so` 9.96 MB，APK 8.8 MB，同样 0 非系统未解析符号 |
| 运行 | MuMu（Android 15 x86_64）安装成功，启动并稳定运行；标题画面 → 主菜单 → 冒险 1-1 → 选中卡槽 → 在草坪种下豌豆射手（见 2.8 截图） |
| 日志 | 自有日志全部打到 logcat tag `PvzAndroid`（见 2.5）；`TodTrace`/`log.txt` 因 userdata 目录差异未落盘，M2 处理 |
| 修改器 | master 的 `ToolkitOverlay` 在 Android 上可用：默认隐藏、TOOLKIT 按钮/CLOSE 切换、点开面板可交互；按钮因触屏改到右下角 |

构建命令：

```bat
:: 全量 M1（x86_64，MuMu 用）
D:\data\code\pvz\wt-android\scripts\build_android.bat x86_64 m1
:: 真机 arm64
D:\data\code\pvz\wt-android\scripts\build_android.bat arm64-v8a m1
```

### 2.2 平台层（`SexyAppFramework/platform/android/`）

| 文件 | 作用 |
|---|---|
| `win_compat/android_win32.h` | Win32 兼容大头：`HWND/HDC/HFONT/HANDLE/DWORD/BOOL/...`、`__int64/__time64_t`、调用约定宏、GDI/窗口/消息常量、`FindFirstFile*/CreateFile*/CreateFileMapping/MapViewOfFile`、`_wfopen`、`QueryPerformanceCounter`、`sscanf_s`、time64 CRT 等声明；末尾 `#include "win32_app.h"` |
| `win_compat/win32_app.h` | 窗口消息/虚拟键/控件样式常量、`WNDCLASSA/DEVMODEA/TEXTMETRICA/BITMAPFILEHEADER/DLGTEMPLATE`、imagehlp/安全/ACL 类型、ANSI→A 别名、约 70 个函数原型 |
| `win_compat/{dx_stub,imagehlp,aclapi,tchar,new}.h` | DirectDraw/Direct3D/DirectSound 不透明类型与方法（死代码路径）、imagehlp/ACL/tchar/new.h 垫片 |
| `PortableWin32.cpp` | 用 POSIX/SDL 实现文件/线程/时间/CRT/Win32 应用层（窗口/GDI/对话框/剪贴板/注册表/CoInitialize 等 no-op）；文件映射用读入内存 + 命名映射模拟，保证 `PakInterface` 的 `gPakInterfaceP` 跨 TU 共享 |
| `AndroidPrefix.h` | 强制 `-include`（仅 C++）：先包含标准头再定义 `min/max` 宏（等价 Windows 语义） |
| `AndroidEntry.cpp` | 真实入口：`SDL_GetAndroidExternalStoragePath()`（回退 `/data/data/<pkg>/files`）→ `chdir` → `AndroidSetAppDir` → 打印 pak 存在性 → `new LawnApp`（`mNoSoundNeeded=true`）→ `Init/Start/Shutdown` |
| `AndroidDebug.{h,cpp}` | Android 调试助手：文件触发式截帧（`screenshot.request` → `SDL_RenderReadPixels` → `screenshot_N.bmp`，无需 F10）；启动时打印修改器面板可见性 |
| `PortableAudio.cpp` | 静音版 `SoundManager`（`LoadSound` 假成功，否则 ResourceManager 会 FATAL）、真实 `BassMusicInterface` 桩对象（`Music.cpp` 有 cast）、`BASS_INSTANCE` 全函数指针 no-op、PortAudio `Pa_*` 返回“无设备” |
| `DDInterface_portable.cpp` / `DDImage_portable.cpp` | 无 DirectDraw 的 `DDInterface`（`Init` 恒成功、`GetScreenImage` 给 MemoryImage 垫片）与 `DDImage`（虚函数转发 MemoryImage）；`D3DInterface::RecoverBits/DrawTrianglesTex` 桩 |
| `SEHCatcher_stub.cpp`、`HTTPTransfer_stub.cpp`、`ModVal_stub.cpp`（含 `PopDRMComm` 桩） | Android 不编译的 Windows 类的最小实现（`PopDRMComm::QueryData()` 返回 true=已购买，避免试玩锁关） |
| `SysFont_portable.cpp`、`SDL3TTF_stub.cpp` | 无 GDI 的 `SysFont`；SDL3_ttf 全 API no-op（见 2.6） |

`CMakeLists.txt` 关键项：`find_package(SDL3 CONFIG REQUIRED)`；`find_package(ZLIB REQUIRED)`（vendored libpng 1.0.5 需要）；
`_VISUALC_` 定义（vendored jpeg 只认 Visual C++）；不链 SDL3_ttf；C++-only `-include AndroidPrefix.h`；
`-Wl,--error-limit=0` 一次列出所有未解析符号。

### 2.3 编译期问题（346 条错误 / 100 种 → 0）

主要类别与修法（多数只改平台层，Windows 语义不变）：

1. **MSVC 类型/宏缺失（约 78 类）**：`__int64`（`-fms-extensions` 内建）、`__time64_t`、`_wopen`、`wtypes.h`、
   `Interlocked*`、`LPARAM`、`HFONT`、`ANSI_CHARSET`、`_cdecl/__stdcall`、`LPEXCEPTION_POINTERS` → win_compat。
2. **Win32 文件/映射 API（约 150 条）**：`_wfopen`、`FindFirstFileA/FindNextFileA`、`CreateFileMappingA/MapViewOfFile`、
   `PAGE_READWRITE`、`FILE_MAP_ALL_ACCESS` → `PortableWin32.cpp` POSIX 实现。
3. **第三方头文件缺失（46 条）**：`<bass.h>`、`<portaudio.h>`、`new.h` → 加 include 目录/垫片。
4. **LP64 问题**：
   - `Common.h` 增加 `__ANDROID__` 下 `typedef unsigned int ulong;`（Windows `unsigned long` 是 32 位）；
   - `DataSync.h/.cpp` 的序列化字段全部 `unsigned long`→`ulong`（存档 4 字节布局不变）；
   - 像素缓冲 `ImageLib.h/.cpp`、`TodCommon`、`ResourceManager`、`ReanimationLawn`、`PoolEffect`、
     `ZombatarScreen`、`ReanimAtlas`、`FilterEffect`、`SexyAppBase` 等处的 `unsigned long*`→`ulong*`；
   - `PakInterface.cpp` 的本地 `typedef unsigned long ulong` → Android 下 `uint32_t`（**运行期 pak 解析的根因之一**）；
   - 指针算术/比较：`DataArray.h`、`SaveGame.cpp`、`ZenGarden.cpp`、`TodList.cpp`、`Resources.cpp` 用 `uintptr_t`；
   - `0LL/1000LL/-1000LL` 等字面量修正。
5. **MSVC 专有语法**：`#pragma comment(lib, ...)`（clang 在 `-fms-extensions` 下会真的去找 `winhttp.lib`）→
   `LawnApp.cpp`/`imgui.cpp` 加 `#if defined(_MSC_VER)`；`= NULL` 纯虚说明符 → `= 0`（`DescParser/Font/SoundInstance/SoundManager`）；
   `_asm nop`（`SWTri_Pixel8888.cpp`）→ Android 分支空操作。
6. **枚举前向声明**：clang 需要底层类型 → `enum FoleyType : int;`、`GameMode : int`、`DrawStringJustification : int`、
   `ConstEnums.h` 两处定义加 `: int`。
7. **Windows-only 代码路径 ifdef**：`LawnApp.cpp` 的 ffmpeg 视频、Win32 启动辅助函数/更新线程、`ParticleScreen`
   （Editor 不编译）、`EnforceCursor`；`SexyAppBase.cpp` 的 `GetProductVersion`（version.dll）、DirectX 检测、
   声音/音乐对象创建；`WidgetBuildBase.cpp` 排除 `FlashWidget.cpp`。
8. **C 文件误吃 C++ 头**：`AndroidPrefix.h` 用 `$<COMPILE_LANGUAGE:CXX>` 限定；`fastsyntax.py` 复刻同一命令行。

### 2.4 链接期问题（20 种未解析符号 → 0）

| 未解析符号 | 修法 |
|---|---|
| `Sexy::gBass`、`BassMusicInfo/BassMusicInterface`、portaudio `Pa_*`、`new DSoundManager` | `PortableAudio.cpp` 静音实现；`SexyAppBase` 创建声音管理器/音乐接口处 `#ifdef __ANDROID__` |
| `deflate/inflate/crc32`（zlib） | CMake `find_package(ZLIB)` + `ZLIB::ZLIB` |
| SDL3_ttf 与 vendored libpng 1.0.5 的符号冲突（`png_ptr` 结构不符） | **不链接 SDL3_ttf**，用 `SDL3TTF_stub.cpp` 提供 no-op TTF API（调试字体不显示，M2/M3 再解） |
| `Sexy::SEHCatcher::m*`、`HTTPTransfer` ctor/dtor | `SEHCatcher_stub.cpp` / `HTTPTransfer_stub.cpp` |
| `PopDRMComm`、`ModVal`、`gD3DInterfacePreDrawError`、`D3DInterface::RecoverBits/DrawTrianglesTex` | `ModVal_stub.cpp` / `DDInterface_portable.cpp` |
| `PlaySoundA`、`MultiByteToWideChar`、`WideCharToMultiByte`、`DialogBoxIndirectParamA` | `PortableWin32.cpp` 补实现 |
| `ParticleScreen::*` | `LawnApp.cpp` 中 3 处引用 `#ifndef __ANDROID__`（编辑器不编译） |

### 2.5 运行期启动链路 —— 逐点定位并修复（"第一个失败点"用 logcat 精确定位）

启动顺序：`AndroidEntry` → `LawnApp()` 构造 → `Init()`（窗口/渲染器/资源/pak）→ `Start()` 主循环。
按实测顺序，失败点依次是：

1. **第一个失败点：`SexyAppBase::GetProductVersion()` 空函数指针（version.dll）**
   - 日志：`W PvzAndroid: LoadLibraryA(version.dll) unsupported on Android` 后
     `F DEBUG: #01 ... SexyAppBase::GetProductVersion(std::string const&)+162`，
     `F libc: Fatal signal 11 (SIGSEGV), code 1 (SEGV_MAPERR), fault addr 0x0`。
   - 原因：`LoadLibraryA` 桩返回 NULL，`GetFileVersionInfoSize` 等函数指针未赋值就被调用。
   - 修法：`GetProductVersion` 在 `__ANDROID__` 下返回空串（版本号只用于日志/自动更新）。

2. **DirectX 依赖检查**：`SexyAppBase::Init()` 里 `if (gDSoundDLL==NULL) { MessageBox("This application requires DirectX"); DoExit(0); }`
   - 日志：`I PvzAndroid: MessageBox[You need DirectX]: This application requires DirectX...` 后进程退出。
   - 修法：Android 跳过该检查（声音走静音 SoundManager、画面走 SDL3）。

3. **pak 头解析：`ulong` 在 LP64 下是 8 字节**
   - 日志：`W PvzAndroid: pak version failed: dependency.pak (1701065984)`（版本字段本应为 0）。
   - 原因：`PakInterface.cpp` 顶部 `typedef unsigned long ulong;`，Android `unsigned long` 64 位，`sizeof(ulong)`=8，
     magic/version 读越界 4 字节。
   - 修法：Android 下 `typedef uint32_t ulong;`（与 Windows 一致）。修复后：
     `I PvzAndroid: pak loaded: dependency.pak records=293` / `pak loaded: main.pak records=3492`。

4. **散装数据文件缺失**：pak 里没有 `properties/partner_logo.jpg` 等散装资源
   - 日志：`I PvzAndroid: MessageBox[FATAL ERROR]: Failed to load image: properties/partner_logo`。
   - 原因：Windows bin 目录除 pak 外还有 `properties/`、`extension/`、`dependency/` 散装目录；
     `ResourceManager` 先查 pak 再查文件系统，M1 部署只 push 了 pak。
   - 修法：把 `properties/extension/dependency` 一起 push 到 `/sdcard/Android/data/<pkg>/files/`（M2 改为 assets/first-run）。

5. **音效加载被当作致命错误**：`ResourceManager::LoadSound` 失败 → `Fail("Failed to load sound: sounds/buttonclick")` → FATAL。
   - 修法：静音 `SoundManager::LoadSound` 返回成功（假加载），`GetSoundInstance` 返回 nullptr（`TodFoley` 有判空，直接跳过播放）。

6. **SDL 渲染器创建失败 → 黑屏**：`renderer.txt` 内容 `renderer=(null)`。
   - 原因：`LawnApp::MakeWindow()` 里 `SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11,direct3d12,opengl,gpu,software")`
     是 Windows 专用后端列表，Android 只有 `opengles2`，`SDL_CreateRenderer` 返回 NULL，游戏循环照跑但什么都不画。
   - 修法：Android 分支不设该 hint，默认后端；若落到不支持回读的 `gpu` 后端再换 `opengles2`。
     修复后 `renderer.txt` = `renderer=opengles2`，标题画面出现。

7. **点标题进主菜单崩溃：`ZombatarWidget::CreateZombatarClothes`**
   - 日志：`SIGSEGV ... #01 ZombatarWidget::CreateZombatarClothes()+865`（`memset_avx2`）。
   - 原因：`aImage->mBits = new ulong[aBitsCount+1]; memset(mBits, 0, aBitsCount * sizeof(unsigned long));`
     —— `ulong` 在 Android 是 4 字节、`unsigned long` 是 8 字节，memset 写了两倍，堆越界。
   - 修法：三处 `sizeof(unsigned long)`（`ZombatarScreen.cpp`、`ReanimationLawn.cpp`×2）→ `sizeof(ulong)`（Windows 语义不变）。
     修复后主菜单/建档/Kill 流程正常。

8. **修改器悬浮窗（master 的 ToolkitOverlay）适配**
   - 面板默认隐藏，日志确认：`I PvzAndroid: toolkit overlay visible at startup: no`。
   - 问题 A：SDL 逻辑呈现（800x600 画布 letterbox 到 2560x1440）下 ImGui 仍用窗口像素坐标 → 面板放大 2.4 倍并裁切，
     TOOLKIT 按钮跑到屏幕外。修法：Android 下把 ImGui `DisplaySize` 设为游戏逻辑尺寸（事件坐标已由
     `SDL_ConvertEventToRenderCoordinates` 转换到逻辑空间，两者一致）。
   - 问题 B：Android 触摸同时产生 finger + 合成 mouse 事件，ImGui 两套都处理 → 一次点按被当成双击（开→关），
     面板打不开。修法：只把非 FINGER 事件喂给 `ImGui_ImplSDL3_ProcessEvent`。
   - 问题 C：ImGui 的 `WantCaptureMouse` 是上一帧状态，触摸没有 hover，导致"点面板也点穿到游戏 / 用过面板后游戏点不动"。
     修法：`PvzToolkitOverlay::WantsMouseAt(x,y)`（按钮/面板矩形命中测试）+ `LawnApp` 事件循环按事件坐标逐事件判断。
   - 问题 D：PC 的右上角按钮在 Android 上压住主菜单 `ADVENTURE` 墓碑。修法：Android 按钮改到右下角（PC 保持右上角）。
   - 验证：点 TOOLKIT → 面板打开（按钮变 CLOSE，Cheats/Battle/Slots/Formation/Spawn/Misc 标签可见）；点 CLOSE 关闭；
     关闭后点标题/菜单/关卡均正常（见 2.8）。

### 2.6 Android 降级 / 排除清单（M1 可接受）

| 项 | M1 行为 | 原因 | 后续 |
|---|---|---|---|
| SDL3_ttf | 不链接，`SDL3TTF_stub.cpp` 全部 no-op（调试字体不显示） | SDL3_ttf→freetype→libpng16 与 vendored libpng 1.0.5 符号冲突 | M2/M3：改 vendored libpng 或换 stb_truetype/自带字体 |
| 声音 | `mNoSoundNeeded=true`，静音 SoundManager + BASS 桩 + PortAudio"无设备" | 无 BASS/DirectSound/PortAudio 库 | M3.5：SDL3 audio + libopenmpt |
| 视频 | `PlayVideo` 直接返回 false（过场动画跳过） | ffmpeg 未交叉编译 | M3.5 |
| 自动更新/崩溃上报/外部修改器启动 | 全部禁用 | WinHTTP/ShellExecute/更新器为 Windows 实现 | 不做（Android 走商店更新；修改器已内置） |
| `SysFont` | `SysFont_portable.cpp` 静默 | 无 GDI | 不需要（游戏用 ImageFont） |
| FlashWidget | 不编译 | Flash 已废弃 | 不需要 |
| DirectDraw/Direct3D | 空实现，`DDInterface::Init` 恒成功；渲染走 SDL3 | Android 无 D3D | 不需要 |
| ParticleScreen（编辑器） | 不编译，`LawnApp` 3 处引用 ifdef | 桌面开发工具 | 不需要 |
| `PopDRMComm` | 桩，`QueryData()` 返回 true | 无 DRM IPC | 不需要 |
| `version.dll` 信息 | `GetProductVersion` 返回空串 | 无 Win32 版本 API | 不需要 |
| 麦克风小游戏 | PortAudio 无设备，`TryToInitializePA` 返回 false 自动禁用 | 无 PortAudio | 可选 M4 |
| 贴图/字体缓存首帧较慢 | 首次进关卡会生成 `.compiled` 粒子定义到数据目录（正常） | 与 Windows 一致 | — |

### 2.7 master 合并（`e889dcb` ToolkitOverlay）

- `git merge master`：只 1 处冲突 —— `LawnApp::DrawDirtyStuff()` 里新增的
  `PvzToolkitOverlay::Frame()` 与 Android 的粒子编辑器 ifdef 相邻。解决：保留 master 的
  `#if _HAS_TOOLKIT_OVERLAY ... Frame()`，粒子编辑器行继续 `#ifndef __ANDROID__`。
- 合并后重新 `python tools\android\gen_android_sources.py`：**207 个单元**（新增 `SexyAppFramework/ToolkitOverlay.cpp`），
  全部编译通过；ImGui 核心 + `imgui_impl_sdl3.cpp` + `imgui_impl_sdlrenderer3.cpp` 本来就在源清单，无需另加。
- 修改器跨平台注意事项（已处理）：`PvzToolkitBridgeV1`/`PTKBRIDGE1` 结构未改动；`GameConstants.h` 顶层 `#include <wtypes.h>`
  由 win_compat 提供；面板字符串保持 ASCII。
- 已验证：默认隐藏、TOOLKIT/CLOSE 开关、面板可交互（标签页可见）、不遮挡主菜单、不点穿游戏。

### 2.8 证据（`D:\data\code\pvz\android-port\out\`）

| 文件 | 内容 |
|---|---|
| `impl_m1_framebuffer.png` / `impl_m1_title_hidden.png` | 标题画面（1920x1440，游戏内 `SDL_RenderReadPixels` 截帧），TOOLKIT 按钮右上（旧位置） |
| `impl_m1_13_menu.png` | 主菜单（START ADVENTURE / MINI-GAMES / PUZZLE / SURVIVAL），TOOLKIT 按钮已移到右下 |
| `impl_m1_16_level_hud.png` | 冒险 1-1：阳光 150、种子卡槽、割草机、MENU、教程文字 |
| `impl_m1_17_planted.png` | 卡槽选中后在草坪种下豌豆射手（触摸→鼠标输入链路 OK） |
| `impl_m1_toolkit_open.png` / `impl_m1_state_now.png` | TOOLKIT 面板打开（PvZ Toolkit (in-game) + Cheats/Battle 标签） |
| `impl_m1_toolkit_closed.png` | 关闭面板回到标题画面 |
| `impl_m1_01_title.png`、`impl_m1_03_toolkit_closed.png` | 最终构建的标题画面（按钮已移至右下）/ 关闭面板后 |

关键 logcat（`adb logcat -d | findstr PvzAndroid`，节选）：

```
I PvzAndroid: === PvZ GOTY Android M1 entry ===
I PvzAndroid: SDL 3.4.10
I PvzAndroid: Data dir: /storage/emulated/0/Android/data/io.github.vmware001.pvzgodyt/files
I PvzAndroid: cwd:      /storage/emulated/0/Android/data/io.github.vmware001.pvzgodyt/files
I PvzAndroid: main.pak present: yes
I PvzAndroid: dependency.pak present: yes
I PvzAndroid: creating LawnApp
I PvzAndroid: toolkit overlay visible at startup: no
W PvzAndroid: LoadLibraryA(version.dll) unsupported on Android
I PvzAndroid: LawnApp::Init()
I PvzAndroid: pak loaded: dependency.pak records=293
I PvzAndroid: pak loaded: main.pak records=3492
I PvzAndroid: LawnApp::Start()
I PvzAndroid: screenshot saved: screenshot_0.bmp (1920x1440)
```

### 2.9 M1 剩余 / M2 建议（按优先级）

1. **输入**：游戏内触摸→鼠标映射已验证；M2 增加触屏专用操作（双指缩放/拖动、卡槽放大、返回键=菜单）、
   去掉"点击穿透"类边界（面板外点击）。
2. **显示**：全屏 letterbox 下 ImGui 位置已修；再做安全区（挖孔屏）、横竖屏切换、分辨率自适应。
3. **音频**：SDL3 audio 后端 + 音乐解码（libopenmpt/直接 SDL_mixer），恢复音效/BGM（M3.5）。
4. **字体**：解决 libpng 版本冲突后接回 SDL3_ttf（中文/调试字体），或换 stb_truetype。
5. **资源部署**：把 `properties/extension/dependency` + pak 放进 APK assets，首启复制到外部目录（现在靠 adb push）。
6. **存档路径**：确认 `userdata` 落到应用私有目录（现在 `SHGetFolderPathA` 桩返回 app dir，需实测读档/写档）。
7. **日志**：`TodTrace` 的 `log.txt` 落盘（userdata 目录创建）+ 崩溃上报接入 Android（`ApplicationExitInfo`/tombstone）。
8. **视频**：ffmpeg 交叉编译或改用 SDL3 + 平台解码（过场动画）。
9. **性能**：Release 已 -O3；观察 MuMu/真机帧率，必要时把软件绘制路径换 SDL3 纹理批处理。
10. **CI**：把 `build_android.bat ... m1` 纳入脚本化验收（依赖 `logs/fastsyntax.py` 那套 clang 命令行）。

---

## 3. 已知坑（M0/M1 遇到并解决）

1. `if(NOT ANDROID)` 写在 `project()` 之前会误判 —— `ANDROID` 由 `Modules/Platform/Android.cmake` 在 `project()` 阶段才定义。
2. SDL3 改名：`SDL_GetCPUCount→SDL_GetNumLogicalCPUCores`、`SDL_GetCPUType` 在 3.4.10 已不存在。
3. vcpkg/clang 在 DSH 沙箱下写 `%LOCALAPPDATA%`/`%TEMP%` 被拒 → 构建脚本重定向（照抄参考构建）。
4. AGP 需要 `platforms;android-37.0`（不是 `android-37`）；本机已装。
5. **MuMu 每次 `am start` 新建虚拟 display**：`adb screencap` 默认截到 launcher，`screencap -d <id>` 对该 display 返回 -2；
   可靠办法是游戏内 `SDL_RenderReadPixels` 截帧（`AndroidDebug.cpp` + `screenshot.request`，文件落在
   `/data/data/<pkg>/files/`，需 `adb root` 拉取），或 MuMu 窗口置顶 + 宿主 `PrintWindow`（会裁切/缩放，不精确）。
6. **pak 头字段是 32 位**：`ulong` 在 LP64 Android 是 8 字节，`PakInterface.cpp` 本地 typedef 必须改 32 位。
7. **SDL 渲染器 hint 是桌面专用**：`SDL_HINT_RENDER_DRIVER` 列表里没有 `opengles2` 时 `SDL_CreateRenderer` 返回 NULL，
   游戏不会崩但会黑屏——务必检查 `renderer.txt`。
8. **散装资源**：`properties/`、`extension/`、`dependency/` 不在 pak 里，只在 Windows bin 目录；Android 需一起部署。
9. **`sizeof(unsigned long)` 与 `ulong` 混用**：Android 上两者 4/8 不等，`memset/memcpy` 会堆越界（`ZombatarScreen`、
   `ReanimationLawn`）；写像素缓冲一律用 `sizeof(ulong)`。
10. **x86 intrinsics**：`Board.cpp/DDImage.cpp/MemoryImage.cpp` 无条件 `#include <immintrin.h>`，arm64 编译报
    "only meant for x86"——加 `__SSE__/__x86_64__` 防护宏。
11. **ImGui + SDL 逻辑呈现**：Android 下要把 ImGui `DisplaySize` 改成游戏逻辑尺寸，否则 UI 放大/裁切；
    触摸会同时产生 finger+mouse 事件，只喂 mouse 给 ImGui，否则单击变双击。
12. **`WantCaptureMouse` 有 1 帧延迟**：触摸没有 hover，必须自己做 ImGui 区域命中测试，否则点穿/点不动。

## 4. 复现命令

```bat
:: 构建（x86_64，MuMu 用）
D:\data\code\pvz\wt-android\scripts\build_android.bat x86_64 m1

:: 真机 arm64
D:\data\code\pvz\wt-android\scripts\build_android.bat arm64-v8a m1

:: 安装
C:\app\adb.exe -s 127.0.0.1:16384 install -r android\app\build\outputs\apk\release\app-release.apk

:: 数据（M1 手工 push 到外部数据目录）
set D=/sdcard/Android/data/io.github.vmware001.pvzgodyt/files
C:\app\adb.exe -s 127.0.0.1:16384 push "Plants Vs. Zombies\main.pak" %D%/
C:\app\adb.exe -s 127.0.0.1:16384 push "Plants Vs. Zombies\dependency.pak" %D%/
:: properties/extension/dependency 取自 Windows ReleaseGOTY bin 目录
C:\app\adb.exe -s 127.0.0.1:16384 push "D:\data\code\pvz\stabledecompile\build\ReleaseGOTY_Win32\bin\properties" %D%/
C:\app\adb.exe -s 127.0.0.1:16384 push "D:\data\code\pvz\stabledecompile\build\ReleaseGOTY_Win32\bin\extension" %D%/
C:\app\adb.exe -s 127.0.0.1:16384 push "D:\data\code\pvz\stabledecompile\build\ReleaseGOTY_Win32\bin\dependency" %D%/

:: 启动 + 日志
C:\app\adb.exe -s 127.0.0.1:16384 shell am force-stop io.github.vmware001.pvzgodyt
C:\app\adb.exe -s 127.0.0.1:16384 shell am start -n io.github.vmware001.pvzgodyt/.PvzActivity
C:\app\adb.exe -s 127.0.0.1:16384 logcat -d | findstr /i "PvzAndroid SDL"

:: 截帧（M1 调试用；文件在 /data/data/<pkg>/files/，需要 adb root 才能拉）
C:\app\adb.exe -s 127.0.0.1:16384 shell "touch %D%/screenshot.request"
C:\app\adb.exe -s 127.0.0.1:16384 root
C:\app\adb.exe -s 127.0.0.1:16384 pull /data/data/io.github.vmware001.pvzgodyt/files/screenshot_0.bmp .
```

## 5. 提交

- `bf3d080` Android: add M0 toolchain scaffolding …（M0 全部内容）
- `ad7e36f` Android M1 scaffolding: generate the portable source list from SexyAppBase.vcxproj …
- `551027b` Android M1: fix source-list generation paths (vcxproj-relative), add wtypes.h …
- `9ef6180` Android M1: compile and link all 205 units into libmain.so and boot to the PvZ title screen
  （平台层、编译期/LP64/MSVC 修复、链接桩、pak/渲染器/音频/修改器运行期修复）
- `29fd1d1` Merge master (ToolkitOverlay) and finish Android M1: playable on MuMu
  （合并 `e889dcb`、207 单元素清单、pak/渲染器/音频/Zombatar/修改器/arm64 运行期修复、本文件更新）
