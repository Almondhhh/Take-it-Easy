# 主菜单与选关页最终素材修正

日期：2026-12-12。

- 主菜单使用 `limited_restaurant_corrected_ui_assets.zip` 的 `main_menu_background.png`。该图已经包含完整的两只厨师熊，程序没有重复叠加熊图。主菜单标题框换成 Almond 提供的 `codex-clipboard-91de8f37-7c71-435e-b3c8-bc738af19e8b.png`；选关页不显示顶部标题。
- 选关页背景使用同一系列的无熊波点图。两张修正版透明卡片使用相同尺寸，卡片间可见空隙为 140 设计像素；关卡名称、难度和按钮仍由程序绘制。
- 成功及未达标结算页共用修正版主菜单背景。结算面板未遮挡两只熊。
- 中文文字仍使用 `resources/assets/ui/fusion-pixel-12px-proportional-zh_hans.ttf`，未把文字烘焙入图片。菜单按钮事件和两关规则未改。

真实截图：`docs/acceptance/ui_menu.png`、`ui_select.png`、`ui_win.png`、`ui_loss.png`。主菜单设置、进入第一关、窗口调整、最大化和全屏切换已由 `tools/validation/capture_ui_windows.py` 实际点击验证；两关加载和结算由 `capture_ui_pages.py` 验证。VS2026/MSVC Release 编译成功，CTest 4/4 通过。便携文件夹中 EXE 与构建输出 SHA-256 一致，素材检查通过（2 张地图、6 个 tileset、72 个图片引用）。

交付：`dist/TimedRestaurant-20261212-final-menu-win32.zip`，SHA-256 `2A8DA548F462EEE80FB3B8B845B6BB4220C084E65013869BBDFCB4FD6225D109`。单文件版的自动关闭检查未通过，因此本次以 ZIP 便携包作为已验收的可交付版本。其他电脑尚未现场测试；没有创建 Git 提交或推送。

## 最新标题框与选关布局

主菜单标题框最终换为 Almond 提供的 `codex-clipboard-d309ec06-f3b7-480d-8e0d-a217c0cf0e83.png`，放大显示尺寸以恢复上一版标题与边框之间的留白。选关页移除顶部标题，并把两张卡片拉开。最新截图仍为 `docs/acceptance/ui_menu.png` 和 `ui_select.png`；最新便携包为 `dist/TimedRestaurant-20261212-final-title-win32.zip`。该包已检查 EXE 与 Release 构建哈希一致、地图资源完整、CTest 4/4 通过。
