# 轻松小厨（Take It Easy）V2.4

**同济大学 2026 年《程序设计范式》期末团队项目**

在限时内按订单备料、切配、烹饪、装盘并出餐。游戏支持**单人**和**本地同屏双人**，共有七种食材、八道菜和五个正式关卡，包含新手教学、连击计分、动态炉灶、烘烤、外带订单和关卡编辑器。

[下载 Windows 单文件版](https://github.com/Almondhhh/Take-it-Easy/releases/download/v2.4/TakeItEasy-V2.4-Windows.exe)　[下载完整工程与运行版](https://github.com/Almondhhh/Take-it-Easy/releases/download/v2.4/TakeItEasy-V2.4-Full.zip)　[查看发行页](https://github.com/Almondhhh/Take-it-Easy/releases/tag/v2.4)

**试玩**　单文件版直接运行。完整包解压后打开 `Windows_可运行版/TakeItEasy.exe`，保留旁边的 DLL 和 Resources。首次游玩建议先进入新手教学。

**课程评阅**　建议下载完整包。它包含运行目录、源码、离线引擎依赖和验收记录。GitHub 自动生成的 Source code 不包含完整依赖。私有仓库需要登录有读取权限的账号。

| 阅读目的 | 推荐入口 |
| --- | --- |
| 安装与验收 | [启动步骤、验收示例及故障排查](docs/RELEASE_NOTES.md) |
| 面向对象设计 | [工位接口与继承](src/core/Stations.h)、[工位实现](src/core/Stations.cpp)、[对局与命令处理](src/gameplay/GameController.cpp) |
| 规则与验证 | [菜谱和关卡](resources/data/RestaurantRules.h)、[双人测试](tests/unit/CoopTests.cpp)、[验收记录](docs/evidence/v2.4/) |
| 分工与开发过程 | [课程与协作记录](docs/COURSE_AND_GIT.md)、[AI 辅助开发](docs/AI_ASSISTANCE.md) |

## 游戏玩法与操作

- **移动：** 单人／P1 用 `W` `A` `S` `D`；双人模式中 P2 用方向键。
- **交互：** 单人／P1 用 `E`，P2 用 `J`。靠近工位后可取料、放料、取走加工品或交付订单，具体操作取决于当前物品与工位状态。
- **确认和撤回：** 单人／P1 用 `F` 确认装盘或开火，`R` 撤回装盘台或炉灶中尚未确认的最后一份配料；P2 对应用 `K` 和 `L`。
- **切换背包格：** 单人／P1 用主键盘 `1–9`；P2 用右侧数字小键盘 `1–9`（建议开启 Num Lock）。单人模式也可用左、右方向键循环切格。
- **暂停：** `Esc` 打开暂停菜单。暂停时关卡、订单和加工计时停止，可继续或重新开始。

每位玩家拥有**独立九格背包**，同种物品每格最多三件，每次只选中并操作其中一件。开局后，按订单栏的原料与处理提示制作菜品，及时取走成品，再交到对应出餐口。超时、错口或错误菜品不会计作成功出餐。

### 八道菜

基础食材为番茄、生菜、蘑菇、鸡蛋、牛奶、面包和奶酪。炉灶和装盘台放齐食材后都要按确认键；烘烤台放入切好的番茄后开始烘烤。

- **番茄生菜沙拉：** 切番茄和生菜，放到装盘台确认。
- **蘑菇汤：** 切蘑菇，和牛奶一起放入炉灶确认。
- **煎蛋：** 将生鸡蛋放入炉灶确认。
- **蔬菜汉堡：** 切番茄和生菜，加入面包，在装盘台确认。
- **平底锅蘑菇披萨：** 切蘑菇，和面包、奶酪一起放入炉灶确认。
- **蘑菇芝士烘蛋：** 切蘑菇，和鸡蛋、奶酪一起放入炉灶确认。
- **烤番茄小碟：** 番茄先切再烤，取出后在装盘台确认。
- **烤番茄芝士吐司：** 番茄先切再烤，和面包、奶酪一起放到装盘台确认。

## 游戏特色与五个正式关卡

下列目标分数为三星门槛。只要得分为正即有一星，达到目标一半（向上取整）为二星；达到目标不会提前结束关卡。同一队伍若在上次成功出餐后 12 秒内再次交付，可叠加连击奖励，每单最多额外加 60 分。

1. **开张日：150 秒，500 分。** 四道基础菜，适合熟悉切配、炉灶和出餐。
2. **午间高峰：180 秒，800 分。** 六道基础菜，同时最多三张订单，并可能出现急单。
3. **烘焙小馆：180 秒，650 分。** 八道菜；切好的番茄烤 5 秒，烤好后有 7 秒取出，逾时会烧焦。
4. **流动厨房：180 秒，750 分。** 八道菜，炉灶在三个位置间移动，先预告落点。若落点被占最多等待 3 秒，仍未清空则取消此次移动。移动不重置炉灶菜品或进度。
5. **外带小站：180 秒，750 分。** 八道菜均可出现堂食和外带单。纸袋订单先到打包台处理 2.5 秒，再交外带口；正确交付外带单额外加 25 分。

主菜单、选关和新手教学使用 **Baking Time**。各关音乐与作者见[音频署名和许可](resources/assets/audio/LICENSE.txt)。

![流动厨房：动态炉灶落点预警的实际截图](docs/evidence/final/04-动态预警.png)

## 关卡编辑器

从主菜单进入 **关卡编辑器**，可新建地图或载入「示例厨房」。左键放置，右键删除；出生点占 1 格，工位占 2×2 格。可配置时长、目标分数、单双人、菜谱预设、订单数及背景音乐，也可试听。

地图可保存到五个本地槽位；通过工位和可达性检查后即可试玩。试玩时可从暂停或结算页返回编辑器，保留当前布局和设置。见[编辑器操作说明](docs/LEVEL_EDITOR.md)。

## 技术架构与主要目录

- [`src/app/`](src/app/) 与 [`src/platform/`](src/platform/)：应用入口、窗口与平台接口。
- [`src/core/`](src/core/) 与 [`src/gameplay/`](src/gameplay/)：C++ 游戏规则、角色库存、工位、订单和计分。控制器接收交互命令，推进游戏时钟并输出状态。
- [`src/presentation/`](src/presentation/)：Cocos2d-x 场景、地图显示、输入、UI 与声音。表现层通过桥接接口提交动作、读取状态快照和事件。
- [`resources/`](resources/)：正式地图、菜单规则和游戏资源；[规则配置](resources/data/RestaurantRules.h)集中记录菜谱与关卡参数。
- [`tests/`](tests/) 与 [`tools/`](tools/)：自动化测试与依赖准备、构建、打包和验证脚本。
- [`docs/`](docs/)：设计说明、验收证据、课程核对与授权记录。

代码分别使用 STL 容器与迭代器、工位类虚函数多态，以及 C++17 的 `std::variant`、`std::optional`。职责与源码实例见[技术索引](docs/FINAL_TECHNICAL_INDEX.md)。

## 开发环境、依赖与源码构建

- **已验证平台：** Windows 11 x64；游戏目标为 **Win32（x86）**，需可用的 OpenGL 图形驱动。未验证 Linux 或 macOS。
- **编译器：** C++17；Visual Studio 2026 Build Tools 18.12.1，MSVC 19.52.37029（工具集 14.52.37025），Windows SDK 10.0.26100.0。
- **构建工具：** 实测使用 Visual Studio 自带的 CMake / CTest 4.3.1-msvc1。请安装「使用 C++ 的桌面开发」及 CMake 工具。仓库也提供 VS2022 / v143 预设，**未在验收环境实测**。
- **依赖：** Cocos2d-x **4.0**，子模块固定到 `e3438ed3fd10a304b7ca2cd3dad9b29fead818d2`，附带 Win32 预编译依赖 `metal-support-22`。Windows 音频使用 XAudio2；关卡存档使用引擎提供的 tinyxml2。

### 准备源码

- **完整项目 ZIP：** 进入解压出的 `项目源码`。其中已有引擎和 Win32 依赖，不用运行子模块命令或再下载。
- **从 Git 克隆：** 使用有仓库读取权限的 GitHub 账号。依次运行以下命令；如需复现现有正式发行，可在最后两条命令前先执行 `git switch --detach v2.4`。

```powershell
git clone https://github.com/Almondhhh/Take-it-Easy.git
cd Take-it-Easy
git submodule update --init
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/bootstrap-engine.ps1
```

### 配置、构建、测试及启动

在项目源码根目录打开 **Developer PowerShell for VS 2026**：

```powershell
cmake --preset vs2026 '-DCMAKE_POLICY_VERSION_MINIMUM=3.10'
cmake --build --preset vs2026-debug --parallel 1
ctest --preset vs2026-debug
cmake --build --preset vs2026-release --parallel 1
ctest --preset vs2026-release
```

构建后运行 `.\build\vs2026-win32\bin\TakeItEasy\Release\TakeItEasy.exe`，或在相同路径下使用 `Debug` 配置的 EXE。不要把 EXE 与同目录 DLL、`Resources` 分开。若当前 PowerShell 找不到 CMake，可在仓库运行 `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/build.ps1 -Configuration Release`，让[构建脚本](tools/build.ps1)尝试定位 VS 自带的工具并执行构建和测试。

## 测试与技术文档

- [最终测试报告](docs/TEST_REPORT.md)和[原始测试证据](docs/evidence/final/)记录 Win32 Debug、Release 以及独立解包源码重建 Release，三次均为 **11/11 项 CTest 通过**。便携版解包启动、单文件版启动与退出也有记录。另见 [V2.4 运行与回归记录](docs/evidence/v2.4/)。
- [功能核查与演示](docs/FEATURE_EVIDENCE.md)、[设计和答辩技术索引](docs/FINAL_TECHNICAL_INDEX.md)、[课程要求与 Git 协作](docs/COURSE_AND_GIT.md)、[AI 辅助开发索引](docs/AI_ASSISTANCE.md)


## 第三方资源与许可

引擎 **Cocos2d-x** 按 MIT 许可使用。美术、字体和声音使用了 Corner Cafe、Slopbot、Cream Cozy、Fusion Pixel Font、Kenney 与 Pixabay 等来源；Baking Time 的作者为 **GoldenSoundLabs**。使用和再分发请遵守各自许可，不要把随游戏分发的音轨或美术作为独立素材包再分发。

详见[第三方组件说明](docs/third-party/README.md)、[美术与字体署名](docs/art/ASSET_CREDITS.md)及[音频署名和许可](resources/assets/audio/LICENSE.txt)。
