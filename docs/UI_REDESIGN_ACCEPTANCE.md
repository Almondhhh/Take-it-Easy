# 限时餐厅 UI 改版与验收

日期：2026-12-12。只修改 Cocos 表现层、窗口设置、UI 资源及相关验收脚本；未修改地图、菜谱、订单、碰撞或玩法规则，未提交或推送 Git。

## 实施内容

- 主菜单改为「限时餐厅／开始游戏／设置／退出游戏」，按钮具备普通、悬停、按下三态。设置页提供窗口缩放说明及全屏切换按钮。
- 选关页只显示关卡编号、名称、难度和进入按钮。
- 游戏页使用同一套奶油色九宫格面板。时间、分数、目标及订单集中在右侧；订单继续读取真实菜谱与订单快照，食材和步骤图标已放大。底部九格仍直接读取逻辑快照，暂停、工位提示、F3 调试和原有操作保持可用。
- 成功结算使用「营业成功！」和轻微缩放的星星动画；未达标结算使用「打烊啦」。得分使用递增动画，订单、超时、烧焦数据均读取实际游戏快照。提供重新开始、选关和主菜单按钮。
- Windows 窗口现在可拖动边缘调整大小、最大化，F11 可切换全屏并返回窗口。仍采用 1280×720 设计坐标和 Cocos `SHOW_ALL` 等比布局，在不同宽高比下留白，不拉伸地图与 UI。

## 素材和字体

- 主视觉：用户提供的 Cozy Pixel UI Basics v1.1 的 Cream/x2 组件，筛选了 Panel、Panel_Inset、Button 三态、Slot、Slot_Selected、Tooltip；源码在 `resources/assets/ui/`，使用九宫格拉伸和 point filtering。许可副本是 `COZY_LICENSE.txt`。
- 字体：从 [Fusion Pixel Font 官方 Release 2026.11.10](https://github.com/TakWolf/fusion-pixel-font/releases/tag/2026.11.10) 下载 `fusion-pixel-font-12px-proportional-ttf-v2026.11.10.zip`，只提取 `fusion-pixel-12px-proportional-zh_hans.ttf` 与 OFL 许可。所有正式界面文本使用该字体，文件加载失败时回退 Microsoft YaHei。以字体 cmap 检查当前 C++ UI／适配层的 330 个中日韩字与星形符号，缺字数为 0。
- Kenney Pixel UI 和 Input Prompts Pixel 已检查。其蓝灰键帽及另一套边框与本轮奶油木色面板不协调，未混入正式界面，也没有把预览图作为 UI 使用。

## 修改文件

- `src/presentation/scenes/RestaurantScene.cpp`、`.h`：菜单、选关、HUD、设置、暂停、结算、字体、按钮状态及 F11。
- `src/app/AppDelegate.cpp`：可调整大小的桌面窗口与验收页面入口。
- `resources/assets/ui/`：筛选后的 Cozy UI PNG、Fusion Pixel Font 及许可。
- `tools/package-windows.ps1`：把新 UI 资源纳入交付包。
- `tools/validation/capture_ui_pages.py`、`capture_ui_windows.py`、`check_single_exe.py`、`drive_game.py`：页面、窗口、单文件及旧交互回归脚本。
- `README.md` 与本文档：使用方法、交付包和验收记录。

## 真实运行截图

| 页面/状态 | 文件 |
| --- | --- |
| 主菜单 | `docs/acceptance/ui_menu.png` |
| 菜单按钮悬停、按下 | `docs/acceptance/ui_menu_hover.png`、`docs/acceptance/ui_menu_pressed.png` |
| 关卡选择 | `docs/acceptance/ui_select.png` |
| 设置、暂停 | `docs/acceptance/ui_settings.png`、`docs/acceptance/ui_pause.png` |
| 第一关、第二关 | `docs/acceptance/ui_level1.png`、`docs/acceptance/ui_level2.png` |
| 成功、未达标结算 | `docs/acceptance/ui_win.png`、`docs/acceptance/ui_loss.png` |
| 默认、调整、最大化、全屏、返回窗口 | `docs/acceptance/ui_game_default.png`、`ui_game_resized.png`、`ui_game_maximized.png`、`ui_game_fullscreen.png`、`ui_game_window_restored.png` |

结算截图通过真实 `LivePresentationBridge` 操作取得。成功样例制作并交付 4 单，最终 610/500 分，完成 4 单、超时 0、烧焦 0；未达标样例由真实关卡计时结束，最终 0/500 分。验收模式只驱动游戏动作和时间，不直接填写 UI 统计值。截图使用游戏自身 F12 或 Cocos captureScreen，避免桌面通知遮挡。

## 验收记录

- VS2026/MSVC Win32 Release 构建成功。`ctest -C Release`：4/4 通过（环境、接口、订单多样性、六菜菜谱）。
- `python tools/validation/capture_ui_pages.py`：主菜单、选关、两关、成功与未达标六张真实 GPU 帧导出成功。
- `python tools/validation/capture_ui_windows.py`：默认 1024×576、调整 1402×813、最大化 2560×1351、全屏 2560×1440、恢复 1024×576；页面边界完整，未见地图和 HUD 拉伸变形。
- 主菜单按钮普通、悬停和按下三态均由真实鼠标事件及游戏内截图验证，截图像素差异局限于目标按钮区域。
- `python tools/validation/drive_game.py --v22-digits`：1–9 物品格逐一切换截图成功。`--island`：第二关岛台及 F3 碰撞调试截图成功。
- 新版便携包地图资源检查：两张 TMX、六个 TSX 和 72 个图片引用完整。单文件 EXE 实际拉起游戏窗口，关窗返回码 0，临时解包目录清理成功。

## 本次交付

- 单文件：`dist/TimedRestaurant-20261212-ui-final-win32-onefile.exe`，6,483,977 字节，SHA-256 `9448B0411F9051EA93841E551EDA9D7E1A8EBAD0A46CB36183FE76AC75D963A7`。
- 备用 ZIP：`dist/TimedRestaurant-20261212-ui-final-win32.zip`，6,276,089 字节，SHA-256 `26BF5B7D5A5ADDE67C46189B55F9C5AB2FDB1406F39E9CEB4DB1C6EEBA68F2C4`。
- 便携文件夹：`dist/TimedRestaurant-20261212-ui-final-win32/`。其游戏 EXE 与当前 Release 构建的 SHA-256 一致。此前 V2.3 包未被覆盖。

本机以 Windows 11 x64、2560×1440 桌面验收。其他电脑尚未现场测试。任意极窄窗口仍按设计分辨率整体缩小并留白，可操作性会受窗口物理尺寸限制；目前没有独立的窄屏 HUD 排版。字体缺失有系统字体回退，但正常交付包已经包含字体。
