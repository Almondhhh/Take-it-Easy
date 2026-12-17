# 玩法参考与菜单视觉修正（2026-12-12）

- 帮助页区分冷食与热食：冷食在装盘台放料、按 F 确认、取回交付；热食材料汇合入锅、加热、取回交付。说明文字改为「按订单图标依次操作」。
- WASD 使用 Kenney Input Prompts Pixel 素材，按 W 在上、A/S/D 在下排列。九格快捷栏改为以左侧游戏区域中心为基准居中，输入和物品逻辑未改。
- 主菜单与关卡选择换用用户提供的黄色波点双熊背景；面板避开右下角两只小熊。边框使用项目现有 Cozy Pixel UI Basics 的 Panel 和 Panel_Inset 九宫格素材，没有引入新边框包。
- 两关订单数量维持第一关 2、第二关 3；地图与游戏规则未修改。

真实运行截图：`docs/acceptance/ui_menu.png`、`ui_select.png`、`ui_help.png`、`ui_level1.png`。窗口模式检查含默认、调整大小、最大化及全屏。VS2026/MSVC Release 编译成功，CTest 4/4 通过；新版单文件 EXE 已实际启动并正常退出，临时解包目录清理成功。

交付：`dist/TimedRestaurant-20261212-help-menu-win32-onefile.exe`，SHA-256：`E311487F5B53DDB4FA2A1C70F888356FE53D555CB9DF6F5FFB5F139F2F146BC8`。未在其他电脑实测，未创建 Git 提交或推送。
