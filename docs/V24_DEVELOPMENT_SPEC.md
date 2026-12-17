# 轻松小厨 Take it Easy — V2.3 基线上的 V2.4 增量开发规格

**V2.4｜以当前工作目录源码与分阶段验收为准**

**B7 现行展示**：01 开张日（难度 1/5，目标 500）、02 午间高峰（2/5，800）、03 烘焙小馆（3/5，650）、04 流动厨房（4/5，750 暂定）、05 外带小站（4/5，750）。编号只用于展示和导航，规则、地图、音乐按稳定关卡配置关联；`bakery` 复用原 TMX 与规则。五个目标在单双人模式共用。结算保留三颗成绩星和「打烊啦！」标识，按真实星级依次显示「明天再努力！」「初露锋芒！」「生意不错！」「满星小厨！」。

> 现行基线是交接时的 B4.1 源码，不是 V2.3 ZIP。§0–§6 中的旧审查、故障和已实施阶段保留为历史；现行控制、星级和声音见 [操作说明](../README.md) 与 [开发记录](DEV_PROGRESS.md)，实测状态见 [测试报告](TEST_REPORT.md)。不为本轮运行 Git，不重做 B0–B4.1。

> 本文完整替代旧《TakeItEasy_V0.9_游戏规则与Codex开发规格.md》的开发指导用途。旧 V0.8/0.9 仅作为历史设计参考，不能用来覆盖 V2.3 实际代码。正式交付版本名由团队确认，本文暂称 V2.4（含多个可独立交付的里程碑）。不要求一次实现全部扩展；每一批均须可构建、可测试、可独立试玩。

## 0. 给 Codex 的总指令与事实来源

- 基线：`TakeItEasy_V2.3.zip` → `轻松小厨_TakeItEasy_V2.3/项目源码/`。该目录才是 CMake 工程根目录；同级 `Windows_可运行版/` 和单文件 EXE 是交付物，不是开发目录。快照不含 `.git`，不可凭空认定来自某一提交。先和队友核对真实远程仓库及提交，禁止覆盖旧仓库、强制推送或把快照冒充既有 Git 历史。
- 源码依据：`src/core/`、`src/gameplay/`、`src/presentation/logic/`、`src/presentation/scenes/RestaurantScene.*`、`src/presentation/map/FormalMapView.*`、`src/app/AppDelegate.cpp`、`resources/data/RestaurantRules.h`、正式 TMX、`CMakeLists.txt`、`CMakePresets.json`、`README.md`、测试与 `docs/V23_ACCEPTANCE.md` 等。旧 CSV 灰盒、KitchenScene、旧测试并非正式游戏的首要开发入口。
- 验收依据：老师《2026年程序设计范式期末项目说明》第1、2–3、4页（基础功能、OOP、Git、至少三项指定 C++ 特性、可选功能、素材许可及 AI 使用记录）；V0.8 §5–8、12–18 与旧 V0.9；用户实际试玩所报告的反馈问题。老师要求“同一时间只持有一件物品”，V2.3 是九格×3库存、当前格一次转移一件。保留这一已确认设计，但务必问助教是否认可快捷背包与该条款的解释；不要自行改成空手单物品模式或宣称老师已经认可。
- 本次核查：读取真实代码、配置、测试和版本说明；用 Linux g++ -std=c++17 单独编译运行 EnvironmentInfoTests、GameInterfaceTests、OrderDiversityTests、V23RecipeTests，均 exit=0。未在 Windows 运行 EXE，未重新构建完整 Cocos/MSVC 工程；不把此前报告、截图和测试注入画面当成本次人工试玩。旧 `RestaurantGameplayTests` / `InventoryV21Tests` 仍编译目标存在但未注册 CTest，不能宣称其通过。队友文档记载 Debug CTest 4/4，Release 第四测试被环境移除；本次 Linux 结果不能替代 Windows Debug/Release 验收。
- 证据标签：**[现有]** 已由源码支持；**[缺陷]** 源码可定位；**[试玩]** 用户报告，需窗口复现；**[提案]** 本文新规则；**[待验]** 尚未实际验证。任何新代码接口均为迁移建议，不强制使用同名类；先检查实际版本是否已变化。若本地仓库较此 ZIP 更新，先提交差异清单，不盲目实施。
- 强制保留：九格、数字键、每格最多3件、同 itemId 才堆叠、自动选择成功接收格（现有特定操作）、原配方与分数、两张正式 TMX、界面缩放和像素风、教学、原单人流程、现有移动速度和几何交互，不因旧文档或加分项重做。
- 任何非法动作不得消耗物品/改变工位/完成订单/加分（时钟独立推进）；逻辑层唯一真实状态，UI 不生成物品或计算分数；统一事件一次消费；新功能仅在对应配置启用；未达标的阶段不合并。不要改引擎 `external/cocos2d-x`，不要提交 build、dist、`.vs`、大压缩包、个人路径及密钥；新素材登记来源/许可/用途。保存相关 AI 对话与模块记录，确保负责成员能解释代码。

## 1. 真实 V2.3 规则（禁止沿用旧 V0.9 数值覆盖）

### 1.1 实际菜谱和加工

规则唯一来源 `resources/data/RestaurantRules.h` → `src/core/BaselineLevels.cpp::baselineLevelRules` → `RecipeBook`。`RecipeDefinition` 含 recipeId、requirements（IngredientAmount + processingSteps）、baseScore、finishStation。菜名、图标当前分散在 `LivePresentationBridge.cpp::dishName/ingredientName` 与 `RestaurantScene.cpp::itemIcon`，后续新增菜时三处都须接入，建议增设统一展示表，但不把 Cocos 依赖引进 core。

| ID | 名称 | 所需实际状态（各1） | 完成工位 | 基础分 | 关卡 |
|---|---|---|---|---:|---|
| D01 | 番茄生菜沙拉 | Chopped番茄 + Chopped生菜 | PlatingCounter | 130 | 1、2 |
| D02 | 蘑菇汤 | Chopped蘑菇 + Raw牛奶 | CookingStove | 160 | 1、2 |
| D03 | 煎蛋 | Raw鸡蛋 | CookingStove | 100 | 1、2 |
| D04 | 蔬菜汉堡 | Raw面包 + Chopped番茄 + Chopped生菜 | PlatingCounter | 200 | 1、2 |
| D05 | 平底锅蘑菇披萨 | Raw面包 + Chopped蘑菇 + Raw奶酪 | CookingStove | 240 | 2 |
| D06 | 蘑菇芝士烘蛋 | Chopped蘑菇 + Raw鸡蛋 + Raw奶酪 | CookingStove | 260 | 2 |

- 食材架无限供料；7种食材。切配只接受 Raw番茄/生菜/蘑菇，自动加工2.5s；完成为 Chopped，切菜板不烧焦。牛奶、面包、奶酪、鸡蛋不切。V2.3 热菜是整道 Dish，而非旧版 Cooked蘑菇/熟鸡蛋再装盘；炉灶 E 收集材料进入 Plating，合法完整配方仍必须按F才开火；D03 4s，其他现有热菜6s，完成后5s未取成为 BurnedDish。恰好达到加工时间为Ready，恰好到安全期终点为Burned；dt跨两阶段继续累计，不重置。冷食按F生成 DishReady，E取成品；R撤回最后加入的食材。
- `RecipeBook::bestMatch(contents, finishStation)` 过滤完成工位，按类型+状态+份数匹配（与顺序无关），候选缺少总份数最少、同数 recipeId 字典序最小。F只接受精确配方。任何在本关启用菜谱中的有效子集可提前备料，不依赖当前订单。`PlatingCounter::confirm` 当前要求发起者背包可以容纳成品才允许 F，即使成品仍在工位，保留为单人兼容规则；双人专门讨论修改。
- `GameTypes.h::Item=variant<Ingredient,Dish,BurnedDish>`；`Dish{recipeId}` 与 `BurnedDish{recipeId}` 不同类型。`itemId` 为 RAW_/CHOPPED_/COOKED_/BURNT_ + 类型、DISH_Dxx、BURNT_DISH_Dxx；Milk/Bread/Cheese 当前直接 MILK/BREAD/CHEESE（新增状态时必须审查是否冲突）。不要写旧类 IngredientItem/DishItem/RecipeCatalog/OrderManager 当成现有类。

### 1.2 九格库存与每次交互

`src/core/PlayerInventory.h`：`array<InventorySlot,9>`，每格 optional<Item> 与 quantity，最多3；`heldItem()` 返回 selected_ 这一格中的 Item，不另存手持副本。`tryHold(item,selectReceived)` 先找从前向后首个同 itemId 的非满堆，再找第一个空格；成功时按参数切选，失败不改。`clear()` 名称实际语义是从当前格扣一件（减到0重置 optional），不是清空所有库存；改造时可增加明确的 consumeSelectedOne wrapper 或重命名并迁移调用，禁止误清整格。`selectSlot` 模运算循环索引。E食材架 `tryHold(ingredient)` 默认不切选，因此选中格可仍是原物；E取回加工品/成品与R撤回使用 `true` 自动选中接收格。当前选中格有物不妨碍从架拿料或接收成品；满格时拒绝且原工位状态保留。角色画面显示选中格的一件物品，库存容量最大27件（非27件同时操作）。保留既有行为，禁止用 HandNotEmpty 一概拒绝。

| 工位 | E 行为 | F | R |
|---|---|---|---|
| 食材架 | 放入背包可用格/堆叠 | 无 | 无 |
| 切菜板 Idle | 取当前格一份 Raw 合法食材并立即加工 | 无 | 无 |
| 切菜板 Processing / Ready | 未完成拒绝 / 完成后直接入背包并切槽 | 无 | 无 |
| 炉灶 Idle/Plating | 收集当前格合法材料，一次一份 | 精确匹配开始加热 | 取回最后一份到背包并切槽 |
| 炉灶 Processing/Ready/Burned | 未完成拒绝 / 取整道成品 / 取烧焦菜 | 拒绝或提示先取走 | 拒绝或提示先取走 |
| 装盘台 Idle/Plating | 加入一份 Chopped或面包且属于有效冷食子集 | 完整时生成DishReady | 撤回最后一份 |
| 装盘台 DishReady | 取成品，即使选中格已有别的物品 | 提示先取成品 | 提示先取成品 |
| 出餐口 | 匹配当前选中格 Dish 并消耗一份 | 无 | 无 |
| 垃圾桶 | 丢弃选中格一份（不扣分） | 无 | 无 |

### 1.3 真实订单、计分、关卡

| 参数 | opening-day / 第一关 | lunch-rush / 第二关 |
|---|---:|---:|
| 总时长 | 150s | 180s |
| 目标分 | 500 | 800 |
| 初始 / 最大在做订单 | 2 / 2 | 3 / 3 |
| 普通订单 | 65s | 55s |
| 急单 | 0% | 后续生成20%，35s、基础分×1.5向下取整 |
| 权重 | D01–D04：30/25/25/20 | D01–D06：18/17/17/17/16/15 |
| 声明冷却字段 | 14s | 11s |
| 实际补单 | 帧末立即补满可用菜 | 同左 |

`OrderBook::refill()` while 补至 maxActiveOrders，按约20张权重券洗牌袋；同菜 Active 不重复，尽量避开最近两张及同类制作流程，候选不足先放宽历史/类别限制，但不放宽在做去重。初始全普通。当前 `orderCooldownSeconds` 保留但未使用；不得悄悄恢复冷却、改权重或允许同菜重复。交付 `OrderBook::deliver(recipeId)` 查找当前有效单并删除，返回 OrderDelivered（急单分已乘倍率）；默认在做唯一，未来若允许同菜重复须显式按最小 orderId/FIFO。旧 F/R、旧 T01–T53 用例中的菜谱和重复订单假设不能照抄。

`ScoreManager::recordDelivery`：首次×1；距上次成功<=12s连击加1，否则从1开始；第2/3/4及以上分别加20/40/60。订单超时立即断连，超过12秒的连击随模拟时钟清零。本段计分规则未因B4.1调整。**B4.1起，关卡目标分就是三星目标**，历史的目标×1.0/×1.3/×1.6阈值已废弃。单人和双人一律0分零星、正分一星、达到向上取整的半目标二星、达到目标三星。第一关阈值1/250/500，第二关1/400/800。过早达标不结束游戏、不限制选关；关卡结束仍先于订单更新和交互，未完成订单不增加 expired 数。

### 1.4 正式场景、地图、教学和构建入口

- `AppDelegate.cpp` 启动 `RestaurantScene::open(Page::Menu/...)`；正式页面由 RestaurantScene 管理，`buildGame/buildResult/buildSelect/showHelp/setPaused/keyDown/updateTarget/updateHud/update` 是实际接入点；旧 `MainMenuScene/KitchenScene/HUDLayer/PlayerController` 等灰盒路径不要误改当正式入口。
- 两图 `resources/maps/level_01_opening_day.tmx`、`level_02_lunch_rush.tmx`；`FormalMapView::load` 解析 Tiled `FunctionalStations`、`Collision`、`InteractionPoints`、`PlayerSpawn` 等；`StationArt` 等对象美术由正式地图渲染。101番茄、102生菜、103蘑菇、104鸡蛋、105牛奶、106面包、107奶酪（第二关）；201切菜板、202炉灶、203装盘台、301出餐、401垃圾桶。第一关11工位，第二关12。不要改正式图路径、原工位ID和坐标，新增图独立保存。
- 地图逻辑坐标边界768×512，`mapOrigin(35,83)`、`MAP_SCALE=1.125`、1280×720设计分辨率（实际窗口可缩放）；`PLAYER_SPEED=115*1.2*1.3*1.3=233.22`地图单位/s，WASD移动、斜向归一化、逐轴碰撞、半径9、移动dt截断0.05s。`FormalMapView::approachFor` 按工位矩形四边候选站位，最多42单位，候选用半径8，线段12次采样用半径4，无遮挡；`targetAt` 最近站位，同距比较 Tiled 交互点距离。F/R当前只对202/203，E对实际 target；左右方向键循环切格，1–9直选，ESC暂停。F12截图、F3调试几何。别把旧72px/180速度/方向键移动写入正式单人。
- 既有独立教程 `Page::Tutorial`，`LivePresentationBridge::startTutorial` 固定 D01、D03 两单，`update(...,freezeOrderClock=true)` 只冻结关卡/订单/连击时钟而仍加工。教程状态机 `tutorialAction/refreshTutorial` 依赖原ID和具体动作、数字切槽、烧焦后恢复，完成后进入第一关。保留教学、帮助、菜单、暂停、重开；禁止测试钩子或教程逻辑混入普通关。扩展关另加可选说明，不破坏原教学。
- `AppDelegate` 后台/恢复入口、`RestaurantScene::setPaused`、窗口缩放已有实现；实际失焦与按键卡住需 Windows 验证。任何新计时需尊重 Playing/Paused/Result 及教程冻结差异。

## 2. 源码缺陷与优先级（B0 审查记录）

| ID | 证据位置 | 现状/风险 | 要求 |
|---|---|---|---|
| F01 P0 | LivePresentationBridge.cpp::update | refresh 后 consumeEvents 结果被丢弃 | 保留并传递所有一次性事件 |
| F02 P0 | 同文件 submit | 仅遇首个 OrderDelivered 返回字符串；其余事件丢失，Rejected 只映射通用名称，忽略缺料参数 | 结构化结果+完整事件队列 |
| F03 P0 | Stations.cpp::CookingStove::advance | 热菜变 Ready/Burned 无事件，只有烧焦次数增加；旧 ProcessingFinished/IngredientBurned 类型用于单食材 | 新 DishCookingFinished/DishBurned 或统一类型安全事件，不虚构 Ingredient |
| F04 P0 | Stations.cpp ServingCounter/PlatingCounter/CookingStove | BurnedDish 被通用拒绝，未区分超时历史、缺料/先切配原因 | 专用 reason 与下一步提示 |
| F05 P1 | ScoreManager.h, GameSnapshot.h, PresentationBridge.h | 有 combo 值但表现快照未映射；无剩余/最高值 | 完整计分视图 |
| F06 P1 | RestaurantScene.cpp::buildResult | 达标直接画3颗星，不读取 core stars；已有完成/超时/烧焦统计，不需重做统计 | 真星级、差额、最高连击 |
| F07 P1 | RestaurantScene.cpp::updateTarget | 只显示E淡入淡出；无正式游戏目标外框（教程另有高亮） | 高亮与同一 target 绑定 |
| F08 P1 | RestaurantScene.cpp::itemIcon | 切配与原料共用 PNG，未知ID默认番茄可能误导；Cooked蛋图存在但实际热菜是D03 | 状态图注册/正确降级 |
| F09 P1 | RestaurantScene.cpp::updateHud | 订单仅急单文字与剩余时间变色；card按索引重建，无法保留完成动画；烧焦已有风险条/烟雾，无明确秒数 | 订单ID视图、非阻塞通知、具体状态 |
| F10 P2 | RestaurantScene.cpp keyDown/updateHud | 202/203/201硬编码，finishAtStove bool、订单行最多3、固定3卡；新工位/双人/编辑器需迁移 | 按类型/能力/配置，不改现有ID |
| F11 P2 | GameController.cpp::checkRecipeStations | 检查食材及processingSteps，但未显式逐菜检查 finishStation；强制所有有菜关均有装盘台 | 新图验证 recipe.finishStation 及配送/垃圾设施，正式两图保持完整 |
| F12 P2 | FormalMapView.h/.cpp | obstacles_ 裸Rect数组无owner，几何固定边界，target返回vector元素指针 | 动态/编辑器阶段引入稳定几何ID/查询；非此阶段不重写 |
| F13 P1 | CMakeLists.txt tests | 4组当前测试，旧2组因菜谱不匹配未注册；不能把旧测试当有效验收 | 补针对真实规则的新测试 |
| F14 待验 | RestaurantScene::keyDown submit(0), update(dt) | 输入与时钟分两条调用；未来同帧双人/动态需定义动作顺序；单人现有行为不能无意改变 | B1保持接口，B4再迁移统一动作队列并回归 |
| F15 待验 | OrderBook::refillBag | 若可用券仅含当前在做菜，会补新袋；长期极端自定义权重下券可能累积 | 先压力测试，不随意改变分布；编辑器拒绝全零权重 |
| F16 待验 | PlatingCounter::addIngredient/confirm | 硬编码 Chopped 或 Bread；未来扩展 Baked 需改为完整配方校验；confirm 解引用 bestMatch 假定始终存在 | 新工位阶段显式检查、保留当前合法冷食 |
| F17 P1 | RestaurantScene::seconds | 直接int截断，尚未过期的0.x秒可显示00:00 | Active时向上取整，0才表示过期；逻辑时钟不改 |

## 3. B1 — 反馈数据、订单生命周期和失败原子性（先做逻辑，不重画整个UI）

### 3.1 一次性事件管道与兼容

保留真实三层：`GameController::getSnapshot()`（可重复读）、`consumeEvents()`（取走一次）、`ActionResult`（每次动作对应结果）。`LivePresentationBridge` 当前已经转换类型，是唯一正确的适配层，不要让 RestaurantScene 引用 core 私有 Round 或手工计算业务。

建议：`PresentationEvent`（type、eventSeq、playerId 默认1、orderId、recipeId、stationId、itemId、score breakdown、reason 或展示字段）与 `PresentationFeedback`（status、failureReason、candidateRecipeId、missing list、actor/target、message/show/applied 兼容）。`PresentationBridge::takeEvents()` 返回并清空局内队列。`LivePresentationBridge::collectEvents` 在 update 和 submit 后调用一次 controller.consumeEvents()，完整转换且按原序追加；`refresh()` 不清事件队列。Scene 每帧更新及按键回调之后 drain 一次，教程 `tutorialAction` 继续以 applied 驱动。事件不要绑定已删除 order/站位指针；`eventSeq` 每局递增；新局清队列、动画及去重状态；无需求不要引入线程。先迁移数据结构再增加UI。保留当前 `submit` 返回成功状态；成功通知只有事件路径负责，避免 submit 和 event 各播放一次。

建议 core 新增（也可扩展现有 struct）：

```cpp
// 增量字段，注意现有聚合初始化及所有调用点同步修改；不要求照搬。
struct ScoreBreakdown { int baseScore{}, rushAdjusted{}, packageBonus{}, comboBonus{}, totalDelta{}, totalAfter{}; };
struct DishCookingFinished { StationId stationId; RecipeId recipeId; };
struct DishBurned { StationId stationId; RecipeId recipeId; };
// OrderDelivered 保留 orderId, recipeId, scoreDelta, comboBonus；追加 isRush、baseScore、
// comboCount、scoreTotalAfter、后续 playerId/fulfillment，兼容默认值。
```

- `CookingStove::advance`: Processing→Ready 发一次 DishCookingFinished，Ready→Burned 发一次 DishBurned，burnedItems+=1；大dt跨两个阶段事件顺序保持（完成→烧焦），UI可合并为最终烧焦提示，不播误导音效。切菜板沿用 ProcessingFinished；`PlatingCounter` 完成可增加 DishPlated；垃圾桶丢弃可增加 ItemDiscarded，切格/拾取只用动作结果。必要时给 ProcessingStarted 事件但不与动作结果双触发。所有 `std::variant` visitor 补新类型；编译警告未覆盖枚举也须处理。
- 订单到期先标记/记录历史、发布 `OrderExpired{orderId,recipeId,...}`、统计、清旧连击，再推进工位；交互在有效单上执行，正常更新末尾即时补齐。新增 `OrderCreated`（ID/时限/类型）或由快照差分识别新卡，二者只选一条用于动画。关卡结束优先，停止订单、丢弃未执行动作。教程 freezeOrderClock 禁止补单，原两单结束后教学跳转保留。
- 成功交付的事务：校验物品（variant 类型/状态）→ 查有效订单→ 原订单删除并返回分数明细→ 当前槽 `clear()` 扣一件→ `ScoreManager` 计分→ stats completed++→ OrderDelivered；检查不变量，所有新失败必须在变更前处理。无需引入数据库事务；单线程按序执行，异常前置校验避免半途状态不一致。不要在UI计算/补发分数。库存数量大于1时仅扣一份。
- 如接入 UI 消息需要旧订单信息，事件必须自带数据（id、菜名通过 catalog、isRush、订单原时限等），不要在已删除订单上找指针。

### 3.2 提前备菜与超时提示（明确区分）

V2.3 菜谱与订单未绑定，允许囤积已加工材料/成品；保持。`OrderBook` 新增 round 内有限历史，例如 `deque<ExpiredOrderRecord>`（最多32条、记录 id/recipeId/expiredAtSimTime，扩展后另有 fulfillment）。可用 `lastExpiredByRecipe` + 历史统计代替；推荐提示窗口30模拟秒，超过则普通暂无订单。历史仅用于文案，不影响 `deliver` 或配方；重开清除。当前活跃同菜优先：即使此前一张同菜超时，新有效同菜仍正常交付。若订单在上一帧已经补成同菜，正确交付新单，不显示阻断性旧超时提示。未来双人共用历史，外带按交付方式分别保存。

| 场景 | 规则 | 反馈 |
|---|---|---|
| 旧单超时当帧 | 失效，计超时1，连击中断一次 | 顶部“订单超时 · 蘑菇汤”+旧卡红色动画 |
| 冷食F合法确认，暂无同菜有效单 | 允许生成成品（仍需遵守现有容量） | “当前暂无番茄生菜沙拉订单，可提前备菜” |
| 炉灶F合法开火，暂无同菜有效单 | 允许加热，完成/烧焦计时正常 | “当前暂无蘑菇汤订单，可提前烹饪” |
| 多种候选、只有合法子集 | 不绑定候选订单，不提前误报超时 | 展示候选及缺料（F才拒绝） |
| E出餐、同菜有效订单 | 正常交付一次 | 成功反馈；过去的超时不影响它 |
| E出餐、无有效同菜且30s内该菜超时 | 拒绝，背包不变 | “该菜品订单刚刚超时，暂无可交付订单” |
| E出餐、无有效且无近期超时 | 拒绝，背包不变 | “当前没有这道菜的订单，可留作备餐” |
| 之后新生成同菜 | 之前的成品仍可交付 | 无需重做、不绑定历史orderId |

关键：成品只是 recipeId，不存“该菜过期”；不要根据订单颜色拒绝装盘或烹饪。`FailureReason::ExpiredMatchingOrder`（新增，名称可调整）、NoMatchingOrder；`NoActiveOrderForRecipe` 是成功附加提醒而非 Rejected，使用 ActionResult info/PresentationFeedback hint 或结构化事件，不要让合法制作返回失败。超时历史不需要持久存档。

### 3.3 具体失败原因矩阵（按实际 V2.3 优先级）

| 动作/场景 | 期望 | 文案（例） |
|---|---|---|
| 任何加工/装盘/出餐尝试投入 BurnedDish 或 Burned Ingredient | Rejected 专用 BurnedItem；当前槽不变；若工位Ready的E实际是取回不是投入，应先按工位语义取回，不误报 | 食物已烧焦，请前往垃圾桶丢弃 |
| E食材架背包满且无可堆叠 | InventoryFull；不减资源 | 物品栏已满，请清出一格或同类堆叠空间 |
| E食材架，当前格非空但背包有空间 | Applied 保持原选择 | 已获得番茄×1（显示接收槽） |
| E加工中工位 | ItemNotReady；加工不受影响 | 正在切配/加热，还需 X 秒 |
| E空切菜板拿鸡蛋/面包/牛奶/奶酪 | 不允许切配，保留食材 | 鸡蛋无需切配，请直接入锅；牛奶无需切配，按菜谱入锅 |
| E切菜板拿已切食材 | 拒绝 | 已切配，请放入对应完成工位 |
| E炉灶拿 Raw蘑菇 | NeedsChopping | 蘑菇需要先切配，再入锅 |
| E炉灶拿其他不匹配材料 | InvalidIngredientForStation/InvalidRecipeCombination | 与当前锅内食材不匹配，按R撤回最近材料 |
| E装盘 Raw番茄/生菜 | NeedsChopping | 先切配再装盘 |
| E装盘 Raw面包属于D04有效子集 | Applied | 已加入面包，不提示非法 |
| E装盘/入锅合法材料 | Applied，扣选中槽一份 | 已加入 · 还缺…（可选持续状态） |
| E装盘容量超3 | PlateFull | 餐盘已满，按F确认或R撤回 |
| E装盘组合不合法（含重复超配方数量） | InvalidPlateCombination | 此组合不符合菜谱，按R撤回最近加入的材料 |
| F锅/盘合法子集缺料 | IncompleteRecipe，保持原内容 | 蘑菇汤还缺牛奶×1；汉堡还缺切好生菜×1 |
| F锅/盘空 | NoEffect/轻量上下文 | 请先放入食材；不弹全局错误 |
| F/R工位Ready/Burned/DishReady | Rejected | 先按E取走成品/烧焦菜 |
| E Ready但背包无法接收 | InventoryFull，不清工位 | 物品栏已满，腾出空间后取走 |
| R Plating背包满 | InventoryFull，最后一份仍在工位 | 腾出空间后再撤回 |
| R Plating当前格非空但背包可接收 | Applied，自动选接收格 | 已撤回×1 |
| E出餐持原料/切配品 | InvalidItemForServing | 这里只收成品菜；请按F确认装盘或烹饪 |
| E出餐无单 | 见3.2 | 暂无/刚超时（不吞菜） |
| E垃圾桶有物 | Applied扣一份 | 已丢弃×1，不扣分 |
| E/R/F无目标/空手不适用 | NoEffect | 不误报成功；可在键位提示中置灰 |

优先考虑动作语义：Ready工位 E 是“取回”，即使当前选中烧焦菜也不应把取回误判为投入；烧焦优先校验仅用于确实尝试投放/交付的路径。`FailureReason` 不带中文；core 附 `candidateRecipeId, missingIngredients, itemId, stationId, actionType`，bridge 映射详细中文。不要只用一行“操作成功”。候选缺料展示最多3项，中文名称从现有 `ingredientName` 扩展。

## 4. B2 — 正式场景反馈、UI、素材和声音

### 4.1 UI 三层与消息管理

沿用 `RestaurantScene::buildGame/updateHud/updateTarget/setFeedback`、1280×720设计坐标与现有 UI 美术；右侧三张订单卡，九格栏位置不动，先检查可用空间（截图评审）。新增轻量 `FeedbackLayer`/`NotificationQueue`（表现层）而非重做界面。顶部栏1.3s（0.15进、0.9停、0.25出），非阻塞，不抢输入、不暂停；角色/工位旁局部提示1.5–2.2s，持续状态绘制在原工位。全局最多2条，超时可合并多单数量但保留事件ID；低优先消息替换/合并，不积压十几秒。重复按键已有 held_防重复；同player+station+reason 约0.65s UI 去重，业务校验仍执行。成功绿、警告琥珀、失败红棕，配文字和图标；避免强闪。窗口缩小时不挡九格、菜谱、菜单；长中文可换行、合理缩放。暂停时冻结局内消息及动画，恢复不重播；重开、切场景、Result清理节点/回调/队列。

交付成功：HUD分数和库存立即刷新，顶部显示菜名 + 实际总分；第二行基础、急单增量、连击/外带奖励。分数旁浮字0.8s。旧订单卡按 orderId 绿色对勾“已完成”淡出0.35–0.6s；超时红色“已超时”淡出0.5s；旧卡临时复制为 ghost，不占 Active 容量、不接受输入、无计时，new active card 当帧可见（不能因动画而隐藏已倒计时的新单）。`updateHud` 当前按数组i换卡时 removeAllChildren，需按事件ID和缓存旧数据创建独立离场层；避免前后快照索引错配、空卡仍残留。新卡0.15s轻淡入，三卡仍正常重排。事件同时发生可合并顶部文字，不可遗漏统计与不同orderId。

急单：`OrderViewData.isRush` 明确字段而不是 status 中文判断；闪电/“急单×1.5”徽标与橙金卡边，时间比例>50正常、20–50紧迫、<20危急；紧迫/危急用时间文本与进度条，不能把急单类型和紧迫级混为一谈；外带以后用独立纸袋标识。倒计时向上取整防尚活跃显示00:00，烧焦剩余显示0.1s或整秒上取整。订单卡食材图继续展示原料及加工步骤，悬浮显示所需确切状态；热菜末行“入锅→F加热→出餐”，冷食“装盘→F确认→出餐”。最多3食材当前约束；扩展先保持<=3，编辑器上限3单，避免布局超载。

### 4.2 工位高亮与动作提示

用 `FormalMapView::targetAt(playerPosition_)` 唯一目标给 E、F/R（现有正式单人使用相同目标）、高亮、提示。`updateTarget` 维护 DrawNode 外轮廓与现有eTip，绘制实际 `FormalStation.bounds` 的薄绿/金边，不可与鼠标 hover 冲突，hover只介绍对象，不表示E可交互。无目标/遮挡/超距/暂停即隐藏。保持当前距离、站位、Tiled tie-break；可追加最终 stationId tie-break（仅在距离与Tiled点均相等时）并回归。不要重新实现旧72px圆形算法。工位忙也可高亮当前目标，用灰/警告提示不可做及下一步，不能跳到邻居而实际按E又操作别处。F/R按钮随目标类型/状态显示，Processing禁止撤回，Ready显示“E 取走”；炉灶/盘 Plating 显示材料列表、候选、F是否完整、R可撤回。背包满可预告，但仍以 core 结果为准。状态可由 `StationViewData` 增加 type、state、remainingProcessingSeconds、secondsUntilBurned、contents vector、candidate/missing，切菜板与炉灶/盘实际不同；当前快照只有last itemId +拼接文字，不能让玩家误认只有最后一份。按键时重新查询目标（若未移动仍相同），避免旧指针。

烧焦：现有炉火、烟雾、风险条保留。Ready安全期5s，首次<=2s时发一次警报（可以在 Scene 比较上一快照的状态/剩余时间；按stationId+加工周期标识，避免重复）。持续显示“可取 · 2.0s”，<=2s红色并短音。Burned 时显示“已烧焦 · E取走丢弃”，烟雾及焦菜图；拿在手里显示“送到垃圾桶”，可在垃圾桶上有非干扰方向提示；该提示不改变真实交互距离。失败尝试放回炉灶/盘/出餐同专用原因。取焦菜后工位恢复Idle；垃圾桶扣一件并清对应提醒（选中焦菜换槽也隐藏，切回恢复）。加工中完成与超时同时发生不得误报。热菜成品可直接交付，不能强制经过装盘。

### 4.3 美术素材（增量，不替换团队现有地图）

现有 `resources/assets/slopbot-cooking/ingredients_4x/` 的番茄、生菜、蘑菇、鸡蛋为基础图；`dishes_4x` 有 salad/soup/fried_egg/burger/pizza/pie/burnt_mess；动画 `anim_4x` 保留。用户希望切片区分，优先找/自制3张真正需要的图：CHOPPED_TOMATO（多片红番茄）、CHOPPED_LETTUCE（切丝叶）、CHOPPED_MUSHROOM（蘑菇片）。鸡蛋不应添加“切鸡蛋”业务状态；D03成品 fried_egg 与 RAW_EGG 已不同，重点核对工位/背包实际显示。D06 pie 图像外观待团队评估。新增图建议 `resources/assets/selected/food_states/`，PNG透明、统一像素密度、留白、统一轮廓，nearest采样；正视与现有顶视风格保持一致。

`RestaurantScene::itemIcon/setIcon` 目前按字符串子串识别与未知默认番茄；改成显式 itemId→texture 路径/菜品展示注册，不让 Baked/打包未来误匹配 Raw。若素材缺失，回退到同种原料+“切/熟/焦”明显角标，未知用通用问号/占位而不是番茄。四处同步（九格、手持、工位、订单要求图/悬浮）；订单原料图应保留加工步骤语义，不因 requiredName=切好就误改成原始食材可直接入锅。地图架图已统一，不更换源图/碰撞。素材可从已授权包扩展、自制或逐个查许可的开源像素素材；没有明确许可不得直接商用/复制其他游戏素材。`docs/art/ASSET_CREDITS.md` 追加文件名、作者、原链接、许可、修改用途、获取日期，实际许可证随项目。

### 4.4 声音和设置（新功能）

建议新增 `src/presentation/audio/AudioManager.*`，Cocos2d-x 4.0 的实际 audio API 以项目包含头文件与引擎版本为准（通常 `audio/include/AudioEngine.h` 和 `AudioEngine`；先查现有依赖，不修改引擎或混用旧 SimpleAudioEngine）。core 不依赖音频。素材路径 `resources/assets/audio/bgm/`、`sfx/`，优先短 WAV/OGG、BGM OGG/MP3 经 Windows 真机测试。仅添加项目实际可合法分发文件。来源候选：Kenney Interface Sounds（核查具体包CC0）、Freesound（逐项核查，优先CC0）、Pixabay Music（逐项检查许可/再分发限制），不是已下载的素材。关键词 chopping vegetables/frying egg sizzle/timer ding/soft warning beep/success chime/cash register/paper bag rustle/cozy kitchen game music。不可用时以团队原创或其他明确可再分发素材替代，登记来源，勿误把整首授权不明音乐打包。

| 触发 | 音效 | 触发规则 |
|---|---|---|
| 菜单点击/暂停按钮 | ui_click | 实际点击一次；不每帧 |
| 取料/放料/取回 | pickup/place | Applied一次；轻微，不压过警报 |
| 切配/加热/烘烤启动 | chop_start/cook_start | 一次；持续声循环可选，停止时按工位ID结束 |
| 完成 | ready_chime | ProcessingFinished / DishCookingFinished / DishPlated / PackagingReady |
| 烧焦前<=2s | burn_warning | 每次加工周期一次 |
| 已烧焦 | burn | DishBurned一次，持续状态不重复声 |
| 交付/急单/连击 | serve/chime | OrderDelivered一次，组合音效不堆叠刺耳 |
| 订单超时 | expired | 每次超时或同帧合并 |
| 明确拒绝 | error_soft | 与消息去重同周期 |
| 结算 | success/fail | Result一次，结束BGM或渐弱 |

主音量、音乐、音效 0–100% 独立滑杆/静音（建议0.7/0.5/0.7默认，可调），有效音量=master×channel×mute；设置页从主菜单、暂停访问，保留当前缩放。通过 Cocos UserDefault（或既有设置模块）保存，重启读取安全默认，限制范围。切场景停止旧音乐/循环、释放不用资源；暂停冻结/暂停局内声音，菜单是否继续BGM明确；恢复不重复播放已消费事件。资源不存在/音频初始化失败时静默降级或日志，不影响游戏。重点警报必须同时有视觉。正式包 `tools/package-windows.ps1`/single-exe 检查新增资源和许可，移动到干净机器能读。

### 4.5 游戏手感与教学、暂停

保留速度233.22、既有碰撞和窗口缩放，先实际试玩再决定是否减速。建议新手帮助新增“每格3件、当前格一次用一件、E取料可叠堆、炉灶收齐按F、R撤回、烧焦要垃圾桶”的示例，已有教程两单不要重做；可以增加可选跳过/重复进入，而非强制玩家每次教学。选关卡展示实际菜池和难度，正式两关各自可直接进入。总时钟最后20秒已有变色，加轻微文字/音效一次；结算失败显示差目标分、建议重试；重开/返回菜单可增加确认（不消耗游戏时间）。窗口失焦不是已确认Bug：Windows Alt+Tab/最小化实测，若回到前台出现卡键或继续扣计时，`AppDelegate`后台通知或经验证的窗口焦点事件让场景进入暂停、清 held_、不补算离开dt，恢复需玩家明确点击继续。不要改变已有正常最大化/缩放行为。

## 5. B3 — 连击、经营反馈与真实星级（老师选做功能一）

现有 `ScoreManager` 已实现老师的连续出餐加分，不应重新写一套。扩展它的 `lastDelivery_`/`elapsed_`、`combo_`：新增 `maxCombo_`、`comboRemaining()`（未有有效连击返回0）、计分来源统计（可选 basic/rushExtra/combo/package），有效连击展示由 core 决定。成功时先比较间隔≤12s，之后更新连击和最高连击；超过12s可在 `advance` 清零当前 combo_ 与 lastDelivery_，最高不变。恰好12s仍有效，UI 显示“最后机会”而不是提前判失败；浮点比较只针对模拟时钟的精度，禁止随意增大容差。超时立即断连，错误交付/丢弃/加工烧焦不直接断连（除非有订单超时），按既有规则。暂停与教程 freezeOrderClock 不推进连击时钟；重开清全部统计。每张 OrderDelivered 附实际本次连击、基础分、急单分、额外奖金、最终累计；UI 不重复算。

`GameSnapshot` 将实时与结算共用的核心评价（星级、下一星差额、是否达到三星目标）、连击和统计传入 `PresentationSnapshot`。B4.1规则见 1.3；一/二星表示已有进步但尚未达成三星目标。结算只按逻辑星级显示实星，声音映射为零星 `fail.wav`、一/二星 `success.wav`、三星 `victory_3star.wav`；声音不参与计算。三星后HUD显示“已达成三星目标”，不存在第四星差额。关卡仍按原时限结算，保持订单、烧焦、最高连击和奖励统计，不变更菜品分数、急单倍率或连击奖励。关卡保留12秒连击条与超时打断提示。计分例：D02急单=160×1.5=240，第3连击+40，总280；D04普通第4连击200+60=260；第一次D03=100。

| 编号 | 测试步骤 | 结果 |
|---|---|---|
| C01 | 首次D01交付 | 130，combo1，最高1 |
| C02 | 12s内再交付D03 | +120，combo2 |
| C03 | 上次交付恰好12s | 连击继续，不提前断 |
| C04 | 12s+可区分正增量后交付 | combo重回1，额外0 |
| C05 | 第3/4/5次连击 | +40/+60/+60，最高5 |
| C06 | 有订单超时且同一update交另一有效单 | 先断连，新交付combo1 |
| C07 | 暂停100s再恢复 | 无额外游戏计时、连击余量原值 |
| C08 | 错误交付/丢弃 | 原分、连击不因错误动作改变 |
| C09 | 第一关0/1/249/250/499/500/501/640，验证局中与结算 | 0/1/1/2/2/3/3/3星；下一星差额1/249/1/250/1/0/0/0；只有三星达标 |
| C10 | 第二关0/1/399/400/799/800/801；追加奇数目标501时250/251分 | 0/1/1/2/2/3/3星，差额1/399/1/400/1/0/0；奇数目标分别1/2星 |
| C11 | 普通/急单与连击分来源求和 | 等于最终分，结果页显示正确 |
| C12 | 重开/离开场景 | 清历史最高、进度条和通知 |
| C13 | C09/C10分别用单人、双人测试，并验证结果音轨 | 同一评分和目标达成规则；0星失败音，1/2星成功音，3星独立音，不提前结束 |

## 6. B4 — 同屏双人（老师选做功能二，优先展示）

### 6.1 模式与不变量

菜单增加“单人游戏 / 双人协作”（单人入口、教学、帮助保留）；双人可选择适配过的两图变体或独立合作地图。无网络、无分屏，同一厨房；共享 OrderBook、RecipeBook、ScoreManager、RoundStats、关卡时钟、工位、动态布局；每人独立九格×3、选中格、位置、颜色、输入。每次交互只消费该玩家当前槽的一件。不同玩家的 Item 不互相堆叠，不共享物品栏；不得将旧单人库存复制给两人。初始空背包、不同安全出生点；初版玩家间允许穿过，仍撞墙/工位，不在角色间设置推挤；用颜色+P1/P2标识，不只靠颜色。同一工位可以在两个人之间顺序协作，不为某玩家永久锁定。B6.1 单人和双人共用关卡目标，订单容量保持现行配置。

### 6.2 键位与物品栏（B4.1 已确认）

双人P1使用WASD、E/F/R和主键盘1–9；P2使用方向键、J/K/L和右侧数字小键盘1–9（建议开启Num Lock），取消B4旧U/O循环选槽。Windows项目层在Cocos合并按键前分流GLFW的小键盘1–9，其余事件转发原回调，不修改第三方引擎。Esc暂停双方；暂停、重开与失焦清除两套按键和待执行命令。单人保留主键盘和左右方向键切槽。双人背包在厨房底部**同一行左P1右P2**共18格，按厨房有效宽度平分，组间留间距，两组尺寸一致并以橙/蓝选中框区分；单人保留原居中九格。Windows双人关最小窗口为680×420；1280×720设计布局按等比视口缩放。顶部共享订单和分数，局部失败标识P1/P2，不恢复工位高亮。

### 6.3 代码迁移，逐批小改

1. 在 `core/GameTypes.h` 引入 `PlayerId`（建议1/2）与默认单人值；`InteractAction` 追加 playerId，保持旧 `{stationId,actionType}` 聚合初始化仍可用；新增选槽动作或 `selectInventorySlot(PlayerId,int)`，原虚接口留兼容 wrapper。`GameController.cpp::Round` 将单个 `inventory` 改为按playerId索引的 `PlayerState`/array/vector，模式配置默认1人；`interactionContext(playerId)` 只引用该玩家库存，共享 recipes/orders/events/stats/score。工位类不各自存 playerId 或库存。未知playerId拒绝并保证无副作用。
2. `GameSnapshot` 新增 `players[]` 每人9格/selected/held，兼容旧单人字段（只从P1投影，不创建第二真状态）；`ActionResult` 与行为事件附 actor；工位时间事件无归属玩家，交付事件明确执行者。`PresentationBridge` 同步 players 与 actor，并支持按玩家提交；单人测试不需要全部重写。
3. 正式 `RestaurantScene` 拆出轻量 `PlayerRuntime`（position、sprite、heldKeys/键位、targetId、持物图、hotbar view），可用新 `LocalPlayerController` 或复用可用代码，但灰盒 PlayerController 不一定兼容。每玩家调用 `map_->canOccupy`、`targetAt`，不把两人的移动方向加成一个向量。`FormalMapView` 仍共享唯一地图实例，若第二出生点未定义则不得启动双人关。第一版地图可在现有TMX副本加入第二 `PlayerSpawn` 对象并扩展解析；不要更改原图唯一出生点。
4. 当前 keyDown 立即 submit(update(0))，普通帧另 update(dt)。双人需要队列：按键按下沿收集 `InputCommand{sequence,playerId,action,stationId,optional slotIndex}`；选择槽也进同一序列（否则先按E再按数字会消费错误槽）。先记录目标ID而非裸指针；每帧推进时钟/工位一次、再按输入顺序处理。明确规则：跨玩家按事件入队顺序（单线程序号）；如果测试/采集同一时点无法确定顺序，按 playerId 低者先，再同玩家序号。不要让“P1永远抢先”成为不必要优势；若团队坚持固定同帧 P1优先，须写明且不重排同玩家选槽/动作。处理每条前重新校验目标仍可达，旧目标失效拒绝且不自动换目标。单人可先保留现有即时调用，迁移统一队列时须测同一按键序列结果及时间边界。所有动作在共享时钟同一帧只推进一次（禁止每玩家额外 advance(dt)）。
5. 新 `updateFrame(dt,commands)` 可通过旧 `update` 包装实现。原局结束优先、订单超时、工位advance、（动态布局预留）、动作、最后补单；不要每条动作调用会补单的 `update(0)`，否则两个玩家同帧可重复享受新订单/洗牌袋。教程独立原单人路径（不迁移成双人教程）。Pause清队列、两个 heldKeys、resume不补算；Result/restart清两个库存与局事件。

### 6.4 争用与交接规则

| 同时/连续场景 | 正确处理 |
|---|---|
| 两人取同一无限食材架 | 均有空间则成功，各加一件 |
| 两人同一切菜板投入 | 第一个开始；第二收到加工未完成/忙，物品不变 |
| 两人往空炉灶投入不同合法材料 | 按顺序重新做 bestMatch，若组合合法都成功；非法者保留 |
| 两人取同一Ready物品 | 第一成功后工位Idle；第二原意是取回时不得意外放入自己手持物（命令含 expectedInteractionKind/预期状态，失效提示“已被队友取走”）；没有同帧意图快照时需明确默认按当前状态解释并避免误投，建议前者 |
| P1确认冷盘，P2取成品 | 同帧合法顺序可完成接力，前提P2动作确实为取成品；下一帧亦可 |
| P1背包满按F冷食、P2有空间 | 单人保留原容量预检；双人建议允许生成在工位，不要求确认者有空间，之后谁有空间谁取；此模式差异需确认（避免合成卡死） |
| P1放最后材料、P2按F | 按顺序后精确配方才确认；F先于放料则缺料不改变状态 |
| 两人同时R取同一最后材料 | 每次检查最新工位；只有一份则仅一人得到；若原来两份可按序各撤一份（明确LIFO） |
| 两人各拿同菜交付同一Active | 一张单一次结算；第一得分，第二保留菜，无论谁先都不能同帧补新单给第二 |
| 两人交不同有效单 | 均成功，连击/总分按实际顺序，共享最高连击 |

MVP不增加地面丢物、任意玩家间转让或“远程共用背包”。合作靠共享锅/盘、取回对方制作的成品以及路线分工。若想交接原料，可后续加中转台（独占一件、E放/取、独立station类型），另做规则；不要将垃圾桶当交接台。注意V2.3的选中槽堆叠不是独立一件对象ID；不要为双人给每件创建不必要的全局实例追踪，按实际数量不变量测试。

### 6.5 验收用例

D01 双方分别取料，P1选格不影响P2；D02 P1库存满P2可取；D03 相同数字/箭头无串键，单人仍能左右切格；D04 同时移动及两人穿过互不卡墙；D05 双人出生无障碍且可分别到所有工位；D06 争同一切菜板/Ready成品无复制、无意外投入；D07 合法材料两人同锅收集、非法保持槽；D08 P1放料P2确认并取走；D09 同一份成品仅一人获得；D10 同菜同一订单只一次计分；D11 两张不同订单同帧成功按序；D12 先选择格再E与先E再选择格结果不同且正确；D13 一人按暂停双方冻结订单/工位/连击/输入；D14 重开双方清空与出生；D15 Result分数共享、无继续扣物；D16 教程/两原关单人回归；D17 两个数字区同时选槽不串键；小键盘区分Num Lock开关消息，实机另测；U/O无效；双人18格在小窗/常规/最大化均完整；D18 失焦清两人键；D19 不存在/超距/移走目标拒绝；D20 F/R按实际目标类型，不依赖原ID。

## 7. B5 — 新加工方式：烘烤（老师选做功能三）

旧方案建议烤番茄+熟鸡蛋，但 V2.3 鸡蛋烹饪产出完整 D03，不能拿“熟鸡蛋食材”组合，因此修改为一个真正与多食材炉灶不同的加工方式：**烘烤台产生烘烤后的单一原料 BakedTomato，再进入冷食装盘**，保留D01–D06。可演示切菜板→烤箱→装盘三阶段；烘烤台不是把D05披萨换图，也不将已有热菜迁往新工位。

| 机制 | 现行规则 |
|---|---|
| 新状态 | IngredientState::Baked，`itemId=BAKED_TOMATO`（与Raw/Chopped不同） |
| 新工位 | StationType::Oven（命名团队定），Idle/Processing/Ready/Burned；放入一件 Chopped番茄自动开烤，E取回；F/R不适用 |
| 时长 | 烤5s；安全7s；恰好12s为Burned Ingredient，不能加工/交付 |
| D07 烤番茄小碟 | Baked番茄×1；PlatingCounter，F确认，125分 |
| D08 烤番茄芝士吐司 | Baked番茄×1 + Raw面包×1 + Raw奶酪×1；PlatingCounter，F确认，210分（无新食材） |
| 新关 | 第三关“烘焙小馆”，第三、第四关可出D07/D08；保留六菜，七架齐全。180s、目标650、3/3单、普通60s、急单概率10%、急单40s，权重 D01..D08 = 12/12/10/12/10/10/17/17；立即补单、同菜不重复。 |

材料校验：生番茄提示先切；其他食材提示仅接收切配番茄；烤好拒绝重复烘烤；烧焦优先提示垃圾桶。取回 Ready/Burned 时自动选接收格；满格不取，工位继续计时。D07/D08 的番茄加工链为 `[CuttingBoard, Oven]`，装盘台根据本关菜谱做子集检查，按 F 只完成精确配方。D07 是 D08 子集：烤番茄单独确认做 D07，加面包和奶酪做 D08。D01–D06 不迁移工位。

实现：`Oven` 继承 `ProcessingStation`，复用大步长推进、接收与一次性事件。核心检查每道菜的食材、加工链及完成工位；表现层以 `StationType` 渲染加工状态与订单完成步骤。新地图 [level_03_bakery.tmx](../resources/maps/level_03_bakery.tmx) 的 204 是烘烤台，类型来自 TMX，不由编号推断；原两图不改。两种番茄状态及新菜有独立像素图。

验收 O01 Raw番茄拒绝；O02 切番茄入烤恰好5s Baked；O03 恰好12s Burned；O04 大dt与分段相同；O05 满背包取回不吞物；O06 Baked与Chopped不能堆叠；O07 D07精确完成；O08 D08任意顺序完成、缺奶酪文案准确；O09 原关不生成新菜/拒绝新状态；O10 烤品/烧焦正确视觉；O11 暂停/重开；O12 两人争用；O13 缺Oven的配置拒绝；O14 新关所有菜完整制作；O15 既有六菜测试全通过。

## 8. B6 — 外带订单（老师示例原创扩展）

### 8.1 规则与状态

订单紧迫程度 Normal/Rush 与交付方式 DineIn/Takeaway 分离（不是互斥的第三种订单）；旧 `OrderSnapshot.isRush` 保留，新增 `FulfillmentType` 默认DineIn。`Dish` 增加包装状态 `Unpacked/Packed`（可用 enum `PackagingState` 或独立类型；推荐扩展 Dish 默认Unpacked，仍 `std::get_if<Dish>`）；`BurnedDish` 永远不可包装。`itemId` 需区分 `DISH_D02`、`PACKED_DISH_D02`，同菜不同状态不可堆叠；不把纸袋当配方食材，不生成额外库存。所有热菜和冷菜成品都可包装，不强制先装盘热菜。打包后不能拆包（MVP），可保存等待新外带单或垃圾桶丢弃。

新工位类型为 `PackagingCounter` 和 `TakeawayServingCounter`，仅 [level_05_takeaway.tmx](../resources/maps/level_05_takeaway.tmx) 使用。外带口与堂食口复用同一个 `ServingCounter` 实现及计分入口。打包台容量 1，空闲只接受未打包的成品并扣当前格 1 件；加工 2.5 秒、不烧焦、可离开，不能提前取出。完成后收进可用格或堆叠并自动切格；背包满保持就绪。原料、切配、焦菜、已打包物品、空手均不可开始。F/R 无业务操作，暂停/重开走统一时钟。

| 交付输入 | 堂食口 | 外带口 |
|---|---|---|
| 原料/切好食材 | 拒绝非成品 | 同左 |
| 烧焦菜 | 专用烧焦提示 | 同左 |
| Unpacked Dish | 匹配有效堂食订单 | “请先到打包台” |
| Packed Dish | “请送往外带出餐口” | 匹配有效外带订单 |

订单匹配键 `(recipeId, fulfillment)`。相同菜品及交付方式不能同时有效，但同菜堂食和外带可并行。匹配从创建最早的有效订单查找，急单不插队。订单先从带权券袋中选至少有一种可用交付方式的菜，再在合法方式中按概率选择；只有一种可用时直接使用该方式。延用最近两张与流程避让，先放宽偏好；外带关剩余券全部被活跃组合占用时换袋，无合法组合则停止补单，不无限重抽。全零权重配置拒绝。无外带的关卡保留原随机调用顺序。外带关首单堂食、次单外带，初始三单都非急单。无对应外带单也可提前打包；超时提示按同一个复合键匹配。

第五关“外带小站”启用 D01–D08，权重为 18/17/17/17/16/15/16/16。固定烘烤台沿用 5 秒加工、7 秒安全期；烘烤菜装盘后既可堂食，也可打包外带；180 秒、三星目标 750、初始/最大 3/3，普通堂食 55 秒、急单堂食 35 秒，补单急单率 20%、外带选取概率 35%（两种方式都合法时）。普通外带 63 秒，急单外带 40 秒。评分为 `floor(base*3/2 if rush)+packageBonus+comboBonus`；外带 +25 只在有效交付时计入一次且不乘急单倍率。D02 外带急单第二连击为 160×1.5+25+20=285；D01 堂食普通仍为 130。外带订单用纸袋单独标识，急单保留橙框和倍率标记。第一至第四关不出外带订单。

### 8.2 实现触点和验收

`OrderBook` 拥有生成、匹配和超时记录，向 HUD 提供已计算订单分值；`ServingCounter` 只在匹配有效订单后扣库存，调用 `ScoreManager` 一次，再发布明细事件。核心验证外带非零配置需打包台和外带口。表现层用菜图和「包」角标保留成品辨识度，不自行计算奖励。新旧工位沿同一控制器更新，双人先到先得不复制物品。

P01 Unpacked外带拒绝；P02 Packed堂食拒绝；P03 同菜不同方式可并行且不串单；P04 只完成最早有效匹配（未来允许重复时）；P05 恰好2.5s打包完成；P06 原料/烧焦禁止；P07 重复打包禁止；P08 之前外带超时、新外带出现可交旧包装；P09 普通/急单×两方式计分正确；P10 无单可提前包装；P11 原两关无外带；P12 背包堆叠状态区分及满格取回；P13 双人争打包物；P14 暂停/重开；P15 同帧超时后交付不补单作弊；P16 只有堂食设施的错误外带配置不启动；P17 扩展关大量订单测试无无限循环、最多3单、初始组合正确；P18 程序完整走通D03热菜和D01冷食的包装交付。

## 9. B7 — 动态工位（老师选做功能四）

第四关「流动厨房」独立 TMX 复用正式材质；固定七架、切菜板、烘烤台、装盘台、堂食口、垃圾桶及家具。启用 D01–D08，不启用外带。单／双人均为 180 秒、目标 750（暂定）、初始／最大三单、普通限时 60 秒、急单 40 秒、补单急单率 10%，权重 12/12/10/12/10/10/17/17。除目标外沿用烘焙规则，不改菜价或烧焦速度。

- 初始炉灶 #202 在 A；20 秒后从另外两格等概率选一格并锁定目标，预警 4 秒后尝试切换。阻塞时等最多 3 秒，期间一安全即移，超时保持原位；成功或取消后重新计周期。暂停不调用推进，重开新建布局状态回到 A。
- 原图不声明 MovingStove 即禁用动态。04 的候选位置（Tiled 左上坐标，64×64）为 A (576,64)、B (144,224)、C (528,192)。加载时验证固定碰撞/工位不重叠，并以 4 单位四邻接 BFS、玩家半径 9 验证两个出生点及全部工位旁的合法站位。运行时查询候选布局中玩家当前位置是否能进入已验证连通域。
- 切换同帧更新工位几何、专属碰撞、美术和业务浮层；保持同一个 StationId 和 GameController 内的业务对象。双人队列同时核验目标 ID 和布局修订号；旧动作不转派，不吞物。烹调和烧焦仍由核心每帧推进一次。
- 大步长按时间余量跨越多个状态边界。正常游戏从随机设备取种；测试可传固定种子。顶部提示及落点箭头不干预碰撞；采用立即切换，不做滑动画。

## 10. B8 — 游戏内关卡编辑器

- 主菜单「关卡编辑器」进入。固定 24×16 格，每格 32 世界单位；工位 2×2，墙、浅色地板和出生点 1×1。底层为默认木地板；同层重叠拒绝。支持七架、切配、炉灶、装盘、堂食、垃圾桶、烘烤、打包及外带。现有像素素材，不支持动态路线或任意 TMX 导入。
- EditableLevel 持有布局和值类型参数。菜谱为煎蛋练习、六道基础菜、八道含烘焙、六道含外带四种预设，转换为 LevelRules。不重写菜价、加工、计分和星级。时长 1–600 秒、目标 1–99999 分；同时 1–3 单（仅煎蛋预设为 1 单）；支持单人或双人。
- 放置校验检查边界和同层碰撞。试玩前校验出生点、出餐口、垃圾桶、菜谱食材/工序/最终工位以及外带设施。两人分别检查连通域；用半径 9、4 单位四邻接 BFS 与工位周围的站位判定，不在实体内找路。
- 编辑器背景音乐：Jazz Cocktail Bar Music、Baking Time（默认）、Cute - Funny Kids Music、Coffee Jazz - Coffee Shop Music、Still smells like summer、无背景音乐。试听独占现有 BGM 声部；离开编辑器后清理试听。配置只影响自定义试玩及重开，不修改正式关曲目，不影响音效。
- LevelStorage 使用 TinyXML2 与 schemaVersion=1，新增可选 musicId；旧档缺字段默认 Baking Time，未知 ID 同样回退并提示。五个固定槽位，写到 Cocos 可写路径的 custom-levels 目录。名称只写入内容；不允许通过名称选择路径；先写临时文件，再替换目标。非法结构、未知对象、未知版本和类型错误给中文提示；合法参数下可保存未完成布局草稿。
- 试玩通过 FormalMapView 的自定义适配入口及 LivePresentationBridge 的统一 LevelRules 入口进入 GameController。采用独立只读副本，页面栈保留编辑内容；暂停、重开、单双人、结算统计沿用正式系统。见 [编辑器使用说明](LEVEL_EDITOR.md)。

## 11. 公共结构、配置及迁移顺序

真实架构（无需大重构）：

```text
AppDelegate → RestaurantScene (页面、输入、角色、UI、事件消费)
                    ├─ FormalMapView (TMX、几何、target)
                    └─ LivePresentationBridge (DTO转换)
                        └─ GameController / RestaurantGame / Round
                           ├─ PlayerInventory (后续按playerId)
                           ├─ RecipeBook (数据来自 RestaurantRules.h)
                           ├─ OrderBook (生成/计时/匹配/历史)
                           ├─ ScoreManager (计分/连击/星级)
                           └─ vector<unique_ptr<Interactable>>
                               ├─ IngredientShelf, TrashBin, ServingCounter
                               └─ Workstation → ProcessingStation/CuttingBoard,
                                    CookingStove, PlatingCounter, Oven/Packaging(新)
```

注意匿名命名空间里的工位具体类当前在 `Stations.cpp`，并非一类一文件；只有出现明确维护痛点才拆文件，更新CMake，不能为了凑设计模式改所有类。实际程序通过 `std::variant`、`std::optional`、STL容器、类虚函数、多态工位、unique_ptr资源所有权、`std::move/std::exchange` 等满足多项C++特性，答辩选自己能解释的至少3项，不硬凑模板。UI绘制/音频/文件路径等不进 core；地图业务类型不要误用灰盒 `restaurant::shared::GameTypes`。新的 `LevelDescriptor` 逐步替换 hardcoded level_ 仅在 B5/编辑器需要时做；正式两图与教程先作为回归。LevelRules追加字段默认旧值，聚合初始化与测试要同步；不要直接改前面字段顺序。Runtime DTO与 core 类型迁移同步，现有 `hotRecipes` bool 最终改成 finishStation 映射。新增类型后完整 switch、itemId、ingredientName、dishName、stationType、图标和地图校验都检查。任何未来的状态或新图应尽量同一配置来源，不把菜谱又手写到UI和测试生产代码。

### 11.1 关卡建议（不承诺新增三张图必须完成）

| 入口 | 既有/提案 | 机制 |
|---|---|---|
| 教学 | 既有 | D01/D03固定，订单冻结、真实加工 |
| 开张日 | 既有 | D01–04，150s/500，2单、无急单 |
| 午间高峰 | 既有 | D01–06，180s/800，3单、急单 |
| 双人协作 | 新模式 | 两个独立九格、共享厨房；单人不变 |
| 烘焙小馆 | 新关/变体 | Oven、D07/D08，三类加工路线 |
| 流动厨房 | 新关/变体 | 一个动态炉灶，A/B/C 随机预警 |
| 外带小站 | 新关/变体 | 包装台、双出餐口、外带订单 |
| 自定义厨房 | 新入口 | 静态网格编辑保存试玩 |

可只先做一张扩展挑战地图，用不同 LevelDescriptor/配置分别启用烘烤、外带、动态（每种仍须可独立演示）；别把所有新机制强塞进第一关。参数为提案，原关不调数值。固定种子用于测试，不锁定正式玩家随机；开发测试可用受控 smoke 参数但正式游戏默认入口必须正常，禁止测试作弊功能暴露为正式玩法。

## 12. 现有游戏回归测试矩阵（B1–B3）

旧测试保留历史但新用例基于V2.3。新增建议 `tests/unit/FeedbackTests.cpp`、`ScoreTests.cpp`、`InventoryV23RegressionTests.cpp`，CMake显式 add_executable/link restaurant_core/add_test；表现层事件适配可抽纯C++ mapper测试或通过 Cocos integration smoke验证，勿假称已有测试覆盖UI。禁止为了让用例通过而删断言。基础四组每批必跑，再增加对应扩展组。固定 seed 与明确 recipe/模拟dt，验证实际输出及不变量。

| ID | 操作 | 应通过的断言 |
|---|---|---|
| R01 | 7个架取料 | 对应itemId，原架无限，第一关无奶酪架不生成需奶酪的订单 |
| R02 | 同物4件 | 3+1堆叠，不能超过3 |
| R03 | Raw与Chopped同类 | 不同格，状态不混叠 |
| R04 | 当前槽非空再取 | 可入背包，不误拒绝HandNotEmpty，保留选择 |
| R05 | 9格全满再取 | 无副作用、提示InventoryFull |
| R06 | 选中格3件投放切菜板 | 只扣一件 |
| R07 | 完成切菜板E且选中槽已有其他物品 | 自动选接收格，原格不丢 |
| R08 | 炉灶配方未齐 | F拒绝，具体候选缺料不变，E继续收料 |
| R09 | 炉灶材料齐但未按F | 不开始加工，R可撤回 |
| R10 | D03恰好4s Ready，9s Burned；D02恰好6s/11s | 边界正确、每次烧焦只记一次 |
| R11 | 大dt跨加工/安全期 | 结果与分段累计一致、完成/烧焦事件各一次 |
| R12 | 烧焦菜取回、尝试装盘/入锅/出餐 | 专用拒绝、物品/工位/分数保持 |
| R13 | 烧焦菜入垃圾桶 | 只丢当前槽一份，烧焦数不重复计 |
| R14 | D01合法添加及D04 Raw面包 | 成功Applied，F缺料才Rejected |
| R15 | 盘中有切好番茄，加入重复番茄 | 拒绝，盘及库存均保留 |
| R16 | R撤回有空间/满背包 | 有空间取回最后一份并切格，满时内容保持 |
| R17 | D01–D06逐菜完整制作交付 | 正确分数，每份只完成一单；关卡启用菜池与测试固定规则一致 |
| R18 | 交付原料/错菜/无单 | 拒绝、库存保留、无计分、提示明确 |
| R19 | 旧订单过期，尚无同菜有效单 | 近期超时原因，保留菜品 |
| R20 | 旧单超时但已有同菜新单 | 正常交付新单，不错误禁止 |
| R21 | 暂无该菜仍F冷盘/炉灶 | 允许备菜，成功状态+非阻塞提示 |
| R22 | 当前只有一单、本帧到期且同帧E交付 | 先过期，拒绝；帧末新单不能被本帧动作完成 |
| R23 | 同时两单超时 | 两独立统计及事件，连击清零一次，帧末补单 |
| R24 | 关卡时间归零 | 停止动作，未完成单不计超时，结果只一次 |
| R25 | getSnapshot两次、consumeEvents两次 | 快照不清事件；首次消费全序列、二次空；bridge也不丢失 |
| R26 | 暂停时切配/锅加工/烧焦/订单/连击 | 所有冻结；教程专用freeze只冻结指定时钟 |
| R27 | 重开时加工/消息/库存非空 | 全局初始状态，新局无旧动画 |
| R28 | 按住E/F/R | 不因自动重复多次操作 |
| R29 | 多目标、隔墙、第二关201与203等距 | 高亮、E实际目标与地图算法一致 |
| R30 | 窗口最大化/缩小/Alt+Tab | 文字可读、无卡键、规则与暂停设计一致 |
| R31 | 成功交付/超时同一帧多个事件 | 顶部各反馈/合并合规，订单卡ID正确，无重复音效 |
| R32 | 急单卡紧迫度 | 类型与剩余时间分别表达 |
| R33 | 0.5s有效单 | UI不显示误导的00:00，仍可交付直到0 |
| R34 | 全部3种切配状态图 | 物品栏/手持/工位图一致且明显；原料仍真实 |
| R35 | 音量/静音/重启 | 音效与BGM受控、设置持久化，无资源时游戏正常 |
| R36 | C09/C10边界、双人共用规则及结算音 | 零分无成果，正分经营部分成果，目标分三星；差额、声音、统计与核心一致 |
| R37 | 教学完整D01→D03，包含烧焦恢复 | 真实操作、F/R、数字槽、最终进入第一关 |
| R38 | 同菜长时间即时补单 | Active不重复；权重袋无死循环；现有seed序列回归 |
| R39 | Windows干净目录启动可执行包 | DLL、Resources、字体、地图、PNG、音频均可加载 |

R01–R27偏核心可自动化，R28–R39含实际窗口/素材检查；不能用核心测试替代人工试玩。旧文档中的 T编号不再作为唯一测试标准；新 R/C/D/O/P/M/E 编号在本文件内使用。交付每批注明实测/未测/失败，不预打勾。

## 13. 分批执行与提交门槛

| 批次 | 主要改动文件 | 交付门槛 |
|---|---|---|
| B0 | 无玩法修改，确认仓库/ZIP差异、README、CMake、测试 | 当前Windows构建、四组测试、两图及教学启动；Git基线 |
| B1 | GameEvent/GameTypes/OrderBook/Stations/GameController、PresentationBridge/LivePresentationBridge | 事件不丢、缺料/超时/焦菜明确、原子操作；R08–R25 |
| B2 | RestaurantScene、UI新层、FormalMapView轻量目标、audio、素材/credits | 顶部提示/卡片/高亮/音效，九格保持；R28–R35 |
| B3 | ScoreManager、GameSnapshot、bridge、buildResult | 连击可见、真实星级，C01–C12 |
| B4 | 玩家ID、Round库存、actions、bridge、Scene、出生点 | 双人独立九格、共享工位，D01–D20及单人回归 |
| B5 | ProcessingStation/Oven、RecipeBook/Rules、registry、第三关 | 真新加工、D07/D08，O01–O15 |
| B6 | OrderBook、PackagingCounter、ServingCounter、Item、外带关 | 包装与交付类型、P01–P18 |
| B7 | FormalMapView/MapGeometry、动态布局协调、Scene、新图 | 状态不丢、几何同步、M01–M15 |
| B8 | Editor/LevelDescriptor/MapValidator/存储/选择页 | 保存加载试玩、E01–E18 |
| B9 | README、构建脚本/资源核验、测试记录、答辩文档 | Debug/Release真实结果、打包、团队Git/AI记录 |

建议12月27日截止前首先确保 B0–B3 完成；B4展示价值高；B5、B6 可由两人分工但共享接口先确认；B7依赖可靠几何/动作队列；B8最后，时间不足时只保留已验收功能，绝不为赶数量牺牲基础。B4和B5可在共同确定 Action/Station DTO 后各自分支并集成，但不要并行覆盖 `Stations.cpp`/`RestaurantScene.cpp` 等核心大文件。禁止直接自动合并、推送；每个批次先列文件变更计划，用户确认再改，一次只交付一个批次。建议负责人：逻辑层 owner 管 core/规则/测试，表现层 owner 管场景/地图/UI/素材，交叉接口联合review，实际贡献与Git相符。

### 13.1 每批 Codex 指令模板

```text
阅读 docs/TakeItEasy_V2.3_增量开发规格_V2.4.md、README.md、CONTRIBUTING.md、
docs/V23_ACCEPTANCE.md 和当前 Git diff。当前只执行 B{N}，不做后续功能。
先检查真实文件与本文是否一致，发现冲突先报告而不是把旧V0.8/V0.9覆盖到源码。
保留V2.3七食材六道菜、九格每格3件及数字键、两张正式TMX、窗口缩放、教学、已有C++17架构；
不修改external/cocos2d-x，不破坏队友未提交更改、不自行commit/push，不删除现有测试。
先写本批计划（改哪些类/函数/配置、为何、接口兼容、测试），经确认后实施。
完成后运行项目已有构建脚本、4组原CTest、增加本批测试并执行；如果Windows图形/资源无法验证，明确指出。
汇报：1.文件和函数级变更；2.实际测试命令与结果；3.未验证/风险；4.本机试玩步骤；
5.我需要理解的核心C++代码与模拟答辩题；6.建议commit message；7.下一批依赖。
```

### 13.2 B0 首轮（专用）

```text
先不改任何源码，不生成额外功能。请检查 git status、git log -5、git remote -v、项目根路径、
README、CMakePresets、.gitmodules、测试清单、resources/data/RestaurantRules.h、正式RestaurantScene及bridge。
确认是否确为V2.3，是否包含队友最新修改，是否存在未提交文件。对照新文档§1–2逐项复核并给出差异，
尤其注意九格槽、七食材六菜、F入锅、R撤回、即时补单、同菜去重、教程、事件丢弃、实际星级。
按当前可用VS/CMake环境构建Debug并运行CTest，实际启动Windows程序检查两关和教程。
若构建失败保留完整日志，定位环境/依赖，不擅自换x64、不关闭系统安全设置、不编辑引擎、不推送。
输出可复现基线与B1实施计划；只有我确认后才开始B1。
```

### 13.3 B1 首轮实施（B0通过后）

```text
只执行新规格B1（§3），优先打通GameEvent→LivePresentationBridge→Scene，不重画整个UI或增加选做功能。
保留现有成功/失败的业务结果、即时补单、在做订单去重、F收齐再开火、九格堆叠与自动选接收格。
新增热菜完成/烧焦事件、完整转发缺料、区分近期超时/没有订单、烧焦物拒绝；成功无单备菜仍允许。
确保每个事件恰好消费一次，出餐计分/库存原子性，现有教学按applied继续工作。
写真实V2.3测试，固定种子，验证成功/拒绝无副作用、过期优先、同帧补单和大dt跨阶段。
提供B2可用的结构化字段及接口说明，不做大规模重构。完成后向我展示可运行版本和人工复现步骤。
```

## 14. Windows 本地准备、Git和发布（给团队成员）

### 14.1 是否新开窗口

建议新开一个 Codex 对话/项目工作窗口，工作目录指向 **真实 V2.3 Git 工作树根目录（含CMakeLists.txt、src、resources、tests）**，不要指向 EXE、ZIP 或外层打包文件夹。旧 Codex 对话可能仍基于 V0.8 或旧工程；保留它的记录用于AI使用说明，不在旧窗口直接执行新版本。若已有正确仓库且 Codex 旧窗口已准确识别当前最新工作树，也可复用，但首轮必须明确重新加载此基线。不要同时让两个 agent 编辑同一工作树；并行开发使用不同分支/worktree并协调接口。Codex具体界面/按钮随版本变化，选本地项目/打开文件夹即可，终端若已有本地 Codex CLI可在根目录启动；不要求重新安装。

### 14.2 首选：队友最新源码已在团队Git仓库中

1. 先询问队友：V2.3 对应远程仓库、分支、commit hash、是否有未提交内容。ZIP `文件说明.md` 明确没有 `.git`，不能确认对应commit。
2. 在自己已有正确仓库 PowerShell：`git status --short --branch`、`git remote -v`、`git log -5 --oneline`；有本地修改先备份/提交到自己的分支，禁止 reset --hard 或无脑覆盖。
3. `git fetch --all` 后按队友确认的分支/hash建立新开发分支（示例 `git switch -c feat/v24-feedback <已确认的V2.3提交>`；尖括号是待替换说明，不要照抄）。如果队友刚发的ZIP没有推到Git，让队友先正常提交并推送其修改分支；双方确认后再基于该提交创建分支，保护真实个人贡献。
4. 将本文放 `docs/TakeItEasy_V2.3_增量开发规格_V2.4.md`，老师PDF放 `docs/requirements/` 或只提供给Codex读取的资料路径，旧V0.8/V0.9可标 historical，**不要把整个ZIP、exe、build缓存加入Git**。提交前按团队约定审核文档是否允许入库；若不入库，Codex可从外部资料路径读取。

### 14.3 备选：只能使用ZIP，暂未拿到队友提交

保留原ZIP不动，解压到短、尽量英文路径例如 `D:\Dev\TakeItEasy_V23_snapshot`；检查内部 `项目源码` 下有 CMakeLists.txt、src、resources、tests、external。可将整个 `项目源码` 复制到 `D:\Dev\TakeItEasy`（包括隐藏配置文件、external；不要只复制src），不把同级发布包当项目。该副本无 `.git`，建议先在本地进行只读审查与构建；若必须开始修改，建立独立本地 Git 基线或另存完整备份并明确注明“ZIP导入，历史缺失”，但 engine 是submodule，需要先和团队决定如何恢复 `.gitmodules`/引擎追踪，**不要直接 `git add .` 把六千多个第三方文件都提交或推到团队远程**。更稳妥是待拿到正确仓库后比较/移植这份ZIP增量；禁止用ZIP整树覆盖队友仓库。可以临时保存自己的patch/改动文件清单用于后续集成。备份与正式Git历史不是一回事。

### 14.4 Codex应该拿到什么

- 打开的真实本地工程根目录（源码/配置/地图/测试/资源/构建脚本/文档完整），不要反复上传整个244MB ZIP。必要时忽略 `external/cocos2d-x` 深入阅读，但构建需要引擎与依赖。
- 本文 Markdown（唯一现行增量设计；旧V0.8和旧V0.9是参考，不执行其中冲突条款）、老师PDF、队友V23验收与README（仓库已有），你的试玩复现步骤/截图可放 `docs/acceptance/user_feedback/` 或单独发送。
- 当前 Git分支/hash、是否保留未提交改动、实际安装 VS2026/VS2022 哪套、构建错误日志；有了团队Git仓库不需要给 Codex 你的账号密码、令牌或个人隐私。
- 在新窗口先发送 §13.2 B0，等它给审查报告你亲自核对；然后发送 §13.3 B1，之后每批照§13.1。要求 Codex 每次解释真实类/关键语句/测试，不能一口气改完整份文档。

### 14.5 构建、测试与打包

源码README锁定：Windows 11 x64 主机、Win32/x86 目标、C++17、Cocos2d-x 4.0、参考机VS2026/MSVC19.51、SDK10.0.26100.0、CMake4.3.1；VS2022 preset存在但参考机未验证。按实际 VS 安装使用对应 Developer PowerShell，不盲换x64。Git clone版本初始化引擎 `git submodule update --init`、`powershell -ExecutionPolicy Bypass -File tools/bootstrap-engine.ps1`，ZIP内已有引擎源码，先检查依赖不要无故重下。不运行引擎旧 Python2 setup.py、不随意修改系统PATH。构建示例（仓库根目录）：

```powershell
cmake --preset vs2026
cmake --build --preset vs2026-debug --parallel 1
ctest --preset vs2026-debug --output-on-failure
python tools/validation/check_formal_maps.py
# 或使用仓库已有封装
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Debug
```

若你安装VS2022，按README换 `vs2022/vs2022-debug/vs2022-release`，安装 Desktop development with C++，实际可用后验证。若cmake找不到，优先用仓库 wrapper/VS Developer PowerShell；若EXE锁定先正常关闭游戏，不改安全软件。正式CMake输出路径按缓存/README确认（通常 build/vs2026-win32/bin/TakeItEasy/Debug/TakeItEasy.exe）；可设置 `RESTAURANT_APP_OUTPUT_SUBDIR=TakeItEasyV24` 隔离输出，勿混淆V2.3交付包。测试报告列每一项是否通过、实际exit code；旧测试目标未注册的事实要保留。Windows最终用真实键盘试玩原两关及新关，最好一人开发一人验收并记录截图/复现步骤。

```powershell
cmake --build --preset vs2026-release --parallel 1
ctest --preset vs2026-release --output-on-failure
cmake --build --preset vs2026-release --target restaurant_self_extractor --parallel 1
pwsh -NoProfile -File tools/package-windows.ps1 -PackageName TakeItEasy-V24-win32
pwsh -NoProfile -File tools/build-single-exe.ps1 -PackageName TakeItEasy-V24-win32
```

按README需PowerShell7构建单文件版；先检查新资源是否进入展开包，再在与源码分离的干净目录测试启动；单文件exe仅Windows支持，不声称Mac通过。各批变更用 `git diff --stat`、`git diff`人工review；测试通过、理解代码后按团队约定 `git add <明确文件>`、`git commit -m "feat(feedback): ..."`，推送仅在确认分支/remote后由用户明确授权。建议每批独立commit，保留真实分工。打包生成的dist不进源代码提交；按老师要求最终另提交源码、可执行文件和项目文档。

## 15. 答辩与最终验收

老师基础要求1–5：移动/墙工位碰撞/一次操作一件（九格解释与助教确认）；至少3食材与3加工/装盘工位；组合菜及依次经过两类工位（V2.3 D02/D05/D06切配→炉灶，D01切配→装盘）；独立订单、计分、非法交付可见反馈；至少两原创地图、暂停/继续/重开/Result。新手教程/菜单已存在，但要真机完成一局并返回。选做：连击已有core、B3可视化；B4同屏；B5新加工；B7动态；B8编辑器；B6外带原创；分别演示实际规则并提供测试，不把未完成写成加分。老师要求Cocos、Git、至少3项C++特性、文档明确类职责/状态/关键交互、README依赖构建、资源许可及AI对话。保存实际 Git 日志与成员贡献、相关AI生成文件/模块记录；不只提交一份功能表。

建议个人理解与独立演示（不能以阅读代替掌握）：1）从E键按下追踪 `RestaurantScene::keyDown→bridge.submit→GameController::update→Round::interact→Interactable::interact`；2）解释 `PlayerInventory::clear` 与 tryHold 的数量不变量，为什么失败不吞物；3）`std::variant` 如何区别 Ingredient/Dish/BurnedDish；4）`std::unique_ptr<Interactable>` 和虚析构/工位工厂；5）RecipeBook 子集/精确匹配与LIFO撤回；6）OrderBook 洗牌袋、去重、即时补单、独立时间；7）为何快照与事件分离，V2.3如何丢事件、你们如何修；8）ScoreManager 12秒边界与星级；9）双人输入序列、共享对象争用；10）Oven复用ProcessingStation；11）动态工位业务状态与几何独立；12）编辑器BFS为什么必须验证 finishStation/半径/遮挡。每人至少挑实际负责模块独立讲解，并自己修改一个小规则、运行相应测试。老师可能就AI生成代码提问，需能解释实际实现、模块交互与边界，而非背本文建议。

## 16. 待团队确认的决策（未确认不自动覆盖）

| 项目 | 默认建议 | 原因 |
|---|---|---|
| 九格×3与老师“只持一件” | 保留并向助教说明当前槽一次转移一件 | 用户明确保留，不能假定符合验收 |
| 即时补单与旧冷却 | 保留即时；冷却字段暂保留历史/标未用 | V2.3实际行为 |
| 同菜重复 | 原关绝不重复；外带关可同菜不同方式 | 保留现有难度与新机制展示 |
| 近期超时文案窗口 | 30模拟秒 | 不把历史永久绑定成品 |
| 成功通知 | 顶部1.3s，卡片ghost约0.5s | 不阻塞交互或隐藏新单 |
| 单人移动速度 | 233.22不变，试玩再调 | 避免覆盖队友改动 |
| 双人F冷盘容量 | 单人保留；双人允许直接生成工位成品 | 支持协作，待确认 |
| 双人键位/碰撞 | P1 WASD/E/F/R/主键盘1–9，P2箭头/J/K/L/右侧数字小键盘1–9（建议Num Lock），互相可穿 | B4.1替代旧U/O；双人18格同一行 |
| 单人与双人星级 | 0分零星，正分起一星，半目标向上取整为二星，达到目标为三星 | B4.1替代旧1.0/1.3/1.6倍率 |
| 新加工D07/D08 | 烤番茄小碟、烤番茄芝士吐司；5s+7s | 不依赖不存在的熟鸡蛋食材 |
| 动态工位 | 24s、4s预警、3s等待，原子切换 | 易测试不推挤 |
| 外带 | 2.5s打包、+25、35%概率，堂食/外带双口 | 规则清晰，参数待试玩 |
| 编辑器尺寸 | 固定真实地图范围，最大3单，先静态 | 兼容现有碰撞/UI |
| 单人正式关参数 | 原值不改 | 已有基线 |
| 额外关卡数量 | 可一张挑战图多个配置或三张变体 | 根据时间/素材成本 |
| 功能冻结 | 优先B0–B3，再扩展；末期至少留验收与答辩时间 | 保证课程必做可靠 |

**最终原则：每项选择必须先落实为可重复的业务规则，再通过源码、测试、运行截图或实际试玩核查。没有实际运行的功能标待验，不能声称全部完成。**

## B6.2 · 外带工位素材替换

打包台沿用切菜板的浅木框架，使用牛皮纸袋和标签／封口贴；外带口沿用堂食口底座，使用封装纸袋和低饱和灰绿色箭头。输出为 48×48 RGBA，保留原透明留白和台面外阴影。第五关地图、订单步骤和帮助共用这两张图；裸纸袋仍是外带订单标记。仅调整地图美术层的显示尺寸，工位占地、碰撞、交互、加工和奖励不变。

### B6.2 补充：烘焙美术及音乐绑定

烘烤台与炉灶共用金属设备风格，仅调整烘烤台美术对象的绘制尺寸，不移动工位或改变任何玩法几何。烤番茄为散放切片，D07 为小圆盘，D08 为芝士吐司；所有展示场景共用原资源映射。

B7 更新：菜单族沿用菜单曲；教学／01 用 Baking Time（kitchen.wav），02 用 Cute - Funny Kids Music（kitchen_level2.wav），03 烘焙小馆用 Coffee Jazz - Coffee Shop Music（kitchen_level3.wav），04 流动厨房与 05 外带小站共用 Still smells like summer（kitchen_level45.wav）。按稳定关卡 ID 查询音乐，原 WAV 未重新处理；单双人共用，结算继续无 BGM。

## B9.1 团队测试预览

发布运行包和可构建源码包，区分核心 CTest、窗口自动化、本机独立解压目录和跨机器测试。归档路径、恢复方式、包边界见 [工程审查](ENGINEERING_REVIEW.md)。本轮不操作 Git；课程验收和集成准备见 [课程核对与 Git 建议](COURSE_AND_GIT.md)。
