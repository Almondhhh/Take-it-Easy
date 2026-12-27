# 开发进度：B0.1 / B1

## 2026-12-13 · 本地基线与课程要求

- 唯一基线是当前目录的 V2.3 完整项目源码。本轮直接在此目录开发，未核对远程、初始化 Git、合并旧代码或改写原始备份。
- 已核对 V2.4 规格、课程 PDF（共 5 页）、构建配置、架构、验收说明与正式代码。课程对最终提交的 Git 贡献记录、素材许可和 AI 使用记录仍适用，但不要求本轮改变已确认的本地开发流程。九格背包依旧每次只操作选中格的一件，是否符合课程的“同时只持一件”要求仍由团队向助教确认。
- 以实际项目为准：正式入口是 [RestaurantScene](../src/presentation/scenes/RestaurantScene.cpp)，不是旧灰盒；两图实际有 11/12 个工位，不是早期接入说明中的各 9 个；现有目标名是 `TakeItEasy.exe`，历史交付文档中的 `TimedRestaurant` 不是本轮产物；现装 MSVC 19.52，非 README 参考环境的 19.51；实际帧末立即补单且在做同菜去重，不启用历史冷却；旧两组玩法测试仍是编译目标但不在当前 CTest 门禁中。

## B0.1 · 构建恢复

旧失败发生在 CMake 探测阶段：`Hostx86/x86/link.exe` 创建 Debug 探测 PDB 时报告 LNK1101，尚未编译游戏源码。因此为游戏目标改 `/Z7` 不能解决这处旧错误。当前检查未发现不同版本 MSVC 混用；新目录中同一安装的 x86 和 x64 宿主都已成功完成 C/C++ ABI 链接探测，未能重现旧错误，无法从旧日志反推当时实际载入的 DLL 或进程状态。

本次采用新构建目录，固定 x64 **编译工具宿主**，目标仍为 preset 的 **Win32/x86**。保留旧缓存和日志，不修改系统变量、不替换 DLL、不修改 Cocos 源码。完整 Debug 在正常 Windows 进程中成功；受限沙箱内另实测了 FileTracker 权限错误和资源同步无法启动 WindowsApps Python，不能把这两者混写为历史 LNK1101 的已证实根因。安装清单、复现命令和实际结果见 [TEST_REPORT.md](TEST_REPORT.md)。

## B1 · 实施记录

- [GameTypes.h](../src/core/GameTypes.h) 的 `ActionResult` 附原因、候选与缺料、物品、接收槽、加工剩余时间及无有效订单提示。[PlayerInventory.h](../src/core/PlayerInventory.h) 的 `tryHold` 可报告接收槽，但保留堆叠、选槽及失败无副作用的既有语义。
- [GameEvent.h](../src/core/GameEvent.h) 与 [Stations.cpp](../src/core/Stations.cpp)：`CookingStove::advance` 在真正跨状态时各发一次完成和烧焦事件；切配事件仍沿原路径。锅、盘、切菜板与出餐口区分烧焦物、需切配、缺料和满格等情况。可取回工位的 E 仍优先取回；取回和撤回先接收再移除工位内容。出餐只为有效单扣一件及计分，事件附原单 ID、菜谱、普通/急单、基础/调整后分数、连击及累计分。
- [OrderBook.h](../src/core/OrderBook.h) 和 [OrderBook.cpp](../src/core/OrderBook.cpp)：`advance` 保留最多 32 条局内超时记录；`recentlyExpired` 按实际到期时刻查询最近 30 模拟秒。历史只影响拒绝文案，`deliver` 始终优先匹配有效单。合法 F 即使无单也可做菜，返回成功与备菜提示。[GameController.cpp](../src/gameplay/GameController.cpp) 补齐动作物品上下文，保留关卡结束优先，以及“过期 → 工位推进 → 按键 → 帧末补单”。
- [PresentationBridge.h](../src/presentation/logic/PresentationBridge.h) 与 [LivePresentationBridge.cpp](../src/presentation/logic/LivePresentationBridge.cpp)：`update`、`submit` 都收集完整有序事件；`snapshot` 可重复读，`takeEvents` 取走一次，开新局清队列及序号。向场景返回结构化拒绝和中文指引，成功交付文案只来自事件。
- [RestaurantScene.h](../src/presentation/scenes/RestaurantScene.h) 与 [RestaurantScene.cpp](../src/presentation/scenes/RestaurantScene.cpp) 的 `showFeedbackEvents` 在按键后和帧更新后消费事件，沿用现有提示标签；同批热菜先完成后烧焦只显示最终烧焦提示。真机截图发现旧标签被地图层覆盖，已调到地图上方并加浅描边。教学仍由动作是否成功推进。
- [CMakeLists.txt](../CMakeLists.txt) 增加 `core.b1_feedback`；[B1FeedbackTests.cpp](../tests/unit/B1FeedbackTests.cpp) 使用真实控制器/桥接和可复现的规则；[V23RecipeTests.cpp](../tests/unit/V23RecipeTests.cpp) 为六菜回归补上正确得分、订单统计和成品消耗断言。

本轮不改变地图、食材架、配方、分数规则、移动、背包容量与切换键位。B2 的卡片动画、音效、高亮和 UI 重绘，以及 B3–B9 均未实施；未构建 Release 或输出新的便携包。

## 答辩可讲的 C++17 与面向对象点

1. **`std::variant` / `std::visit`**：原料、成品、烧焦成品以及不同业务事件是不同类型；访问时不用靠字符串判断业务状态。桥接访问器要求显式处理事件分支。
2. **STL 容器与查找**：固定大小 `std::array` 保存库存槽，`std::deque` 为超时历史提供有界 FIFO，`std::vector` 保存按发生顺序追加的事件；`std::exchange` 取走旧队列并换成空队列。
3. **运行期多态和职责分离**：控制器组合订单、库存、计分及工位；用 `unique_ptr<Interactable>` 持有工位并通过虚函数统一交互，各工位负责自身状态与合法性。桥接只转换数据，场景只渲染，不重新计算计分或修改业务库存。
4. **先检查再变更**：配方先在候选材料上验证，容量先检查或先成功接收。命中有效订单才删除订单、扣库存、记分；无单拒绝只返回原因。

以上列出的 B1 源码和测试变更属于本次 AI 辅助开发，请在课程最终提交中附相关对话记录；团队后续按实际贡献完成集成记录。

## B2 · 游戏反馈、交互和声音

- [KitchenFeedback.h](../src/presentation/logic/KitchenFeedback.h)：用固定大小的分类队列，按优先级展示至多一条通知，等待中的同类事件合并计数；合并交付累计真实得分。事件序号只在当前场景消费一次。倒计时向上取整，急单按订单 ID 快照差分，烧焦预警仅在真实剩余时间首次跨入最后两秒时触发。
- [RestaurantScene.h](../src/presentation/scenes/RestaurantScene.h)、[RestaurantScene.cpp](../src/presentation/scenes/RestaurantScene.cpp)：
  - `showFeedbackEvents/updateNotice` 渲染 1.30 秒非阻塞顶部条，按 B1 事件显示基础/急单/已有连击分及短暂得分浮字；局部拒绝另有提示和 0.65 秒同工位同原因去重。暂停冻结计时、通知、卡片和工位显示；新场景不复播。
  - `updateOrderCards/leaveOrderCard` 按订单 ID 复用活动卡，急单金边和倍率标识独立于剩余时间色阶。离场副本位于活动卡左侧，约 0.50 秒缩小淡出，既不抢输入，也不延迟当帧补单。暂停/切关不改真实订单。
  - `updateTarget/updateTargetPrompt/keyDown` 共用原地图目标查询；E 仍使用同一个实际目标，F/R 只在具备能力的炉灶/装盘台生效。显示材料、配方缺项和剩余时间，按键才进入核心校验，不用试执行来计算提示。GLFW 的既有聚焦事件只清按键集合，不改失焦是否暂停的策略。
  - `itemIcon/updateItemBadge` 使用显式物品图注册及状态角标；火焰、蒸汽、就绪闪光及烟雾沿用原素材。主菜单、暂停菜单进入声音设置，原九格栏和教学保留。
- [GameSnapshot.h](../src/core/GameSnapshot.h)、[Stations.cpp](../src/core/Stations.cpp)、[PresentationBridge.h](../src/presentation/logic/PresentationBridge.h)、[LivePresentationBridge.cpp](../src/presentation/logic/LivePresentationBridge.cpp)：只引出工位状态、已有计时数据与明确的急单字段；桥接只读复用配方匹配。未改变配方、工位状态转换、计分、B1 的超时历史、失败及备菜规则。
- [AudioManager.h](../src/presentation/audio/AudioManager.h)、[AudioManager.cpp](../src/presentation/audio/AudioManager.cpp)、[AppDelegate.cpp](../src/app/AppDelegate.cpp)：统一播放和 Cocos UserDefault 持久化。Windows 采用自带 XAudio2 2.9 播放 PCM WAV，避免 Cocos 旧预编译音频库引入未安装的 x86 VC++ 2012 运行库；其他平台保留 Cocos AudioEngine 分支（未实测）。主音量、音乐、音效独立调节并支持静音；暂停冻结局内声音，恢复继续而不重触发；离场停止旧音乐和玩法音效；菜单点击可播完，结果只播结算音。无资源时不阻断。预警、出餐、加工完成、订单过期等均在事件或明确动作边沿发声。
- [CMakeLists.txt](../CMakeLists.txt)、[KitchenFeedbackTests.cpp](../tests/unit/KitchenFeedbackTests.cpp)：增加无图形依赖的表现层回归；仍使用 B0.1 的 Windows preset、MSVC 工具集和缓存。更新 [package-windows.ps1](../tools/package-windows.ps1) 的音频资源目录清单，未制作 Release 或单文件包。
- [素材缺口清单](art/B2_ASSET_GAPS.md) 记录三种切配态、可选烘蛋图和正式音频缺项。现有角标和 [合成占位音](../resources/assets/audio/LICENSE.txt) 可运行，不标记为正式资源完成。

答辩要点：`std::unordered_map` 按稳定业务键保存 UI 对象，消失的订单只移除视图；`std::array<std::optional<...>>` 有界存放等待通知，避免高频事件无限增长；`std::optional<float>` 区分“不在可烧焦阶段”和真实剩余时间。场景负责定时绘制和输入，适配器提供只读数据，音频管理器集中管理设备调用和跨场景生命周期。上述改动为本轮 AI 辅助范围。本轮未操作 Git，未进入 B3–B9。

## B2.1-A · 试玩反馈

- [RestaurantScene.cpp](../src/presentation/scenes/RestaurantScene.cpp) 的 `buildMenu` 用同一按钮素材、字号和尺寸，改为 92 设计单位等距排列。移除通用工位描边及正式关就绪闪光；保留 E 标记、上下文、加工状态与教学自身的引导描边。工位目标、距离及遮挡查询和 E/F/R 分派未改。
- [KitchenFeedback.h](../src/presentation/logic/KitchenFeedback.h) 的 `FeedbackTiming` 统一管理交付 2.50 秒、超时 3.00 秒、离场卡 0.90 秒及淡入淡出参数。仍按类合并等待消息，离场卡保留原数量上限及独立位置；控制器结算和补单不变。[KitchenFeedbackTests.cpp](../tests/unit/KitchenFeedbackTests.cpp) 更新持续时长和合并回归断言。
- [AudioManager.cpp](../src/presentation/audio/AudioManager.cpp) 临时关闭 BGM/SFX，保留全部素材、事件映射、设置与存档。不新增或下载音频。目录、正式替换文件名、编码、复制和打包方式见 [B2_ASSET_GAPS.md](art/B2_ASSET_GAPS.md)。未操作 Git，未进入 B3。

## B2.1-B · 正式素材整合

- [AudioManager.cpp](../src/presentation/audio/AudioManager.cpp) 保留 XAudio2 和音量存档，新增菜单、第一关/教学、第二关、无背景音乐四种选择。进入选关或设置不重建菜单声部；切到其他音乐前释放旧声部。新用户默认 80/40/70，有存档不覆盖。SFX 总并发上限四路并衰减至 55%，旧占位音移出运行目录，文件缺失仍静默。
- [转换脚本](../tools/art/b21b-import-audio.py) 导入用户提供的三首正式音乐；Kenney 官方下载未成功，未导入正式 SFX，保留十二项触发接口和 [具体缺口](art/B2_ASSET_GAPS.md)。没有生成新占位音。
- [RestaurantScene.cpp](../src/presentation/scenes/RestaurantScene.cpp) 按页和关卡选择音乐，并将原三个切配 ID 映射到新透明像素图；只移除相应临时「切」标。[package-windows.ps1](../tools/package-windows.ps1) 增加切配图目录白名单。原玩法、CMake 工具链、B2.1-A 按钮、反馈时长和正式工位表现不变；未进入 B3 或操作 Git。

## 连续开发阶段 A · Kenney 正式音效
- 导入十二项，保留原 CC0 许可证、波形转换脚本和音效映射；未重转正式 BGM。阶段 A 的源码、配置、文档、资源备份见 stage-A.zip（记录路径 `../build/stage-backups/20261213-183242/stage-A.zip`）。

## 阶段 B3 · 连击与经营统计
- ScoreManager 集中管理 12 秒有效窗、最高连击、急单与连击累计奖励及星级阈值/差额。保留先过期、后交付及原倍率计算。核心快照经桥接传给 HUD 与结算；原事件计分明细继续驱动 2.5 秒通知。B3 源码资源备份（记录路径 `../build/stage-backups/20261213-183242/stage-B3.zip`）。

## 阶段 B4 · 同屏双人及补充修正

- 恢复点：已核实阶段 A 十二项正式音效与原 CC0 许可证、B3 源码和稳定 EXE；只补上尚未接入的双人桥接、场景、模式和测试，没有回退已写入的 B4 控制器扩展。
- [GameTypes.h](../src/core/GameTypes.h)、[GameSnapshot.h](../src/core/GameSnapshot.h)、[GameEvent.h](../src/core/GameEvent.h)、[Stations.cpp](../src/core/Stations.cpp)、[GameController.cpp](../src/gameplay/GameController.cpp)：命令/反馈/交付事件识别玩家；核心单个 Round 共享同一套工位、订单和计分；按成功的物品转移决定所有权，并拒绝已失效的取物意图。单人旧快照保留 P1 投影。
- [LivePresentationBridge.cpp](../src/presentation/logic/LivePresentationBridge.cpp)、[RestaurantScene.cpp](../src/presentation/scenes/RestaurantScene.cpp)、[FormalMapView.cpp](../src/presentation/map/FormalMapView.cpp)：双人 FIFO 一次提交，先验几何范围，再按实际按下顺序处理；模式选择、双人暂停与重开、各自角色/按键/九格/反馈，以及两张地图的第二安全出生点。没有新增正式工位高亮。交互与流程见 [B4_COOP.md](B4_COOP.md)。
- 正式音效已完整接入。B4 仅更换出餐和成功结算，并增加三星独立音轨，[AudioManager.h](../src/presentation/audio/AudioManager.h) 根据真实星级选择声音；同一结算只触发一次，离场停止局内声音。已备份旧 WAV。选择与可试听候选见 [声音来源](art/B2_ASSET_GAPS.md)。原料“生生菜”统一为“生菜”，保留 RAW_LETTUCE 和“切好生菜”等加工名称。
- 已核实运行、资源复制与打包无候选目录依赖；候选原件已迁移至 `D:/TakeItEasy_Backup/audio_candidates`，未覆盖备份。正式 `resources/assets/audio` 及许可证保留。
- C++ 设计：有界场上玩家集合用 `std::array` 持有独立对象；`std::optional` 表示可选选槽命令；队列按值保存绑定目标及意图，避免延迟使用工位指针；多态工位只接收当前玩家库存引用，控制器是共享时钟的唯一拥有者。
- B4 稳定源码与资源备份（记录路径 `../build/stage-backups/20261213-183242/stage-B4.zip`）。本轮未操作 Git，未进入 B5–B9。

## B4.1 · 正式星级、键位和单行物品栏

- 开始改动前已保存 B4 恢复点（记录路径 `../build/stage-backups/b41-pre-20261213-211356.zip`），不含引擎与构建缓存。保留原 B4 可执行目录。
- [ScoreManager.h](../src/core/ScoreManager.h) 将正分、向上取整的半目标、完整目标定义为一/二/三星门槛；游戏中与结算均经 [GameController.cpp](../src/gameplay/GameController.cpp) 和 [LivePresentationBridge.cpp](../src/presentation/logic/LivePresentationBridge.cpp) 传播星级、目标达成与下一星差额。结果描述区分无成果、已有成果和达成三星；三星不提前结算，无第四星差额。B4 历史 640/500 一星结果保持原记录，B4.1 起该分数为三星。
- [AppDelegate.cpp](../src/app/AppDelegate.cpp) 在 Cocos 合并 GLFW 键值前分流双人小键盘，仍转发其他事件；[RestaurantScene.cpp](../src/presentation/scenes/RestaurantScene.cpp) 用独立按下沿和既有 FIFO 处理 P2 选槽，取消 U/O，暂停/失焦一起清键。没有修改引擎源码。
- [KitchenFeedback.h](../src/presentation/logic/KitchenFeedback.h) 根据厨房可视区域计算单行 18 格的组宽、标签和间距；P1 左橙、P2 右蓝，单人九格仍按原有居中布局。仅双人关限制 Windows 最小窗口 680×420，退出后恢复原限制。正式关无工位高亮。
- [ScoreTests.cpp](../tests/unit/ScoreTests.cpp) 与 [KitchenFeedbackTests.cpp](../tests/unit/KitchenFeedbackTests.cpp) 扩充星级、目标达成、差额、音效分派和几何边界断言。同步更新现行规格、帮助、选关和操作说明。现有 WAV 不动，等待指定替换素材；不操作 Git，不进入 B5。

## B4.1 收尾 · 指定出餐与结算声音

- 替换三个用户指定的 WAV；其余 13 个 WAV（含三个 BGM 和零星失败音）与上一轮稳定包 SHA-256 一致。复用现有 FFmpeg、音频映射、XAudio2 和场景离场生命周期，不改声音代码和玩家设置。
- [音效来源与许可](art/B2_ASSET_GAPS.md#b41-收尾--指定-pixabay-音效) · 原 MP3 与旧 WAV（记录路径 `../build/stage-backups/b41-audio-originals/`） · 音效阶段恢复包（记录路径 `../build/stage-backups/b41-audio.zip`）。

## B5 · 烘焙小馆

- [Stations.cpp](../src/core/Stations.cpp) 的烘烤台复用切配加工状态机；D07/D08 是新冷菜，不改旧六菜。配方、分数和关卡参数在 [RestaurantRules.h](../resources/data/RestaurantRules.h)，装盘校验按启用菜谱判断材料子集。
- [GameTypes.h](../src/core/GameTypes.h)、[GameSnapshot.h](../src/core/GameSnapshot.h)、[GameController.cpp](../src/gameplay/GameController.cpp) 增加工序状态、烧焦视图和缺工位校验。[第三关地图](../resources/maps/level_03_bakery.tmx)、[桥接](../src/presentation/logic/LivePresentationBridge.cpp)、[正式场景](../src/presentation/scenes/RestaurantScene.cpp) 接入新工位、两种新菜、进度、提示与图标。原两图的文件未改。
- B5 恢复包（记录路径 `../build/stage-backups/b5.zip`）。独立 Debug、单测、窗口验收见 [报告](TEST_REPORT.md)。

## B6 · 外卖高峰

- [OrderBook](../src/core/OrderBook.cpp) 把紧迫程度与堂食/外带分开；订单去重、交付和过期历史均认「菜品＋方式」。同菜双方式同局并存，外带加时和 +25 由核心规则计算。旧关保留带权券袋及随机调用顺序。
- [Stations.cpp](../src/core/Stations.cpp) 增加单件打包台；热菜和冷菜都能打包，装包状态参与堆叠 ID。堂食与外带共用交付类，错口或过期先拒绝、不扣物、不加分。双方继续走既有同帧 FIFO、暂停和重开。
- [第五关地图](../resources/maps/level_05_takeaway.tmx) 独立开放外带。选关、纸袋订单、包装角标、堂食口与外带口标牌接入 [正式场景](../src/presentation/scenes/RestaurantScene.cpp)；[打包清单](../tools/package-windows.ps1) 同步地图及素材。
- B6 源码与资源恢复包（记录路径 `../build/stage-backups/b6.zip`）；独立运行环境与验证结果见 [测试报告](TEST_REPORT.md)。恢复包不含第三方引擎和构建缓存，应在已有 Cocos2d-x 4.0 工程副本中恢复。前两阶段 ZIP 的文档位于顶层，复原时将常规开发文档移回 `docs/`，将 `B2_ASSET_GAPS.md` 和 `ASSET_CREDITS.md` 移回 `docs/art/`。
- AI 辅助改动：上述核心、配置、表现、地图／像素图，以及 [ExpansionTests.cpp](../tests/unit/ExpansionTests.cpp) 和验收文档。未操作 Git，未修改第三方引擎，未开展 B7–B9。

### B6 开发文件索引

- 音效：[serve.wav](../resources/assets/audio/sfx/serve.wav)、[success.wav](../resources/assets/audio/sfx/success.wav)、[victory_3star.wav](../resources/assets/audio/sfx/victory_3star.wav)、[音频许可证](../resources/assets/audio/LICENSE.txt)。
- 两阶段共用：[BaselineLevels.h](../src/core/BaselineLevels.h) / [实现](../src/core/BaselineLevels.cpp)、[GameTypes.h](../src/core/GameTypes.h)、[GameSnapshot.h](../src/core/GameSnapshot.h)、[Stations.cpp](../src/core/Stations.cpp)、[GameController.cpp](../src/gameplay/GameController.cpp)、[RestaurantRules.h](../resources/data/RestaurantRules.h)。
- B6 订单和事件：[OrderBook.h](../src/core/OrderBook.h) / [实现](../src/core/OrderBook.cpp)、[GameEvent.h](../src/core/GameEvent.h)。
- 表现与窗口验收：[AppDelegate.cpp](../src/app/AppDelegate.cpp)、[PresentationBridge.h](../src/presentation/logic/PresentationBridge.h)、[LivePresentationBridge.cpp](../src/presentation/logic/LivePresentationBridge.cpp)、[KitchenFeedback.h](../src/presentation/logic/KitchenFeedback.h)、[RestaurantScene.h](../src/presentation/scenes/RestaurantScene.h) / [实现](../src/presentation/scenes/RestaurantScene.cpp)。
- 地图与美术：[第三关 TMX](../resources/maps/level_03_bakery.tmx)、[第五关 TMX](../resources/maps/level_05_takeaway.tmx)、[扩展图集和八张 PNG](../resources/assets/selected/expansion/)。
- 构建、测试和发行：[CMakeLists.txt](../CMakeLists.txt)、[ExpansionTests.cpp](../tests/unit/ExpansionTests.cpp)、[地图校验](../tools/validation/check_formal_maps.py)、[便携资源校验](../tools/validation/check_portable_assets.py)、[打包清单](../tools/package-windows.ps1)。
- 说明：[现行规格](V24_DEVELOPMENT_SPEC.md)、[测试报告](TEST_REPORT.md)、[操作说明](../README.md)、[双人操作](B4_COOP.md)、[来源及替换记录](art/B2_ASSET_GAPS.md)、[素材署名](art/ASSET_CREDITS.md)。

### 答辩示例

1. **继承与虚函数多态**：`makeStation` 把不同工位构造成 `std::unique_ptr<Interactable>`。核心同样调用 `interact/advance/snapshot`；`Oven` 继承 `ProcessingStation` 并只覆写接受条件与耗时。用 5 秒和 12 秒的测试演示同一状态机跨边界。
2. **C++17 类型安全状态**：`std::variant` 区分食材、成品和焦菜，通过 `std::get_if` 保证只有未打包的 `Dish` 可进入打包台；`std::optional` 表达空库存格和未匹配订单。包装是成品状态，不新增食材类型。
3. **STL 容器与算法**：`std::array` 保存固定九格，`std::vector` 维护创建有序的活动订单，`std::deque` 保存近两张和超时历史；`std::find_if` 按菜品与交付方式查找最早的一张。说明满库存或交错口失败为什么不消耗物品。
4. **组合与职责分离**：一局组合两套独立库存和一套共用工位、订单、计分。控制器先扣时和过期，再处理按键，最后补单；表现层只接收快照和事件，不重复算分。

## B6.1 · 结算与关卡展示统一

- 保留 B6 源码恢复点 b6.zip（记录路径 `../build/stage-backups/b6.zip`） 和 B6 独立运行版（记录路径 `../build/stage-B6-delivery/runtime/TakeItEasy.exe`），没有覆盖。
- [正式场景](../src/presentation/scenes/RestaurantScene.cpp) 统一四种结算文案以及单双人 2×2 选关卡片。展示 04 仍使用内部编号 3 / bakery；05 仍用内部编号 5 / takeaway-rush。03 流动厨房只预留，不提供入口。
- [关卡配置](../resources/data/RestaurantRules.h) 将烘焙、外带目标更新为 650、750；选关与窗口测试夹具从规则读取目标，局内 HUD 和真实结算仍走原快照。更新 [阈值回归](../tests/unit/ExpansionTests.cpp)。未改地图、音乐或玩法参数。

## B6.2 · 外带工位美术统一

- [素材脚本](../tools/art/b62-takeaway-counters.py) 复用切菜板、堂食出餐口的实际底座，仅改台面图案；[前后对比](art/b62-counter-comparison.png) 以相同尺寸并排展示。原 PNG 保留在 备份（记录路径 `../build/stage-backups/b62-originals/`）。
- 工位 PNG 沿用原路径；第五关只统一两个美术对象的绘制尺寸，原工位定义、交互点、碰撞和出生点逐组核对不变。订单流程与帮助引用同一套工位 PNG，纸袋仍独立用于订单类型标识。未改玩法、计分及音效。
- B6.1 恢复包（记录路径 `../build/stage-backups/b61.zip`） · B6.2 恢复包（记录路径 `../build/stage-backups/b62.zip`）

## B6.2 补充 · 烘焙美术和扩展关音乐

- [Pillow 脚本](../tools/art/b62-bakery-art.py) 复用炉灶底座绘制金属烘烤台，并重画烤番茄、D07、D08；保持原路径、原状态和菜谱。旧图存于 恢复素材（记录路径 `../build/stage-backups/b62-polish-originals/`）。
- [音频路由](../src/presentation/audio/AudioManager.cpp) 按内部 ID 配置。04、05 共用一份正式 WAV；03 只预留映射及资源。现有三首 BGM、音效和 XAudio2 生命周期保留。
- 补充版恢复包（记录路径 `../build/stage-backups/b62-polish.zip`），继承 B6.2 原恢复包（记录路径 `../build/stage-backups/b62.zip`）。

## B6.2 补充 · 选关收边与 D06 烘蛋

- 单人和双人共用 2×2 四层卡片：标题、五颗难度星、同一行的玩法和三星目标、进入按钮。卡片与按钮尺寸、行距集中配置；目标仍读取核心关卡规则。
- D06 新像素图使用米白盘、厚金色烘蛋、少量融化芝士及三片蘑菇。订单、库存、手持和炉灶成品共用原 D06 标识和统一图标映射。未动菜谱、分数、资源打包边界或操作流程。

## B6.3 · 食材与菜图审查、急单排版

- 检查七种基础食材、八道菜、三种切配和烤／焦状态。蔬菜汉堡、蘑菇披萨、蘑菇汤基于 Slopbot 原图改绘，焦番茄基于项目烤番茄重新着色；其余保留。D08 已有黄色融化层和番茄片，本轮未改。
- [正式目录与映射](../resources/assets/README.md) 区分原包、项目改绘和自制；[Pillow 脚本](../tools/art/b63-food-art.py) 可重生成正式 PNG 和对比图。正式订单、背包、手持及工位共用同一物品映射。
- 急单标题与得分采用共同左边界；闪电独占图标宽度和间距，外带纸袋留在标题行，时间和进度条固定在右栏，菜名与得分按各自剩余宽度缩放。未改规则、结算、声音或地图。

## B6.3 补充 · D08 烤番茄芝士吐司

- D08 重绘成上缘圆拱、两侧较直、底部平整的开放式吐司。金棕面包皮、浅米色内层、融化金黄芝士与两片带籽的椭圆番茄采用同一 16×16 网格，最近邻放大为 64×64。未加餐盘或额外食材。
- 继续使用原 D08 资源映射，烘焙帮助也共用该图；B6.3 三道原菜改绘、焦番茄和急单布局已包含在同一版本。更新[正式总览](art/b63-dishes.png)及[对比图](art/b63-toast-comparison.png)。

## B7 · 开发检查点

- B6.3 修改前已保存完整源码和独立运行文件，EXE SHA-256 与 B6.3 合并版相同：恢复点（记录路径 `../build/stage-backups/B63-stable/`）。
- 核心完成：模拟时钟、固定种子、锁定目标和等待取消；正式关卡及音频表按稳定 ID 配置。
- 地图及界面完成：独立 04、A/B/C 预检、实际几何/视觉同步、队列修订号、五卡选关。构建和窗口实测另见测试报告。
- B7 最终验收：Debug 全目标、CTest 10/10，真实窗口单双人交单及动态状态复验通过。保留独立运行版和源码，继续 B8。

## B8 · 开发检查点

- 核心数据和 BFS：固定 24×16 编辑网格，定义一处两格工位占地、完整对象表、参数和菜谱预设；两个出生点分别检查到达各工位的实际操作位。
- 保存载入：五个独立 XML 槽位，版本、字段、未知类型检查，临时写入后替换；参数合法但布局未完成时保留草稿。
- 真实试玩接线：编辑器通过校验后传入只读地图副本，复用正式场景、地图碰撞、控制器、订单、计分和星级；从暂停或结算返回原编辑场景。结果以测试报告实测为准。
- B8 最终验收：Debug 和 CTest 11/11；真实按钮与键盘路径、存档重读、真实单/双人烹饪、烘焙、打包、重开与回编辑通过。存档与结果见 [测试报告](TEST_REPORT.md)。
- 稳定恢复：B7（记录路径 `../build/stage-backups/B7-stable/`） · B8（记录路径 `../build/stage-backups/B8-stable/`）。直接运行各目录 runtime/TakeItEasy.exe（同目录资源和 DLL 不可拆开）；重建时使用各自 source 与本机现有 external/cocos2d-x。未复制引擎或构建缓存。

## B8.1 · 自定义配乐和第五关烘烤

- 编辑器试听复用单一 BGM 声部。XML 保持 schemaVersion=1；六个稳定 musicId 往返，缺失及未知 ID 回退 Baking Time，未知 ID 提示。五关音频映射及 WAV 不变。
- 第五关新增固定烘烤台 #204，Tiled 占地 (640,160,64,64)；八菜双渠道保留目标 750 和原打包、时间、奖励规则。自定义外带预设仍保持六菜，旧档无需加烘烤台。
- 增量 Debug、CTest 11/11；D07/D08 堂食、外带（D08 双人分工）、自定义选曲和静默出餐均窗口通过。完成 B8.1 独立备份后进入 B9.1。

## B9.1 · 工程与团队测试预览

- 清理前保留 B8.1 完整恢复点。正式 CMake 移除历史灰盒表现链与两个已失效、未注册的旧测试入口，保留有效 CSV 测试和 11 个 CTest。归档分两批可原路径恢复；未操作 Git 或外部发布。
- [工程审查及体积记录](ENGINEERING_REVIEW.md) · [课程核对、答辩和 Git 建议](COURSE_AND_GIT.md) · [AI 辅助索引](AI_ASSISTANCE.md)。
- 最终验证：新目录 Debug、Release CTest 均 11/11；运行 ZIP 从中文空格路径启动，单文件临时解包验收通过。说明和校验见团队测试预览目录。
