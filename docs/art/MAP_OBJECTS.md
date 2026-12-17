# 地图对象与坐标（V0.3）

坐标原点是逻辑地图左上角，x 向右、y 向下。两张地图均为 12×8 个 64×64 逻辑格，Tiled 为 48×32 个 16×16 素材格；逻辑格 `(x,y)` 的 Tiled 左上角为 `(4x,4y)`，游戏中心为 `((x+0.5)×64,(8-y-0.5)×64)`。下列全部工位与交互坐标沿用 V0.2 原图，V0.3 仅调整视觉层。

## 开张日

出生点 `(5,5)`。外圈为墙。工位占一个逻辑格。交互点为相邻且可行走的逻辑格。

| ID | 类型 | 名称 | 格坐标 | 交互点 |
| --- | --- | --- | --- | --- |
| 101 | IngredientShelf | 番茄架 | (1,1) | (1,2) |
| 102 | IngredientShelf | 生菜架 | (3,1) | (3,2) |
| 103 | IngredientShelf | 蘑菇架 | (5,1) | (5,2) |
| 104 | IngredientShelf | 鸡蛋架 | (7,1) | (7,2) |
| 201 | CuttingBoard | 切菜板 | (8,1) | (8,2) |
| 202 | CookingStove | 炉灶 | (10,3) | (9,3) |
| 203 | PlatingCounter | 装盘台 | (8,5) | (8,4) |
| 301 | ServingCounter | 出餐口 | (10,5) | (10,4) |
| 401 | TrashBin | 垃圾桶 | (10,2) | (9,2) |

## 午间高峰

出生点 `(5,5)`。第二关中央岛台现占 `(4,3)`、`(5,3)`、`(6,3)`、`(4,4)`、`(5,4)`、`(6,4)` 六个逻辑格；Tiled 碰撞矩形为 `(256,192,192,128)`，与 192×128 的木质台面图一致。岛台上方经 `y=2`、下方经 `y=5` 均可从左侧 `x=3` 绕到右侧 `x=7`。外圈为墙。

| ID | 类型 | 名称 | 格坐标 | 交互点 |
| --- | --- | --- | --- | --- |
| 101 | IngredientShelf | 番茄架 | (1,1) | (1,2) |
| 102 | IngredientShelf | 生菜架 | (3,1) | (3,2) |
| 103 | IngredientShelf | 蘑菇架 | (1,5) | (2,5) |
| 104 | IngredientShelf | 鸡蛋架 | (3,6) | (3,5) |
| 201 | CuttingBoard | 切菜板 | (8,5) | (8,4) |
| 202 | CookingStove | 炉灶 | (9,1) | (9,2) |
| 203 | PlatingCounter | 装盘台 | (9,6) | (9,5) |
| 301 | ServingCounter | 出餐口 | (10,6) | (10,5) |
| 401 | TrashBin | 垃圾桶 | (10,1) | (10,2) |

Tiled 的 `FunctionalStations` 对象层保留了原来的 `stationId`、`objectType`、`displayName`、食材架的 `ingredientType`、64×64 占用矩形、`sourceSprite`、`interactionSide` 和 `interactionPointId`。`sourceSprite` 是 V0.2 旧图集引用，为了保护原属性没有改值；V0.3 另加 `presentationSprite`，对应 `StationArt` 图层中的新俯视 PNG。后续游戏集成应优先读取 `presentationSprite`，按 `stationId` 绑定视觉与逻辑，不应再以旧 `sourceSprite` 载入画面。

`InteractionPoints` 中每个点反向保存 `stationId`。`Collision` 层覆盖外墙、工位和第二关中央岛台；第一关没有岛台。外墙碰撞像素矩形为 `(0,0,768,64)`、`(0,448,768,64)`、`(0,64,64,384)`、`(704,64,64,384)`。每个工位仍各占一个 64×64 矩形；第二关旧四块岛台碰撞已合并并扩展为一块 192×128 矩形，不包含周围棕色地板。出生点为 Tiled 像素 `(352,352)`，`PlayerSpawn` 默认隐藏仅为导出干净预览，不影响对象数据。TMX、TSX 和 PNG 引用均为相对路径，游戏使用时需将 Tiled 左上原点 y 坐标转为 Cocos2d-x 左下原点。

## B7 · 流动厨房

独立 04 TMX 复用 03 地板、岛台和工位图。MovingStove 对象层仅给出 A/B/C 落点与 StationArt/Collision 对象 ID 关联，不生成额外炉灶。游戏维护唯一炉灶 #202；其他家具、烘烤台均固定。
