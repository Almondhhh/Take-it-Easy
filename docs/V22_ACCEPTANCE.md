# 限时餐厅 V2.2 验收记录

本轮在现有完整工程上修改。两张 TMX 地图、九个工位、四种基础食材、六道菜、原有订单时限、目标分数、奖励及急单参数均未改动；未创建提交或推送。

## 改动

| 部分 | 实现 |
| --- | --- |
| 背包 | `PlayerInventory`、`GameSnapshot` 与表现层快照均扩至九格；每格仍最多三件，按完整 itemId 堆叠。数字键 1–9 直接选格，角色手持图立即从选中格刷新。所有物品转移仍由 `GameController` 处理。 |
| 移动 | 速度常量由 V2.1 的 138 调为 179.4 地图单位/秒，即乘 1.3；斜向向量归一化、逐轴碰撞检测保留。 |
| 交互 | 从工位矩形的四边计算可达站位，在 42 地图单位内寻找最近位置；直线采样检查碰撞，隔墙和岛台无法操作。缩小 E 提示并加入淡入淡出。Tiled 原交互点保留为地图数据。 |
| 订单 | 按原菜谱权重构造约 20 券的洗牌袋；在做订单绝不重复，优先避开最近两张及同类制作流程。候选不足时放宽历史约束，但不放宽在做订单去重。 |
| 表现 | 订单卡从真实订单快照读取菜名、成品图、原料与数量、加工步骤、时限和奖励；原料图悬浮显示准确中文状态。进度条加宽，火焰、锅具、蒸汽、烧焦烟雾和完成闪光取自原 Slopbot 包。无独立切配/熟制 Sprite 的状态继续共用原图，以 itemId 与中文状态区分。 |

### 订单卡与食材图一致性修正

根据试玩截图，订单卡现改为每种食材独立一行；一行内按「食材 → 切配 → 加热」的实际菜谱步骤排布，最后单列「汇合 → 装盘 → 出餐」。三种食材的招牌拼盘也能完整显示，切配与加热图标不再叠压。四个取料架的原地图 PNG 曾内嵌另一套食材剪影，因此游戏运行时覆盖货架内板，并用与订单、背包和手持图一致的 Slopbot 原图绘制番茄、生菜、蘑菇、鸡蛋。TMX、工位 ID、碰撞和原始美术文件未改动。

## 自动化测试

`cmake --build --preset vs2026-debug --target ALL_BUILD --parallel 1` 成功；`ctest --preset vs2026-debug --output-on-failure`：5/5 通过。新测试覆盖九格容量、跨格堆叠、不同加工状态分离、满格取回时工位物品保留、两关各 40 张订单及洗牌袋两轮循环。两关首 12 张订单的确定性记录见 [v22_order_trace.txt](v22_order_trace.txt)。测试临时将补单冷却设为 0，仅为加速生成订单；正式关卡规则没有变。

`tools/validation/check_formal_maps.py`：两张正式地图均加载成功，九个工位完整，分别有 3080 和 2672 个可达网格点。四面探测记录见 [v22_reach1.txt](acceptance/v22_reach1.txt) 和 [v22_reach2.txt](acceptance/v22_reach2.txt)：对地图上实际可站立的一侧，目标选择均为对应工位；墙体、边界或其他家具占据的方向拒绝交互，远处测试点也拒绝。此项是通过实际游戏场景的 `FormalMapView` 算法记录，不等同于对每一工位逐一人工按 E。角色朝向没有参与目标选择。

订单洗牌后的菜品顺序不固定；旧玩法测试曾假设 D01 总在 D02 之前，修正为按菜品与订单 ID 验证去重和独立计时。修正后 5 项测试全通过，玩法测试额外连续运行 5 次均通过。

## 实际窗口与画面

- 第一关（记录路径 `acceptance/v22_level1.png`）、第二关（记录路径 `acceptance/v22_level2.png`）：真实 Release 游戏窗口的 Cocos GPU 截图，两关均可启动。
- 九格第 9 格（记录路径 `acceptance/v22_keyboard_slot9.png`） 和 切回第 1 格（记录路径 `acceptance/v22_keyboard_back_to_slot1.png`）：在窗口中实际发送 1–9 键；`docs/acceptance/v22_keyboard_slot1.png` 至 `v22_keyboard_slot9.png` 留有逐格截图。切回第 1 格时番茄重新出现在角色手上。拾取番茄使用实际 E 键。
- 控制器驱动的背包状态（记录路径 `acceptance/v22_v22_inventory.png`）：番茄、蘑菇、鸡蛋与番茄第二件均通过正式表现桥提交给控制器，显示同 ID 堆叠。
- 订单原料状态悬浮（记录路径 `acceptance/v22_order_hover.png`）、切配进度（记录路径 `acceptance/v22_v21_progress.png`）、加热进度（记录路径 `acceptance/v22_v21_heat.png`）、烧焦风险（记录路径 `acceptance/v22_v21_risk.png`）、烧焦效果（记录路径 `acceptance/v22_v21_burn.png`）：均由运行中的游戏场景和真实控制器状态导出，而非静态 UI 合成。

## 复现

当前 Visual Studio 2026 配置：

```powershell
cmake --preset vs2026 -DRESTAURANT_APP_OUTPUT_SUBDIR=TimedRestaurantV22
cmake --build --preset vs2026-debug --target ALL_BUILD --parallel 1
ctest --preset vs2026-debug --output-on-failure
cmake --build --preset vs2026-release --target TimedRestaurant --parallel 1
```

运行 `build/vs2026-win32/bin/TimedRestaurantV22/Release/TimedRestaurant.exe`。`RESTAURANT_APP_OUTPUT_SUBDIR` 仅用于把 V2.2 可执行文件写入独立目录，以避开本机旧版本可执行文件被占用的情况。

## 限制

- 自动化已验证核心背包和订单状态、九键真实输入、两关启动及工位四边目标选择；本轮没有完成每一道菜的全程人工键盘试玩，也没有录制完整操作视频。截图与测试记录不声称覆盖这种人工验收。
- Slopbot 包没有提供本项目各食材的独立切配和熟制图，视觉用基础图与中文状态提示区分。
- 第三方 Cocos 与 Bullet 在本机链接时仍会给出既有的 `LNK4098`、`LNK4099` 警告；编译和运行成功，但第三方库的部分调试符号缺失。
