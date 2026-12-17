# Architecture baseline

The repository separates engine-facing presentation code from portable game
rules:

- `src/core`: pure C++17 rules and data; no Cocos2d-x headers.
- `src/app`: application lifecycle and scene startup.
- `src/presentation`: Cocos2d-x scenes, UI, animation, and input adapters.
- `src/platform`: platform entry points and platform-specific adapters.
- `src/gameplay`: restaurant-specific orders, recipes, stations, levels, and
  scoring orchestration.
- `src/network`: optional transport and synchronization adapters; disabled by
  default and never the owner of gameplay rules.

Keep logic in `src/core` whenever it can be tested without opening a window.
The single-player game must remain complete when networking is disabled.

## B7 / B8 实现与答辩

- [正式关卡表](../../src/core/BaselineLevels.h) 将展示索引和稳定业务 ID 分开，集中声明地图、名称、难度、音乐；[经营规则表](../../resources/data/RestaurantRules.h) 让 04 只覆盖烘焙版的目标分。后端继续使用原音频生命周期。
- [DynamicLayout::advance](../../src/gameplay/DynamicLayout.h) 是可注入随机种子的时钟状态机。它只发事件和调用尝试移动回调，不拥有玩家或炉灶。[FormalMapView](../../src/presentation/map/FormalMapView.cpp) 通过 TMX 对象 ID 登记精灵和碰撞；更新同一个工位的空间字段与修订号。[RestaurantScene](../../src/presentation/scenes/RestaurantScene.cpp) 再移动浮层、刷新玩家目标，并在同帧动作提交前检查修订号。
- [ReachableKitchen](../../src/shared/KitchenGeometry.cpp) 从出生点搜索四邻接站立区域。每条边验证玩家扫过的范围；站位测试选工位外侧。B7 缓存三张候选的连通掩码后检查实时玩家位置；B8 从每个启用的出生点分别搜索。
- [EditableLevel](../../src/gameplay/EditableLevel.cpp) 是值类型：选择、放置、删除是编辑操作，经营规则从正式预设派生。[LevelStorage](../../src/gameplay/LevelStorage.cpp) 通过白名单读取 XML，使用同目录的临时文件替换，槽位与显示名称无关。
- [LevelEditorScene](../../src/presentation/scenes/LevelEditorScene.cpp) → 校验 → pushScene(正式游戏) → 自定义地图适配 → [LivePresentationBridge](../../src/presentation/logic/LivePresentationBridge.cpp) → [GameController](../../src/gameplay/GameController.cpp)。用 shared_ptr<const EditableLevel> 让重开、游戏、结算都使用同一个只读定义；popScene 回到保留的编辑器。Round 的工位和背包从不回写该定义。
- 答辩建议：现场解释为何移动不会重置烧焦时间；为何只校验目标空位仍可能困住玩家；为什么修订号能阻挡旧 E/J 指令；演示编辑器篡改地图与正常经营是两个不同生命周期，以及写入中断时为什么旧存档仍可载入。

## B8.1 / B9.1

编辑器长标题只用于渲染；XML 保存稳定 ID。试听调用同一路由替换 AudioManager 的单一 BGM 声部，不额外建立玩家；暂停与设置仍使用现有生命周期。正式外带配置重用烘焙菜谱，编辑器旧外带预设继续用六菜。正式入口、编译目标和发布资源边界见 [工程审查](../ENGINEERING_REVIEW.md)。
