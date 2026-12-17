# 两关厨师头像与背景验收

日期：2026-12-12。

## 修改

- 使用 `E:/limited_restaurant_chef_head_assets.zip` 的两张独立透明 PNG：第一关棕熊、第二关奶油熊。资源存于 `resources/assets/characters/`。仅替换 `src/presentation/scenes/RestaurantScene.cpp` 中两关共用的临时圆形玩家图案；没有修改玩家位置、碰撞半径、工位或地图数据。
- 两张头像均以原始 265×253 图片的 0.18 倍、最近邻过滤显示，地图局部尺寸约 47.7×45.5 像素，锚点居中，局部中心 `(0, 7)`。游戏地图还有 1.125 倍统一缩放。
- 原手持物/成品图标位于玩家局部 `(0, 29)`，现移至 `(0, -35)`；Cocos 的 Y 轴向上，后者在画面中位于玩家侧。随物品显示的名称从 `(0, 47)` 移至 `(0, -55)`。地图装盘台及其静态盘子本身与出生点无重叠，原视觉坐标、交互点和碰撞区未动。
- 主菜单及结算页改用用户提供的纯色双熊背景；选关页改用用户提供的纯色无熊背景，均为 1280×720。字体、按钮与玩法逻辑未改。

## 验证

- VS2026/MSVC Win32 Release 编译成功，CTest 4/4 通过。
- 真实游戏截图：`docs/acceptance/v23_level1.png`（棕熊）、`v23_level2.png`（奶油熊）、`v23_dish_1.png`（头像与手持成品分离）、`ui_game_default.png` 与 `ui_game_after_move.png`（D 键移动前后）。背景截图：`ui_menu.png`、`ui_select.png`、`ui_win.png`、`ui_loss.png`。
- 两关加载、窗口缩放、最大化和 F11 全屏返回通过。便携包地图与图片路径检查通过；单文件 EXE 已启动、关闭，临时文件清理通过。
- 已废弃 `dist/TimedRestaurant-20261212-chef-solid-bg-win32-onefile.exe`：该包漏带了 `assets/characters`，所以另一台电脑或单文件运行时看不到熊头像。旧版资源检查没有覆盖头像资源。
- 修复后 `tools/package-windows.ps1` 将 `assets/characters` 纳入打包，`tools/validation/check_portable_assets.py` 会检查两张头像。新包已从便携目录实际运行并截图，第一关、第二关均显示正确头像。
- 最新 EXE：`dist/TimedRestaurant-20261212-avatar-fixed-win32-onefile.exe`，SHA-256 `82B3A94F852A5F373492ED14281E49091D305F4D304916360A2961B26ED28ABE`。没有提交或推送 Git。其他电脑尚未现场测试。
