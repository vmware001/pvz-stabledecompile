# Android 移植 M3.5：音频（音效 + 背景音乐）

本里程碑把 Android 版的静音桩（M1 起 `mNoSoundNeeded = true`）替换成真正的音频后端：
**SFX 走 SDL3_mixer**，**背景音乐（MO3）走 libopenmpt**，OGG 音乐走 SDL3_mixer 解码。
Windows 侧的 BASS / DirectSound 代码路径一字未改（Android 平台层用 `#ifdef __ANDROID__` 隔离）。

- 分支：`android-port`（基于 `e319bef`）
- 工具链：NDK `29.0.14206865`、vcpkg `D:\data\code\pvz\android-port\third_party\vcpkg`
- 依赖（vcpkg 二进制缓存命中，无需 bootstrap）：
  `sdl3-mixer 3.2.2`、`libopenmpt 0.8.7`（传递依赖 `libogg 1.3.6`、`libvorbis 1.3.7`、`mpg123 1.33.4`、`zlib`）

---

## 1. 方案概览

```
Lawn/System/Music.cpp ──(原有 BASS 调用, 未改)──> Sexy::gBass (BASS_INSTANCE)
      │                                            │
      │                                     platform/android/AndroidBass.cpp
      │                                     ├─ MO3/MOD  → libopenmpt（每轨一个 module 实例）
      │                                     └─ OGG/MP3  → SDL3_mixer MIX_Audio + MIX_Track
      │
      └─(mMusicInterface, BassMusicInterface, 原有代码)──┐
                                                          ▼
                              BassMusicInterface.cpp（真实实现；Android 只去掉 WinMM 混音器调用）
                                                          │
ResourceManager/SoundManager ──> platform/android/AndroidAudio.cpp
                                   ├─ 单例 MIX_Mixer（44100Hz/F32/2ch，AAudio 输出）
                                   ├─ SoundManager：pak 内存加载 wav/ogg/mp3/au，MIX_Track 播放
                                   └─ 生命周期 Suspend/Resume（后台暂停全部 track）
```

关键取舍：**不改 `Music.cpp` / `BassMusicInterface.cpp` 的音乐逻辑**（BASS 调用保持原样，Windows 零影响），
而是在 Android 平台层实现一个 BASS 兼容子集（`AndroidBass.cpp`）。这样：

- `MusicFile/MusicTune` 映射表、prep 逻辑、stem（main/drums/hihats）拆分与 burst/淡入淡出全部沿用原版；
- `BassMusicInterface` 的 fade/volume/`GetMusicOrder` 等逻辑也复用原实现；
- Windows 构建仍然链接真正的 `bass.dll` 路径，行为不变。

`Music.cpp` 只增加了 `#ifdef __ANDROID__` 的 logcat 诊断日志（`PVZ_MUSIC_LOG`），不影响 Windows 分支。

---

## 2. 平台层实现

### 2.1 `SexyAppFramework/platform/android/AndroidAudio.h`

与平台无关的小接口：

| API | 作用 |
|---|---|
| `AndroidAudio::Mixer()` | 懒初始化单例 `MIX_Mixer`（`SDL_InitSubSystem(SDL_INIT_AUDIO)` + `MIX_Init` + `MIX_CreateMixerDevice(默认播放设备)`），失败返回 nullptr（游戏静音但不崩） |
| `AndroidAudio::SampleRate()` | 混音器实际采样率（libopenmpt 用同一采样率渲染） |
| `AndroidAudio::SetMusicGain/GetMusicGain` | 音乐总线增益（对应 BASS `BASS_CONFIG_GVOL_MUSIC/STREAM`） |
| `AndroidAudio::Suspend/Resume` | 后台暂停/恢复（`MIX_PauseAllTracks` / `MIX_ResumeAllTracks`） |
| `AndroidAudio::LogInfo` | logcat（tag `PvzAndroid`）音频日志 |
| `Sexy::AndroidCreateSoundManager()` | 替代 DSoundManager 的工厂（`SexyAppBase.cpp` 原有 Android 分支） |

### 2.2 音效 `AndroidAudio.cpp`

- **从 pak 内存加载**：`ResourceManager::DoLoadSound()` 传入 `aRes->mPath`（如 `sounds/plant`），
  依次探测 `.wav/.ogg/.mp3/.au`（与 Windows `DSoundManager::LoadSound` 的探测顺序一致，`.au` 是原版 `diamond.au` 等）。
  用 `p_fopen/p_fread` 直接读 pak 记录（`PakInterface` 负责 XOR 解码和路径归一化），
  `SDL_IOFromConstMem` + `MIX_LoadAudio_IO(predecode=true)` 一次性解码进内存。
  **不做 Windows 那套 `userdata/cached/*.wav` 落盘**。
- 打不开音频设备时 `LoadSound` 返回 true（保持资源加载成功、游戏静音），不会像 Windows 那样把缺文件当致命错误；
  文件存在但解码失败时也只记录日志并保持静音（避免 `ResourceManager::Fail` 弹窗退出）。
- **SoundInstance**：每个实例一个 `MIX_Track`；`Play(looping, autoRelease)` → `MIX_PlayTrack`
  （loop 用 `MIX_PROP_PLAY_LOOPS_NUMBER`）；`SetVolume/SetBaseVolume` 与 `SoundManager` 主音量相乘后
  `MIX_SetTrackGain`；`AdjustPitch` → `MIX_SetTrackFrequencyRatio`；`IsReleased/IsPlaying` 与 DirectSound 版语义一致
  （autoRelease + 播放结束自动释放，`FindFreeChannel` 每秒回收一次）。
  `SetBasePan/SetPan` 接口保留但目前是 no-op（SDL3_mixer 需要 `MIX_SetTrackStereo` 增益矩阵，原版游戏几乎不用 pan）。
- 未找到任何格式时返回 false（与 Windows 行为一致：资源缺失仍然算致命错误）。

### 2.3 音乐 `AndroidBass.cpp`（BASS 兼容子集）

实现 `Sexy::BASS_INSTANCE`（`BassLoader.h` 里的函数指针表）并绑定到平台实现，
`LoadBassDLL()/FreeBassDLL()` 在 Android 上不再加载 DLL，而是创建该 shim。

句柄表：`DWORD handle -> BassChannel{ module | MIX_Audio, MIX_Track, volume, state, flags }`。
所有会触碰 libopenmpt 状态的操作（取/设播放位置、设通道音量、起停）都先 `MIX_LockMixer()`，
避免和混音线程里的渲染回调并发访问同一个 `openmpt_module`。

| Music.cpp / BassMusicInterface.cpp 调用 | Android 实现 | 底层 |
|---|---|---|
| `BASS_Init` | 打开 AAudio（经 SDL3_mixer） | `AndroidAudio::Mixer()` |
| `BASS_MusicLoad(BASS_FILE_MEM, data, …, flags)` | 拷贝数据并创建 `OpenMptMusic`（单实例 libopenmpt + `SDL_AudioStream` get 回调）+ `MIX_Track` | `openmpt_module_ext_create_from_memory` |
| `BASS_StreamCreateFile(mem, data…)` | `MIX_LoadAudio_IO(predecode)` + `MIX_Track`（用于 `ZombiesOnYourLawn.ogg`） | SDL3_mixer |
| `BASS_ChannelSetAttribute(BASS_ATTRIB_VOL)` | `MIX_SetTrackGain` | MIX |
| `BASS_ChannelSetAttribute(BASS_ATTRIB_MUSIC_VOL_CHAN + n)` | `set_channel_volume(module, n, v)`（stem 静音/独奏就靠它） | libopenmpt ext interactive |
| `BASS_ChannelSetAttribute(BASS_ATTRIB_MUSIC_BPM/SPEED)` | 记录并原样回报（3 个 stem 是同一文件同时启动，无需 BASS 的微调同步） | — |
| `BASS_ChannelSetAttribute(BASS_ATTRIB_MUSIC_PSCALER)` | 接受但忽略（BASS 的立体声声像缩放） | — |
| `BASS_ChannelSetPosition(pos, BASS_POS_MUSIC_ORDER)` | `SDL_ClearAudioStream` + `openmpt_module_set_position_order_row(order=低16位, row=高16位)` | libopenmpt |
| `BASS_ChannelGetPosition(BASS_POS_MUSIC_ORDER)` | 返回 `(row << 16) | order`（与 BASS 的 `MAKELONG(order,row)` 一致） | libopenmpt |
| `BASS_ChannelPlay(restart)` / `Stop` / `Pause` / `Resume` | `MIX_PlayTrack` / `MIX_StopTrack` / `MIX_PauseTrack` / `MIX_ResumeTrack`，restart 时清空流并回卷 | MIX |
| `BASS_SetConfig(BASS_CONFIG_GVOL_MUSIC/STREAM)` | 更新音乐总线增益并重算所有音乐 track 的 gain | MIX |
| `BASS_MusicPlay/PlayEx/StreamPlay/MusicSetAmplify/ChannelResume`（`BassLoader.cpp` 里的成员函数） | 在 `AndroidBass.cpp` 中按 Windows 版**同样逻辑**转调上面的 shim | — |
| `BASS_Sample*/FX/Sync/PluginLoad/GetLevel/GetData` | 空实现（Android 不编译 DSoundManager / FMod） | — |

`OpenMptMusic`（适配自 pvz-portable 的 `src/SexyAppFramework/sound/OpenMptMusic.cpp`，LGPL-3.0-or-later，
Copyright (C) 2026 Zhou Qiankang）：
`SDL_CreateAudioStream(F32/2ch/@混音器采样率)` + `SDL_SetAudioStreamGetCallback`，
回调里用 `openmpt_module_read_interleaved_float_stereo` 填充，再把 stream 挂到 `MIX_SetTrackAudioStream`。
`openmpt_module_set_repeat_count(-1)` 循环播放（与 `BASS_MUSIC_LOOP` 一致），
`seek.sync_samples=0` 与 BASS 的位置跳转语义对齐。

### 2.4 `BassMusicInterface.cpp`

`SoundBuild.cpp`（Windows unity）里的真实实现被加入 Android 源码列表；**构造函数里的 WinMM 混音器
音量保存/恢复代码被 `#ifdef __ANDROID__` 包起来**（Android 没有 `mixerOpen` 等 API），
`BASS_Init` 改由 shim 打开 SDL3_mixer 设备，其余代码（fade、`GetMusicOrder`、`SetSongVolume`…）完全复用。

### 2.5 游戏 / 框架侧改动（仅 Android 生效）

| 文件 | 改动 |
|---|---|
| `SexyAppFramework/platform/android/AndroidEntry.cpp` | `mNoSoundNeeded = false`（之前 M1 静音时是 true，音乐根本不会加载） |
| `SexyAppFramework/SexyAppBase.cpp` | 无改动（原有 `#ifdef __ANDROID__` 分支调用 `AndroidCreateSoundManager()`） |
| `LawnApp.cpp` | `SDL_Init` 后注册 `SDL_AddEventWatch`：`WILL/DID_ENTER_BACKGROUND → AndroidAudio::Suspend()`，`WILL/DID_ENTER_FOREGROUND → Resume()`。事件循环里也保留同样的 case 作兜底。之所以必须用 event watch：SDL Android 在 `onPause` 里默认 block-on-pause（`SDL_HINT_ANDROID_BLOCK_ON_PAUSE`），事件循环要等恢复后才会处理这两个事件，那时已被冻结，无法在后台真正停音频。 |
| `Lawn/System/Music.cpp` | 仅新增 `#ifdef __ANDROID__` 的 `PVZ_MUSIC_LOG` 诊断日志（LoadSong/PlayMusic/GameMusicPause/StopAllMusic），Windows 分支为空宏 |
| `Lawn/System/Music.h`、`MusicFile/MusicTune` 映射表 | **未改动** |

音量分离：
- 设置 → 音量（`NewOptionsDialog`/游戏内暂停菜单）→ `SetMusicVolume()` → `BassMusicInterface::SetVolume()`
  → `BASS_CONFIG_GVOL_*` → `AndroidAudio::SetMusicGain()` → 所有音乐 track 的 gain；
- `SetSfxVolume()` → `AndroidSoundManager::SetVolume()` → 每个 SFX 实例 gain 里乘主音量。
实测项见 §5。

---

## 3. 构建与依赖

### 3.1 `vcpkg.json`

```json
{
  "dependencies": ["sdl3", "sdl3-ttf", "sdl3-mixer", "libopenmpt"]
}
```

`x64-android` / `arm64-android` 两个 triplet 都是 vcpkg 内置静态 triplet（overlay 只在 `CMake/triplets`
里设 `VCPKG_CMAKE_SYSTEM_VERSION 24` 和 `SDL_SYSTEM_ICONV=OFF`）。
首次 Gradle configure 时 `vcpkg install` 从本机二进制缓存
（`D:\data\code\pvz\android-port\localappdata\vcpkg\archives`）恢复，**不需要重新 bootstrap**；
产物安装在 `android/app/.cxx/Release/<hash>/<abi>/vcpkg_installed/`。

### 3.2 `CMakeLists.txt`

- `find_package(SDL3_mixer CONFIG REQUIRED)`、`find_package(libopenmpt CONFIG REQUIRED)`；
- 链接顺序：`SDL3_mixer` → `libopenmpt` → `SDL3` → `ZLIB::ZLIB`（静态库依赖方在前）；
- `find_package(ZLIB REQUIRED MODULE)`：`SDL3_mixerConfig.cmake` 会把
  `CMAKE_FIND_PACKAGE_PREFER_CONFIG` 设为 ON，若用默认模式会找到 zlib 自己的 `ZLIBConfig.cmake`
  （只导出 `ZLIB::ZLIBSTATIC`），导致 `ZLIB::ZLIB` 目标不存在；显式 MODULE 模式沿用 CMake 的 FindZLIB。

### 3.3 源码列表与符号冲突

`tools/android/gen_android_sources.py`：

- 新增 Android 平台源：`platform/android/AndroidAudio.cpp`、`platform/android/AndroidBass.cpp`，
  以及复用的 `SexyAppFramework/BassMusicInterface.cpp`；
- `PortableAudio.cpp` 现在只剩 PortAudio 空实现（麦克风小游戏）；
- **排除 `SexyAppFramework/ogg/*`（vendored Tremor Vorbis）**：它只被 Windows 的 `DSoundManager.cpp` 使用；
  Android 上 OGG 由 SDL3_mixer 解码，而 libopenmpt 会链真实 `libvorbis/libogg`，
  两份同名全局符号会 `ld.lld: error: duplicate symbol: vorbis_synthesis / ogg_page_* …`。
- `CMake/android_sources.cmake` 由脚本重新生成（195 个源文件，原先 210）。

### 3.4 不需要额外 `.so`

`libopenmpt`、`SDL3_mixer`、`libvorbis/libogg/mpg123` 全部静态链接进 `libmain.so`，
APK 里仍然只有 `libmain.so` + `libSDL3.so`（与 M1/M2 相同），没有新增动态库。

---

## 4. 体积变化

| 产物 | M3（静音） | M3.5（音频） | 变化 |
|---|---|---|---|
| `pvz-goty-android-arm64-v8a.apk` | 99,189,163 B | **102,220,539 B** | **+3,031,376 B（+3.03 MB / +3.1%）** |
| `pvz-goty-android-x86_64.apk` | 99,919,144 B | **103,171,848 B** | **+3,252,704 B（+3.25 MB / +3.3%）** |
| `lib/arm64-v8a/libmain.so`（APK 内未压缩） | 8,383,048 B | **11,414,424 B** | **+3,031,376 B（+36%）** |
| `lib/x86_64/libmain.so`（APK 内未压缩） | —（该 ABI 旧包已被覆盖，未留档） | **12,365,736 B** | 与 arm64 同量级 |

增量来自静态链接的 `libopenmpt.a` + `SDL3_mixer.a`（及其 vorbis/ogg/mpg123 依赖），
同时移除了不再参与 Android 构建的 vendored Tremor ogg 目标文件（约 0.2MB）。
APK 的其余部分是游戏数据（main.pak/dependency.pak 等 85.8MB，无变化）。
APK 里仍然只有 `libmain.so` + `libSDL3.so` 两个 native 库，**没有新增 .so**。

---

## 5. 实测（MuMu 模拟器，x86_64）

环境：MuMu `adb -s 127.0.0.1:16384`，包名 `io.github.vmware001.pvzgodyt`，activity `.PvzActivity`，
冷启动（`am force-stop` 后 `am start`），`logcat -s PvzAndroid` + `dumpsys media.audio_flinger` + `dumpsys audio`。

### 5.1 设备/混音器初始化

```
I PvzAndroid: audio: mixer open, 44100 Hz, 2 channel(s), 7 decoder(s)
I PvzAndroid: audio: decoder[0] = WAV
I PvzAndroid: audio: decoder[1] = STBVORBIS
I PvzAndroid: audio: decoder[2] = VOC
I PvzAndroid: audio: decoder[3] = AIFF
I PvzAndroid: audio: decoder[4] = AU
I PvzAndroid: audio: decoder[5] = SINEWAVE
I PvzAndroid: audio: decoder[6] = RAW
I PvzAndroid: audio: SoundManager ready
I PvzAndroid: music: BASS_Init -> ok
I AAudio  : AAudioStreamBuilder_openStream() returns 0 = AAUDIO_OK for s#1
D AudioFlinger: createTrack_l(): ... format=0x5 sampleRate=44100 ...
```

`dumpsys media.audio_flinger`（播放标题音乐时，属于本进程的 track）：

```
1 Tracks of which 1 are active
   ... 49823/10066  session 25  S=A  Flags 0x000  fmt 0x5 44100 2ch ... G db 0 L dB 0 R dB 0 ...
```

即：AAudio 输出流已打开、本进程有 **active audio track**、音量 0dB（未静音）。

### 5.2 冷启动 → 标题 → 主菜单 → 冒险 1-1（音乐全程切换）

```
# 标题幕（MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME=7, order 0x98）
I PvzAndroid: music: module loaded, 20777699 bytes -> handle=0x10000 (libopenmpt)
I PvzAndroid: music: song 'sounds\mainmusic.mo3' loaded (file=1)
I PvzAndroid: music: play tune=7 offset=0x98 ...
I PvzAndroid: music: render active, peak=0.255      # 非零 PCM，证明解码不是静音
I PvzAndroid: music: render active, peak=0.341
...
# 点标题/菜单按钮（音效）
I PvzAndroid: audio: sfx play #6
I PvzAndroid: audio: sfx play #7
# START ADVENTURE → 选卡/过场 → 1-1 关卡（DAY_GRASSWALK=1, order 0，3 个 stem）
I PvzAndroid: music: StopAllMusic tune=6
I PvzAndroid: music: play tune=1 offset=0x0 drumsOffset=0xffffffff (files main=1 drums=2 hihats=3)
# 选卡/种植（种子拾取、种植音效）
I PvzAndroid: audio: sfx play #16
I PvzAndroid: audio: sfx play #17
```

`mainmusic.mo3` 实际加载的是 `dependency\sounds\mainmusic.mo3`（20,777,699 B，GOTY 高音质版，
`TodLoadMusic` 的 `dependency\` 搜索路径命中），与 Windows 完全一致；
`music: render active, peak=0.2~0.6` 来自渲染回调，证明 libopenmpt 输出的 PCM 非静音。

### 5.3 暂停 / 恢复（游戏内暂停菜单）

```
I PvzAndroid: audio: sfx play #18
I PvzAndroid: music: GameMusicPause(true) tune=1
...
I PvzAndroid: audio: sfx play #19
I PvzAndroid: music: GameMusicPause(false) tune=1
I PvzAndroid: music: play tune=1 offset=0x3001d drumsOffset=0x0 (files main=1 drums=2 hihats=3)
```

`offset=0x3001d` 是暂停时记录的 packed order（order=0x1d，row=0x3），恢复后从该位置继续
（`BASS_POS_MUSIC_ORDER` 的 `row<<16|order` 语义正确）。

### 5.4 切后台 / 回前台（Android 生命周期）

在关卡内把游戏所在虚拟显示灭屏（`input -d <display> keyevent KEYCODE_SLEEP`），
Activity `onPause` → SDL `WILL_ENTER_BACKGROUND`：

```
I PvzAndroid: music: render active, peak=0.603     # 灭屏前最后一帧
I PvzAndroid: audio: suspended (app in background) # 事件 watch 里立刻停掉所有 track
#  ~10s 无任何 render 日志（渲染回调已停 = 音频确实停了）
I PvzAndroid: audio: resumed (app in foreground)   # 亮屏/回前台
```

> 说明：MuMu 的虚拟游戏显示不响应 HOME 键，用灭屏模拟后台；真机 HOME/应用切换行为待真机复测。
> SDL Android 默认 block-on-pause，所以暂停/恢复钩子放在 `SDL_AddEventWatch`（见 §2.5），
> 实测事件在灭屏瞬间就送达并生效。

### 5.5 退出关卡回到主菜单

```
I PvzAndroid: music: GameMusicPause(true) tune=1
I PvzAndroid: music: StopAllMusic tune=1          # 关卡音乐（3 stem）全部停止
I PvzAndroid: music: StopAllMusic tune=-1
I PvzAndroid: music: play tune=7 offset=0x98 ...  # 回到主菜单主题曲
I PvzAndroid: audio: sfx play #20                 # 按钮音效
```

### 5.6 音量分离（设置 → 音量）

游戏内暂停菜单拖动“Music”滑条：

```
I PvzAndroid: music: global volume -> 0.22        # 0.85 -> 0.22，只影响音乐总线
```

“Sound FX”滑条走同一个 UI 回调 → `SetSfxVolume()` → `AndroidSoundManager::SetVolume()`
（启动时 `audio: sfx master volume -> 0.55` 即该路径的日志；滑条拖动本身未单独抓日志，
但两个滑条共用同一 Slider/回调机制，Music 侧已实测）。两者互不影响：
音乐增益在 `AndroidAudio::SetMusicGain` 里只作用于音乐轨，音效增益在
`AndroidSoundInstance::RehupVolume` 里乘到每个 SFX 实例。

### 5.7 音效加载

启动时 171 个 wav/ogg/au 音效全部从 pak 解码成功，例如：

```
I PvzAndroid: audio: sfx 'sounds/plant.ogg' loaded (12675 bytes)
I PvzAndroid: audio: sfx 'sounds/buttonclick.ogg' loaded (16360 bytes)
I PvzAndroid: audio: sfx 'sounds/diamond.au' loaded (4225 bytes)
I PvzAndroid: audio: sfx 'dependency/sounds/reverse_wakeup.ogg' loaded (8431 bytes)
```

（首个 fatal：`sounds/diamond` 是 `.au`，M3.5 初版只探测 wav/ogg/mp3 导致 `ResourceManager` 报
`Failed to load sound`；补上 `.au` 后与 Windows 的探测顺序一致。）

### 5.8 回归：IZE 增强模式 + 悬浮窗 + 存档

- `am start ... --es pvzargs "--iz-enhanced"` 进入 IZE Enhanced（Mode 91）：
  `music: play tune=9 offset=0xb1`（`MUSIC_TUNE_PUZZLE_CEREBRAWL`，与 Music.cpp 的映射表一致），
  关卡内音乐正常渲染（`render active, peak=0.5`）；
- 打开右上角 TOOLKIT 悬浮窗（ImGui）面板正常显示（Mode 91 / 25 植物 / 15 卡槽），
  面板打开期间音乐继续播放、无 crash；
- 后台/暂停流程触发的自动存档有效：灭屏回后台后再次冷启动，进入关卡时弹出 `CONTINUE GAME?`，
  Continue 后音乐按暂停偏移恢复（§5.3 的 `offset=0x9001c` 即来自“继续游戏”恢复）。

### 5.9 内存

关卡内 + 播放 3 个 stem（同一 MO3 3 个 libopenmpt 实例）+ 171 个预解码 SFX：

```
dumpsys meminfo io.github.vmware001.pvzgodyt
  Native Heap: 412,272 KB (PSS)
  TOTAL PSS:   449,066 KB   (RSS 549,776 KB)
```

主要开销：`dependency\sounds\mainmusic.mo3` 20.7MB × 3 个 module 实例 + libopenmpt 解码后的
sample 内存 + SFX 预解码 PCM。MuMu（PC）无压力；真机内存占用待实测，
见 §7 的后续优化项（当前优先保证功能和音质）。

---

## 6. 产物

| APK | 大小 | SHA256 |
|---|---|---|
| `android-port\out\pvz-goty-android-x86_64.apk` | 103,171,848 B | `C0A74CCAB872567C55629204D4994A5E35E0367EC846DA10B519769CED6A68AD` |
| `android-port\out\pvz-goty-android-arm64-v8a.apk` | 102,220,539 B | `CB9DC714E33614947EA4FDE0D8AAB23D39F860F105865ED98C45AB5706819928` |

构建：`scripts\build_android.bat x86_64 m1` / `scripts\build_android.bat arm64-v8a m1`
（两者均带资源自动部署 + 音频；arm64 已构建成功但未上真机）。

---

## 7. 未验证项 / 已知问题 / 后续

1. **真机 arm64 未实测**：arm64-v8a APK 只验证了构建成功；MuMu 的 arm64 是翻译层，不能替代真机，
   需要真机验证 AAudio 输出、音量、后台切换、发热/内存。
2. **没有宿主侧录音证据**：本机 Windows 默认输出设备在测试时处于静音，宿主 WASAPI loopback 录制工具
   （自写 C# `IAudioClient` loopback）在当前环境 `IAudioClient::Initialize` 卡住，未能录到声音。
   因此“能听到音乐”这一点只能由以下 Android 侧证据间接证明：
   - `dumpsys media.audio_flinger` 里本进程 active track、0dB；
   - libopenmpt 渲染回调输出非零 PCM（`render active, peak=0.2~0.6`）；
   - 音乐加载/切歌/暂停/恢复/后台暂停日志齐全。
   **建议：真机或未静音的宿主上实际听一遍。**
3. **音频焦点（AudioFocus）未实现**：切到后台会停，但来电/其他 App 抢占音频焦点时不会自动让出/恢复；
   真机需要补 `AudioManager.requestAudioFocus` 或 SDL 的焦点处理。
4. **BPM/SPEED 微调同步是“仅记录”**：`Music::MusicResyncChannel` 通过 `BASS_ATTRIB_MUSIC_BPM`
   微调 3 个 stem 的相位；Android 上 3 个实例读同一文件、同时启动，天然同步，所以只记录数值不做实际变速。
   NIGHT_MOONGRAINS 的 drum 跳到 76/77 order 后与 main 的长期漂移未做长时间（>10 分钟）验证。
5. **credits 歌曲 `ZombiesOnYourLawn.ogg` 未实测**（需要通关冒险才加载）；代码路径是
   `BASS_StreamCreateFile` → `MIX_LoadAudio_IO`，加载日志/播放接口与 MO3 分离，风险低但未跑。
6. **“换关”未完整打通到下一关**：进入关卡（tune=1）、关卡内暂停/恢复、退出关卡回主菜单（tune=7）都实测过；
   但完整打通 1-1 后自动进入 1-2 的换关流程没跑（两者都会走 `Board::StartLevel → Music::StartGameMusic`，
   同一代码路径，风险低）。
7. **SFX pan 未实现**（`SetBasePan/SetPan` 保留 no-op）；原版只有极少数资源带 pan。
8. **内存偏大**（§5.9）：后续可考虑：
   - SFX 改为 `predecode=false` 按需解码；
   - 3 个 stem 的 module 实例共享（需要重新设计 Music 的 stem 方案，风险较高，暂不做）。
9. **MuMu 虚拟显示**上 HOME 键不产生真实 Activity 后台事件，本次用灭屏验证生命周期；
   真机 HOME/最近任务切换待复测（与 M2 的结论一致）。

---

## 8. 文件清单

新增：

- `SexyAppFramework/platform/android/AndroidAudio.h`
- `SexyAppFramework/platform/android/AndroidAudio.cpp`
- `SexyAppFramework/platform/android/AndroidBass.cpp`

修改：

- `SexyAppFramework/platform/android/PortableAudio.h`（改为包含 AndroidAudio.h）
- `SexyAppFramework/platform/android/PortableAudio.cpp`（只保留 PortAudio 空实现）
- `SexyAppFramework/BassMusicInterface.cpp`（`#ifdef __ANDROID__` 去掉 WinMM 混音器调用）
- `LawnApp.cpp`（Android 生命周期 event watch）
- `Lawn/System/Music.cpp`（Android-only logcat 诊断日志）
- `SexyAppFramework/platform/android/AndroidEntry.cpp`（`mNoSoundNeeded = false`）
- `CMakeLists.txt`、`vcpkg.json`、`CMake/android_sources.cmake`、`tools/android/gen_android_sources.py`

许可证说明：`AndroidBass.cpp` 里的 `OpenMptMusic` 适配自 PvZ-Portable
（`src/SexyAppFramework/sound/OpenMptMusic.cpp`，LGPL-3.0-or-later，Copyright (C) 2026 Zhou Qiankang），
文件头已保留出处说明；`include/bass/bass.h` 的 BASS API 子集为 Un4seen 头文件的兼容声明。
