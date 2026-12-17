# AI 辅助开发索引

这是辅助范围，不是个人贡献或学习结论。历史工作详见 [DEV_PROGRESS.md](DEV_PROGRESS.md) 与 [TEST_REPORT.md](TEST_REPORT.md)；完整 AI 对话由团队在提交前从对应会话导出，检查是否含私人信息后按课程要求提供。

- **B7 动态布局**：[DynamicLayout.h](../src/gameplay/DynamicLayout.h)、[KitchenGeometry.cpp](../src/shared/KitchenGeometry.cpp)、[FormalMapView.cpp](../src/presentation/map/FormalMapView.cpp)、[第四关 TMX](../resources/maps/level_04_moving_kitchen.tmx)。AI 辅助实现状态机和几何同步，固定种子、运行时占位和 D03/D07 窗口交付已测。答辩解释身份不重建、命令修订号与 BFS。
- **B8 自定义编辑和试玩**：[EditableLevel.cpp](../src/gameplay/EditableLevel.cpp)、[LevelStorage.cpp](../src/gameplay/LevelStorage.cpp)、[LevelEditorScene.cpp](../src/presentation/scenes/LevelEditorScene.cpp)、[LivePresentationBridge.cpp](../src/presentation/logic/LivePresentationBridge.cpp)。AI 辅助数据校验、XML、编辑 UI 与真实试玩接入；测试覆盖单双人、返回保留内容及原子替换。成员应理解校验、存档、玩法对象生命周期边界。
- **B8.1 音乐与外带烘烤**：在以上编辑器文件、[AudioManager.cpp](../src/presentation/audio/AudioManager.cpp)、[经营配置](../resources/data/RestaurantRules.h)、[第五关 TMX](../resources/maps/level_05_takeaway.tmx)、[ExpansionTests.cpp](../tests/unit/ExpansionTests.cpp) 和 [LevelEditorTests.cpp](../tests/unit/LevelEditorTests.cpp) 中有 AI 辅助。六选项、兼容旧/XML 错曲、第五关两种履约及双人已测。解释为何无背景音乐仍有 SFX、为何自定义旧预设不被正式关卡规则扩展污染。
- **B9.1 工程和交付**：[CMakeLists.txt](../CMakeLists.txt)、[CMakePresets.json](../CMakePresets.json)、[tools](../tools/)、[工程审查](ENGINEERING_REVIEW.md) 为 AI 辅助核查和调整范围。团队应能复现构建，解释便携包与源码包边界，说明原始素材及本机缓存为何未发布。


## 本轮贡献依据与原始对话清单

- **初期计划（分工方案，第 1–11 节）**：Almond 负责表现、地图、输入和整合；songzi 负责纯 C++ 规则、工位、订单、计分和测试；双方定接口。方案里的旧目录和类名不是现在源码事实。教师对人数是建议，登记与成员信息待查。
- **实际过程（用户提供，待成员和 Git 交叉确认）**：Almond 提案、环境和仓库；songzi 做核心逻辑与接口；Almond 做 UI、美术／地图、输入与接线，整合两关、菜单、教学到 V2.3；之后 songzi 主导规则、AI 辅助迭代、试玩与 B0–B9.2 打包。B9.2 后双方有初步审查，不推断本轮已共同验收。[历史快照说明](B92_DELIVERY.md)及[阶段过程](DEV_PROGRESS.md)可以核对技术历程，不能代替个人作者记录。
- **B1 反馈和失败原子性／B4 双人**：songzi 主导据用户陈述；实际模块 [Stations](../src/core/Stations.cpp)、[GameController](../src/gameplay/GameController.cpp)、[RestaurantScene](../src/presentation/scenes/RestaurantScene.cpp)；复核 [B1 用例](../tests/unit/B1FeedbackTests.cpp)、[B4 用例](../tests/unit/CoopTests.cpp)。具体工具、原始会话与选取 prompt 待相关成员提供。B7、B8、B9 同理，上面的历史索引不是聊天原文。
- **本地可引用的原提示词**：[厨师图标与盘子调整](acceptance/chef_head_review/codex_prompt_chef_icons_plate.txt)。原文开头：「请先检查项目当前的关卡场景、厨师/人物代表图标、盘子或餐盘对象的资源与坐标配置，再进行最小范围修改。保留现有玩法逻辑、碰撞逻辑和其他 UI，不要顺手重构无关部分。」作者归属需成员确认；文本不是完整问答。对应 [阶段验收](CHEF_HEAD_ACCEPTANCE.md)。
- **本轮 Codex**：操作者提供冻结任务书、素材截图和不改规则边界；Codex 辅助设计注释、菜单声部路由、编辑器出生标识、测试及打包。实际代码见 [音频](../src/presentation/audio/AudioManager.cpp)、[地图预览](../src/presentation/map/FormalMapView.cpp)及相关场景。原提示词与原回复保留于当前 Codex 会话「项目最终收尾工作安排」；回看记录后从客户端导出。成员尚未演示讲解，不声称已理解或确认贡献归属。
- **随课程提交仍缺**：成员自己导出 ChatGPT/Codex 和其他 AI 工具的全部项目相关原对话，核对去除无关隐私或密钥后单独交课程；不能用摘要或精选 prompt 替代。当前工具未获得队友私有会话或完整历史，不把私人记录放进对外包。

## 对话提交操作

1. Songzi 和 Almond 分别在实际使用的账号、工作区和客户端检索本项目。ChatGPT 网页：**设置 → 数据控制 → 导出数据**，按[官方步骤](https://help.openai.com/en/articles/7260999-exporting-your-chatgpt-history-and-data)下载并在本机检索。新版导出的查看器可检查 ChatGPT 和 Codex 的记录；若本地 VS Code 会话未包含在其中，从该客户端逐会话保存可见的项目提问与回复，不先删除聊天或把会话摘要当完整记录。
2. 整理为单独课程附件，按成员和阶段列出会话日期、工具、相关代码和原文文件位置。只保留项目相关内容，删减无关隐私时注明，不删减与课程需要说明的 AI 参与情况。不要上传整份账号导出包到 GitHub。
