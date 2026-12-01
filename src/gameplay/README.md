# Restaurant gameplay layer

This directory will contain restaurant-specific orchestration after gameplay
development begins. Suggested modules are orders, recipes, ingredients,
stations, levels, and scoring.

Keep reusable state machines and calculations in `src/core`. Do not put Cocos
nodes, sprites, audio calls, or socket APIs in this layer.

## 阶段一交接 · 设计方案 §16.1

Almond 的场景包含 `gameplay/GameController.h`，通过控制器引用调用接口。
数据在 `game::core` 中，控制器在 `game::gameplay` 中。当前交付是抽象接口。
阶段二由 songzi 提供实现，Almond 再把实例接到 GameScene。

| 文件（相对 src） | 双方约定 |
| --- | --- |
| core/GameTypes.h | 食材和工位类型、关卡规则、菜谱、玩家动作及其结果。食材架必须带供应的 ingredientType，其他工位留空。坐标保留在地图层。 |
| core/GameSnapshot.h | 当前画面的数据副本。heldItem 无值即空手，有值时是食材或成品。只在结算时填写 targetReached，启用扩展后才填写 combo 和 stars。 |
| core/GameEvent.h | 一次性事件。GameEvent 的具体类型决定携带哪些字段，例如 OrderDelivered 含 orderId、recipeId 和本次得分。 |
| gameplay/GameController.h | 启动、推进、暂停、继续、重开、读快照、取事件的公共入口。 |

### 从一帧输入到一帧画面

1. GameScene 用同一个关卡 ID 加载地图与规则，然后调用 `startLevel(levelId, rules, objects)`。控制器保存本局所需数据，调用结束后场景可以释放入参。正式工位 ID 由 Almond 的地图提供。
2. 按下 E/F/R 时记录目标 ID 和动作。E 选最近可操作对象，F/R 只选可操作的装盘台，同距取较小 ID。没有目标时跳过。每帧调用一次 `update(deltaSeconds, actions)`，没有输入也传空列表。
3. 控制器先推进关卡时间，归零即进入结算。仍在营业时依次处理订单过期、工位计时、队列中的动作，最后补单。结果与已处理动作一一对应，顺序相同。暂停、结算或本帧关卡结束时忽略整批动作，返回空列表。
4. 读取 `getSnapshot()` 刷新画面。activeOrders 只列有效订单，以创建顺序排列。requirements 中的 processingSteps 按实际加工顺序排列，例如蘑菇先切配再加热。工位 progress 为 0 至 1，炉灶 Ready 时提供剩余安全秒数。plateContents 按放入顺序排列。
5. 调用 `consumeEvents()` 取出并清空待播放事件，重复调用返回空列表。订单成功交付的得分弹字读取 OrderDelivered。拒绝提示只看 InteractResult，避免重复播放。
6. 按 ESC 调用 `pause()` 或 `resume()`。暂停时场景清掉待处理动作，恢复时从暂停前继续计时。`restartLevel()` 沿用当前地图与规则，清除上一局事件，恢复初始订单、持物、计时和统计。场景同步重置位置与输入。

### 首次取料怎么验收

示例 ID 101 是番茄架，102 是生菜架。空手时对 101 发出 Interact，应得到 Applied / None，快照显示手持 Raw 番茄。紧接着对 102 发出 Interact，应得到 Rejected / HandsFull，手中的番茄保留。对空盘按 F 则为 NoEffect / None。这三个结果的名称已经确定。IncompleteRecipe 才需要填写候选菜和缺料清单。

本阶段的独立测试位于 `tests/unit/GameInterfaceTests.cpp`。它编译一段完整的场景层调用，并运行数据表示检查。T01/T02 的实际取料行为留给下一阶段验证。单菜示例使用固定 D01、一个初始订单，正式关卡由 LevelRules 指定菜品池和订单数。

在项目根目录的 VS 开发者 PowerShell 中，可按下列命令复查。第一行按项目的 C++17 和中文编码设置编译，第二行运行。build 目录由现有项目构建创建。

```powershell
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /permissive- /Isrc tests/unit/GameInterfaceTests.cpp /Fobuild/GameInterfaceTests.obj /Febuild/GameInterfaceTests.exe
./build/GameInterfaceTests.exe
```

给 Almond 的构建交接：四个头文件使用现有的 src 包含路径。独立测试有自己的 main，如需纳入 CTest，请给它单独的测试目标。课程 AI 使用记录：本次 Codex 对话对应上述四个接口和此测试，songzi 保留对话用于报告。
