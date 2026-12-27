# Almond 表现层验收记录（2026-12-10）

## 构建和启动

| 项目 | 结果 |
| --- | --- |
| VS2026 Win32 Debug | 通过，`TimedRestaurant.exe` 生成 |
| VS2026 Win32 Release | 通过，`TimedRestaurant.exe` 生成 |
| Debug / Release 资源同步 | 通过，正式 TMX、TSX、PNG 均复制到 `Resources` |
| Debug CTest | 通过，环境、接口、玩法 3/3 |
| Release CTest | 2/3 通过；`core.game_interface` 可执行文件在生成后消失，CTest 报 `operation not permitted` / `BAD_COMMAND`，原因待查 |
| 两关正式地图静态校验 | 通过，`python tools/validation/check_formal_maps.py` |
| Debug 实际窗口 | 通过，Cocos 帧缓冲截图见下方 |
| Release 实际窗口 | 通过，第二关截图回调返回成功 |

本机 MSVC 19.51 的 Debug `/Zi` 出现 `C1902` PDB 管理器不匹配，游戏目标改用 `/Z7` 后完成编译。该选项仍生成可供源码断点使用的调试信息；本轮没有在 Visual Studio 内实际按 F5 单步，因此 IDE 调试流程仍需人工复核。

## 已实际验证

- 两张 48×32 的正式地图均加载成功。图块、工位、家具、角色和订单 HUD 在真实窗口中显示。第一关截图（记录路径 `acceptance/level_01_game.png`）、第二关截图（记录路径 `acceptance/level_02_game.png`）。
- 角色目前是同色系 `DrawNode` 临时占位，因为当前项目素材里没有合适的完整俯视角色动画。后续替换外观不影响移动和碰撞代码。
- 两关各有九个唯一 `stationId` 和对应交互点，图片资源引用均存在。独立网格可达性检查：第一关 3080 个、第二关 2672 个可达采样点，所有工位交互点可从出生区到达。第二关中央岛台 `x=256,y=192,w=192,h=128` 是不可通行碰撞矩形；棕色地板未被当作碰撞。
- 在两关实际 Cocos 进程中，对九个交互点调用 `FormalMapView::targetAt`，18 次均返回自身 `stationId`（101、102、103、104、201、202、203、301、401）。
- 正常画面没有永久工位名称、ID、网格和碰撞框。悬浮中文名（记录路径 `acceptance/hover_name.png`）、E 提示（记录路径 `acceptance/interaction_e.png`）按需显示。F3 截图（记录路径 `acceptance/f3_debug.png`）显示 ID、类型、碰撞、交互圆和玩家碰撞圈。
- 实际桌面鼠标移入番茄架后显示番茄架提示（记录路径 `acceptance/input_hover_on.png`），移到空地后自动隐藏（记录路径 `acceptance/input_hover_off.png`）。
- 实际使用 W、A 从出生点走到番茄架，出现单个 E 提示（记录路径 `acceptance/input_interact_e.png`）；按 E 后手持生番茄并显示操作成功（记录路径 `acceptance/input_interact_feedback.png`）。
- 用实际桌面鼠标点击从主菜单进入关卡，再用 D 键移动。角色位置在移动前（记录路径 `acceptance/input_before_move.png`）和移动后（记录路径 `acceptance/input_after_move.png`）明显不同。F3 和 Esc 的实际按键分别打开调试层（记录路径 `acceptance/input_f3.png`）与暂停层（记录路径 `acceptance/input_pause.png`）。
- 第二关从出生点持续按 W 两秒，角色停在中央岛台下缘，未穿过台面。碰撞前（记录路径 `acceptance/island_before.png`）、碰撞后（记录路径 `acceptance/island_after.png`）、带碰撞框的画面（记录路径 `acceptance/island_collision_debug.png`）。
- 接入前的演示版暂停后等待 2.2 秒再次截图，两张 PNG 逐像素完全相同；恢复后画面变化。暂停等待图（记录路径 `acceptance/input_pause_wait.png`）、恢复图（记录路径 `acceptance/input_resumed.png`）。正式控制器的暂停行为有单元测试，窗口暂停还需重验。
- 菜单（记录路径 `acceptance/menu.png`）、关卡选择（记录路径 `acceptance/level_select.png`）、暂停（记录路径 `acceptance/pause.png`）、结果页（记录路径 `acceptance/result.png`）是接入前的窗口截图；正式两关窗口截图见下文。

## 尚需联调和人工复核

- 当前运行使用 `LivePresentationBridge`，将 songzi P0 控制器快照映射到 HUD。两关真实运行截图见 开张日（记录路径 `acceptance/live_level1.png`） 和 午间高峰（记录路径 `acceptance/live_level2.png`）。
- 食材加工、菜谱、得分、烧焦和订单规则已由控制器实现；独立逻辑测试通过，窗口内已验证取料。完整订单交付和目标分平衡仍待人工试玩验收。
- 对角线速度归一化与碰撞、最近目标、同距较小 ID、隔墙过滤在代码中实现；已做地图可达性与九点目标选择检查，但尚未逐项做真人操作录屏或 C++ 自动断言。建议联调时按 V0.6 T28/T29/T30/T38/T44 再验收。
- 旧结果页截图是接入前的演示截图；当前结算页读取控制器的真实统计，尚未重新截图。

## 复现

在 VS2026 Developer PowerShell 中：

```powershell
cmake --preset vs2026
cmake --build --preset vs2026-debug --target TimedRestaurant --parallel 1
cmake --build --preset vs2026-release --target TimedRestaurant --parallel 1
ctest --preset vs2026-debug
ctest --preset vs2026-release
python tools/validation/check_formal_maps.py
```

在交互式 Windows 桌面运行 `tools/validation/capture_game.ps1` 可重新导出九张 Cocos 帧缓冲验收图；`python tools/validation/drive_game.py` 会通过窗口消息做菜单点击、移动、F3、暂停和恢复的输入测试。追加 `--island`、`--hover`、`--interact` 分别验证岛台碰撞、真实鼠标悬浮和 E 提示。截图从 Cocos 的 Windows 可写目录逐字节复制到 `docs/acceptance`。

正式业务接入记录见 [INTEGRATION_WITH_SONGZI.md](INTEGRATION_WITH_SONGZI.md)。本轮没有创建 Git 提交或推送远程。
