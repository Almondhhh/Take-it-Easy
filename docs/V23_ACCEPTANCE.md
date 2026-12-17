# 限时餐厅 V2.3 验收记录

日期：2026-12-11。工作仅保存在本地工程；未创建 Git commit，也未推送。

## 本轮结果

- 食材来源为番茄、生菜、蘑菇、鸡蛋、牛奶、面包、奶酪。切配只接受前三种。生食与切配品使用不同 itemId；九格物品栏每格最多三件，同 itemId 才能堆叠。
- 统一菜谱注册表位于 `resources/data/RestaurantRules.h`。D01 番茄生菜沙拉、D02 蘑菇汤、D03 煎蛋、D04 蔬菜汉堡、D05 平底锅蘑菇披萨、D06 蘑菇芝士烘蛋，配方和完成工位均按任务表。第一关开放 D01–D04，第二关开放全部六道；目标分数仍是 500/800。
- 炉灶按菜谱逐件收集材料，未集齐不加热，错误材料拒收且不扣背包。加热完成后取回独立成品；超过五秒烧焦缓冲后转成 `BURNT_DISH_Dxx`，不能交付。冷食在装盘台通过 F 确认。
- 两张正式 TMX 保留原尺寸、原工位和中央岛台。第一关增加 105 牛奶架、106 面包架；第二关另加 107 奶酪架。新增架由 Tiled `FunctionalStations`、`StationArt`、`Collision` 和 `InteractionPoints` 对象层定义。原有四架的美术也换成与物品栏一致的 Slopbot 食材图。
- Tiled 对象式美术等比扩大 1.2 倍，地板、墙和网格未缩放。第二关中央岛台碰撞随家具一同等比扩大。新增架台面的碰撞按其放大后可见占地调整。
- 六道菜分别使用 `salad.png`、`soup.png`、`fried_egg.png`、`burger.png`、`pizza.png`、`pie.png`。牛奶、面包、奶酪从项目中的 Slopbot 素材目录读取。食材/工位/背包共用同一图标映射，像素纹理使用 nearest/alias 采样。加工条、炉火、蒸汽、烧焦烟雾与完成特效接入游戏状态。

## 修改范围

- 规则与逻辑：`src/core/GameTypes.h`、`src/core/RecipeBook.*`、`src/core/Stations.cpp`、`src/core/OrderBook.cpp`、`resources/data/RestaurantRules.h`。
- 游戏表现与地图加载：`src/presentation/logic/LivePresentationBridge.cpp`、`src/presentation/logic/PresentationBridge.h`、`src/presentation/scenes/RestaurantScene.cpp`、`src/presentation/map/FormalMapView.cpp`、`src/app/AppDelegate.cpp`。
- 正式地图与资源：`resources/maps/level_01_opening_day.tmx`、`resources/maps/level_02_lunch_rush.tmx`、`resources/assets/selected/formal_maps/restaurant_formal_extra.tsx`、`resources/assets/slopbot-cooking/`。
- 验证与说明：`tests/unit/V23RecipeTests.cpp`、`tests/unit/OrderDiversityTests.cpp`、`tools/art/v23_*.py`、`tools/validation/check_formal_maps.py`、`tools/validation/export_tiled_previews.ps1`、`tools/validation/capture_v22.py`、`README.md`、`CMakeLists.txt` 和本文档。

## 编译与测试

参考机：Windows 11、Visual Studio 2026/MSVC 19.51、CMake 4.3.1、Cocos2d-x 4.0、Tiled 1.12.2。运行：

```powershell
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Debug
python tools/validation/check_formal_maps.py
powershell -ExecutionPolicy Bypass -File tools/validation/export_tiled_previews.ps1
```

Debug 游戏及 Release 游戏均完成 MSVC 链接。最新 Debug CTest 为 4/4 通过。`v23_recipe_tests` 逐一制作并交付 D01–D06，覆盖多食材炉灶、材料未齐不加热、错误材料不消耗、烧焦品不可交付、七种食材 itemId、九格满背包拒收与不可切配的新食材。Release 游戏已启动并截图。Release CTest 的前三项通过；第四项的可执行文件在启动时被环境移除，故 **不能声称 Release CTest 全通过**。同一逻辑测试在 Debug 构建通过；未修改系统安全设置。

旧 `gameplay_tests` 和 `inventory_v21_tests` 源码仍在工程中，但其断言固定引用已取消的旧菜谱，已从当前 CTest 集合移除；它们不能作为 V2.3 验收证据。

`OrderDiversityTests.cpp` 检查第一关四道、第二关六道、活动订单不重复及洗牌袋。各关前 12 张订单实录见 `docs/v23_order_trace.txt`。订单流程类别依据实际完成工位划分。

地图校验结果：第一关 11 个工位、2900 个可达 8px 网格点；第二关 12 个工位、2189 个可达网格点。两图所有交互点周围均有可达位置；第二关中央岛台中心不可通行。Tiled 1.12.2 的 `tiled.exe --export-map` 已解析并重新保存两张 TMX；`tmxrasterizer.exe` 已从正式 TMX/TSX 导出两张无网格预览。未在可见的编辑器窗口内进行人工逐项检查。

## 实际画面与记录

- Tiled 地图预览：`docs/acceptance/v23_level1_tiled.png`、`docs/acceptance/v23_level2_tiled.png`。
- Release 游戏画面：`docs/acceptance/v23_level1.png`、`docs/acceptance/v23_level2.png`。
- 六道成品在真实游戏场景中的画面：`docs/acceptance/v23_dish_1.png` 至 `v23_dish_6.png`。这些场景通过实际控制器注入已完成菜品后由 Cocos GPU 截图；六道菜的完整制作与交付由上述自动测试逐一执行，并非六次人工键盘试玩。
- 新架游戏截图及拾取记录：`docs/acceptance/v23_shelves1.png`、`v23_shelves2.png` 与同名 `.txt`。记录表明第一关 105/106、第二关 105/106/107 均从 TMX 装载并进入实际控制器物品栏。
- 数字键 1–9 真正发往游戏窗口的截图：`docs/acceptance/v22_keyboard_slot1.png` 至 `v22_keyboard_slot9.png`，以及 `v22_keyboard_back_to_slot1.png`；名称沿用验证脚本历史命名，文件是本轮 Release 运行重新生成。

## 尚需人工试玩

- 逐关手动走通完整六道菜、对放大物件后的每条狭窄通道做手感检查；自动测试和截图不能代替这些操作。
- 在 Tiled 图形界面中检查物件层选中效果、图层操作与保存流程；本轮已用 Tiled 官方命令行打开、重存和渲染地图。
- 部分 Slopbot 素材没有独立的切配态图片，背包/鼠标提示使用“切”字和准确中文名称区分。`pie.png` 是任务指定的蘑菇芝士烘蛋成品图，视觉上更像派，建议团队再看是否接受。
- Cocos2d-x 预编译依赖在链接时仍会给出 PDB 缺失和运行库冲突警告；当前 Debug/Release 游戏均可构建和启动，但本轮未重编引擎依赖。

## 装盘修复补记

实际排查发现第二关装盘台 203 的 Tiled 交互点与切菜板 201 的可站立点等距，旧目标判定按较小 ID 选中了 201。现在等距时以 Tiled 交互点距离作次级判定；真实 Debug 游戏记录为 `201 -> 201`、`203 -> 203`。另一个问题是成品已装好时，选中格尚有其他食材会阻止 E 取回。现在只要背包能容纳成品就允许取回，并自动选中成品格，原食材仍保留。新增回归测试验证此流程，Debug CTest 再次 4/4 通过。
