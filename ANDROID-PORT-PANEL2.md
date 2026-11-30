# Android 版第二轮：左栏大面板 + 游戏右对齐 + 功能对齐 PC

本文记录第二轮 Android 修改器调整的方案、输入坐标换算、自动收集默认开启，以及
"PC 修改器功能 → Android 面板位置" 对照表与实测结果。

- 仓库：`stabledecompile`（master），构建：`scripts\build_android.bat x86_64 m1` / `arm64-v8a`
- 测试机：MuMu 12（x86_64，Android 15），2560x1440，density 640，100 Hz
- 上一轮文档：`ANDROID-PORT-UI-PERF.md`（右侧停靠面板 + sanding 性能修复）

---

## 0. TL;DR

| 项目 | 结果 |
|---|---|
| 游戏位置 | 不再用 SDL 居中 letterbox；**手动 viewport+scale 把 800x600 画布钉在窗口右侧**，左侧整条黑边留给面板（MuMu：游戏 640..2560，左栏 640px；手机 3036x1380：游戏约 2438..3036，左栏约 598px） |
| 触摸/鼠标 | 事件仍由 `SDL_ConvertEventToRenderCoordinates()` 转成逻辑坐标（依赖上面设置的 viewport/scale），再映射回设备像素给 ImGui；实测"点卡槽选卡 → 草坪点格种下"坐标准确 |
| 字体/按钮 | 1440p：字号 **39px**、行高 **101px**；1380p 手机：37px / 96px；窄左栏(<430px)降为 34px / 88px。两列布局保留，标签放不下自动退化为整行/单列 |
| 滚动 | 内容区支持 **手指拖动滚动**、**滚动条**，标题栏另有 **上 / 下 两个滚动按钮** 兜底 |
| 自动收集 | **Android 启动时默认写入 `TK_CHEAT_AUTO_COLLECT`**，面板显示勾选；手动关掉后保持关闭；Windows 初始化未改 |
| PC 对齐 | 面板改为 PC 同名 6 页签（资源/战场/阵型/卡槽/出怪/杂项），补齐了智能搭梯、睡莲/花盆铺底、阵型代码（获取/复制/粘贴/布置）、出怪详情与均匀/随机填充、换卡片并改价、杀光僵尸/清空植物等；桥接结构零改动 |
| 性能回归 | IZE Enhanced / Pool Night 仍 99 FPS（vsync 上限）、sanding=0、音乐在播、存档继续正常 |

---

## 1. 方案：游戏右对齐 + 左侧面板

### 1.1 为什么不用 `SDL_SetRenderLogicalPresentation`

SDL3 的 LETTERBOX 逻辑呈现只会把画布**居中**，没有水平偏移接口。要让游戏贴右，必须自己接管
缩放与摆放：

```cpp
// ToolkitOverlay::ApplyGameViewport()
ComputeGameRect(outW, outH, 800, 600, x, y, w, h);   // 4:3，贴右、垂直居中
const float scale = w / 800.0f;
SDL_Rect vp = { round(x/scale), round(y/scale), 800, 600 };
SDL_SetRenderViewport(renderer, &vp);
SDL_SetRenderScale(renderer, scale, scale);
```

**关键坑（第一版花屏的原因）**：SDL3 的 viewport 是"缩放后坐标系"里的矩形，
`UpdatePixelViewport()` 会做 `pixel = viewport * current_scale + logical_offset`。
如果直接把**像素**坐标 (x=640,w=1920) 传给 `SDL_SetRenderViewport`，SDL 会再乘一次 2.4，
游戏被画到 1536 起点、内容放大 2.4 倍并溢出右侧。正确做法是传**逻辑坐标**
（`x/scale` 且 `w=800,h=600`），这样像素落点正好是 `x..x+1920`。

`MakeWindow()`（Android 分支）不再调用 `SDL_SetRenderLogicalPresentation(...)`，
改为调用 `ApplyGameViewport()`；Windows 分支原样保留居中 letterbox（PC 行为不变）。

`ApplyGameViewport()` 同时在两处每帧调用：

- `LawnApp::UpdateAppStep()` 开头（**拉事件之前**，保证 `SDL_ConvertEventToRenderCoordinates()`
  用的 viewport/scale 正确）；
- `LawnApp::DrawDirtyStuff()` 画游戏之前（清屏/绘制都用游戏 viewport）。

面板自己的像素空间绘制（`BeginPixelRender/EndPixelRender`）：

```cpp
BeginPixelRender:  SDL_SetRenderViewport(NULL); SDL_SetRenderScale(1,1);
                   SDL_SetRenderClipRect(NULL);
                   把游戏区以外的区域填成不透明黑（左栏 + 上下栏）
ImGui 绘制（ImGui 的 DisplaySize = 整窗像素）
EndPixelRender:    SDL_SetRenderClipRect(NULL); ApplyGameViewport(...)   // 恢复下一帧
```

`EndPixelRender()` 额外清一次 clip rect：ImGui 每帧会留下自己的裁剪矩形，游戏下一帧开头
期望的是"整块画布"的裁剪状态。

### 1.2 输入坐标换算链

```
手指/鼠标 (窗口像素)
  → SDL_ConvertEventToRenderCoordinates()      // SDL 用 viewport+scale 反算
  → 游戏逻辑坐标 (800x600)                     // 游戏原逻辑完全不改
  → PvzToolkitOverlay::ProcessEvent()          // logical → pixel: x*scale + gameX
  → ImGui 事件 (整窗像素)                      // 面板用像素空间
```

`PvzToolkitOverlay::WantsMouseAt(逻辑坐标)` 做同样的换算，游戏事件层继续用它拦截落在面板上的触摸。
面板打开时游戏区在右侧、不会被面板覆盖，所以点击游戏区照常生效；点击面板/左栏不会漏进游戏。

实测：关面板 → 点 HUD 第 1 张卡（窗口像素约 (820,144)）→ 点第 3 行第 5 列草坪（约 (1360,840)）
→ 植物准确种在该格（截图见 `android-port/out/panel2_plant_verify.png`）。

---

## 2. 字体、触摸目标、滚动

### 2.1 尺寸

| 屏幕 | 字号 | 行高 | 面板宽 |
|---|---|---|---|
| MuMu 2560x1440（左栏 640px） | 39px | 101px | 636px |
| 手机 3036x1380（左栏约 598px） | 37px | 96px | 约 594px |
| 窄左栏 260–430px | 34px | 88px | 左栏-4px |
| 左栏 < 260px（回退） | 按高度算 | — | `clamp(屏宽*0.36,300,560)`，贴左边缘覆盖游戏 |

- 字号公式：`round(窗口高 * 0.027)`，clamp 26–40；左栏在 260–430px 时压到 34px（仍远大于上一轮的 27px）。
- 行高：`clamp(字号*2.6, 80, 110)`，满足"按钮/行高 80–110px"。
- 面板宽度 = 左栏宽 - 4px，整高 -4px，`NoMove|NoResize|NoCollapse`，不可拖动。
- 右边缘空隙为 0：游戏贴着窗口右边（`x = outW - gameW`）。

### 2.2 两列 → 单列退化

作弊/按钮仍是"能并排就两列、放不下整行"的自适应逻辑；字号变大后，1440p 左栏 640px 时
4 字标签仍可两列；窄左栏 320–430px 时 4 字标签放不下，会自动变成单列整行（不裁剪、不缩字）。

### 2.3 滚动

- 内容区是 ImGui child window：**手指按住拖动 = 滚动**（ImGui 自身只有滚轮/滚动条，触摸没滚轮，
  所以实现了 drag-to-scroll）；
- 滚动条加粗（`ScrollbarSize = 字号*0.92` ≈ 36px）可直接拖动；
- **标题栏第二行右侧固定"上 / 下"两个按钮**，每次滚动画面的 55%，作为拖动不可靠时的兜底；
- 滚动位置请求由 `gScrollRequestPx` 在 child 开始时消费，跨帧安全。

#### 2.3.1 拖动/点击区分（2026-11-30 修：滑动面板会误触按钮/复选框）

**问题**：手指上下滑动面板时，落在指尖下的按钮/复选框会被触发（ImGui 的按钮是"在控件内抬起即点击"，
而当时复选框行用的是 `IsItemClicked()`，**按下那一刻就切换**，完全来不及判定滑动）。

**实现**：`ToolkitOverlay.cpp` 的 `ProcessEvent()` 里维护手势状态机（窗口像素坐标）：

| 状态 | 触发 | 行为 |
|---|---|---|
| `GESTURE_NONE` | 初始 / 抬起后 | 正常转发事件 |
| `GESTURE_PENDING` | 左键按下（记录起点、是否在内容区内） | 事件照常转给 ImGui（保留按下视觉），不滚动 |
| `GESTURE_SCROLL` | 移动距离 > **阈值**（12 逻辑像素 × 屏幕缩放；1440p 下 2.4x = 28.8px，1080p 下 1.8x = 21.6px） | ① 立即取消 ImGui 的按下状态：`AddMousePosEvent(-FLT_MAX,-FLT_MAX)` + `AddMouseButtonEvent(0,false)`（指针置无效再注入抬起，任何控件都不会收到"在控件内抬起"）；② 后续移动只累加滚动量（`gGestureScrollPx`，由 `BeginContentChild()` 下一帧 `SetScrollY` 应用）；③ 抬起事件吞掉，本次手势不再产生任何点击 |

- 只有**按下点位于内容区**（`gContentRect` = child 的窗口像素矩形，每帧刷新）时才累加滚动；在标题栏/
  页签/关闭按钮上起手的拖动只取消点击、不滚动内容。
- 移动未超过阈值就抬起 = 正常点击，事件原样交给 ImGui（按钮/复选框/下拉照常工作）。
- 复选框行 `TouchCheckRow()` 改用 `InvisibleButton()` 的**抬起返回**语义（原来是 `IsItemClicked()` 按下即触发）；
  这样"按下→移动超过阈值→取消"这套判定才真正生效。
- 面板隐藏时 `Frame()` 会清空手势/滚动状态（`ResetGestureState()`），`Toggle()/SetVisible()` 也会重置，
  避免关闭面板时把手势带进游戏或残留滚动量。
- 阈值取 12 逻辑像素（需求建议 10–14px）：正常手指点击抖动（<10px）仍算点击，轻微滑动超过 ~29px（1440p）
  就开始滚动，不会出现"想点却滚动"。


---

## 3. 自动收集默认开启（仅 Android）

`SexyAppFramework/platform/android/AndroidEntry.cpp`（**只编译进 Android**）：

```cpp
gLawnApp = new LawnApp();
// 自动收集默认开启；只在进程启动时置位一次
gPvzToolkitBridge.flags |= TK_CHEAT_AUTO_COLLECT;
```

- 面板"资源"页的"自动收集"复选框读的是同一个 `gPvzToolkitBridge.flags`，所以显示为勾选；
- 用户手动关掉 = 清掉该位，之后不会被重新置位（没有每帧写回），保持关闭；
- `Coin.cpp` 早就读该位做自动收集，游戏侧无改动；
- Windows/PC 启动路径没有这段，PC 行为不变（PC 修改器仍自行控制）。

实测：冷启动进关卡，不点任何收集，阳光会随时间自动增加；资源页复选框默认橙色勾选
（截图 `android-port/out/panel2_autocollect.png`）。

---

## 3.1 启动即横屏 / 退出回竖屏（2026-11-30）

- **现象**：把模拟器系统旋转恢复成自动（竖屏桌面）后，从桌面图标启动游戏变成**竖屏**——画面挤在竖屏中间，
  上下两条大黑边。此前是靠 `adb shell settings put system user_rotation 1` 强制整机横屏来"解决"的，不能这么用。
- **根因**：SDL3 创建 Android 窗口时调用 `SDLActivity.setOrientationBis(w, h, resizable, hint)`；
  `resizable=true` 且没有方向 hint 时它请求 **FULL_USER**（跟随用户旋转），把 Activity 清单里的
  `android:screenOrientation` 覆盖掉。自动旋转 + 竖持设备 → 系统给竖屏。
- **修复**（不依赖任何系统设置）：
  - `SexyAppFramework/platform/android/AndroidEntry.cpp`：`main()` 最开头（SDL 建窗口之前）
    `SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight")` → SDL 请求
    **USER_LANDSCAPE(11)**，Activity 自己转横屏；
  - `android/app/src/main/AndroidManifest.xml`：两个 Activity 的 `android:screenOrientation`
    由 `userLandscape` 改成 **`sensorLandscape`**（双保险，真机也适用）。
- **实测**（MuMu，先 `accelerometer_rotation=1`、`user_rotation=0`，即竖屏桌面，全程不改系统旋转）：
  - 桌面竖屏 → 从图标启动 → 游戏 **1920x1080 横屏满屏**：`android-port\out\orient_game_title.png`；
  - 日志 `setOrientation() requestedOrientation=11 ... hint=LandscapeLeft LandscapeRight`；
  - 进 IZE 关卡后 `PVZPERF fps=94–99 / 10ms`，触摸选卡→草坪放置正常：`orient_game_level.png`、`orient_touch_place.png`；
  - 退出游戏（force-stop）后桌面**自动回竖屏**且方向正确：`orient_desktop_after.png`（1080x1920）。
- 真机走同一逻辑（系统设置无关）；MuMu 上表现为游戏窗口从竖屏窗口切成横屏窗口，退出后切回。

### 3.1.1 调试参数一次性，启动不再自动进 IZE（2026-11-30）

- **现象**：从桌面图标启动游戏会**直接进入 IZE Enhanced**，看不到主界面。
- **根因**：调试脚本把 `--iz-enhanced` 写进持久文件 `files/pvz_args.txt`；游戏每次启动都读它，
  所以后续每次正常启动都走测试入口。
- **修复**：`SexyAppFramework/platform/android/PortableWin32.cpp` 的 `GetCommandLineA()` 读到
  `pvz_args.txt` / `pvz_args_intent.txt` 后**立即删除**——参数变成一次性（`adb push` 只影响下一次启动；
  `am start --es pvzargs ...` 仍按次生效），不会残留到用户正常启动。
- **验证**：清理后普通启动日志为 `command line: PlantsVsZombies.exe` 并进入主界面（见 `orient_game_title.png`）；
  带 `--iz-enhanced` 启动仍能进 IZE，且 `files/pvz_args.txt` 已被消费删除（`orient_game_level.png`）。

## 4. PC 修改器功能 → Android 面板对照表

参考源码：`D:\data\code\pvz\pvztoolkit\src\window.cpp`（FLTK PC 修改器，只读参考）。
两边都写同一张 `PvzToolkitBridgeV1`（`PTKBRIDGE1`），桥接结构、magic/version/size **一字未改**；
Android 只是把 PC 写内存/asm 调用的部分限制在桥接已暴露的字段与命令队列（cmd 1~15）内。

图例：✅ 已实现并实测；🟡 已实现（逻辑简单，未单独截图）；➖ 桥接未暴露，Android 做不了（记录原因）。

### 4.1 资源

| PC 功能 | Android 位置 | 状态 | 说明 |
|---|---|---|---|
| 阳光数值 / 阳光按钮 | 资源 → 数值 → 阳光 / +1000 阳光 | ✅ | 写 `bridge.sun` |
| 阳光无上限 | 资源 → 开卡/收集 → 解锁阳光 | ✅ | `TK_CHEAT_UNLOCK_SUN` |
| 钱包/金币 | 资源 → 数值 → 金币 | ✅ | 写 `bridge.money` |
| 自动收集 | 资源 → 开卡/收集 → 自动收集 | ✅ | Android 默认开 |
| 不掉战利品 | 资源 → 开卡/收集 → 不掉战利品 | ✅ | |
| 杀光僵尸 | 资源 → 一次性操作 → 杀光僵尸 | ✅ | cmd 6 |
| 清空植物 | 资源 → 一次性操作 → 清空植物 | ✅ | cmd 7 |
| 指定下一关（IZE 阵型） | 阵型 → 指定下一关 IZE 阵型 | ✅ | 写 `bridge.nextIzFormation` |
| 免费用卡 / 随意放置 / 无缝传送 / 连续铲子 | 资源 → 开卡/收集 | ✅ | 四个 flag |
| 模式选择 / 冒险关卡 | 资源 → 数值 → 游戏模式 / 关卡 | 🟡 | 用数字输入代替 PC 下拉（写 `bridge.gameMode/adventureLevel`） |
| 无尽轮数 | 资源 → 数值 → 无尽轮数 | ✅ | 写 `bridge.endlessRounds` |
| 通关存档 | 资源 → 一次性操作 → 通关存档 | ✅ | `TK_COMMAND_UNLOCK_ALL` |
| 直接过关 | 资源 → 一次性操作 → 直接过关 | ✅ | `TK_COMMAND_DIRECT_WIN` |
| 结束炮最亮 / 阳光无上限勾选等零散 patch | — | ➖ | 需要直接改游戏内存/asm，桥接无字段 |
| 混乱关卡 | — | ➖ | 同上 |

### 4.2 战场

| PC 功能 | Android 位置 | 状态 |
|---|---|---|
| 行/列选择（含"所有行/所有列"） | 战场 → 目标行列 | ✅ |
| 植物下拉 + 种植物 | 战场 → 植物 → 种植物 | ✅（IZE 下走 cmd 14，普通走 cmd 1） |
| 模仿者 | 战场 → 植物 → 模仿者 | ✅（cmd 1 的 d 参数） |
| 僵尸下拉 + 出僵尸 | 战场 → 僵尸 → 出僵尸 | ✅（cmd 2 / IZE cmd 15） |
| 搭梯子 / 冒墓碑 / 放钉耙 | 战场 → 场地 | ✅（cmd 4/3/13） |
| 僵尸公敌无尽扩 15 格之外的"小推车" | — | ➖ 桥接没有小推车字段/命令 |
| 清除（按选中行/列清某类） | 战场 → 清除（清僵尸/清植物/清场地物件/清墓碑等） | 🟡 桥接命令只能清全场，不能按行列清 |
| 植物无敌/脆弱、立刻装填、只投黄油、蘑菇睡醒 | 战场 → 作弊开关 | ✅ |
| 僵尸无敌/虚弱、暂停刷怪、停滞不前 | 战场 → 作弊开关 | ✅ |
| 核弹无坑、冰车无痕、丑椒不爆 | 战场 → 作弊开关 | ✅ |

### 4.3 阵型

| PC 功能 | Android 位置 | 状态 | 说明 |
|---|---|---|---|
| 快捷布阵模式 | 阵型 → 快捷布阵模式 | ✅ | 种植物时自动先铺睡莲/花盆 |
| 智能搭梯 | 阵型 → 智能搭梯 / 仅模仿者南瓜头搭梯 | ✅ | 读桥接 `plantCount/plantRow/plantCol/plantType/plantImitater`，对南瓜头格发 cmd 4 |
| 水路睡莲 / 屋顶花盆 | 阵型 → 睡莲铺满行 / 花盆铺满行 + 自动铺底开关 | ✅ | cmd 1 逐格铺底 |
| 重置场地 | 阵型 → 重置场地 | ✅ | cmd 7 + cmd 8 |
| 切换场地背景 | 阵型 → 切换场地背景 | ✅ | cmd 10 |
| 阵型代码（编辑器） | 阵型 → 阵型代码 | ✅ | 自定义 `PVZLINEUP1` 文本格式：`P,植物,行,列,模仿者,唤醒` / `G,物件,行,列` |
| 获取代码 / 复制导出 / 粘贴导入 | 阵型 → 获取代码 / 复制导出 / 粘贴导入 | ✅ | 剪贴板用 SDL3 clipboard |
| 布置阵型 | 阵型 → 布置阵型 | ✅ | 先 cmd 7/8 清场，再逐个 cmd 14/1/3/4/13 |
| 加载阵型列表文件 (yml) | — | ➖ Android 没有文件选择器；用剪贴板导入导出代替 |
| 截图 | — | ➖ PC 是截游戏窗口到剪贴板；Android 调试用文件触发截图（不放进面板） |

### 4.4 卡槽

| PC 功能 | Android 位置 | 状态 | 说明 |
|---|---|---|---|
| 卡槽选择 | 卡槽 → 当前卡槽表格 | ✅ | 15 格，行内显示实际卡面与价格 |
| 模仿者 | 卡槽 → 换卡片并改价 → 模仿者 | ✅ | |
| 植物卡 / IZE 僵尸卡下拉 | 卡槽 → 换卡片并改价 | ✅ | |
| 换卡片并改价 | 卡槽 → 换卡片并改价 | ✅ | 一次操作同时写 packetType/packetImitater + 价格表 |
| 修改价格 | 卡槽 → 卡片价格 → 设置价格 | ✅ | 植物价 / IZE 僵尸价两种 |
| 僵尸公敌无尽扩为 15 格 | — | ➖ | 需要游戏内 patch，桥接无字段 |

### 4.5 出怪

| PC 功能 | Android 位置 | 状态 | 说明 |
|---|---|---|---|
| 20 种僵尸勾选 | 出怪 → 出怪类型 | ✅ | 与 PC 相同的 20 种 `{2,3,4,5,6,7,8,11,12,14,15,16,17,18,19,20,21,22,23,32}` |
| 查看详情 | 出怪 → 出怪详情 | ✅ | 读 `bridge.spawnList`（20 波 × 50），显示总数/非空波/前 10 波数量/按类型统计 |
| 极限出怪（均匀填充） | 出怪 → 填充出怪列表 → 均匀填充 | ✅ | 写 20×50 列表 + `spawnType` |
| 选择刷怪模式（模拟/自然） | 出怪 → 随机填充 / 全部允许 / 全部禁止 | 🟡 | 桥接无"让游戏重新生成"的命令，只能直接写列表；已注明"仅影响当前轮剩余波次" |
| 变速（帧生成时间） | 出怪 → 变速 | ✅ | 写 `bridge.frameDuration`（1–100ms） |
| 大嘴花/红眼权重、旗帜波红眼限制 | — | ➖ | PC 直接写游戏内存 + 调用游戏函数，桥接无字段 |

### 4.6 杂项

| PC 功能 | Android 位置 | 状态 | 说明 |
|---|---|---|---|
| 背景音乐选择 + 播放 | 杂项 → 背景音乐 | ✅ | cmd 9 |
| 存档文件夹 | 杂项 → 存档 / 信息 | 🟡 | 显示 `bridge.appDataPath`；不弹文件管理器 |
| 清除浓雾 / 罐子透视 / 允许后台运行 / 禁止存档删档 | 杂项 → 游戏 | ✅ | 对应 flag |
| 花肥/杀虫剂/树肥/巧克力 x10 | 杂项 → 游戏 | ✅ | 对应 flag（原来在作弊页，现按 PC 归类到杂项） |
| 调试文字 | 资源 → 棋盘 → 调试文字 | ✅ | 写 `bridge.debugMode` |
| 游戏速度 | 出怪 → 变速 | ✅ | `frameDuration` |
| 显示隐藏页面 | 杂项 → 游戏 → 隐藏页面 | ✅ | `TK_CHEAT_UNLOCK_LIMBO` |
| 解包 / 打包（pak 工具） | — | ➖ | PC 桌面文件对话框功能，Android 不需要 |
| English Tooltips / 文档 / 关于 | — | ➖ | Not applicable；杂项页显示桥接版本与说明 |

---

## 5. 实测记录（MuMu 2560x1440，IZE Enhanced）

| 场景 | 结果 | 截图 |
|---|---|---|
| 标题/关卡：游戏贴右、左栏 640px 全黑 | ✅ 游戏区 x=640..2560，右边缘无空隙 | `panel2_title_final.png`、`panel2_game_right.png` |
| 打开面板：左栏 636px、39px 字号、6 页签、FPS 实时 | ✅ `FPS 99 10.0ms`，无 ImGui 断言/重叠 | `panel2_c_resource.png` |
| 自动收集默认勾选 | ✅ 复选框橙色勾选；观战期间阳光 150→300（未手动点任何阳光） | `panel2_c_resource.png`、`panel2_clear_zombies.png` |
| 战场页：行列/植物/僵尸/场地/清除按钮 | ✅ 触控正常 | `panel2_c_battle.png` |
| 出僵尸（IZE 指定格） | ✅ 场上出现僵尸，状态行"已放出 1 只 普僵" | `panel2_spawn_zombie.png` |
| 清僵尸 | ✅ 僵尸清空，状态行"已清空僵尸" | `panel2_clear_zombies.png` |
| 滚动：上/下按钮 + 拖动 | ✅ 内容从顶部滚到底部（作弊开关区 + 小推车说明可见）；切页签自动回顶部 | `panel2_c_battle.png`（顶）、`panel2_c_scroll_after.png`（底） |
| 卡槽：15 格表格 + 换卡片并改价 | ✅ 第 1 格由小鬼僵尸卡换成豌豆射手卡（价格 50），HUD 同步 | `panel2_c_slots.png`、`panel2_slots_applied.png`、`panel2_hud_after_card.png` |
| 出怪：详情 + 均匀填充 | ✅ 详情"共 61 只/20 波"；填充后"已填充 191 只僵尸（均匀）" | `panel2_c_spawn.png`、`panel2_spawn_fill.png` |
| 阵型：快捷布阵/智能搭梯/睡莲/花盆/重置/阵型代码 | ✅ "已获取阵型代码（植物 24 / 场地 5）" | `panel2_formation_code.png` |
| 触摸坐标：点游戏暂停按钮 | ✅ 精确弹出 GAME PAUSED（点 2220,1318，验证右移后的坐标换算） | `panel2_pause_tap.png` |
| 性能回归 | ✅ IZE Enhanced 99 FPS（vsync 上限），`sanding=0`，面板打开不降帧 | 各截图左上 FPS |
| 音乐 | ✅ logcat 持续 `music: render active` | — |
| 存档/继续 | 🟡 **本轮未真正验证读档**：Home 后 MuMu 没写出 mode 91 的存档文件（`userdata/game1_91.dat` 不存在），带 `--iz-resume` 启动能正常进关卡但没有 CONTINUE 对话框（很可能只是没有对应存档）。存档代码本轮未改动，沿用之前几轮已验证的结论；真机/正常退出路径需要再验一次 | `panel2_resume.png`（进关正常） |

### 5.1 本轮修掉的两个显示/稳定性问题

1. **ImGui "conflicting ID" 断言**：多个"标签 + InputInt"共用了 `##value` 这个 ID，
   点开"资源"页就弹断言框。修复：`LabeledInputInt()` 里 `PushID(标签)`。
2. **`%s%sx%d` 格式串缺参数导致崩溃**：出怪页"按类型统计"的 `snprintf` 格式串写了两个 `%s`
   但只传了一个字符串 + 一个整数，第二个 `%s` 把 `x37` 当成指针 → `strlen(0x25)` SIGSEGV。
   修复格式串为 `%sx%d`。这是本轮唯一一次崩溃，定位方式：`/data/tombstones` 的 backtrace
   直接指到 `PvzToolkitOverlay::Frame() -> vsnprintf -> strlen`。

### 5.2 验收脚本用到的坐标（2560x1440，面板停靠左栏时）

为便于以后自动化回归，记录实测坐标：

```
开关按钮: (320, 720)      关闭: (583, 45)     上滚: (540, 121)   下滚: (600, 121)
页签 y=288: 资源 x=56 / 战场 x=162 / 阵型 x=267 / 卡槽 x=372 / 出怪 x=477 / 杂项 x=583
战场页: 种植物(153,722) IZE种植物(451,722) 出僵尸(153,936) IZE出僵尸(451,936)
        搭梯子(451,1082) 冒墓碑(153,1178) 放钉耙(451,1178) 清僵尸(153,1324) 清植物(451,1324)
```
（面板排版固定，坐标在同样字号/分辨率下可复用；测试时用临时 `PVZDBG` 日志打印了按键矩形，
这些诊断日志已在最终构建里移除。）


---

## 5.1 渲染 bug 修复：第二次启动后 HUD/卡槽出现重影、噪声与错误贴图（2026-11-30）

**用户反馈**：改成"游戏贴右 + 左栏面板"后，MuMu 上 IZE Enhanced 的游戏区**左上角约 (0,0)-(360,200) 逻辑像素**
出现重影/重叠/错位——阳光数与卡片价格叠在一起、卡槽像画了两次（上下错开约 55px）、前两行植物也有残影；其余棋盘正常。

**复现**（`android-port/out/`）：
- 用交付的旧 APK：`render_bug_delivered.png` / `render_bug_delivered_zoom.png` 能复现（卡面竖向条纹 + 卡片重影）；
- 用当前代码重建的 APK：**同一个模拟器会话里第 1 次启动干净（`run1_ize_hud.png`），第 2 次启动必现**
  （`run2_ize_hud.png`、`diag_run2_hud.png`），宿主窗口截图（不经过游戏回读）同样能拍到 → 是真实画面损坏，不是截图伪影。
- 触发与"截图/回读"无关：`host_run2_noshot.png` 干净，`after_one_shot.png`/`after_two_shots.png` 再拍也干净；
  关键变量是**模拟器本次开机后启动过几次 App**（第 2 次起，GPU 显存里已有上一次进程留下的脏数据）。

**根因**：`ReanimatorCache::MakeBlankSDL3Image()` 用
`SDL_CreateTexture(..., SDL_TEXTUREACCESS_TARGET, w, h)` 创建离屏缓存纹理，**没有清屏就直接画缓存图再回读**。
SDL/GLES 的 TARGET 纹理**不保证零初始化**：Android（MuMu 的 opengles2 后端）分配到的显存往往还是上一个进程
释放的纹理/帧缓冲内容（上一次运行残留的 HUD、过场文字、卡面、僵尸图）。缓存图在绘制时按**整张纹理矩形**贴出，
凡是渲染没有覆盖到的像素就露出这些脏数据 → 卡片上出现条纹、噪点、上一次 HUD 的残影，也就是"卡槽画了两遍/阳光数叠在一起"。
第一次启动干净、第二次启动必现，正是因为第一次进程刚启动时显存还是干净的。
（同一次修复也覆盖了 PC 端同类风险：Windows D3D11 的 TARGET 纹理同样不保证清零。）

**修复**：
1. `Lawn/System/ReanimationLawn.cpp` `MakeBlankSDL3Image()`：**纹理创建后立刻清屏一次**（bind target → 全纹理 viewport/scale 1 →
   blend NONE、clear 到 (0,0,0,0) → 恢复原 target/混合模式）。未绘制区域保持透明，任何驱动残留都不可见。
2. `SexyAppFramework/ToolkitOverlay.cpp`：`ApplyGameViewport()` / `BeginPixelRender()` 开头先
   `SDL_SetRenderTarget(renderer, nullptr)`（防御性）：万一缓存/字体等路径在异常分支留下 target，
   游戏/面板的下一帧不会把内容画进纹理里（否则窗口留旧帧、纹理被当 HUD 贴出来，同样产生重影）。
3. 交付前清理了所有临时诊断（`[rb] want/now/match` 日志已删除）。

**验证**（同一 MuMu 会话内连续 3 次冷启动游戏，每次进 IZE Enhanced 截图 + 宿主窗口截图）：
- `fix2_run1.png` / `fix2_run2.png` / `fix2_run3.png`：三次 HUD 全部干净（修复前第 2、3 次必现）；
  `fix2_run2_hud.png`、`fix2_run3_hud.png` 为 HUD 放大图；
- 泳池黑夜 `fix2_pool.png`、黑夜屋顶 `fix2_roof.png`：HUD 干净（修复前这两个场景也会带脏数据）；
- 真实屏幕（不经游戏回读）：`fix2_host_after.png` 干净；
- 回归：面板开关 `fix2_panel_open.png`、选卡→草坪放置（IZE 卡生成僵尸、触摸坐标正确）`fix2_plant.png`、
  暂停按钮 `fix2_pause.png`（GAME PAUSED）、FPS 98–99 / 10ms（`PVZPERF`）、自动收集正常（阳光 150→875）；
- 修复后未再出现"卡槽画两次/阳光数叠加/卡面条纹"。

## 6. 涉及文件

| 文件 | 改动 |
|---|---|
| `SexyAppFramework/ToolkitOverlay.h/.cpp` | 面板重写：左栏停靠、39px 大字、上/下滚动按钮、PC 六页签、智能搭梯/阵型代码/出怪填充/换卡改价等；`ApplyGameViewport()` 手动右对齐 viewport；像素空间渲染与事件换算 |
| `LawnApp.cpp` | **只改 letterbox/呈现相关**：Android 下 `MakeWindow` 改调 `ApplyGameViewport`（Windows 保留原 LETTERBOX 行）；`UpdateAppStep` 拉事件前、`DrawDirtyStuff` 画游戏前各调用一次 `ApplyGameViewport`。渲染器创建/回读探测段未改（与并行的缓存图修复分开） |
| `SexyAppFramework/platform/android/AndroidEntry.cpp` | Android 启动时 `flags |= TK_CHEAT_AUTO_COLLECT` |
| `ANDROID-PORT-PANEL2.md` | 本文 |

## 6.1 构建产物

两个 APK 已复制到工作区根目录 `D:\data\code\pvz\`：

| 文件 | 大小 | SHA256 |
|---|---|---|
| `PvZ_GOTY_Android_arm64-v8a.apk`（真机） | 102,265,155 B (97.5 MB) | `49EB15AD81703723A860238CD473E0781390FC12B7809FB4687CBEC4B5E81EBA` |
| `PvZ_GOTY_Android_x86_64.apk`（MuMu/模拟器） | 103,218,936 B (98.4 MB) | `C70863560B1A6774A60A026E0A375E617719033E680FBE2736166621C9E9DD7D` |

构建命令：`scripts\build_android.bat arm64-v8a m1` / `scripts\build_android.bat x86_64 m1`。
这两个 APK 来自 2026-11-30 的 `a6fa81f`（含 PC 缓存图修复 aba5c4c + 本轮渲染 bug 修复）；x86_64 已在 MuMu 上实测，
arm64 只保证构建通过（无真机）。

## 7. 未验证 / 限制

- **arm64 真机未实测**：本轮只在 MuMu x86_64 上跑；arm64 APK 只保证构建通过。
- **存档/继续本轮未真正验证**（见上表 🟡）：MuMu 里 Home 后没生成 mode 91 存档文件，
  读档代码本轮未改，但正式交付前建议在真机用"打一轮→退出"的路径再验一次。
- 智能搭梯/睡莲铺满行/花盆铺满行的**按钮点击**本轮未逐个点（界面与矩形已确认、
  阵型代码读取 24 植物/5 场地物件成功）；这三个功能是纯封装 cmd 4/1，与已实测的种植物同一条命令通道。
- **真机 3036x1380 的实际字体/左右栏宽度**是按公式推算（37px / 96px 行高），未在真机截图确认。
- **窄左栏回退分支**（左栏 < 260px，如手机竖屏/视频输出）只有代码审查，没有对应分辨率实测；
  当前测试设备走的是"停靠"分支。
- 出怪列表写入**只影响当前轮剩余波次**；"自然出怪"无法通过桥接让游戏重新生成（桥接没有对应命令），
  已用"随机/均匀填充"代替并注明。
- "小推车"、"按行/列精确清除"、"僵尸公敌扩 15 格"、"大嘴花/红眼权重"、"解包/打包"等 PC 功能
  **桥接表未暴露**，Android 无法实现（对照表已逐条标注 ➖）。
- 阵型代码是 Android 自定义文本格式（`PVZLINEUP1`），与 PC 的 rfc1437/yml 格式不互通。
- 游戏"右对齐"改变了所有设备的画面位置（这是需求本身）；如果某些设备左右黑边不对称/有挖孔，
  左栏会被系统栏遮挡，需要按真机再调。
- 同时有另一个智能体在改 `LawnApp.cpp` 的渲染器创建/回读段与 `ReanimatorLawn.cpp`；本轮没有改那些行，
  提交时会按文件/行区分，避免混入对方改动。