# 可复核功能与答辩演示

代码定位和本轮实测见[技术索引](FINAL_TECHNICAL_INDEX.md)、[测试证据](TEST_REPORT.md)。下列现场操作供复核；未标为本轮实测的步骤不是已通关声明。

- **同屏双人**：[输入、场景和队列](../src/presentation/scenes/RestaurantScene.cpp)、[双人用例](../tests/unit/CoopTests.cpp)；选择 01 双人。P1 放鸡蛋并确认，P2 取菜出餐；再让两人争取一份成品，验证只取走一次、失败者物品未被误放。物理键盘多键冲突须现场复验。
- **连续出餐**：[计分](../src/core/ScoreManager.h)、[边界用例](../tests/unit/ScoreTests.cpp)；备好多份有效订单，12 秒内连续交付，观察连击奖励；等超过 12 秒再交。此项窗口展示和测试逻辑分开，不以假造数值截图证明实际交付。
- **动态工位**：[阶段机](../src/gameplay/DynamicLayout.h)、[几何迁移](../src/presentation/map/FormalMapView.cpp)、[状态边界测试](../tests/unit/DynamicLayoutTests.cpp)；04 接近 20 秒开火，录像观察预警、落点、换位后仍有原菜。用 P2 阻挡落点，演示让开与超时取消；同时核对过时交互不会吞物。
- **烘烤**：[Oven 及处理站](../src/core/Stations.cpp)、[扩展测试](../tests/unit/ExpansionTests.cpp)；03 番茄切配后进烤箱，等待 5 秒、7 秒窗口内取出装盘。另一次让其烧焦，取出丢弃，观察进度、状态和错误提示。
- **自定义编辑**：[编辑器](../src/presentation/scenes/LevelEditorScene.cpp)、[布局与存储用例](../tests/unit/LevelEditorTests.cpp)；示例厨房设置双人，保存、清空、载入；堵住工位交互侧后「检查地图」应拒绝试玩。恢复后完成煎蛋，下锅及交付可分工；通过暂停、重开或结算回编辑器确认原图未变。
- **规则扩展：外带订单**。这是教师提供的扩展示例，不是原创概念声明。[第五关规则](../resources/data/RestaurantRules.h)、[出餐工位](../src/core/Stations.cpp)、[扩展用例](../tests/unit/ExpansionTests.cpp)；05 取纸袋标记的 D08，切、烤、配面包及奶酪装盘，再用打包台与外带口。未打包到外带口、已打包到堂食口分别拒绝且持物／分数不变；正确交付加 25，急单倍率不乘该 25 分。
- **质量与工程**：用同一树重建 Debug/Release；展示失败原子性、跨时间边界、非法 XML 与存档覆盖测试。现有测试使用检查和非零退出或抛异常，不把 Release 的 `NDEBUG` 等同于跳过；11 个 CTest 条目并非只有 11 条断言。Git 贡献需看真实团队远端，不把阶段 ZIP 当提交。
- **体验与平台**：教学从移动、切配、装盘到煎蛋，失败提示结合文字、进度和声音，暂停同步冻结。结算星级按分数计算；主菜单音频设置、编辑器可换曲，允许最小/通常/最大化窗口。平台为 Windows x86 游戏／x64 Windows 主机；其他电脑及 Linux/macOS 未验证。
