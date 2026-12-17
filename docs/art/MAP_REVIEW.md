# 正式地图最终布局调整与验收

日期：2026-12-09。状态：**待 Almond 最终审查**；本轮只调整 Tiled 地图美术与第二关岛台碰撞，不包含 C++ 游戏内集成。

## 制作顺序

1. 将两张 V0.2 正式地图按原字节备份到 `resources/maps/backups/pre_v03/`。备份 SHA-256：第一关 `F26F7886E94B6031C26096D233B6DC6C223FDB8D2372696F19AC05F235E842D8`；第二关 `F273584014D1EA80DDF321D5E13060F3C25E8CA9253DEAE14382E641CA72B4BC`。
2. 最后检查样板房的设备与过渡，在餐厨门洞加一格奶油色地面过渡。保留布局和家具，冻结 V0.2.1 的美术风格。样板房 TMX、预览及说明继续留在 `resources/maps/style_test/`、`docs/art/style_test/`。
3. 用 `tools/art/build_formal_corner_cafe_maps.py` 以备份 TMX 为逻辑基底，为两张正式地图替换地板、墙体和工位画面，并加入 Corner Cafe 样板房的窗、菜单、展示架、植物与桌椅。旧 `StationTiles` 图层清空并隐藏，原有逻辑对象不重建。
4. 最后一轮调整前，将 V0.3 当前正式地图备份至 `resources/maps/backups/pre_island_adjustment/`。第一关 TMX 与该备份逐字节 SHA-256 相同：`D93DB07E643269C5929C405953EE55BF2F8D8891C1E71A27B286FA25CD8CC884`。第二关只在中央岛台及地板视觉上调整：台面扩至 3×2 逻辑格，四块旧岛台碰撞合并为一块精确对应的 192×128 矩形；棕色区域统一为连续木地板。

## 两关视觉差异

| 项目 | 第一关：开张日 | 第二关：午间高峰 |
| --- | --- | --- |
| 路线 | 开放中心，集中备料，工位路线短 | 中央 3×2 逻辑格固定岛台，食材分散；上、下路线均可绕行 |
| 地面 | 上侧与右侧奶油工作区，左下深暖木餐厅区 | 中央及左下统一连续暖棕木地板；上侧和右侧仍为奶油工作区 |
| 装饰 | 墙边窗、菜单、展示架、植物、非游玩边缘用餐角 | 装饰种类一致但位置调整，突出岛台与忙碌布局 |
| 工位 | 九种样板房顶视图块，对应原逻辑 ID | 同样九种图块，按原关卡坐标摆放 |

底边桌椅、外墙窗、菜单、展示架及盆栽均放在原有外墙碰撞范围内；它们是背景布置，不新增可通行区障碍。蓝绿色方形地毯已从样板房和两张正式地图移除。功能工位、出生点及交互点未移动；第二关仅岛台占地和对应碰撞改变。

## 文件与打开方式

| 内容 | 路径 |
| --- | --- |
| 正式地图 | `resources/maps/level_01_opening_day.tmx`、`level_02_lunch_rush.tmx` |
| 作者原始 Tileset | `resources/assets/third_party/corner_cafe/source/corner_cafe_tiles.tsx` |
| 样板房自制 Tileset | `resources/assets/selected/style_test/restaurant_style_test_custom.tsx` |
| 正式地图补充 Tileset | `resources/assets/selected/formal_maps/restaurant_formal_extra.tsx` |
| 完整无网格预览 | `docs/art/previews/level_01_final_preview.png`、`level_02_final_preview.png` |
| 放大细节预览 | `docs/art/previews/level_01_detail.png`、`level_02_detail.png` |
| Tiled 岛台碰撞截图 | `docs/art/previews/level_02_island_collision_tiled.png` |

在 Tiled 中直接打开两张 TMX。TSX 和 PNG 均通过相对路径引用；`Collision`、`InteractionPoints`、`PlayerSpawn`、`DebugLabels` 默认隐藏，可在图层面板按需打开查看。最终预览由本机 `E:\tmxrasterizer.exe` 导出，尺寸各 768×512，无编辑器网格及调试标记。细节图按最近邻放大 2 倍，便于检查像素边缘。

## 实际验收

- 使用本机 Tiled `E:\tiled.exe`（产品版本 1.12.2）在图形界面分别重新打开两个最终 TMX，图块、外部 Tileset 和对象层均显示，无缺失图片提示。两张完整图也由 Tiled 自带 rasterizer 成功导出。
- `python tools/art/validate_formal_corner_cafe_maps.py` 逐一比对原始备份：两张地图的尺寸、原地图属性及 `FunctionalStations`、`InteractionPoints`、`PlayerSpawn`、`DebugLabels` 对象数据保持不变；第一关所有碰撞对象不变，第二关除岛台外所有碰撞对象不变。`PlayerSpawn` 图层仅改为默认隐藏，以避免出生点标记出现在正式预览。
- 九个原 `stationId`、类型、坐标、尺寸、原属性与交互点引用仍在；新增 `presentationSprite` 属性对应九个新图块。第一关 51 个可达逻辑格，第二关因岛台扩展为 45 个；九个交互点均从出生点可达，且可走格无孤立区域。所有 TSX 及其 PNG 路径存在且可加载。
- 第二关岛台视觉图与碰撞均为 Tiled 像素 `(256,192,192,128)`，不包括外侧地板。路径校验分别验证从岛台左侧 `(3,4)` 到右侧 `(7,4)` 的北侧路线（经 `y=2`）与南侧路线（经 `y=5`）；两条均通过，岛台六个逻辑格全部阻挡。代表性的棕色地板格如出生格 `(5,5)` 保持可走。岛台扩展没有新增单出口地格：原地图已有的边缘单出口格 `(1,6)`、`(2,1)`、`(8,6)` 保持原状，均可从出生点抵达且不承担工位交互。岛台碰撞截图取自 Tiled 图形界面打开的临时审查副本；副本仅打开碰撞显示并去掉其他对象标签，正式 TMX 的碰撞层仍默认隐藏。
- 未修改灰盒地图、C++、CMake 或 songzi 的逻辑模块；没有 Git commit、push 或 GitHub 上传。仓库此前已有其他未提交代码修改，保持原状。

## 交接与待处理

后续 songzi 集成时按 `stationId` 读取 `FunctionalStations` 的原始逻辑对象，用新增 `presentationSprite` 或同 ID 的 `StationArt` 做画面。原 `sourceSprite` 为 V0.2 历史字段，不能再作为当前美术图集路径。地图使用 Tiled 左上原点，游戏中的 y 坐标换算见 `MAP_OBJECTS.md`。

现有 C++ 碰撞视图读取的是 `kitchen_01.csv`，并未读取正式 TMX，因此无法用它直接验证新岛台；本轮实际运行了读取 TMX `Collision` 层的 Python 连通性检查。当前尚未在 Cocos2d-x 运行时载入这两张新 TMX，也未验证角色动画、实际遮挡和打包后的素材路径。这些属于后续游戏逻辑整合验收，不应视为本轮已完成。Almond 可先依据完整预览和 Tiled 地图做最终审查。
