# 轻松小厨（Take It Easy）｜答辩技术索引

从这里进入[课程逐项核对](COURSE_AND_GIT.md)、[功能演示与证据](FEATURE_EVIDENCE.md)、[本轮验收](TEST_REPORT.md)、[分工与 AI 索引](AI_ASSISTANCE.md)、[素材署名](art/ASSET_CREDITS.md)及[运行／构建](../README.md)。轻量包不带引擎或 WAV，不用于编译。报告、PPT 只引用可定位的事实；标记「待」的事项不算验收通过。

## 主要对象与调用

- **启动**：[Win32 入口](../src/platform/win32/main.cpp) → [AppDelegate::applicationDidFinishLaunching](../src/app/AppDelegate.cpp)（GLFW、设计尺寸、资源路径、键盘分派）→ [RestaurantScene::open / onEnter](../src/presentation/scenes/RestaurantScene.cpp)。菜单、模式、选关、教学、游戏和结果是同一类的不同页面；编辑器是独立场景。
- **输入与地图**：[RestaurantScene::keyDown / processCoopFrame / update](../src/presentation/scenes/RestaurantScene.cpp) 管玩家坐标、键位、FIFO 和 HUD；[FormalMapView::load / canOccupy / targetAt / approachFor / moveStation / drawEditableObject](../src/presentation/map/FormalMapView.cpp) 管 TMX、自定义图、交互面与动态几何。正式图源 [BaselineLevels.h](../src/core/BaselineLevels.h)，不是由逻辑工位硬写坐标。
- **核心边界**：[LivePresentationBridge::updateFrame / refresh / collectEvents](../src/presentation/logic/LivePresentationBridge.cpp) 转换命令、快照和事件，拥有抽象 [GameController](../src/gameplay/GameController.h) 的实现。实现 [RestaurantGame / Round](../src/gameplay/GameController.cpp) 管逻辑状态。一个 Round 拥有两份库存（按人数激活）、唯一工位集合、订单、菜谱、计时、计分及事件队列。
- **交互链**：E/J（普交互）、F/K（确认）、R/L（撤回）→ 场景确认目标距离和动态修订号 → 表现桥 → 控制器扣时、处理过期、推进所有工位一次 → 按输入顺序调用对应玩家的工位 → 帧末补单 → 失败反馈、事件声画、本帧快照。用快照画持续状态，用事件显示一次性横幅／音效。交互争用不靠固定 P1 优先。
- **加工与交付**：[makeStation / Interactable](../src/core/Stations.cpp) 按定义创建切菜板、炉灶、装盘台、烘烤台、打包台、出餐口等对象。工位只借用 [InteractionContext](../src/core/Stations.h) 本次的玩家库存与共享状态。[RecipeBook::bestMatch](../src/core/RecipeBook.cpp) 比较食材多重集合；[OrderBook::deliver](../src/core/OrderBook.cpp) 匹配菜谱和履约类型；[ScoreManager::recordDelivery / stars](../src/core/ScoreManager.h) 结算。
- **动态布局**：[DynamicLayout::advance](../src/gameplay/DynamicLayout.h) 只做状态转换；场景用回调请地图更换障碍、图块、交互点并递增修订号。工位 ID 不变，因此继续加工／焦化的是同一份对象。旧目标命令被拒绝，不会改投新位置。
- **编辑器**：[LevelEditorScene::play / load / save / previewMusic](../src/presentation/scenes/LevelEditorScene.cpp) → [game::editor::validate](../src/gameplay/EditableLevel.cpp) 与 [ReachableKitchen](../src/shared/KitchenGeometry.cpp) 检查 24×16 布局 → [LevelStorage::save / load](../src/gameplay/LevelStorage.cpp) XML 槽位持久化 → push 场景，以草稿副本启动同一表现桥 → 返回时 pop 保留编辑页。BFS 检查交互侧，不进入实体工位。
- **音频**：[AudioManager::enter / leave / updatePause](../src/presentation/audio/AudioManager.cpp) 管理一个 BGM 声部。菜单页离开时允许复用声部，下一页若是同曲不重开；换曲先停旧声部；离开对局清理玩法音效，结算不播 BGM。编辑器试听走自定义曲目映射。

## 玩法状态和扩展入口

- [库存](../src/core/PlayerInventory.h)：九格各自保存物品类型和数量，同类型优先堆至三件。选中格同时是角色手持视图；只转移一件。成功入包后才移除工位产物，失败时保留。
- [切菜、烤箱、炉灶状态](../src/core/Stations.cpp)：原料 → 计时 → 切好或烤好；可焦化产物在就绪窗口未取时变焦。炉灶先收料再确认成菜，加工中不可撤回；装盘确认无需再计时；打包等待后可取，不能拆包、无需耗材、不烧焦。垃圾桶处理焦物。具体时间、食材与菜表见[经营规则](../resources/data/RestaurantRules.h)。
- [订单](../src/core/OrderBook.cpp)：创建 → 活动倒计时 → 已交付或过期；同菜可同时有堂食与外带，但活动池去重的是「菜谱＋履约」。匹配顺序为活动容器中最早匹配项；单次交付移除一项。错口、焦菜、过期不给正确交付分。关卡到零先终止本帧，不再处理交互。
- [评价](../src/core/ScoreManager.h)：连续有效交付间隔 ≤12 游戏秒，连击加 0/20/40/60（封顶）；连击窗口超时或订单过期会断连，失败交付本身不给分、不计一次交付，参见[测试](../tests/unit/ScoreTests.cpp)。零分零星，正分起一星，半目标向上取整二星，达标三星；不限制选关、不提前结束。
- **扩一种菜**：先改经营配置的食材状态、加工步骤、收尾工位、分值与关卡启用名单，再补图标、本地化和相应逻辑用例。既有加工机制无需加新工位类。
- **扩工位或新规则**：工位类型与定义 → 工厂与具体行为 → 关卡 TMX/编辑器映射和校验 → 快照、提示与测试。改订单或加分机制则修改订单簿或计分器，不在 HUD 重复写规则。

## 指定 C++ 特性：可当场打开的三个实例

1. **类与虚函数多态**：[Stations.h](../src/core/Stations.h) 的 `virtual ActionResult interact(...)=0`，结合 [Stations.cpp](../src/core/Stations.cpp) 的工厂与实现。控制器不必为每种工位维护动作大分支；新增类型仍须登记工厂和配置。替代是标记联合＋集中分派。验证：`core.v23_recipes`、`core.expansions`。
2. **STL 容器与迭代器**：[OrderBook.cpp](../src/core/OrderBook.cpp) 在 `findActive / deliver` 中用活动订单容器查找、取值再删除。容器天然表达创建顺序，`erase` 后不再依赖旧迭代器。可用哈希表按键索引，但仍需维护时间／顺序，当前最多几单不值得并行维护两套结构。验证：`core.order_diversity`、`core.expansions`。
3. **C++17 类型**：[GameTypes.h](../src/core/GameTypes.h) 的 `std::variant<Ingredient, Dish, BurnedDish>`、[GameEvent.h](../src/core/GameEvent.h) 的事件变体及 [GameSnapshot.h](../src/core/GameSnapshot.h) 的 `std::optional`。避免 type tag 与无效指针／字段不一致，仍由业务校验「是否能交付」。替代是手写标签加联合或堆对象多态。验证：`core.b1_feedback`、`core.game_interface`。

可另外讲：动态机模板回调把几何与计时解耦；`unique_ptr` 表示控制器独占工位；初始化输入不一致用 `invalid_argument`，存档错误用错误字符串，边界不混淆。

## 文档导航及历史时效

- 现行：根 [README](../README.md)、[课程与 Git](COURSE_AND_GIT.md)、[功能证据](FEATURE_EVIDENCE.md)、[测试](TEST_REPORT.md)、[编辑器](LEVEL_EDITOR.md)、[资产映射](../resources/assets/README.md)、[第三方说明](third-party/README.md)及本文。
- 架构及阶段演进：`architecture/` 是既有架构说明；`decisions/` 为项目范围决策；`B4_COOP` 为双人按键和设计，旧段落写「两关」是阶段记录；`INTEGRATION_WITH_SONGZI` 是早期接口集成；`GrayboxPrototype` 是不进入正式运行目标的旧原型；`V24_DEVELOPMENT_SPEC` 是计划／规格。
- 历史核查：`DEV_PROGRESS`、`RELEASE_NOTES`、`configuration-record`、`PACKAGING_V23`、`B92_DELIVERY`、`ENGINEERING_REVIEW` 及 `ARCHIVED_ITEMS*.csv` 记录阶段交付/归档；`*_ACCEPTANCE`、`test-plan/`、`acceptance/`、`evidence/previous-build/`、`evidence/B92/` 和订单 trace 不算本轮证据。轻量包不含完整历史二进制、日志和图片。
