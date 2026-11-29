# 修复：IZE 蹦极卡空白 / 幽灵图偏移 / 倭瓜两种压扁不显示（PC 1.32）

日期：2026-11-30
现场：某台 4K（3840×2160，Windows 缩放 175%，副屏 4K 150%）全新安装的机器，
`renderer.txt` = `direct3d11`（回读本身支持）。症状：

1. IZE 增强里**蹦极僵尸卡片空白**（放出来时的预览幽灵图也不对/太靠上被裁掉）；
2. **倭瓜僵尸砸扁植物**、**倭瓜砸扁僵尸**两种压扁**都不显示**；
3. 其它僵尸卡/植物卡正常。

本机（2560×1440，`cache_scale=2.4`）实测复现到了"蹦极卡只露出脚/几乎空白、
幽灵图偏上"的现象；4K 机器的纹理创建失败路径用环境变量模拟复现，详见下文。

---

## 一、根因（两条独立问题叠加）

### 1. 蹦极卡图布局回归（所有机器都有，与分辨率无关）

`Lawn/System/ReanimationLawn.cpp` 的 `MakeCachedZombieFrame` 在 `ded7396`
（"IZE enhanced modes, in-game updater, squash visuals..."）里被改成了：
把蹦极本体画在 810 高缓存框的**顶部**、省略绳索，并删掉了
`SeedPacketDrawSeed` 里的 `y -= 180`。但蹦极卡槽/幽灵预览/图鉴的偏移常量
（卡槽 `-180`、光标预览 `-600`、图鉴 `-300`）都是按"本体在 810 框**靠下**
区域（图像 y≈640×scale）"配套调出来的，布局一改：
- 卡槽：本体被画到卡片上方并被 `mClipRect.mY = y+10` 裁掉，卡面上只剩几像素脚，
  看起来就是"空白"；
- 光标/放置预览：本体移到缓存图顶部后，`-600` 会把本体推到屏幕外 → "太靠上/看不见"。

本机（正常机器、正常 scale）旧版截图：`.trash/card_bungee_normal.png`（只露出脚）、
`.trash/base_ize_window.png`。修复后：`.trash/FINAL_bungee_card_zoom.png`
（卡面完整本体）、`.trash/FINAL_bungee_normal_bungee_place.png`（放置幽灵图正常）。

### 2. 高 DPI/高分辨率机器的缓存纹理创建失败（4K 现场）

`GetDisplayScale()` = 显示器高度/600 = 3840×2160 时 **3.6**。旧代码把缓存纹理尺寸
放大了**两次**（调用方先 `maxWidth *= scale`，`MakeBlankSDL3Image` 里再乘一次）：

| 缓存 | 旧纹理尺寸（scale=3.6） | 内存 |
|---|---|---|
| 蹦极卡 200×810 | 2592 × **10497** | ≈108 MB |
| 其它僵尸卡 200×210 | 2592 × 2722 | ≈28 MB |
| 压扁画布 512×512 | 1843 × 1843 | ≈13 MB |

蹦极是唯一一个高度爆表的（10497）：在最大 TARGET 纹理 8192/4096 的显卡/驱动
（或显存紧张的老机器）上 `SDL_CreateTexture` 失败 → 旧代码置 `g_SDLCacheBroken=true`
永久禁用离屏缓存：
- 蹦极卡拿到没有纹理的空图 → **卡片空白**；
- `MakeSquishedZombieFrame` 直接 `return nullptr` → **YE 两种压扁都不显示**；
- 更糟的是置位后 `MakeCachedPlantFrame` 跳过 `SetRenderTarget` 直接往当前目标画
  （等于把植物图画到屏幕上），随后返回空白纹理。

这也解释了"只有蹦极卡空白、其它卡正常"：其它卡纹理尺寸小、创建成功，之后走
"直接返回纹理"的分支仍能显示。

---

## 二、诊断信息（给用户那台机器用）

启动时同目录会生成/追加两个文件（安装目录，即 `PlantsVsZombies.exe` 旁边）：

### `renderer.txt`（每次启动覆盖）

```
renderer=direct3d11
sdl=3.4.0
display_mode=3840x2160 content_scale=1.75
window=800x600 pixels=800x600 output=800x600 logical=800x600
max_texture_size=8192
cache_scale=3.600
readback=ok
readback_probe=surface=16x16 fmt=SDL_PIXELFORMAT_ARGB8888 pitch=64 pixel=37,91,163,201 expected=... OK
cache_diag=cache_diag.txt (最近 3 次启动的详细诊断)
```

### `cache_diag.txt`（追加式，自动保留最近 3 次启动）

每次启动一段，段内有：

- `build=... mode=Debug/Release version=... sdl=...`
- `[probe] renderer=... ok=... detail=...`：启动回读探测结果（含 surface 格式/pitch/像素值）；
  以及按顺序尝试 `direct3d11/opengl/d3d12/software` 的结果（失败时才有候选行）；
- `[display]` / `[window]` / `[renderer]`：显示模式、content_scale（Windows 缩放）、
  缓存倍率、窗口/渲染输出/逻辑尺寸、SDL 最大纹理尺寸；
- `[tex] ...`：TARGET 纹理创建失败/降倍率/倍率受限的详细原因（逻辑尺寸、实际尺寸、
  `SDL_GetError()`、上限）；
- `[readback] ...`：回读探测/首次回读失败原因（纹理尺寸、surface 格式、错误）；
- `[img] zombie=bungee(20) ...`：蹦极缓存图的实际尺寸与最终模式（bits / texture-fallback）；
- `[squish] ...`：压扁快照尺寸、内容包围盒、脚底 y、回读失败时的兜底模式。

**用户回传这两个文件即可定位**（外加 `version.txt`）。

---

## 三、修复方案

### 1. 缓存纹理只放大一次 + 自适应降级（治本，4K 现场）

`MakeBlankSDL3Image` 现在接收**逻辑尺寸**，内部按实际倍率创建：

- 实际倍率 = `min(显示器倍率, 4.0, 渲染器最大纹理尺寸/最大逻辑边)`；
- 若 `SDL_CreateTexture` 仍失败，**逐级减半重试**（最低 0.5），失败原因写入 `cache_diag.txt`；
- 每张缓存图记录创建时实际倍率（`mPlantImageScales/mLawnMowerScales/mZombieImageScales` +
  `SDL3Image::mCacheContentScale`），绘制时按 `显示器倍率/实际倍率` **补偿绘制缩放**
  （不补偿位置），保证高 DPI 下卡图/压扁图尺寸位置与正常机器一致；
- 全部失败才真正无图（并用日志明确记录），不再"一次失败永久空白"。

效果：4K（scale=3.6）下蹦极纹理 720×2916（≈8 MB），
5K/8K/竖屏等极端情况会被倍率上限压到 GPU 可创建范围。

### 2. 恢复蹦极卡图布局（治"空白/太靠上"）

- 缓存图里本体画回 810 高框的靠下区域：`ReanimationInitializeType(40*scale, 640*scale)`，
  即上游"210 高子图贴到 (810-210)×scale + 内部 40×scale"的等价位置（绳索仍省略）；
- 恢复 `SeedPacketDrawSeed` 的 `y -= 180`（卡槽）与 `CursorObject::Draw` 的
  `aOffsetY -= 600`（手持/放置预览），图鉴的 `-300` 本来就是配套的；
- 三处偏移都改为按 `SeedPacketGetLayoutSeedType()` 判断，IZE 植物编号卡同样生效。

### 3. 回读不可用时的可见性兜底（保险）

- `ConvertSDL3ImageToMemoryImage` 回读失败时**不再删图返回空白**：保留渲染好的
  TARGET 纹理（`SDL3Image` 本身就是 `MemoryImage` 子类，绘制方走 `GetTexture` 正常显示），
  并只记录一次失败原因；
- `MakeSquishedZombieFrame` 回读不可用时返回**未压扁的静态快照纹理**，标记
  `mCacheSquishDrawFallback/mCacheSquishFeetY`；`Zombie::Draw` 用**纵向压缩到 1/4 的绘制矩形**
  画出压扁效果（脚底轴 = 快照里 `m12 + 120*m11`，与正常路径的像素压缩观感一致）。
  **仍是"静态快照纹理缩放"，不是被否决的"缩放活体动画"方案**，且只在回读异常的机器上启用；
- 纹理创建失败时 `MakeCached*Frame` 返回 `nullptr` 且不再重试（绘制方跳过并留日志），
  不会每帧反复创建。

### 4. 启动回读探测 + 后端自动回退

`LawnApp::MakeWindow` 建好渲染器后（PC，不动 Android/letterbox 逻辑）：

1. 用 16×16 TARGET 纹理做"清屏→`SDL_RenderReadPixels`→校验颜色"探测；
2. 失败（且非 `PVZ_FORCE_NO_READBACK` 测试开关）时按顺序尝试
   `direct3d11 → opengl → d3d12 → software`，选第一个探测通过的后端；
3. 全部失败则按"回读不可用"进入上面的兜底路径；
4. 结果写 `renderer.txt` / `cache_diag.txt`。

### 5. 统一显示器倍率

新增 `ReanimatorCacheGetDisplayScale()`：缓存图生成、卡片绘制、割草机、图鉴、
恐惧罐等所有"除以显示器倍率"的地方统一调用（原来各处各自
`SDL_GetCurrentDisplayMode()->h/600`），避免高 DPI 下生成与绘制倍率不一致。

### 测试开关（不影响正常玩家）

| 环境变量 | 作用 |
|---|---|
| `PVZ_FORCE_DISPLAY_SCALE=3.6` | 本机模拟 4K/高 DPI 机器的缓存倍率 |
| `PVZ_FORCE_NO_READBACK=1` | 强制"回读不可用"，走纹理直接绘制 + 压扁压缩兜底 |
| `PVZ_FORCE_MAX_TEX_SIZE=2048` | 模拟老显卡/驱动 TARGET 纹理上限 |
| `PVZ_FORCE_TEX_FAIL=1` | 模拟 TARGET 纹理创建失败（走降倍率重试/失败日志） |

---

## 四、实测证据（本机 Debug 构建，截图在 `D:\data\code\pvz\.trash\`）

复现（修复前，正常 scale=2.4，旧代码）：
- `card_bungee_normal.png`：蹦极卡只剩顶部几像素脚（"空白"）；
- `base_ize_window.png`：IZE 卡槽旧状态；
- 4K 路径用旧代码逻辑推算：蹦极纹理 2592×10497（>8192/4096 上限）→ 创建失败。

修复后：

| 场景 | 截图 |
|---|---|
| 常态（scale=2.4）蹦极卡完整、卡名提示 | `FINAL_bungee_card_zoom.png`、`FINAL_bungee_normal_bungee_hover.png` |
| 常态放置预览幽灵图位置正确 | `FINAL_bungee_normal_bungee_place.png` |
| 模拟 3.6 倍率 + 回读不可用：卡图仍可见（纹理路径） | `FINAL_bungee_noread_bungee_place.png` |
| 模拟 3.6 + 纹理上限 2048：自适应降倍率后卡图正常 | `D_maxt2048_cards.png` |
| 倭瓜砸扁植物（正常回读路径） | `A_normal_client.png`、`A_cards_zoom.png` |
| 倭瓜砸扁僵尸（正常回读路径，压扁快照） | `A2_normal_client.png`、`A2_fb1_compare.png` |
| 回读不可用时僵尸压扁（静态纹理纵向压缩兜底） | `C2_noreadback_client.png`、`C2_fb1.png` |
| 回读不可用时植物压扁（缓存纹理直接绘制） | `C2_noreadback_client.png` 左侧压扁植物 |

压扁相关截图由**临时 Debug 测试钩子**（`PVZ_TEST_SQUISH`：直接调用
`Zombie::Squish()/Plant::Squish()`，并在屏幕右侧空地放出僵尸）触发——与游戏内
"倭瓜/窝瓜僵尸砸中植物"、"窝瓜植物砸中僵尸"走的是**同一入口**；测试钩子只延长了
尸体停留时间便于截图，**提交前已全部删除**（最终 Debug/Release 构建不含任何测试钩子）。
压扁绘制代码与截图中的构建逐字节相同。

最终交付构建（不含测试钩子的 Debug/Release）的实机验证：

- Debug：进 IZE 增强 → 蹦极卡完整、点选后放置预览幽灵图正常（截图见上表 FINAL 系列）、
  连续出怪/换卡无 crash.txt；
- Release（桌面安装包同源构建）：标题 → 解谜模式 → IZE Enhanced 正常进入，
  `renderer.txt`/`cache_diag.txt` 正常生成，`cache_diag` 含
  `version=1.32` 与 `[img] zombie=bungee ... tex=480x1944 readback=bits`，无 crash.txt；
- 打包后的 `dist/pkg/PvZ_GOTY/PlantsVsZombies.exe` 直接启动冒烟通过（诊断文件正常生成）。
  注意：真实玩法里"窝瓜砸扁"的触发依赖关卡随机阵型里有窝瓜/窝瓜僵尸命中，
  本次没有刻意刷到该事件再截图；压扁图案的可见性由上述同一入口的测试钩子截图证明。


`cache_diag.txt` 关键行（Debug，模拟 3.6 + 无回读）：

```
[probe] renderer=direct3d11 ok=1 detail=surface=16x16 fmt=... pixel=37,91,163,201 ... OK
[probe] PVZ_FORCE_NO_READBACK=1: 强制按“回读不可用”处理(测试兜底路径)
[readback] UNAVAILABLE: ... -> 缓存图改为直接返回 TARGET 纹理, 压扁图改用纹理纵向压缩兜底
[display] mode=2560x1440 content_scale=1.25 cache_scale=3.600 ...
[img] zombie=bungee(20) logical=200x810 tex=720x2916 scale=3.600 readback=texture-fallback
[squish] 回读不可用 -> 返回静态快照纹理 tex=1843x1843 scale=3.600 feet=368, 绘制时纵向压缩到 1/4
```

正常状态（本机 direct3d11、scale=2.4）：所有卡片、影响范围外的画面与修复前一致
（改动只影响缓存图尺寸/倍率补偿与蹦极卡布局；对比 `FINAL_bungee_*` 与
`.trash/base_*`、`fix_normal_squish.png`）。

## 五、构建

- Debug：`.trash\build_debug.bat` → `BUILD_EXIT=0`
- Release：`.trash\build_release.bat` → `BUILD_EXIT=0`
- 修改全部在 PC 共用代码里，未使用 Android 专属路径；`LawnApp::MakeWindow` 只新增
  渲染器创建/探测段，未改 Android letterbox / 逻辑呈现代码；`ReanimationLawn.cpp`
  改动对 Android 无害（诊断文件写失败会静默跳过），Android 仍走原有回读路径。
- 提交：`aba5c4c`（master，已 push origin）。

## 六、发布

- 版本：**PC 1.32**（`_deps/VERSION` 1.31 → 1.32，`build_release.sh` 自动升版）
- 产物：
  - `dist/PvZ_GOTY_Setup_1.32.exe`（94.5 MB）与桌面同名安装包
  - `dist/PvZ_GOTY-1.32.zip`（117 MB 更新包）
  - 更新源：`D:\nginx\html\pvz\version.txt` = `1.32`，`PvZ_GOTY-1.32.zip` 已发布
  - 安装目录 `version.txt` = `1.32`（`cache_diag.txt` 的 `version=` 字段即读它）

## 七、未验证项 / 用户侧验证步骤

**未验证项**：无法接触到用户那台 4K 机器，因此"真实 4K + 该显卡驱动"下的最终画面
未直接验证；本机用 `PVZ_FORCE_DISPLAY_SCALE=3.6`（倍率）+
`PVZ_FORCE_MAX_TEX_SIZE=2048/8192`（纹理上限）+ `PVZ_FORCE_NO_READBACK=1`（回读）
分别模拟并验证。Android 构建本次未跑（改动对 Android 无害，但未实测）。
另外：真实玩法里"窝瓜砸扁"的触发是随机的（取决于关卡阵型里有窝瓜/窝瓜僵尸），
本次没有刷到该事件后截图；压扁图案可见性由同一入口的测试钩子截图证明
（钩子已从提交中删除）。

**那台机器仍异常时，请回传**：安装目录下 `renderer.txt`、`cache_diag.txt`、
`version.txt`（三个都是纯文本，直接发文件即可）。

**请用户装 1.32 后这样验证**：

1. 进 IZE 增强，看卡槽蹦极卡（100 阳光那格）是否显示完整蹦极僵尸；点选后看
   光标/放置预览幽灵图位置是否正常；
2. 用倭瓜僵尸砸植物、用倭瓜砸僵尸，确认两种压扁图案都出现；
3. 若仍异常，把上述三个诊断文件发给开发者——`cache_diag.txt` 里已有后端名、
   显示模式/content_scale、缓存倍率、每张缓存图的尺寸与失败原因、回读探测结果，
   可直接定位是"纹理创建失败"还是"回读失败"或其它。
