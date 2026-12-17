# songzi P0 逻辑接入记录

2026-12-10 从用户提供的 `E:/timed-restaurant-feature-songzi-p0-logic.zip` 导入 `src/core`、`src/gameplay`、`resources/data/RestaurantRules.h` 及两个单元测试。没有覆盖现有 C++ 实现；原有 `src/gameplay/README.md` 已恢复。未提交或推送 Git。

`src/presentation/logic/LivePresentationBridge.cpp` 将正式 TMX 的 `stationId`、`objectType`、`ingredientType` 转为 songzi 的 `StationDefinition`，按 `opening-day` / `lunch-rush` 加载 `baselineLevelRules`。`RestaurantScene` 仍负责移动、碰撞、交互目标、鼠标提示和 UI。E/F/R 经桥接器提交 `InteractAction`；每帧以 `update(dt,{})` 推进计时与加工。快照提供订单、手持物、工位状态、得分和结算。

两张地图各含九个工位；没有修改 TMX 数据。控制器逻辑来自压缩包，接入时未改动其规则。玩法测试覆盖六道菜和两关规则；窗口冒烟测试确认两关启动及番茄架实际取料。

当前限制：一次性非操作事件（订单超时、加工完成、烧焦）的专门弹字或音效尚未制作，HUD 状态会随快照更新。实际完整游玩达到目标分的人工平衡验收还需进行。多人联机仍只是目录和编译开关预留。
