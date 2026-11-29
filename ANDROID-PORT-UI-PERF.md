# Android 版：修改器面板停靠侧栏 + 性能排查

本文记录两件事的实际改动、测量方法、数据与未验证项：

1. **游戏内修改器面板改成"固定停靠在屏幕两侧黑边（letterbox）"** 的样式：不可拖动、两列排布、字体按设备像素调大；
2. **"旗舰手机很卡"的性能排查**：定量基线 → 定位到每帧重复做图像"磨边"（sanding）的 CPU 热点 → 修复 → 复测，
   并给出真机验证方法。

- 仓库：`stabledecompile`（master），Android 构建：`android/` Gradle 工程 + `CMakeLists.txt` + `scripts\build_android.bat`
- 设备：MuMu 12（x86_64，Android 15），分辨率 2560x1440，density 640，显示 100 Hz
- 构建：`scripts\build_android.bat x86_64 m1`（Debug 资源 + Release 优化；`assembleRelease`）
- 关键提交：`git log --oneline` 中 "Android UI: dock the in-game toolkit panel..." / "Android perf: ..."

---

## 0. TL;DR

| 项目 | 结论 |
|---|---|
| 面板 | 改为按**窗口像素**绘制，停靠在右侧黑边；左黑边是 TOOLKIT 开关 + 实时 FPS；不可拖动/缩放；Cheats/Spawn 两列（长标签自动整行），Slots 单栏表格；CJK 27–30 px |
| 真机"很卡"根因 | `TodSandImageIfNeeded()` 把 **掩码** `D3DIMAGEFLAG_SANDING(0x1000)` 当成 `SetBit/TestBit` 的**位号**传入（`1 << 4096` 是 UB，x86 实际只看低 5 位），导致"已磨边"标记清不掉：**每一帧对每张图重复做 `FixPixelsOnAlphaEdgeForBlending`**（逐像素 4 邻域求平均），IZE 关卡里占 **80% CPU** |
| 修复效果（MuMu，IZE Enhanced） | **15.8–17.6 FPS → 99 FPS（vsync 上限）**；帧时间 **56–59 ms → 10.0 ms**；`Board::Draw` CPU **56 ms → 0.8 ms**；sanding 调用 **≈3860 次/秒、5.9 亿像素/秒 → 0** |
| 其它 | 渲染后端 opengles2 + vsync=1（已确认不是 software）；游戏逻辑 `Board::Update` 仅 0.08–0.11 ms，不是瓶颈；每帧无全屏回读、无每帧建纹理 |

---

## 1. 任务一：面板停靠侧边黑边

### 1.1 先搞清楚 Android 的 letterbox 是怎么做的

`LawnApp::MakeWindow()`（`LawnApp.cpp`）创建 SDL 窗口/渲染器后：

```cpp
SDL_Renderer* mSDLRenderer = SDL_CreateRenderer(...);      // Android 上默认 opengles2
SDL_SetRenderVSync(mSDLRenderer, mEnableVsync);            // 默认 true -> 1
SDL_SetRenderLogicalPresentation(mSDLRenderer, mWidth, mHeight,
                                 SDL_LOGICAL_PRESENTATION_LETTERBOX);   // 800x600
```

即 **SDL3 的逻辑呈现（logical presentation）**：游戏所有绘制仍在 800x600 逻辑坐标里，
SDL 按窗口等比例缩放、居中、左右补黑边。设备上实测（`PVZVIDEO` 日志）：

```
renderer=opengles2 vsync=1 logical=800x600 output=2560x1440 window=2560x1440
pixels=2560x1440 display_scale=4.00 letterbox=(320,0 1920x1440)
```

用户手机是 3036x1380 左右：4:3 游戏区 ≈ 1840x1380，**左右黑边各约 598 px**。
原来的修改器在 800x600 逻辑画布上绘制，会被整体放大 2.3–2.4 倍，无法利用黑边。

### 1.2 方案：面板改用窗口像素绘制

新增两个 Android 专用渲染钩子（`ToolkitOverlay.h/.cpp`），由 `LawnApp::Redraw()` 调用：

```cpp
PvzToolkitOverlay::BeginPixelRender(mSDLRenderer);   // 关掉 800x600 逻辑呈现
ImGui_ImplSDLRenderer3_RenderDrawData(drawData, mSDLRenderer);
AndroidDebug::MaybeSaveScreenshot(mSDLRenderer);     // 调试截图也在这段里读整窗
PvzToolkitOverlay::EndPixelRender(mSDLRenderer, mWidth, mHeight);  // 恢复 LETTERBOX
```

- `BeginPixelRender`：`SDL_SetRenderLogicalPresentation(renderer, 0, 0, DISABLED)`，
  并把 letterbox 黑边用不透明白黑色填一遍（游戏只清 4:3 区域，不补黑边的话上一帧的 UI 会残影）。
- `EndPixelRender`：恢复 `SDL_LOGICAL_PRESENTATION_LETTERBOX`，游戏后续绘制不受影响。
- `Frame()` 里把 ImGui 的 `DisplaySize` 设成 `SDL_GetRenderOutputSize()`（2560x1440），
  `DisplayFramebufferScale = 1`，字号/间距全部按设备像素。
- 黑边宽度来自 `SDL_GetRenderLogicalPresentationRect()`（返回游戏区在输出像素里的矩形），
  不写死分辨率。

### 1.3 布局

`ToolkitOverlay.cpp` 的 `ComputeLayout()`：

- 游戏区矩形 = `SDL_GetRenderLogicalPresentationRect()`（失败时按 800x600 等比居中兜底）；
- 左右黑边 `mBandLeft/mBandRight`；
- **右黑边 ≥ 260 px：停靠**。面板 `x = 游戏区右边 + 2`，宽 = 黑边宽 - 4，高 = 整窗高 - 4，
  `ImGuiWindowFlags_NoMove | NoResize | NoCollapse`，没有任何拖拽入口；
- **右黑边 < 260 px：回退**。面板固定贴右边缘、覆盖在游戏上（`x = 屏宽 - 面板宽 - 4`），
  宽 = `clamp(屏宽*0.36, 300, 560)`，同样不可移动。该分支只有代码审查，未在真实窄边设备上实测（见 §4）；
- 左黑边（≥90 px）中间放 **修改器 开关按钮**（打开时变"关闭"），下面是小字实时 `FPS / 帧时间 / 绘制`；
  左黑边太窄时按钮退到左上角固定位置；
- 面板顶部：`PvZ 修改器` + 关闭按钮；下面是状态行；再下面 6 个页签（作弊/战场/卡槽/阵型/出怪/杂项，
  窄面板自动排成 2 行 × 3 列）；内容区可触摸拖动滚动（ImGui 只处理滚轮，触摸没有滚轮，
  因此在内容子窗口里实现了拖拽滚动）。

字号（`ComputeLayout`）：

```cpp
float aFontPx = roundf(outH * 0.021f);      // 2560x1440 -> 30, 3036x1380 -> 29
clamp(20, 32);
if (右黑边在 [260,420) 之间) aFontPx = min(aFontPx, 27);   // 320px 窄黑边保证 4 字标签能两列
rowH = clamp(fontPx * 2.9, 68, 96);         // 1440p: 87px 触摸行高
```

- 用户手机（1380p、黑边 ~598 px）：字号 **29 px**（旧实现是 800x600 画布上 11 逻辑像素 ≈ 25 px）；
- MuMu（1440p、黑边 320 px）：字号 27 px，与旧实现的显示大小接近，但排版、行高、触摸目标都变大。
- 旧实现的行高是 11 + 2*12 = 35 逻辑像素 ≈ 84 设备像素；新实现 1440p 下 76–87 设备像素，
  触摸目标不缩小。

### 1.4 两列排布

作弊页改成数据驱动（`CheatGroup[]`），每行用自定义 `TouchCheckRow` 画整行触摸块：

- 每行先量 `CheckRowWidth(标签)`；**两个相邻标签都能放进半栏**时用 `SameLine()` 排成两列；
- 放不下的长标签（如 `只投黄油（玉米投手）`→现名 `只投黄油`、`不掉战利品`、`显示隐藏页面`、
  `杀虫剂x10` 等）自动独占整行，不裁剪、不缩字；
- 组标题（植物/僵尸/经济 / 种植/杂项）保持单行 `SeparatorText`；
- 出怪页的按钮同样两列自适应（`出僵尸/种植物`、`IZE 出僵尸/IZE 种植物`、`召唤僵王/放梯子`、…），
  长按钮自动整行；
- 卡槽页保持单栏表格（格 / 卡片 / 价格），列宽按字号计算，行高按触摸行高，替换卡片/价格区单栏。

> 说明：为了在 320 px 窄黑边里排下两列，出怪/杂项里几个按钮标签做了缩短
> （`在行/列出僵尸`→`出僵尸`、`在行/列种植物`→`种植物`、`清墓碑/梯子/钉耙`→`清墓碑等`），
> 语义不变；作弊页只把 `只投黄油（玉米投手）` 缩短成 `只投黄油`，其余标签原样保留。

### 1.5 输入

- ImGui 事件原本拿到的是 `SDL_ConvertEventToRenderCoordinates()` 后的 **800x600 逻辑坐标**；
  新增 `PvzToolkitOverlay::ProcessEvent()` 把它映射回设备像素再交给 ImGui SDL3 后端
  （`LawnApp::UpdateAppStep` 的事件循环里，Android 走该入口）。
- `PvzToolkitOverlay::WantsMouseAt(逻辑x, 逻辑y)` 保留原签名，内部把逻辑坐标换成像素后
  hit-test 面板/开关矩形，游戏事件层继续用它拦截落在面板上的触摸（`PVZ_IMGUI_WANTS_MOUSE`）。
- 面板默认隐藏；开/关：左黑边按钮或 F8；返回键逻辑未改动。

### 1.6 截图

`android-port/out/dock_panel_cheats.png`、`dock_panel_slots.png`（另附 battle/spawn 两张），
均为 MuMu 2560x1440 整窗截图（由游戏自身 framebuffer `SDL_RenderReadPixels` 输出，
包含左右黑边与面板，等价于整屏）。

> 为什么不用 `adb shell screencap -d <display>`：本次 MuMu 重启后，游戏运行在 MuMu 新建的
> 虚拟 display 上，`screencap -d` 对该 display 返回 17 KB 全黑图（BUILD-REFERENCE.md 里记录过同样现象）。
> 因此改用游戏内 `screenshot.request` 机制：在游戏数据目录 `touch screenshot.request`，
> 游戏在 **像素空间渲染段内** 用 `SDL_RenderReadPixels` 抓整窗 2560x1440 BMP，再转 PNG。
> 该抓图发生在 ImGui 画完之后、`SDL_RenderPresent` 之前，所以面板/黑边都在图里。

---

## 2. 任务二：性能排查

### 2.1 量化工具：每秒一行 `PVZPERF`（logcat tag `PvzAndroid`）

新增 `SexyAppFramework/platform/android/AndroidDebug.cpp` 性能计数（只在 Android 编译）：

```
I/PvzAndroid: PVZVIDEO renderer=opengles2 vsync=1 logical=800x600 output=2560x1440 window=2560x1440
              pixels=2560x1440 display_scale=4.00 letterbox=(320,0 1920x1440)
I/PvzAndroid: PVZPERF fps=99.0 frame=10.00ms max=10.53ms update=9.99ms draw=8.91ms present=7.98ms
              board_upd=0.10ms(n=100) board_draw=0.85ms(n=100)
              sanding=0.00ms(n=0,px=0) sand1=0.0/0 sand2=0.0/0 sand3=0.0/0 sand4=0.0/0 frames=100
```

字段含义：

- `fps/frame/max`：按 `SDL_RenderPresent` 次数统计的帧率、平均/最差帧间隔；
- `update`：`LawnApp::UpdateAppStep()` 总耗时（含嵌套的 draw+present）；
- `draw`：`LawnApp::DrawDirtyStuff()` 总耗时（含 present）；**`draw - present` ≈ 真正 CPU 绘制耗时**；
- `present`：`ImGui::Render + SDL_RenderPresent`（vsync 等待包含在内）；
- `board_upd` / `board_draw`：`Board::Update()` / `Board::Draw()` 平均耗时；
- `sanding`：`FixPixelsOnAlphaEdgeForBlending()` 每秒总耗时/调用数/像素数，`sand1..4` 分别对应
  4 个调用点（1=TodSandImageIfNeeded，2=Reanimator 非 atlas，3=FilterEffect，4=ReanimAtlas）。
  这个指标是本次定位根因的关键。

日志只在 Android 编译，Windows 行为不变。真机上：`adb logcat -s PvzAndroid`。
面板 Battle 页也显示同一组计数（`FPS / 帧 / 更新 / 绘制`），与日志同源，数值必然一致。

### 2.2 基线（修复前，MuMu 2560x1440 / 100 Hz）

MuMu 窗口最小化时 Android 会把显示降到 15 Hz，测出来全是 14 FPS——**测之前先把 MuMu 窗口恢复/置顶**
（`ShowWindow(SW_RESTORE)`），否则数据无效。

| 场景 | FPS | 帧时间 | draw（含 present） | board_draw | board_upd | sanding/秒 |
|---|---|---|---|---|---|---|
| 标题画面 | 99.0 | 10.00 ms | 5.90 ms（present 5.73） | — | — | 5.0–5.5 ms（5200 次，1.8M px） |
| IZE Enhanced 关卡（25 植物 / 8 僵尸） | **15.8–17.6** | **56.7–59.6 ms** | 56.5–58.9 ms（present ~1.0） | **55.5–58.4 ms** | 0.02–0.03 ms | **978–990 ms（≈3860 次，5.9 亿 px）** |

simpleperf（`cpu-clock`，游戏线程 SDLThread，8 秒采样 7970 个样本）修复前热点：

```
62.94%  AverageNearByPixels(MemoryImage*, unsigned int*, int, int)
17.43%  FixPixelsOnAlphaEdgeForBlending(Image*)
15.70%  @plt
```

调用链（call graph 采样）：

```
LawnApp::UpdateAppStep -> SexyAppBase::Process -> LawnApp::DrawDirtyStuff
  -> WidgetManager::DrawScreen -> Board::Draw -> Board::DrawGameObjects
     -> Board::DrawSeedBankUI -> SeedPacket::Draw -> Plant::DrawSeedType -> TodDrawImageScaledF
     -> ... -> TodTriangleGroup::DrawGroup / TodBltMatrix -> TodSandImageIfNeeded
        -> FixPixelsOnAlphaEdgeForBlending -> AverageNearByPixels
```

即 **80.4% 的 CPU 时间花在"把图片透明边缘的像素颜色补成邻居平均值"**，而且是在**每帧重复做**。

### 2.3 根因

```cpp
// Sexy.TodLib/TodCommon.cpp
#define D3DIMAGEFLAG_SANDING 0x1000                 // 这是"掩码"(mask)
inline void SetBit(uint& n, int idx, ...)  { ... 1 << idx ... }   // 需要"位号"(0..31)
inline bool TestBit(uint n, int idx)       { return n & (1 << idx); }

void TodSandImageIfNeeded(Image* theImage) {
    if (TestBit(aImage->mD3DFlags, D3DIMAGEFLAG_SANDING)) {   // 1 << 0x1000 = UB
        FixPixelsOnAlphaEdgeForBlending(theImage);
        SetBit(aImage->mD3DFlags, D3DIMAGEFLAG_SANDING, false);  // 清错了位
    }
}
```

`1 << 4096` 是未定义行为；x86/ARM 的移位指令只取低 5/6 位，于是实际变成 `1 << 0`：
**测试/清除的都是 bit0（`D3DImageFlag_MinimizeNumSubdivisions`），而 0x1000 位永远不清**。
结果：所有被标记过 sanding 的图（贴图集 atlas、种子包、僵尸缓存帧……）**每帧**都会重新
逐像素磨边一遍；IZE 关卡里 seed bank 的 15 张僵尸卡 + 场上植物/僵尸的 reanimation atlas
每帧合计约 **200 张图、590 万像素/秒 ×100 帧 = 5.9 亿像素/秒**，在手机上直接掉到个位数帧率。

修复（`TodCommon.cpp`）：改成正常的掩码位运算，磨边一次后正确清除标记：

```cpp
if (aImage != nullptr && (aImage->mD3DFlags & D3DIMAGEFLAG_SANDING) != 0) {
    FixPixelsOnAlphaEdgeForBlending(theImage, 1);
    aImage->mD3DFlags &= ~(DWORD)D3DIMAGEFLAG_SANDING;
}
```

> 该改动在共享代码里，Windows 构建也会受益（同一 bug）；磨边函数对同一张图是幂等的，
> 输出像素与"重复磨边"一致，只是不再重复计算。因此**画面不变、只是变快**。

### 2.4 修复后数据

| 场景 | FPS | 帧时间 | draw（含 present） | board_draw | board_upd | sanding/秒 |
|---|---|---|---|---|---|---|
| 标题画面 | 99.0 | 10.00 ms | 0.81 ms（present 0.62） | — | — | 0 |
| IZE Enhanced 关卡 | **99.0** | **10.00 ms**（max 10.5） | 1.78–1.83 ms（present 0.94–1.02） | **0.78–0.87 ms** | 0.10 ms | 0 |
| IZE Pool Night 关卡 | **99.0** | **10.00 ms** | 4.81–4.92 ms（present 3.96–4.03） | 0.77–0.80 ms | 0.08–0.09 ms | 0 |
| IZE 关卡 + 面板打开 | 99.0 | 10.00 ms | 9.85 ms（present 8.89） | 0.83 ms | 0.09 ms | 0 |

- IZE Enhanced：**15.8–17.6 FPS → 99 FPS**（MuMu 显示 100 Hz，99 已是 vsync 上限）；
  帧时间 **56.7–59.6 → 10.0 ms**；`Board::Draw` CPU **≈56 ms → 0.8 ms**（≈70 倍）；
- 面板打开只多约 **0.1 ms** CPU（`draw - present`：0.89 → 0.96 ms），不影响帧率；
- CPU 绘制只剩 ~0.9 ms/帧（present 之外），即 60 Hz 手机上有约 10 倍余量，**不是渲染硬瓶颈**。

修复后同一场景再采 simpleperf（6 秒、1214 样本），热点已完全变样，sanding 相关符号消失：

```
7.58%  Reanimation::GetTransformAtTime(...)      // 动画求值
5.27%  SDL_SetRenderClipRect                      // 每张图的裁剪矩形命令
3.13%  scudo::HybridMutex::tryLock()              // 内存分配器锁
2.97%  glUtilsPackPointerData                     // GLES 顶点数据
2.88%  Reanimation::DrawTrack(...)
...
```

进程 CPU 占用（`dumpsys cpuinfo`，99 FPS、IZE 关卡、面板打开）：**17% user + 0.8% kernel（单核百分比）**。


### 2.5 其它代码审查结论（看过、量过、决定不改）

| 检查项 | 结论 |
|---|---|
| 每帧创建/销毁 SDL 纹理 / `CreateTextureFromSurface` | 无。`SDL3Image::GetTexture()` 按 `MemoryImage::mD3DData` 懒加载缓存；`ImageFont` 缩放图、`ReanimatorCache` 缓存帧只在加载/首次使用时创建；修复后 simpleperf 里无相关热点 |
| 每帧全屏 `SDL_RenderReadPixels` / `UpdateTexture` | 无。全屏回读只在调试截图（`screenshot.request`）时发生；`ImageFont`/`ReanimatorCache` 的回读发生在字体/缓存帧创建时（一次性）。`AndroidDebug::MaybeSaveScreenshot` 只有在请求文件存在时执行 |
| `SDL3Font::DrawString` 每帧建纹理 | Android 上 `SDL3TTF_stub.cpp` 是空实现（`TTF_OpenFont` 返回 null），调试/FPS 字体根本不渲染，也没有纹理创建；面板字体是 ImGui 自己的 atlas（启动时构建一次）。Windows 上 `SDL3Font` 按字符缓存 `mGlyphCache`，不是每帧创建 |
| `CalculateFPS` 里硬编码 `C:\Windows\Fonts\Tahoma.ttf` | Android 上必然打开失败（TTF stub 直接返回 null），但 `gFPSImage`/`gFPSImage->mD3DData` 只创建一次（`if (gFPSImage==NULL)` 门闩），`mShowFPS` 默认 false；即使打开也不会有每帧重试/泄漏，只是看不到数字。本次没有动它（避免改 Windows 行为）；Android 上改用面板/左黑边的 FPS 读数 |
| `ImageFont` / `MemoryImage` 软件绘制路径 | 游戏文本用 pak 里的位图字体（ImageFont），逐字符 Blt 到 SDL 纹理；没有每帧软件重绘整屏。本次未改 |
| 大量 `SDL_SetTextureBlendMode/ScaleMode/ColorMod` 状态切换 | 每张图 Blt 前都会设一次。SDL3 里这些是纹理状态字段，不是独立 draw call；修复后 CPU 绘制 ≈0.9 ms/帧（含几百次 Blt），未做进一步合并，避免引入风险 |
| 游戏逻辑 O(n²) | `Board::Update` 实测 **0.08–0.11 ms/帧**（25–30 植物、8–10 僵尸；出怪/清场操作期间也在此量级）。不是瓶颈；后期关卡更高密度没有单独压测（见 §4） |
| `PoolEffect::UpdateWaterEffect`（泳池每帧水质感） | 每帧 `std::vector` 分配 32 KB + 8192 像素 4 邻域双线性查找 + `SDL_UpdateTexture`。实测 Pool Night 关卡 `board_draw` 0.77–0.80 ms，与草地关卡相同量级 → 不是瓶颈；保留原实现（不动画面/数值） |
| vsync | `mEnableVsync` 默认 true，`PVZVIDEO` 显示 `vsync=1`；游戏逻辑 `mFrameTime=10 ms`（100 Hz 更新），在 100 Hz 显示器上 99 FPS 封顶；60 Hz 手机上 present 会等到 60 Hz，属正常表现。未改 |
| GPU 路径 | `renderer=opengles2`（不是 software/gpu 后端），`output=2560x1440`；与 `renderer.txt` 记录一致。启动时若落到 `gpu` 后端会重建为 `opengles2`（原有逻辑） |

### 2.6 给用户的真机验证方法

1. 安装新的 `PvZ_GOTY_Android_arm64-v8a.apk`（工作根目录）；
2. 进游戏后打开左黑边的"修改器"按钮，能看到实时 `FPS / 帧时间 / 绘制`；
3. 或者接 USB 调试：`adb logcat -s PvzAndroid`，每秒会有一行
   `PVZPERF fps=… frame=…ms update=… draw=… present=… board_upd=… board_draw=… sanding=…`；
4. 把标题/普通关卡/IZE 后期关卡（植物僵尸多的时候）的 `fps`、`frame` 数值发回来即可。
   `sanding` 应该恒为 0（如果非 0，说明还有新的重复磨边路径，把日志发回来）。

---

## 3. 涉及文件

| 文件 | 改动 |
|---|---|
| `SexyAppFramework/ToolkitOverlay.h/.cpp` | 面板重写为设备像素绘制 + 左右黑边停靠 + 两列触摸控件 + 左栏开关/FPS + ImGui 事件坐标映射 + 像素空间渲染钩子 |
| `LawnApp.cpp` | `Redraw()` 里 Android 分支包住 ImGui 渲染（BeginPixelRender/EndPixelRender），截图移入像素段；事件循环 Android 改走 `PvzToolkitOverlay::ProcessEvent`；`MakeWindow()` 记录 `PVZVIDEO`；增加 PVZPERF 计时钩子 |
| `Lawn/Board.cpp` | `Board::Update/Draw` 的 Android 计时钩子（仅统计，`#ifdef __ANDROID__`） |
| `SexyAppFramework/platform/android/AndroidDebug.h/.cpp` | 每秒 `PVZPERF` 汇总、`PVZVIDEO` 一次性输出、sanding 计数；保留原有截图/overlay 状态日志 |
| `Sexy.TodLib/TodCommon.cpp/.h` | **根因修复**：sanding 标记用掩码位运算；`FixPixelsOnAlphaEdgeForBlending(Image*, int reason)`（默认参数，兼容原调用） |
| `Sexy.TodLib/Reanimator.cpp`、`FilterEffect.cpp`、`ReanimAtlas.cpp` | 调用处传入 reason 编号（只用于 Android 统计；逻辑不变） |

## 3.1 构建产物（本次交付）

两个 APK 都已复制到工作区根目录 `D:\data\code\pvz\`：

| 文件 | 大小 | SHA256 |
|---|---|---|
| `PvZ_GOTY_Android_arm64-v8a.apk`（真机） | 102,239,955 B (97.5 MB) | `4FF3CD0B88BD2157E7BE936DC7756F59563325DAFE674E0DD730D6C86863BB27` |
| `PvZ_GOTY_Android_x86_64.apk`（MuMu/模拟器） | 103,192,712 B (98.4 MB) | `681C70F9AFEE2CDD81EB66BA3C17D6C51F3F8D8F2448FBC23E531BEA2C1020A0` |

构建命令：`scripts\build_android.bat arm64-v8a m1` / `scripts\build_android.bat x86_64 m1`
（脚本自动把产物复制到 `D:\data\code\pvz\android-port\out\`，本次再复制到工作区根目录）。

## 4. 未验证 / 限制
- **真机（arm64）未实测**：本机没有 arm64 设备；arm64 APK 只保证构建通过，性能数据全部来自
  MuMu x86_64（100 Hz 显示 + 模拟 GPU）。按根因推断，修复对真机同样有效（磨边是纯 CPU 计算）。
- **窄黑边回退分支**（右黑边 < 260 px）只有代码审查，没有窄屏设备实测；
  当前测试设备（2560x1440）黑边 320 px 走的是"停靠"分支。
- **横竖屏切换/窗口尺寸变化**：布局每帧重算，但 ImGui 字体 atlas 只在字号变化时重建；
  Android activity 固定 `userLandscape`，未专门测旋转。
- **后期高密度关卡**：只测了 IZE Enhanced 第 1 轮（25 植物）和 Pool Night 第 1 轮；没有跑到
  僵尸上百的后期轮次。`Board::Update` 在测到的密度下只有 0.1 ms，但如果后期明显变慢，
  需要再按同样方式加计时定位。
- **Windows 构建**：本次改动中 `TodCommon` 的 sanding 修复是共享代码，Windows 下次构建会包含
  （画面不变、CPU 更省）；本次没有重新构建/实测 Windows 版。修改器面板文件仍不在 Windows 工程里，
  PC 版没有游戏内面板、仍用独立 `PvZToolkit.exe`。
- **MuMu 显示 15 Hz 的坑**：MuMu 窗口最小化时整个 Android 显示会降到 15 Hz，所有 FPS 数据会变成
  14 FPS；测性能前必须把 MuMu 窗口恢复/置顶（本记录里的有效数据都是窗口可见时采的）。
- 面板打开时 `draw` 的绝对值会随 vsync 相位波动（present 等待），比较 CPU 开销请看 `draw - present`。
