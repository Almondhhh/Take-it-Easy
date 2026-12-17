# 限时餐厅 V0.3 美术规范

正式地图沿用已经冻结的 Corner Cafe 样板房方向，细节见 `style_test/ART_DIRECTION.md`。统一采用正交俯视、16×16 原始像素图块和最近邻整数倍放大；当前逻辑格为 64×64，四个图块对应一个逻辑格。两张地图仍为 12×8 逻辑格（Tiled 48×32 图块、768×512 原始像素），适配原有窗口与 HUD 区域。

颜色和素材：低对比深暖木地板用于餐厅／过道，暖奶油地板用于主要工作区；米色边墙、蜂蜜木柜、鼠尾草绿盆栽为统一主色。九个工位使用样板房的顶视 PNG，第二关岛台采用同色系大木台。只从 Corner Cafe & Bookshop 包取地板纹理与调色来源，未混入其他素材包。原包明显带立面的家具仍不采用。

第一关用开阔中心和集中食材架展示“开张日”；第二关中央岛台扩至 3×2 逻辑格，与完整碰撞矩形对应，左侧暖棕木地板连续可走，上下各有一条绕行路线。分散食材与岛台体现“午间高峰”。家具和盆栽装饰落在已有外墙碰撞范围内；蓝绿色方形地毯已按 Almond 意见从样板房及正式地图移除。视觉层与工位、碰撞、交互及出生点对象分离。

图层顺序：`Ground`、`FloorDetails`、`Walls`、`BackDecorations`、`Furniture`、`FurnitureArt`、`StationTiles`（旧图块层，隐藏且已清空）、`StationArt`、`FunctionalStations`、`Foreground`、`Collision`、`InteractionPoints`、`PlayerSpawn`、`DebugLabels`。碰撞、交互、出生点和调试层默认隐藏，便于导出无调试标记预览。`FunctionalStations` 中旧 `sourceSprite` 保留，新增 `presentationSprite` 指向最终美术，交接规则见 `MAP_OBJECTS.md`。
