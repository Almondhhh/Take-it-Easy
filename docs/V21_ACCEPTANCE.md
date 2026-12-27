# 限时餐厅 V2.1 验收记录（2026-12-10）

## 修改范围

- 逻辑：`PlayerInventory` 改为三格、每格上限三件；`itemId` 同时包含食材种类和加工状态；控制器快照提供格子与选中索引。拾取、放入、取回、撤回、成品确认、出餐和丢弃均通过控制器修改物品，不在 UI 另存数量。
- 表现：底部快捷栏、方向键选格、角色手持图、工位图和中文状态提示；切配/加热进度条、烧焦风险条；Slopbot 蒸汽、火焰、完成闪光与烧焦烟雾帧。移动常量从 115 调为 138 地图单位/秒。
- 资源：`resources/assets/slopbot-cooking/` 中 33 个实际使用的文件（含 LICENSE/README），四种食材基础图、少量菜品图与动画帧。素材包没有加工状态独立图，因此状态依靠独立 itemId 与准确中文文字区分。
- 两张 TMX、六道菜、订单生成、计分规则与目标分未修改。

## 按任务编号验收

| # | 结果 | 证据与范围 |
| --- | --- | --- |
| 1 | 通过 | 控制器新增测试同时拾取番茄、蘑菇、鸡蛋；真实游戏背包图（记录路径 `acceptance/v21_v21_inventory.png`）有三格。 |
| 2 | 通过 | 同 itemId 第四件叠入已有格，图中番茄显示数量 2；单元测试核对。 |
| 3 | 通过 | 单元测试将生、切好、熟蘑菇放入三个不同格；itemId 不同。 |
| 4 | 通过 | 单元测试四件番茄分布为 3+1。 |
| 5 | 通过 | 单元测试满格拾取失败，原有数量不变。 |
| 6 | 通过 | 实际按方向键前手持番茄（记录路径 `acceptance/v21_input_before_switch.png`）、右键后空手（记录路径 `acceptance/v21_input_after_switch.png`）、左键后恢复（记录路径 `acceptance/v21_input_switch_back.png`）。 |
| 7 | 通过 | 控制器测试确认放入切菜板/炉灶只消耗当前格一件。 |
| 8 | 通过 | 控制器测试确认切配后 `CHOPPED_MUSHROOM`，加热后 `COOKED_MUSHROOM`，烧焦后 `BURNT_EGG`。 |
| 9 | 通过 | 加工完成后主动 E 取回，快照内进入正确格子。 |
| 10 | 通过 | 满格取回被拒绝，工位仍保留 `CHOPPED_TOMATO`；腾格后可取回。 |
| 11 | 通过 | 切配进度条（记录路径 `acceptance/v21_v21_progress.png`）、加热进度条（记录路径 `acceptance/v21_v21_heat.png`）、烧焦风险条（记录路径 `acceptance/v21_v21_risk.png`）均从真实控制器快照绘制。 |
| 12 | 通过 | 蒸汽（记录路径 `acceptance/v21_v21_progress.png`）、炉火（记录路径 `acceptance/v21_v21_heat.png`）、完成闪光（记录路径 `acceptance/v21_v21_ready.png`）、烧焦烟雾（记录路径 `acceptance/v21_v21_burn.png`）来自 Slopbot 帧图。暂停时 Scene 不更新动画和控制器。 |
| 13 | 通过 | 控制器测试完整制作并交付 D01 和 D05，各记一次订单及对应分数；尚未用人工操作完整跑通两菜。 |
| 14 | 通过 | 速度常量 138=115×1.2；第二关实际持续按 W 后停在岛台下方（记录路径 `acceptance/v21_island_after.png`），原有碰撞仍生效。 |
| 15 | 部分通过 | 第一关（记录路径 `acceptance/v21_level1.png`）、第二关（记录路径 `acceptance/v21_level2.png`）均在 Release 真实窗口启动和渲染；两关完整人工通关尚未做。 |

切配完成状态的悬浮中文名（记录路径 `acceptance/v21_hover_state.png`）由真实加工快照生成。额外测试确认满背包时 F 不生成并丢失成品，R 不丢失餐盘食材，清空一格后 R 可取回。

## 构建与未解决问题

- VS2026 Win32 Release 游戏构建通过并实际启动。Debug 的四项 CTest 全部通过（环境、接口、原玩法、新背包）。
- 旧 Debug `TimedRestaurant.exe` 被其他进程持续占用，链接器报 LNK1168；本轮 Debug 游戏 EXE 未能重链。Release 游戏 EXE 是本轮最新版本，可直接运行。尝试在全新 Debug 构建目录重编译 Cocos 引擎时遇到本机 MSVC `C1902` PDB 管理器不匹配，已停止该次构建；没有改动引擎源码。
- Release 的旧 `gameplay_tests.exe` 曾在生成后消失，不能把它算作通过；对应 Debug 测试已重新编译并通过。未获得足够系统权限读取安全软件事件日志，无法确定文件消失原因。
- 人工完成两关并评估 500/800 分目标、调试器断点、暂停时逐帧视觉冻结尚未实测。
- 本轮没有创建 Git commit，也没有上传或推送。
