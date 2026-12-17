# 课程核对与 Git 集成

## 教师原件逐项核对

依据已直接从《程序设计范式期末大作业.pdf》读取的五页（SHA-256 `2361F6A1204C82CDED589C7BF69620FB969A5FCCA93B991838370072F934BB28`）和[当前测试报告](TEST_REPORT.md)。以下「代码满足」不是教师评审结论。

- **§1.1–2 选题与成员**：选题二；Almond、songzi 两人。教师的三人是建议人数；[分工与实绩](AI_ASSISTANCE.md)区分初始计划、用户陈述及缺少的 Git 证据。团队登记、成员信息及 12 月 6 日截止（§1.6）待核验，未查询共享登记。
- **§1.3 Git、§4 协作工程**：已从团队仓库核实两名成员的历史提交；离线阶段包是补充证据，不伪作逐日 Git 记录。经 [README](../README.md) 构建与 [测试](TEST_REPORT.md) 可审核工程实践。
- **§1.4、§3.2.5、§5.4 引擎、流程、运行**：代码满足，Win32 两配置测试及窗口覆盖见报告。[启动和场景](../src/app/AppDelegate.cpp)、[玩法场景](../src/presentation/scenes/RestaurantScene.cpp)、[控制器](../src/gameplay/GameController.cpp)支持菜单、选关、一局经营、暂停/继续、重开、结算与退出；[可重建说明](../README.md)记录依赖。
- **§3.2.1 移动与交互**：碰撞、拾放、占用和可见反馈有实现：[地图](../src/presentation/map/FormalMapView.cpp)、[库存](../src/core/PlayerInventory.h)、[交互反馈](../src/presentation/logic/LivePresentationBridge.cpp)，对应 `core.b1_feedback`、`core.b4_coop`。**当前规则（团队确认可按此提交）**：每人九格、同类型每格最多三件，当前只举着并操作选中格的一件。保留原机制，报告如实写「一次持有并操作一件，另有九格库存」，不把团队判断写成教师的书面确认。
- **§3.2.2 食材与加工**：代码满足。七种原料、切配/炉灶/装盘，另有取料、出餐、垃圾桶、烘烤和打包；状态、进度、焦化清理在[工位类](../src/core/Stations.cpp)。`core.v23_recipes`、`core.expansions` 与 03 烧焦窗口。
- **§3.2.3 菜谱**：代码满足。[经营配置](../resources/data/RestaurantRules.h)定义八道；D01 需切番茄、切生菜后装盘，D02 切蘑菇后与牛奶加热；[菜谱匹配](../src/core/RecipeBook.cpp)比较数量与状态，[表现桥](../src/presentation/logic/LivePresentationBridge.cpp)展示原料和步骤。`core.v23_recipes`、教学脚本。
- **§3.2.4 订单与计分**：代码满足。[订单簿](../src/core/OrderBook.cpp)同时维护独立倒计时，按菜谱＋履约找活动列表首个匹配，单次只扣一单；同一键活动池去重。错单/焦菜/过期不给正确交付分，处理见[出餐工位](../src/core/Stations.cpp)；[分数和星级](../src/core/ScoreManager.h)。`core.b1_feedback`、`core.order_diversity`、`core.expansions`、`core.b3_score`。
- **§3.2.5 地图与暂停**：五张正式 TMX，01/02 的工位布局及订单数、组合不同，可窗口演示。可证布局存在且不同；地图原创性及素材来源由成员和[素材记录](art/ASSET_CREDITS.md)共同举证，不凭地图数量认定。暂停、重开用[控制器](../src/gameplay/GameController.cpp)及场景冻结与重建，`core.game_interface`、`core.b4_coop`。
- **§1.5、§2.1、§5.1–3 设计与代码规范**：见[技术索引](FINAL_TECHNICAL_INDEX.md)的 STL/迭代器、工位多态、C++17、依赖、扩展路径及规则转换。主要头文件加中文设计注释，复核局部 const、转换、对象所有权、错误路径；没有全仓重排。引擎告警不误报为团队代码；具体见测试报告。
- **§2.2、§4 体验及平台**：教学、占用与失败、声音设置、进度、结果和窗口有实际入口，复核步骤见[功能证据](FEATURE_EVIDENCE.md)。只验证 Windows 同机独立路径，跨电脑、跨平台不声称已过。
- **§2.3 第三方及著作权**：教师题目参考《胡闹厨房》与 Cooked Over 属玩法参考说明，不作为使用其源码的声明。引擎分开存放，资产映射、许可及改绘保留；来源逐项见[素材索引](../resources/assets/README.md)和[第三方声明](third-party/README.md)。原创性和成员现场说明仍待团队核对。
- **§2.4 AI**：已有模块映射和一份项目内真实提示词可查，但尚未达到「全部相关对话随提交」的要求。见 [AI 索引](AI_ASSISTANCE.md)。成员要理解边界并现场解释，不能从测试推断已经理解。
- **§4 四类加分**：五项选做、外带扩展、代码质量、工程实践和体验的入口、用例、操作见[功能证据](FEATURE_EVIDENCE.md)，不预测课程得分。
- **§1.7、§5.4 最终提交**：程序、源码、技术材料由本轮整理；正式 Word、PPT、登记、完整聊天和答辩不属于已交付结果。

## 三方比较与 Git 集成（保留历史）

1. 在独立克隆核对团队仓库及真实历史，而非在当前源码快照新建 Git 历史：

   ```powershell
   git clone https://github.com/Almondhhh/Take-it-Easy.git TakeItEasy-integration
   cd TakeItEasy-integration
   git fetch --all --tags
   git log --all --graph --decorate --oneline
   git branch -a
   git show-ref --tags
   git ls-tree origin/main external/cocos2d-x
   ```

2. 分别比较 **远端 main／所有旧 feature 分支和 PR**、**实际 V2.3 重封装快照**、**最终树**。本地两树已比较：[文件哈希与变动明细](evidence/final/v23-final-team-diff.csv)选取团队源码、测试、工具、资源和根构建配置，旧到新增加 72、修改 33、仅旧版 116、相同 131；「仅旧版」不是远端删除指令。已从远端直接核验：主分支及两个旧快照标签均指向 `f247034`；`feature/songzi-game-core` 为 `1e4178e`，`feature/songzi-p0-logic` 为 `a22295f`，前者是后者的祖先。旧分支是历史依据，不删、不改写、不冒充最终版。
3. 明确三方差异后，`git switch -c integration/final origin/main`。按冻结交付包导入新版文件；旧分支保留为历史引用，不把早期代码强行覆盖到最终实现；`git diff --stat`、`git diff --name-status` 和 `git diff --check` 审核新增、修改、删除及冲突。只导入团队源码、正式资源、构建测试、许可和必要文档。不提交 ZIP、EXE、构建目录、存档、私聊或引擎依赖缓存。
4. 用 `git submodule status` 核对子模块是否为 gitlink，不替换成解包树。当前引擎预期为 `e3438ed3fd10a304b7ca2cd3dad9b29fead818d2`；克隆后确认依赖能取到。逐文件检查 GitHub 100 MiB 单文件限制及实际 LFS 配额，勿擅启付费；以完整资源检查发现 LFS 指针或缺文件。保留现有 `.gitignore` 的构建和产物排除。
5. 由实际修改人提交真实事后快照，注明历史阶段不是逐日 Git 提交。双方在可复现构建和复核后通过 PR 集成；此后从实际最终提交重建、校验，与其对应的技术标签用 `course-final`，显示名用「轻松小厨（Take It Easy）」。保留旧分支、标签和 Release；不得把正式标签绑到未含最终树的旧提交。
