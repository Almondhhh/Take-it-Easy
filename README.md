# 轻松小厨（Take It Easy）

C++17 and Cocos2d-x 4.0 baseline for the Programming Paradigms course project.
The selected topic is **轻松小厨（Take It Easy）**, inspired by cooperative kitchen
games. The default entry opens five formal TMX maps with character movement,
collision, station interaction, orders, processing, plating, scoring, pause,
and result screens. Songzi's P0 single-player controller supplies the game
state. 旧灰盒不进入正式目标；CSV 解析单元测试仍保留。历史工程归档见[工程审查](docs/ENGINEERING_REVIEW.md)。

正式版提供五关、七种食材与八道菜。每位玩家有九格库存，同一物品每格最多三件；
一次只选中并操作一件，不代表角色所有库存最多一件。另有同屏双人、连击、
动态工位、烘烤、外带及自制关卡试玩。

The current UI uses the bundled Fusion Pixel Font and Cream Cozy Pixel UI art.
The window can be resized or maximized with the standard Windows controls. See
[本轮验收](docs/TEST_REPORT.md)及[答辩索引](docs/FINAL_TECHNICAL_INDEX.md)。

## Locked environment

- Windows 11 x64 host; Win32/x86 game target
- Cocos2d-x 4.0 (`cocos2d-x-4.0`, commit `e3438ed3fd10a304b7ca2cd3dad9b29fead818d2`)
- Visual Studio 2026 Build Tools 18.12.1，MSVC 19.52.37029（工具集 14.52.37025）
- Windows SDK 10.0.26100.0
- CMake 4.3.1 from Visual Studio on the reference machine
- C++17 for team-owned code

Visual Studio 2022 with the v143 desktop C++ workload is also represented by
a CMake preset for teammates who use it. That preset is not validated on the
reference machine because its VS 2022 installation currently lacks the C++
workload.

## First-time setup

完整项目包中的「项目源码」已包含引擎和依赖，直接进入该目录构建，无需下载。
从团队 Git 克隆时（集成后），先初始化引擎子模块并补齐依赖：

```powershell
git clone <repository-url>
cd <repository-directory>
git submodule update --init
powershell -ExecutionPolicy Bypass -File tools/bootstrap-engine.ps1
```

Do not run the engine's Python 2 `setup.py` or `download-deps.py`. The project
bootstrap script installs the exact dependency archive without changing PATH
or the installed Python versions.

## Build with Visual Studio 2026

Use a Developer PowerShell for Visual Studio, then:

```powershell
cmake --preset vs2026 '-DCMAKE_POLICY_VERSION_MINIMUM=3.10'
cmake --build --preset vs2026-debug --parallel 1
ctest --preset vs2026-debug
```

Open `build/vs2026-win32/TakeItEasy.slnx`. Select `TakeItEasy` as
the startup project, set breakpoints, and press F5.

若 `cmake` 不在 PATH，可使用 Visual Studio 安装目录内
`Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/` 的 `cmake.exe`
与 `ctest.exe`。也可运行定位工具的包装脚本：

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Debug
```

For a Release build:

```powershell
cmake --build --preset vs2026-release --parallel 1
ctest --preset vs2026-release
```

## Build with Visual Studio 2022

Install the **Desktop development with C++** workload, then substitute
`vs2022`, `vs2022-debug`, or `vs2022-release` in the commands above.

The Cocos2d-x 4.0 official Windows dependency bundle contains Win32
prebuilt libraries. The presets therefore target Win32 intentionally; do not
change them to x64 unless the team also rebuilds and validates every engine
dependency for x64.

The top-level CMake configuration translates two obsolete `GWL_*` identifiers
to pointer-width-safe `GWLP_*` identifiers while compiling the engine. This
keeps the pinned Cocos2d-x submodule unchanged and the Git worktree clean.

## Portable Windows delivery

构建后运行 `build/vs2026-win32/bin/TakeItEasy/Release/TakeItEasy.exe`（Debug 同理）。
从正式 ZIP 解压后直接运行「Windows_可运行版」里的 `TakeItEasy.exe`。
必须将 EXE、DLL 和 `Resources` 保持同目录。

The game needs its `Resources` directory and runtime DLLs. Package the current
Release output, then build the self-extracting single EXE with PowerShell 7:

```powershell
cmake --build --preset vs2026-release --target restaurant_self_extractor --parallel 1
pwsh -NoProfile -File tools/package-windows.ps1 -PackageName TakeItEasy-20261212-win32
pwsh -NoProfile -File tools/build-single-exe.ps1 -PackageName TakeItEasy-20261212-win32
```

The package script reads the executable subdirectory from the CMake cache.
It creates a portable folder, a ZIP, and, after the final command, a single
`-onefile.exe` under `dist/`. The single EXE expands the ZIP into a temporary
directory, waits for the game to close, then removes that directory. It does
not install or change system settings. Windows 10/11 x64 with an OpenGL capable
graphics driver is expected. The bundle includes the x86 MSVC runtime DLLs.
见[本轮测试报告](docs/TEST_REPORT.md)；旧包见[历史打包记录](docs/PACKAGING_V23.md)。

## Smoke-test controls

The application uses a 1280 x 720 design resolution in a 1024 x 576 window.

- On the main menu, click **新手教学** to practise in the first kitchen with
  the existing salad and fried egg recipes. The two tutorial orders have frozen
  countdowns while station processing still runs. The salad must be retrieved
  and delivered before the fried egg lesson begins; one finished fried egg is
  then delivered at the serving counter. Click **跳过教学** to start level one
  immediately; completing both deliveries also starts level one.
  Return to the main menu and choose **新手教学** to replay it.
- Click **开始游戏**, choose single-player or local co-op, then select any
  of the five levels.
- Move with WASD. Diagonal movement is normalized. Walls, stations, furniture
  and the second level's central island use the TMX `Collision` rectangles.
- Move the mouse over a station to see its Chinese name. Approach any open
  side of its actual footprint to see the translucent **E** cue; walls and
  counters still block interaction.
- E interacts with the selected station. F confirms a recipe on the plating
  counter or stove; R withdraws the latest ingredient from either station. Orders, processing,
  scoring and results use the P0 gameplay controller.
- The seven shelves provide tomato, lettuce, mushroom, egg, milk, bread and
  cheese. Use the cutting board for tomato, lettuce and mushroom only. Place
  chopped tomato plus chopped lettuce on the plating counter for a salad;
  add bread for a vegetable burger. Press F to finish a cold dish, then E to
  collect it. The stove accepts chopped mushroom plus milk for soup; raw egg
  for fried egg; bread plus chopped mushroom plus cheese for pizza; chopped
  mushroom plus egg plus cheese for the baked omelet. Add every required item
  with E, then press F to confirm the complete recipe and start heating. Take the ready
  dish with E before it burns, then deliver it at the serving counter.
- In single-player, main-row **1–9** directly select the centered nine slots;
  left and right arrows also cycle them. In co-op, P1 uses WASD, E/F/R and
  main-row **1–9**; P2 uses the arrow keys, J/K/L and the right-side numeric
  keypad **1–9** (Num Lock recommended). The two nine-slot groups share one row.
  See [co-op controls and checks](docs/B4_COOP.md). Only the selected slot is held by the
  character. The controller owns all item counts, with at most three items
  of the same item ID per slot.
- B4.1 rates both modes identically: zero points earns zero stars, a positive
  score starts at one, half the target (rounded up) earns two, and the target
  earns three (500 / 800 / 650 / 750 / 750). Reaching it does not end a round
  early or gate level selection.
- Processing and burn risk appear as separate bars above the station. The
  Slopbot cooking assets supply ingredient/dish icons and animated effects.
- Escape opens pause controls and help. F3 toggles collision/station debug
  information. F12 captures the current GPU frame to the Cocos writable
  directory (on Windows, usually `%LOCALAPPDATA%\TakeItEasy`).
- The controller mapping is in `docs/INTEGRATION_WITH_SONGZI.md`;
  the earlier graybox notes remain in `docs/GrayboxPrototype.md`.
- See the [current test report](docs/TEST_REPORT.md) for the latest executable
  and captures. Open the five [TMX files](resources/maps/) in Tiled 1.12.2;
  preserve the relative TSX and PNG paths.

## 扩展关卡试玩

- **03 烘焙小馆**：取番茄，先切 2.5 秒，再将切好的番茄放进烘烤台。烤 5 秒后在 7 秒内取回；烧焦可取回但只能丢弃。将烤番茄单独装盘并确认，得到 125 分菜品「烤番茄小碟」；加面包和奶酪再确认，得到 210 分菜品「烤番茄芝士吐司」。确认后要先取走成品，再交对应订单。双人可由 P1 烤、P2 取回并装盘。
- **04 流动厨房**：八道菜、堂食。开局炉灶在右上；20 秒时出现 4 秒预告和目标落点。炉灶在三个安全位置间随机移位；占位超 3 秒则本次取消。变化只影响位置，菜、加工、烧焦时间照常保留；烘烤台固定。
- **05 外带小站**：八道菜均可堂食或外带，烤番茄菜先使用固定烘烤台再装盘。堂食单直接送堂食口；纸袋标记的单把成品放进打包台，2.5 秒后取回，再去外带口。同一道菜可能同时有两种单；试着交换出餐口，确认拒绝时不扣菜、不加分。打包不需要耗材、不会烧焦、不能拆包。外带成功加 25 分，急单倍率不乘这 25 分。双人可由 P1 做菜打包、P2 取包送餐。
- **音效**：出餐 Retro Coin 3，一/二星 Level Passed，三星 Victory Fanfare，零星沿用失败音。结算不播背景音乐；在短曲结束前点击「重新开始」或「主菜单」，旧曲应停止。作者与许可见 [音频来源](resources/assets/audio/LICENSE.txt)。
- **04 人工验收**：从鸡蛋架取鸡蛋，走到炉灶按 E 放入、F 开火。可在 20 秒附近开火，确认切换后新炉灶仍有同一份菜；煎蛋取出后交堂食。下次预警时站进标记，观察等待，再让开；另一次一直占到取消。双人用 P2 占位或到新炉灶按 J 取菜。切好的番茄去固定烘烤台，烤好取出、装盘、交付。暂停后确认时间不走，重开确认炉灶回右上。
- **暂停/重开**：烘烤或打包途中按 Esc，确认加工和订单同步冻结；继续后从原进度恢复。重开后检查工位、两人库存和分数清空。

On the reference VS2026 installation, a Debug `C1902` PDB manager mismatch
was observed. The game target uses `/Z7` so source breakpoints remain
available without changing the installed toolchain. Other VS installations
may not need this workaround.

## 关卡编辑器

主菜单选择 **关卡编辑器**，可新建静态厨房，或用 **示例厨房** 快速试玩。左键放置、右键删除；工位占 2×2 格。选择菜谱预设、时间、目标、单双人和订单数后可用左右箭头换曲、点击试听，音乐随存档和试玩重开保留。配置完成后可检查、保存到五个槽位、载入，再进入正式玩法。试玩可从暂停或结算返回编辑器，保留原图和参数。详见[编辑器使用说明](docs/LEVEL_EDITOR.md)。

## 交付与课程材料

完整包带可运行版与可重建源码；轻量包仅供阅读，不带引擎和音频。主菜单、选关及编辑器未试听时播放 Baking Time；其余关卡和自定义配置保持原曲目。

[课程要求及 Git 集成](docs/COURSE_AND_GIT.md) · [功能证据](docs/FEATURE_EVIDENCE.md) · [AI 辅助索引](docs/AI_ASSISTANCE.md) · [素材许可](docs/art/ASSET_CREDITS.md)

## Collaboration workflow

- `main` must remain buildable.
- Create short branches named `feature/<topic>`, `fix/<topic>`, or
  `docs/<topic>`.
- Each teammate must configure their own Git user name and email.
- Commit examples: `feat(order): add independent timer`,
  `test(recipe): cover burned ingredient transition`.
- Merge only after the relevant Debug build and tests pass.
- Do not commit `build/`, `.vs/`, `dist/`, logs, or downloaded archives.
- Do not edit files under `external/cocos2d-x` as part of normal gameplay work.

Large original audio or art files may use Git LFS. Small runtime PNG files do
not need LFS by default.

## Project scope

The single-player restaurant loop is the required baseline. Gameplay rules go
under `src/gameplay`, while reusable state machines and data models stay in
`src/core` so they can be tested without graphics.

Optional LAN cooperation is deliberately disabled:

```powershell
cmake --preset vs2026 -DRESTAURANT_ENABLE_NETWORKING=ON
```

This switch reserves a compile-time boundary only. It does not yet add a
network library or claim that multiplayer works. If the team later chooses
the bonus feature, network transport belongs under `src/network`; game rules
must remain independent from sockets and serialization.
