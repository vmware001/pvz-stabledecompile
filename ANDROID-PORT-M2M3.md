# PvZ GOTY 改版 —— Android 移植 M2 / M3 进度报告

分支：`android-port`（worktree `D:\data\code\pvz\wt-android`）
基线：`66382dc`（M1 完成：MuMu 上标题→主菜单→冒险 1-1→种植物，悬浮窗修改器可用）
本轮目标：**真机能直接装、资源自动就位、存档可用、六个 IZE 模式可验证、悬浮窗触摸收尾**。

验收环境：**MuMu Player 12 / Android 15 (SDK 35) / x86_64**，`adb -s 127.0.0.1:16384`，
显示 2560x1440（游戏 800x600 逻辑画布居中 letterbox：`x_dev = 320 + 2.4*x_log`，`y_dev = 2.4*y_log`）。
产物：`arm64-v8a`（真机）+ `x86_64`（MuMu）两个可直装 APK（见 §6）。

## 0. 结果总览

| 交付项 | 结果 |
|---|---|
| 资源自动就位（APK assets → 首次启动部署） | **通过 ✅**（清空 files 目录冷启动实测：11 文件 / 85.8 MB，0.4s 完成，自动进标题） |
| 存档 / 读档 | **通过 ✅**（冒险：存档→杀进程→CONTINUE GAME→恢复阵容；IZE：每轮自动存档→杀进程→`--iz-resume` 恢复） |
| Android 调试入口（真 Release 可用） | **通过 ✅**（`files/pvz_args.txt` 或 `am start --es pvzargs`；六个 IZE 模式逐个验证并截图） |
| 六个 IZE 模式验证 | **通过 ✅**（截图 12 张 + 主体/卡槽计数，见 §4） |
| 悬浮窗触摸/尺寸 | **通过 ✅**（按用户要求缩小：按钮面积 ≈ 原来的 1/9，面板 620x470 → 420x360 逻辑像素，字号 70px→13px） |
| Android 返回键 | **通过 ✅**（关卡内返回键 = PC 的 ESC：打开 MENU 菜单，不再直接杀进程） |
| 两个 APK | **通过 ✅**（x86_64 99,919,144 B / arm64-v8a 99,189,163 B，见 §6） |

## 1. 资源自动就位（方案 A：APK assets 首次启动自动部署）

### 1.1 选型

采用**方案 A**：把游戏数据打进 APK，首次启动自动复制到外部私有目录。

- 体验最好：真机用户装完 APK 直接点图标即可，无需 adb / SAF / 手动选目录；
- pvz-portable 的 SAF 导入页（方案 B）需要用户找到 90MB 的 `main.pak` 等文件，实际不可行；
- 代价是 APK +90MB（sideload 场景可接受；x86_64 最终 95.3 MiB）。

### 1.2 数据来源（与 Windows 发布一致）

- 源目录：`D:\data\code\pvz\stabledecompile\build\ReleaseGOTY_Win32\bin`（Windows ReleaseGOTY 产物），
  不使用 `Plants Vs. Zombies\` 源目录，避免与 Standalone 源不同步。
- 已核对 hash：`bin\main.pak` 与 `Plants Vs. Zombies\main.pak` **完全相同**
  （SHA256 `acbb6c9813c853907511db82d927a980cc2a48e2af4c92e0c5e1a8a240dda40c`），
  即包含我们修改过的字符串表；`dependency.pak` SHA256 `7683cac6…f7c32dce`。
- 部署清单共 **11 个文件 / 89,939,039 B（85.8 MB）**：
  `main.pak`、`dependency.pak`、`properties\*`（6 个）、`extension\*`（2 个）、`dependency\*`（1 个）。
  `videos\` 不打包（Android 视频播放 M1 起就是跳过）。
- 注：`properties/`、`extension/`、`dependency/` 是**散装**资源，不在 pak 里，必须一起部署，目录结构保持不变。

### 1.3 实现

| 文件 | 作用 |
|---|---|
| `scripts/stage_android_assets.ps1`（新） | 从 Windows `bin` 复制数据到 `android/app/src/main/assets/pvz/data/`，生成 `assets/pvz/deploy_manifest.txt`（`PVZASSETS 1` 头 + 版本 + 总字节 + 每个文件的 `file\|路径\|大小\|sha256`）。版本 = 清单内容 SHA256 前 16 位（本次 `c5aa95925c6aa0ce`），资源不变时版本稳定、不重复部署。 |
| `scripts/build_android.bat` | 构建前自动调用上面的 staging；构建成功后把 APK 复制到 `D:\data\code\pvz\android-port\out\pvz-goty-android-<abi>.apk` 并打印大小。 |
| `android/app/build.gradle` | `androidResources.noCompress += ['pak']`（.pak 在 APK 内不压缩，首启复制约 0.4s；pak 内部已是压缩数据）；`checkPvzAssets` 任务：assets 缺失时直接构建失败，避免发出“没资源”的 APK。`versionCode=1100 / versionName=1.1.0-android`。 |
| `android/.../AssetDeployer.java`（新） | 清单解析、完整性校验、可续拷贝、阶段进度、失败落盘。 |
| `android/.../DeployActivity.java`（新） | **启动 Activity**（launcher）：数据就绪→立即进游戏；缺失→显示进度条/百分比/当前文件并拷贝；失败→弹窗提示+Retry/Exit；返回键可中止（已拷字节保留）。 |
| `android/.../PvzActivity.java` | 直接 `am start .PvzActivity` 时若资源未就绪，自动转到 `DeployActivity`（不会让 `libmain.so` 因缺 pak 直接 FATAL）。 |
| `AndroidManifest.xml` | `DeployActivity` 为 MAIN/LAUNCHER；`PvzActivity` 保留 exported（adb 测试用）。 |

可靠性设计（对应验收要求）：

- **进度**：按字节百分比 + 文件名 + MB 数；部署 85.8MB 在 MuMu 上 403ms。
- **超时**：拷贝循环 60s 无字节进展即中止；`DeployActivity` 另有 75s 看门狗（并置取消标志）。
- **崩溃可续**：每个文件先写 `<name>.part`，写完并校验大小后 rename；重启后从 `.part` 已有长度续传（`skip` + `RandomAccessFile.seek`）。
- **失败提示**：AlertDialog（Retry/Exit），错误同时写入 `files/.pvz_deploy_error.txt` 便于 adb 拉取。
- **幂等/自愈**：每次启动校验清单中 11 个文件的存在+大小（很便宜）；全部匹配且 marker 版本一致 → 跳过部署。
  旧 M1 手工 push 的相同文件也会被识别为“已就位”（实测升级安装后直接进游戏）。
- `.gitignore` 忽略 `android/app/src/main/assets/pvz/`（90MB 生成物不进 git）。

### 1.4 冷启动实测（最终 APK，清空 `files` 目录）

操作：`am force-stop` → `rm -rf files/*` → `am start -n .PvzActivity`（故意直接起游戏 Activity，验证重定向）→ 截图/日志。

```
I PvzAndroid: game data not deployed yet; handing over to DeployActivity      ← PvzActivity 重定向
I PvzAndroid: game data missing/incomplete: starting first-launch deployment
I PvzAndroid: deploying game data: 11 files, 85.8 MB, version c5aa95925c6aa0ce
I PvzAndroid: game data deployment complete                                    (03:19:20.678 → 03:19:21.081，0.4s)
I PvzAndroid: main.pak present: yes / dependency.pak present: yes             ← 自动进入标题
```

部署后 `files/`：`main.pak` 45,453,241 B、`dependency.pak` 44,050,997 B、`properties/`、`extension/`、`dependency/`、
`.pvz_assets.ok`（内容 `c5aa95925c6aa0ce`）；游戏继续正常生成 `compiled/`、`renderer.txt`、`userdata/`。

截图：`android-port\out\m2_coldstart_title.png`（冷启动自动部署后标题画面）。
（部署进度 UI 停留 <1s，MuMu 上截不到中间态；进度条/失败弹窗逻辑为同一 Activity，代码路径已实测失败弹窗→Retry。）

## 2. 存档 / 读档在 Android 可用

### 2.1 实际存档路径

```
/storage/emulated/0/Android/data/io.github.vmware001.pvzgodyt/files/userdata/
    users.dat          玩家列表
    user1.dat          档案（20B→920B）
    game1_0.dat        冒险模式存档（71,019 B）
    game1_0.dat.bak    最近一次成功读档的备份
    game1_70.dat       IZE 无尽（GameMode 70）每轮自动存档（151,315 B）
    game1_70.dat.bak
```

即 **App 专属外部目录 + `userdata/`**（`Sexy::GetAppDataFolder()` = 该目录，带结尾 `/`）。
本机实测可直接 `adb pull` 取档，无需 root。

### 2.2 本轮修复

1. **AppDataFolder 在 Android 上原本是空字符串**：`SexyAppBase::Init()` 走 `CheckForVista()` +
   `LoadLibrary("shell32.dll")` 的 Windows 路径，Android 上 `LoadLibrary` 恒失败，`SetAppDataFolder()` 从未被调用。
   现在：
   - `SexyAppFramework/Common.cpp` 的 `SetAppDataFolder()` 增加 `__ANDROID__` 分支：接受 POSIX 路径、`\`→`/`、补结尾 `/`；
   - `AndroidEntry.cpp` 在 `chdir` 后显式 `Sexy::SetAppDataFolder(aDataDir)`，并打印 `app data dir: …`。
2. **路径分隔符**：游戏源码大量使用 Windows `\`（`userdata\game1_70.dat` 等），POSIX 上会变成“文件名里带反斜杠”。
   处理（全部 Android 平台层，Windows 不变）：
   - `PortableWin32.cpp` 新增 `AndroidPosixPath()`，在 `CreateFileA/DeleteFileA/MoveFileA/CopyFileA/
     GetFileAttributesA/GetFileAttributesExA/FindFirstFileA/GetFullPathNameA` 及 `_wfopen` 中统一转换 `\`→`/`；
   - `Common.h` 的 `sexyfopen` 在 Android 上改为 `AndroidSexyFopen()`（同样转换），覆盖存档写入/读取；
   - `PakLib/PakInterface.{h,cpp}` 的 `p_fopen`/`FOpen` 回退分支也走 `AndroidSexyFopen`
     （这同时修掉了 M1 遗留的 `extension\properties\resources.xml` 找不到的问题——M1 时期散装 extension 资源其实没加载成功）。
   - `Lawn/LawnCommon.cpp` 的 `GetSavedGameName()` 在 Android 上直接用 `/` 拼 `userdata/gameN_mode.dat`。
3. **SAVE_FILE_DATE**：`SaveGame.cpp` 的 `FILE_COMPILE_TIME_STRING` 是硬编码常量，**同一安装内跨构建也能读**；
   实测 M2 早期构建写的 `game1_0.dat` 在后续构建中仍能读（构建之间只有 SO 变化，存档结构未变）。
4. **自动存档点**（沿用 Windows 版逻辑，Android 追加两处触发）：
   - 退出关卡/回主菜单（`Leave Game? Your game will be saved`）→ `Board::TryToSaveGame()`；
   - IZE 每完成一轮（`Board::UpdateLevelEndSequence()` 中 `mNextSurvivalStageCounter==1` + `IsEndlessIZombie`）；
   - **Android 新增**：`LawnApp::LostFocus()` 与 `SDL_EVENT_DID_ENTER_BACKGROUND` 时也 `TryToSaveGame()`
     （防 OS 在后台杀进程丢进度；MuMu 虚拟显示不产生真实后台事件，详见 §7 已知问题）。

### 2.3 实测

**冒险模式（杀进程后继续）：**
1. 主菜单 → START ADVENTURE → 1-1 → 种 1 棵豌豆射手（阳光 150→50）；
2. 返回键 → MENU → MAIN MENU → 确认 `Leave Game? … Your game will be saved` → 回主菜单；
3. `files/userdata/game1_0.dat` 出现（71,019 B，同时生成 `.bak`）；
4. `am force-stop`（等价杀进程）→ 重启 → 点标题 → 主菜单出现 `LEVEL 1-1` 墓碑 →
   点 START ADVENTURE → **CONTINUE GAME?** 对话框（Continue / Restart Level）；
5. Continue → 关卡恢复：同一关、阳光 50、已种的豌豆射手在场。

截图：`m2_continue_dialog.png`、`m2_save_restored.png`、`m2_level_1_1.png`。

**IZE（每轮自动存档 + `--iz-resume`）：**
1. `--iz-endless` 进关 → 打开悬浮窗 Misc → **Direct win current level** 结束本轮；
2. `files/userdata/game1_70.dat` 写出（151,315 B）并更新 `.bak`；
3. `am force-stop` → 用 `--iz-endless --iz-resume` 重启 → 点标题 → **CONTINUE GAME?**
   对话框直接盖在恢复的 IZE 棋盘上（底部显示 `I, Zombie Endless - Streak: 1`，阵容一致）；
4. 点 Continue 正常继续。

截图：`m2_ize_resume_dialog.png`。

## 3. Android 调试入口（Release 可用，不弹窗）

### 3.1 实现（无命令行参数）

两个可选来源，由 `PortableWin32.cpp` 的 `GetCommandLineA()` 合并进游戏的“命令行”：

| 来源 | 用法 | 用途 |
|---|---|---|
| `files/pvz_args.txt` | `adb push` 一行参数（如 `--iz-enhanced`），**持久** | 反复跑同一模式 |
| intent extra `pvzargs` | `adb shell am start -n io.github.vmware001.pvzgodyt/.DeployActivity --es pvzargs "--iz-pool-night"` | 单次运行；Java 写入 `files/pvz_args_intent.txt`，下次正常启动自动删除 |

- `AndroidEntry` 启动时打印 `command line: PlantsVsZombies.exe --iz-xxx` 便于确认；
- `LawnApp::LoadingCompleted()` 里 IZE 快捷入口的编译开关从 `#ifdef _DEBUG` 扩为
  `#if defined(_DEBUG) || defined(__ANDROID__)`：**Release 的 APK 也能用**；
  只有显式提供参数时才触发，正常用户不会误入；
- 进关路径：点标题（CLICK TO START）→ `PreNewGame(mode, resume)` + `StartPlaying()`，直接进 IZE 关卡（跳过菜单）。

支持的参数：`--iz-endless`、`--iz-full-flowers`、`--iz-enhanced`、`--iz-strengthened`、
`--iz-pool-night`、`--iz-roof-night`，以及配合存档验证的 `--iz-resume`。

### 3.2 六个 IZE 模式验证（截图在 `android-port\out\`）

每个模式：启动→点标题→等 11s 关卡稳定→截 2560x1440 全屏；再打开悬浮窗截第二张（面板状态栏显示
`Mode / Level / Sun / Plants(core) / pads / pots / pumpkin / slots / zombies` 计数，便于客观核对）。

| 模式 | GameMode | 截图 | 主体植物 | 花盆 | 睡莲 | 卡槽 | 结论 |
|---|---|---|---|---|---|---|---|
| 原版 IZE 无尽 | 70 | `ize_endless.png` / `ize_endless_counts.png` | 25 | 0 | 0 | 15 | ✅ 进关正常 |
| 满花 | 89 | `ize_full-flowers.png` / `ize_full-flowers_counts.png` | 25 | 0 | 0 | 15 | ✅ |
| 增强 | 91 | `ize_enhanced.png` / `ize_enhanced_counts.png` | 25 | 0 | 0 | 15 | ✅ |
| 困难 | 90 | `ize_strengthened.png` / `ize_strengthened_counts.png` | 25 | 0 | 0 | 15 | ✅ |
| 泳池黑夜 | 92 | `ize_pool-night.png` / `ize_pool-night_counts.png` | 30 | 0 | 10 | 15 | ✅ 黑夜泳池背景/水路正常 |
| 黑夜屋顶 | 93 | `ize_roof-night.png` / `ize_roof-night_counts.png` | 30 | 30 | 0 | 15 | ✅ 屋顶夜/每格花盆正常 |

- 卡槽 15 格：6 个模式全部 15（截图顶部种子栏可见 15 张僵尸卡：50/75/75/75/100/125/125/125/150/175/175/175/175/200/350）。
- 泳池黑夜 30 主体 + 10 睡莲：符合“池夜布阵补满 30 格”的改版规则；黑夜屋顶 30 主体 + 30 花盆：符合“5x6 共 30 格 + 每格花盆”。
- 泳池黑夜：背景为夜色泳池，水路行睡莲 + 植物正常，无淹死/无海豚特判误触发。
- 黑夜屋顶：背景为偏蓝夜晚屋顶斜坡，**每格花盆**、投手/蘑菇替换后的阵型正常，花盆静止不浮动。
- 汇总图：`ize_counts_summary.png`。

复现命令：

```bat
:: 单个模式（MuMu）
C:\app\adb.exe -s 127.0.0.1:16384 shell am force-stop io.github.vmware001.pvzgodyt
C:\app\adb.exe -s 127.0.0.1:16384 shell "echo --iz-pool-night > /storage/emulated/0/Android/data/io.github.vmware001.pvzgodyt/files/pvz_args.txt"
C:\app\adb.exe -s 127.0.0.1:16384 logcat -c
C:\app\adb.exe -s 127.0.0.1:16384 shell am start -n io.github.vmware001.pvzgodyt/.DeployActivity
:: 等标题出现后点一次屏幕（等价 CLICK TO START），几秒后进关卡
C:\app\adb.exe -s 127.0.0.1:16384 logcat -d | findstr "command line"
```

## 4. 悬浮窗修改器（TOOLKIT）触摸收尾

### 4.1 问题与修复

用户反馈“悬浮窗太大”。根因有两层：

1. `LawnApp::MakeWindow()` 里 `main_scale = SDL_GetDisplayContentScale(primary)`（MuMu 640dpi → 4.0），
   对 `style.ScaleAllSizes()` / `style.FontScaleDpi` 全量生效，而 ImGui 的工作空间是 800x600 **逻辑画布** →
   所有控件被放大 4 倍（TOOLKIT 按钮 671x200 px、面板字 70px）。
   **修复**：Android 分支 `main_scale = 1.0f`（Windows 保持原逻辑）。
2. 即便修正缩放，原设计（PC 触摸/鼠标用）的字号 1.35 倍 + 620x470 面板对手机仍然偏大。
   **修复（`#ifdef __ANDROID__` 隔离，Windows 外观不变）**：
   - 字号：`FontScaleMain = 1.0`（默认 13px 逻辑字体，物理约 31px）；`io.FontGlobalScale = 1.0`；
   - 触摸样式：`WindowPadding(8,8)`、`FramePadding(8,6)`、`ItemSpacing(8,6)`、`ScrollbarSize(20)`、`GrabMinSize(18)`；
   - TOOLKIT 按钮：紧凑标签 ~82x30 逻辑像素（`CalcTextSize+40` x `FontSize+15`，窗口内 padding 3、帧 padding 6/2），
     仍在右下角，不压 MENU/卡槽；
   - 面板：默认 `min(420, 800-24) x min(360, 600-36)`，左上角 (16,16)，可拖动/可缩放，长列表在标签页内滚动。

### 4.2 前后对比（像素实测）

| | 旧（M1 / 用户反馈时） | 新（本轮） | 变化 |
|---|---|---|---|
| 逻辑画布 | 800x600 | 800x600 | — |
| TOOLKIT 按钮 | 279x83 逻辑 / 671x200 物理 | **82x30 逻辑 / 196x73 物理** | 面积 **1/9.4**（≈ 要求的 1/8） |
| 面板 | 620x470 逻辑 / 1488x1128 物理 | **420x360 逻辑 / 1008x864 物理** | 面积 0.52x，且文字 70px→13px |
| 字体 | 13*4*1.35 ≈ 70px 逻辑 | 13px 逻辑 / ~31px 物理 | 清晰不溢出 |
| 面板位置 | (24,30)，盖住大半个画面 | (16,16)，默认不超出画布 | — |

对比图：`overlay_scale_before.png`（M1 旧状态）、`overlay_scale_after.png`（新面板打开）、
`overlay_scale_after_button.png`（新按钮，IZE 关卡内）、`overlay_scale_before_vs_after.png`（二合一）。

### 4.3 交互实测（最终 APK / MuMu 触摸）

- 点右下角 TOOLKIT → 面板打开（按钮变 CLOSE）；再点 → 关闭。✅
- 面板内点击有效：Cheats 勾选 `Plant invincible` ✅、切标签（Cheats/Battle/Slots/Formation/Spawn/Misc）✅、
  Slot/Panel 等按钮可点（Misc → Direct win 成功结束 IZE 轮次）✅。
- 面板不超出 800x600 画布，按钮高度 ~72 物理像素（≈18dp@640dpi，但游戏整体按 2.4 缩放，相对于卡槽/铲子按钮量级一致），可点。
- 关闭面板后游戏点击正常（不会点穿/点不动；M1 的逐事件命中测试保留）。
- **Android 返回键**：Java 侧改为向 SDL 注入 **ESC**（原先注入 KEYCODE_BACK，SDL 映射为 SDLK_AC_BACK，游戏不认识）。
  实测关卡内按返回键 → 弹出游戏 **MENU**（RESTART LEVEL / MAIN MENU / BACK TO GAME），进程存活；
  再点 MAIN MENU → 确认 Leave Game（存档）→ 回主菜单。✅ 截图 `m2_back_key_in_level.png`。
- 面板新增 Android-only 调试信息行（主体/花盆/睡莲/卡槽/僵尸计数），Windows 不显示。

## 5. 其他修复（Android 平台层，Windows 不受影响）

- `PortableWin32.cpp`：路径反斜杠统一归一化；`GetCommandLineA()` 支持 args 文件；`AndroidSexyFopen()`。
- `PakInterface`：`extension\properties\resources.xml` 等散装资源现在真的能加载（M1 实际是“跳过”的）。
- `LawnApp::LostFocus()` / `SDL_EVENT_DID_ENTER_BACKGROUND`：后台前自动存档（Android-only）。
- `AndroidEntry.cpp`：显式设置 app data 目录；启动日志补充 `app data dir`、args 文件存在性。

## 6. 产物（最终 APK）

`D:\data\code\pvz\android-port\out\`：

| 文件 | ABI | 大小 | SHA256 |
|---|---|---|---|
| `pvz-goty-android-x86_64.apk`（MuMu） | x86_64 | 99,919,144 B（95.3 MiB） | `5d832698b6fea904d9392e82a9db1c8107f9b19ee303a7858c3c3b10a217c8c4` |
| `pvz-goty-android-arm64-v8a.apk`（真机） | arm64-v8a | 99,189,163 B（94.6 MiB） | `05d35950b8c4c9bf0c17191254b54e425237aa3233d97680729fd896461a0f9d` |

`aapt dump badging`（两者一致）：

```
package: name='io.github.vmware001.pvzgodyt' versionCode='1100' versionName='1.1.0-android'
sdkVersion:'24' targetSdkVersion:'37'
application-label:'PvZ GOTY 改版'
launchable-activity: name='io.github.vmware001.pvzgodyt.DeployActivity'
native-code: 'arm64-v8a' / 'x86_64'
```

签名：未提供 `PVZ_KEYSTORE_*` 时按 `build.gradle` 回退 **debug 签名**（sideload 可直装；正式发布需配 keystore）。
APK 体积构成：staged 资源 85.8MB（.pak 不压缩）+ `libmain.so` ~9MB + 其它。

构建命令：

```bat
:: MuMu x86_64（含资源 staging + APK 复制）
cmd /d /c "D:\data\code\pvz\wt-android\scripts\build_android.bat x86_64 m1"
:: 真机 arm64
cmd /d /c "D:\data\code\pvz\wt-android\scripts\build_android.bat arm64-v8a m1"
```

安装（MuMu；升级安装保留 files 数据与存档）：

```bat
C:\app\adb.exe -s 127.0.0.1:16384 install -r D:\data\code\pvz\android-port\out\pvz-goty-android-x86_64.apk
```

## 7. 已知问题 / 限制

1. **MuMu 多虚拟显示**：MuMu 每次启动游戏会分配/新建一个 `mumuscreenNNN` 虚拟显示，
   `screencap` 必须用 SurfaceFlinger 的 display token（`dumpsys SurfaceFlinger --display-id` 里的 64 位值），
   `input` 要用 WindowManager 的 display id（`dumpsys activity activities` 的 `Display #N`）。
   重启 MuMu 后编号会变，测试脚本需动态解析（本轮 `logs/mumu.ps1` 已处理）。
   另外一次 reboot 后 MuMu 曾把游戏放到 1440x2560 竖屏虚拟显示里（截图变竖屏），重启 MuMu 后恢复，属模拟器状态问题。
2. **“退到后台”自动存档在 MuMu 上无法直接验证**：MuMu 的虚拟游戏显示不会被 HOME 真正暂停，
   用 `am start --display N com.android.settings` 覆盖时 Activity 确实进入 paused，
   但 SDL 的 Android pause 默认会阻塞主线程（block-on-pause），
   `DID_ENTER_BACKGROUND` 事件要等恢复后才被游戏处理（实测恢复后确实触发了一次写档）。
   代码上 `LostFocus()` + `DID_ENTER_BACKGROUND` 两处都会存档；**真机 HOME 键行为待真机复测**。
   当前版本即使后台被杀，IZE 也有“每轮自动存档”兜底。
3. **部署进度 UI 几乎看不到**：85.8MB 拷贝在 MuMu 上仅 ~0.4s；进度/失败弹窗代码路径已测（失败路径用
   “把 main.pak 预先建成目录”可复现，本轮未再走一遍 UI 截图）。
4. 首次冷启动 + 首次进关会有 compiled 缓存生成（`compiled/`、`dependency\compiled`），首次进关稍慢（与 Windows 相同）。
5. `properties` 等目录名里仍会出现带反斜杠的历史目录（`dependency\compiled\...`，M1 时代生成），
   游戏读写自洽、不影响功能；新写入的存档/日志已是干净 POSIX 路径。
6. 声音/音乐仍为静音桩（M1 降级），`mNoSoundNeeded=true`；视频跳过。
7. Release APK 使用 debug 签名；上线商店前需要正式 keystore + 可能拆分 ABI。

## 8. 下一步（M3.5 及之后）

1. **音频**：SDL3 audio + 音乐解码（libopenmpt 或 SDL3 自带），恢复音效/BGM；
   同时把 `LostFocus`/后台逻辑按“有声音”重新过一遍（MuMu 上 BGM 暂停/恢复）。
2. **真机验证**：arm64 APK 装真机（MuMu 的 abilist 虽含 arm64 但走翻译层，不能替代）：
   首次部署耗时/进度、HOME 后台→杀进程→CONTINUE、返回键、触摸手感、性能/温度。
3. **视频/AI**：过场动画（ffmpeg 交叉编译或平台解码）。
4. **字体**：解决 vendored libpng 与 SDL3_ttf 冲突后接回可缩放字体（当前 ImGui 用内置 13px 像素字体）。
5. 悬浮窗进一步优化：字体放大档位（用户可选 1.0/1.25/1.5）、面板记忆位置、标签页手势滚动。
6. 正式签名 + 版本号策略（versionCode 递增从 1100 起）。

## 9. 证据文件索引（`D:\data\code\pvz\android-port\out\`）

| 文件 | 内容 |
|---|---|
| `m2_coldstart_title.png` | 清空 files 目录冷启动 → 自动部署后标题画面 |
| `m2_title.png` / `m2_main_menu.png` / `m2_level_1_1.png` / `m2_planted.png` | 标题/主菜单/冒险 1-1/种植 |
| `m2_back_key_in_level.png` | 关卡内按 Android 返回键 → 游戏 MENU（不杀进程） |
| `m2_continue_dialog.png` / `m2_save_restored.png` | 冒险读档 CONTINUE GAME? / 恢复阵容 |
| `m2_ize_resume_dialog.png` | IZE 每轮自动存档 → 杀进程 → `--iz-resume` 恢复 |
| `ize_*.png` / `ize_*_counts.png` / `ize_counts_summary.png` | 六个 IZE 模式棋盘 + 悬浮窗计数（主体/卡槽等） |
| `overlay_scale_before.png` / `overlay_scale_after.png` / `overlay_scale_after_button.png` / `overlay_scale_before_vs_after.png` | 悬浮窗缩放前后对比 |
| `m2_deploy_progress.png` | 冷启动部署瞬间（<1s，抓到的多为切屏黑帧） |

## 10. 提交

- （见 git log，android-port 分支）：
  1. 资源自动部署（assets staging + AssetDeployer/DeployActivity + manifest/build 脚本）；
  2. 存档/读档（AppDataFolder、路径归一化、后台存档钩子、LawnCommon 存档名）；
  3. Android 调试入口（args 文件 + intent extra + Release 开放 IZE 快捷入口）；
  4. 悬浮窗缩放/触摸适配 + Android-only 棋盘计数 + 返回键=ESC；
  5. 本文件（M2/M3 报告）。
