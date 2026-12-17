# UI 试玩反馈修正与验收

日期：2026-12-12。本轮根据 Almond 的截图和补充意见，修改主菜单、美术悬浮提示、结算统计、顶部入口、两张地图的左侧柜台美术位置，以及订单补单规则。未提交或推送 Git。

## 对应反馈

1. 出餐口等工位提示原先固定 184px，现按实际中文名称宽度缩放；出餐口的真实游戏悬浮截图在 `docs/acceptance/ui_serving_hover.png`。
2. 两张正式 TMX 左列柜台及食材图整体右移 6.4 个地图像素，柜台左边缘与棕色地板左界对齐。两张地图的 `StationArt` 改为对象索引绘制顺序，使 Tiled 预览里的食材图不被台面盖住。仅改变可见美术对象；地图尺寸、工位 ID/坐标、交互点、碰撞、出生点和图块层均与修改前备份一致。备份在 `docs/art/map_backup_ui_feedback_20261212/`。
3. 本轮按最新反馈将第一关恢复为同时 2 张订单，第二关保持 3 张。订单交付或超时后，同一次控制器更新立即补足各关规定数量；正在显示的菜品仍不重复。第一关目标 500、经营时长 150 秒、订单时限 65 秒和四道基础菜均未改。第一关同时订单压力低于第二关。
4. 结算页的完成订单、超时订单、烧焦次数改为居中三行。
5. 顶部增加并排的「?」玩法参考和「Ⅱ」暂停小图标，位于订单栏上方且与边框分开；玩法参考会暂停计时并提供操作和制作流程说明。
6. 主菜单、选关和结算的纯褐色背景改成使用现有 Corner Cafe 风格资源构成的餐厅场景：木地板、浅色像素地砖、窗户、食材展示架、餐桌、椅子和植物。中间面板与按钮保留，地图及游戏玩法场景未添加装饰。
7. 为容纳三张完整订单卡，右侧标题区收紧，卡片高度从 150 增为 160，三张卡均保留底部流程行的边距。

## 真实画面和 Tiled 预览

| 内容 | 截图 |
| --- | --- |
| 新主菜单 | `docs/acceptance/ui_menu.png` |
| 第一关两个订单 | `docs/acceptance/ui_level1.png` |
| 第二关三个订单 | `docs/acceptance/ui_level2.png` |
| 第一关交付一单后仍有两个订单 | `docs/acceptance/ui_refill.png` |
| 出餐口短提示 | `docs/acceptance/ui_serving_hover.png` |
| 玩法参考、暂停 | `docs/acceptance/ui_help.png`、`docs/acceptance/ui_pause.png` |
| 成功、未达标结算 | `docs/acceptance/ui_win.png`、`docs/acceptance/ui_loss.png` |
| Tiled 1.12.2 rasterizer 导出的两张无网格图 | `docs/acceptance/ui_feedback_level1_tiled.png`、`ui_feedback_level2_tiled.png` |

订单真实交付追踪：`delivered=1 active=2 score=200`（一次随机运行）。成功结算样例由真实控制器制作并交付 4 单，`610/500` 分，统计数据未手填。截图的随机订单和分数在不同运行中会变化。

## 验收方法与结果

- VS2026/MSVC Win32 Release 编译成功；`ctest -C Release` 的 4/4 项通过。订单多样性测试新增两关分别初始两单/三单、交付后立即补齐、同时超时后补齐的断言。
- `python tools/validation/capture_ui_pages.py` 导出菜单、选关、两关、补单 HUD、成功和未达标结算。`python tools/validation/capture_ui_windows.py` 验证玩法参考、暂停、窗口调整、最大化及 F11 全屏返回。
- `python tools/validation/check_ui_feedback_maps.py` 对比备份，确认只有 `StationArt` 的 10 个对象 X 坐标和图层绘制顺序变化，所有逻辑与碰撞层完全一致。
- 本机的 `E:/tmxrasterizer.exe`（Tiled 1.12.2 随附工具）已成功渲染两张 TMX；导出时隐藏调试、碰撞、交互和出生图层。游戏本身也成功加载两图。
- 新便携包包含两张 TMX、六个 TSX 和 72 个图片引用。新单文件 EXE 已启动真实游戏窗口、显示出餐口提示、正常退出并清理临时解包目录。

## 当前交付

- `dist/TimedRestaurant-20261212-ui-polish-win32-onefile.exe`，6,490,581 字节，SHA-256 `25A97CEB7B69DC3D77D7638FCE1E5BAC4422F1BBC56E76C39519A2039199D982`。
- `dist/TimedRestaurant-20261212-ui-polish-win32.zip`，6,282,693 字节，SHA-256 `1FC66CAC3B35FA548D09258D6FA64CBB787C0DF87149E19BC3B2B3B5623E3554`。
- `dist/TimedRestaurant-20261212-ui-polish-win32/`：可检查的便携文件夹。文件夹里的游戏 EXE 与本次 Release 编译文件哈希一致。

## 修改文件

- `src/presentation/scenes/RestaurantScene.cpp`、`.h`：菜单背景、提示宽度、顶部入口、帮助页、订单卡和结算排版。
- `src/core/OrderBook.cpp`、`.h`，`resources/data/RestaurantRules.h`：分关卡订单数量和立即补单。
- `resources/maps/level_01_opening_day.tmx`、`level_02_lunch_rush.tmx`：左列柜台美术及 StationArt 顺序。
- `resources/assets/ui/Button_Round_*.png`：顶部小按钮所用的现有 Cozy UI 素材。
- `src/app/AppDelegate.cpp` 和 `tools/validation/` 内的回归脚本：真实补单画面与地图数据验收。

其他电脑尚未现场测试。Tiled 图形编辑器没有通过本次自动化环境打开窗口；使用同版本随附 rasterizer 完成了源 TMX 渲染检查，且实际游戏加载与截图通过。

## 2026-12-12 难度调整

按 Almond 最新反馈，第一关改为同时 2 单，第二关保持 3 单；新增单文件包：`dist/TimedRestaurant-20261212-easy-opening-win32-onefile.exe`。本节之前的旧包记录仅供版本追溯。
