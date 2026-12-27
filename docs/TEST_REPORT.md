# 轻松小厨（Take It Easy）｜最终冻结验收

## 基线与改动

- 工作基线为 `D:/TakeItEasy`。旧测试 ZIP 已核验 SHA-256 `10A942CE73B3E484EF6767F90C5AC90696ECDC2CE4DD6FFA5F7923436CB1C9CD`；其中 6,648 个非文档源码、引擎、测试、工具与资源条目逐个比对，修改前全部同哈希。未随旧包的项目文件包括历史地图或缓存，未视作远端改动。本地没有团队项目级 Git 元数据；旧包与阶段包不替代 Git。另留修改前源码/文档/配置恢复 ZIP，SHA-256 `A7FFBEC5317CA133CCF166C066A36780C1AA9479002CE49B91071701598A6AA3`。
- **设计注释**：核心数据、事件和快照、工位/库存/订单/计分、控制器、几何/BFS、存储、动态时钟、表现桥与场景头文件；说明独占和借用的边界、快照/消费的差别、两名玩家共享一次时钟与失败不吞物。局部实现补充写入临时文件、比较餐盘副本与按帧串行处理。检查与[基线改动清单](evidence/final/source-changes.txt)吻合，不改规则、测试内容、地图或引擎。
- **逻辑改动**：菜单、模式、选关、声音设置及编辑页未试听时用 Baking Time；Jazz Cocktail 仍走独立曲目供试听/自制关卡。菜单到教学/第一关同曲可续播，玩法页退出按既有边界清理。编辑器内头像与文字共享单格锚点、上下分开，窄窗用左栏对应的棕橙／深蓝色标取代小字，保持 P1/P2 的地图格、试玩坐标、碰撞和存档。正式名同步到窗口、README 和运行说明。
- **静态检查**：未全仓重排。编辑器字号的整数到浮点转换改为显式转换；订单多样性测试仍有原有 C4389（有符号比较），不影响 CTest，未为消除警告扩大改动。第三方旧接口与调试信息警告仍可在原构建日志查到。WinPS 5.1 读取 UTF-8 中文脚本需 BOM，修正了发包说明可能出现乱码。源码打包脚本不再错误排除引擎的 Wavefront .obj。

## 全目标构建与 CTest

- Windows 11 x64，Visual Studio Build Tools 2026 18.12.1、MSVC 19.52.37029、Windows SDK 10.0.26100.0、CMake 4.3.1-msvc1；目标 Win32/x86，团队代码为 C++17。引擎 Cocos2d-x 4.0，依赖安装脚本用  `metal-support-22.zip`；引擎依赖树的 version.json（记录路径 `../external/cocos2d-x/external/version.json`） 内部字段仍记录 metal-support-9，不作为改写下载包版本的依据。
- 首次默认沙箱未能识别 MSVC，已改用批准的本机工具链。下面是正式输出使用的标准预设（默认 `/EHsc` 保留），不是诊断构建或历史结果：

```powershell
cmake --preset vs2026 -B build/final-standard '-DCMAKE_POLICY_VERSION_MINIMUM=3.10'
cmake --build build/final-standard --config Release --parallel 1
ctest --test-dir build/final-standard -C Release --output-on-failure
cmake --build build/final-standard --config Debug --parallel 1
ctest --test-dir build/final-standard -C Debug --output-on-failure
```

- **Release 11/11、Debug 11/11**，分别见 [Release 输出](evidence/final/ctest-Release.txt)、[Debug 输出](evidence/final/ctest-Debug.txt)。环境、接口、订单、菜谱、失败反馈、布局/提示、计分、双人、编辑器/存储、动态布局、扩展均注册。抽查测试使用显式判定、异常或非零退出；`NDEBUG` 不禁用这些检查。
- **独立源码解包重建 Release 11/11**：[输出](evidence/final/ctest-independent.txt)。从独立快照解出源码与引擎后在 `build/final-source-unpacked` 配置、编译，不用工作树构建缓存；这是同机检验，不是跨机或跨平台。
- **便携资源**：五张正式图、18 处 TSX 引用、189 处图像引用通过路径校验；运行 DLL、字体、美术与声音按白名单收录。BGM 与 SFX WAV 未改字节。音频通过声部启动日志验证，不冒充真人听感。

## 窗口测试

- 现有 GPU 窗口脚本和原生鼠标检验为两类证据。脚本可跳步或用固定输入；不等于两人手动从头试玩。用例与原日志见 [窗口证据目录](evidence/final/)，操作复现见[功能证据](FEATURE_EVIDENCE.md)。
- 脚本：菜单、01/02、教学沙拉+煎蛋、结算，双人键位/合作、暂停与重开，03 焦化，04 落点预警、阻挡、旧命令及原工位内容，05 烘烤/包装/错口/正确交付。编辑器示例保存载入并进真实玩法；双人试玩完成煎蛋得 100 分、三星；结算返回草稿。
- 音频：菜单到选关、教学/01、02、03、05/04 的 XAudio2 路由；窗口日志显示菜单→教学不额外重开，教学→01 依对局切换规则重开；分别核验失败/成功音效及结算重开、返回时停旧短曲。编辑器试听、换曲、停止、保存/重开由独立过程检查。
- 最终 Release 原生窗口的自动用例复核：普通、最小、最大化下，在相邻最底两格 (8,0)/(9,0) 放置、保存、删除并载入，三项均 PASS；最小窗口采用左栏同色色标，普通及最大化有独立编号。[对比和最终日志](evidence/final/README.md)。另取真实鼠标测试，曾在阶段产物通过修改时长、放置／删除、换曲、载入、试玩重开和返回；最终重复鼠标投递受焦点影响，最终结果按窗口内回归与 CTest 记录，不把它误记成人工通过。
- 五首自定义音乐与无背景音乐均在最终窗口中按顺序切过，停止试听回 Baking Time；[原日志](evidence/final/b8_six_music.txt)。最终单文件版确实启动并在关闭后清理临时目录，[记录](evidence/final/single-exe.txt)；[EXE 的 SHA-256](evidence/final/executable-sha256.txt)不沿用历史文件。
- 尚未验证：组员独立电脑、真实双人长局和物理键盘组合冲突、主观听感或其他平台；见[课程核查](COURSE_AND_GIT.md)。历史阶段记录仅供追溯，如下。

---

## 历史测试记录（非本轮）

# 测试报告：B0.1 / B1

## 环境与复现

- Visual Studio Build Tools 2026 18.12.1（实例版本 18.12.12412.261），根目录 `D:/DevTools/VSBuildTools2026`。本机只发现一个 VS 实例和一个 MSVC 工具集 `VC/Tools/MSVC/14.52.37025`，没有可切换的 VS2022/v143。
- MSVC `bin/Hostx86/x86` 与 `bin/Hostx64/x86` 中：`cl.exe` 均为 19.52.37029.0，`link.exe`、`mspdb140.dll`、`mspdbsrv.exe` 均为 14.52.37029.0；`Common7/IDE` 的 PDB 组件版本也一致。Windows SDK 10.0.26100.0；VS 自带 CMake 4.3.1-msvc1。
- 普通测试 shell 没有预先设置 VS 的 INCLUDE、LIB 或 LIBPATH，PATH 无 MSVC 目录。用 `VsDevCmd.bat -arch=x86 -host_arch=x64` 后，`where` 的第一项均来自 `Hostx64/x86`，包含/链接库指向同一 MSVC 工具集和同一 SDK 的 x86 库。CMake VS 生成器可自行选择已安装实例，不要求改系统 PATH；`tools/build.ps1` 的 CMake 自动定位与本机实例匹配。
- 旧日志保留在 CMakeConfigureLog.yaml（记录路径 `../build/vs2026-win32/CMakeFiles/CMakeConfigureLog.yaml`）：两个 Debug C 编译器探测链接报 LNK1101。新 x64 宿主和 x86 宿主（控制组）都已通过探测；无需 Installer 修复。普通沙箱探测曾报告 `FileTracker / E_ACCESSDENIED`；仅在命令进程设 `TrackFileAccess=false` 时沙箱探测可成功，但 Cocos 的资源同步还需能运行 Python。本次完整构建在沙箱外使用已安装的 Python 3.14.3 和 MSBuild 完成，未关闭系统安全设置。

在仓库根目录、VS Developer PowerShell 中复现。如果 `cmake` 不在 PATH，可调用 `D:/DevTools/VSBuildTools2026/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe`，CTest 在同一目录。

```powershell
cmake --preset vs2026 -B build/b01-host64 -T host=x64 -DRESTAURANT_APP_OUTPUT_SUBDIR=TakeItEasy-B1
cmake --build build/b01-host64 --config Debug --parallel 1
ctest --test-dir build/b01-host64 -C Debug --output-on-failure
```

## 自动化实测

- B0.1：原基线 Debug 构建 exit 0，原四项 CTest 4/4、exit 0。实际 EXE：`D:/TakeItEasy/build/b01-host64/bin/TakeItEasy/Debug/TakeItEasy.exe`。
- B1：Debug 构建 exit 0，`core.environment_info`、`core.game_interface`、`core.order_diversity`、`core.v23_recipes`、`core.b1_feedback` 全部通过，5/5、CTest exit 0。历史 `gameplay_tests` 和 `inventory_v21_tests` 编译目标未注册 CTest，本轮不宣称通过。
- R08–R11：炉灶 F 缺料参数、材料齐仍要 F、4/9 秒煎蛋和 6/11 秒汤边界、跨阶段事件顺序和次数。
- R12–R16：烧焦物不能加工/交付、Ready 工位仍可取、垃圾桶从烧焦堆叠只扣一份、合法盘料/重复组合及按 R 在满格与有空格时的原子性。
- R17–R21：六菜制作交付及具体得分、非成品/错菜/无单不吞物不计分、旧单刚过期/已有同菜新单的区分、冷盘和炉灶可提前备菜。
- R22–R25：同帧先失效再交付最后补单、两单分别发出超时且打断连击、关卡结束优先且只发一次、重复读快照不消费事件、桥接跨 `update/submit` 保序、每轮序号重置。
- 既有 Bullet 缺 PDB `LNK4099` 等警告不拦截生成；不影响团队代码 Debug 构建。未运行 Release CTest。

## 窗口实测与人工复核

B0.1 的主菜单、第一关“开张日”和第二关“午间高峰”分别通过原项目 GPU 验收入口启动、渲染和退出（3 次 exit 0）。画面位于 B0.1 截图（记录路径 `../build/b01-smoke/`）；这不是整局人工试玩。

B1 最终 Debug EXE 运行原有 9 个验收路径，均 exit 0：主菜单、选关、两张正式图、普通教学、烧焦恢复教学、冷菜交付、热菜就绪、教学后进入第一关。两个教学流程均记录 `PASS completed=2 remaining=150 initial=150 expired=0`，通过游戏自己的按键处理和控制器执行；验收入口代替玩家走路，不能据此宣称人工玩完两关。正常入口也启动了实际游戏窗口，但桌面截图被前台窗口遮挡，未独立确认鼠标从主菜单点选两关的完整路径。

最终 GPU 截图确认 交付 +130 分（记录路径 `../build/b1-final-smoke/tutorial_cold_served.png`） 与 煎蛋完成（记录路径 `../build/b1-final-smoke/tutorial_hot_ready.png`） 的反馈文字实际可见；教学完成后进入正式第一关（记录路径 `../build/b1-final-smoke/tutorial_hot_served.png`） 已渲染且计时开始。烧焦恢复有真实游戏流程日志；超时、错交和缺料另由核心及桥接测试断言，未逐条做窗口截图。

正式地图校验脚本 exit 0：第一关 11 个工位、2900 个可达采样点；第二关 12 个工位、2189 个可达采样点。

新版 EXE：TakeItEasy.exe（记录路径 `../build/b01-host64/bin/TakeItEasy-B1/Debug/TakeItEasy.exe`）。运行时保留同目录 `Resources` 和 DLL；不要把单个 Debug EXE 拷走当便携包。

建议亲自试玩：

1. 双击新版，点“开始游戏”，分别进入两关。用 WASD 移动，按 1–9 选格；同一架取 4 份，检查堆叠分为 3+1。暂停十秒再继续，计时不应跳减。
2. 到装盘台只放切好的番茄，按 F 看“还缺切好生菜×1”；再投重复番茄应保留当前格与原盘，按 R 只撤回最后一份。第二关试蘑菇汤：先放切好的蘑菇，F 应提示缺牛奶。
3. 主菜单进入教学，用固定沙拉和煎蛋单各交付一次，检查提示只出现一次、分数同步；新一轮故意等煎蛋烧焦，取出后到出餐口按 E 应失败且保留菜，再用垃圾桶丢弃、重做并完成教学。
4. 在正式关做当前**没有**订单的菜，F 应成功并提示可备菜；去出餐口不会吞菜。如果当场仍无同菜有效单且它刚过期，提示近期超时；出现同菜新单后可直接交之前的成品。若该次立即补出同菜，交付新单应成功，无需人为等到下一张。
5. 等一局自然结束，检查未完成单不被当作同一时刻全部超时；重开后背包和短提示清空。建议再检查缩小窗口时中文提示不挡操作。

## B2 · Debug、窗口、音频

仍使用本机 VS2026、Win32 目标、x64 工具宿主与 B0.1 已验证的构建目录。重新配置的唯一区别是 `-DRESTAURANT_APP_OUTPUT_SUBDIR=TakeItEasy-B2`，以保留 B1 可执行文件：

```powershell
cmake --preset vs2026 -B build/b01-host64 -T host=x64 -DRESTAURANT_APP_OUTPUT_SUBDIR=TakeItEasy-B2
cmake --build build/b01-host64 --config Debug --parallel 1
ctest --test-dir build/b01-host64 -C Debug --output-on-failure
```

- 首次加入音频时，Cocos 的 Win32 预编译 OpenAL、mpg123、Vorbis 动态库通过 PE 导入表要求 `MSVCR110.dll`；本机没有对应 x86 运行库。B2 首次启动 exit `0xC0000135`，同一目录结构的 B1 对照 exit 0。改用 Win10/11 自带 XAudio2 2.9 后无需安装运行库，启动通过；未更改引擎源码或系统 DLL。
- 新增测试目标首次未启用 C++17 编译特性，已补齐后通过；后续 PowerShell 短暂将 CMake 弃用警告当终止错误，改按原生进程退出码判定。不要把这两个过程失败误计为最终 CTest 失败。
- 新版路径：TakeItEasy.exe（记录路径 `../build/b01-host64/bin/TakeItEasy-B2/Debug/TakeItEasy.exe`）。需同目录的运行 DLL 和 `Resources/`（现包含 `assets/audio/` 及其许可）；XAudio2 2.9 为目标 Windows 10/11 系统组件。保留同目录文件，不把 Debug EXE 当成便携安装包。

### 自动和窗口验收

- Windows Debug 全目标构建 exit 0；CTest **6/6 通过、0 失败、exit 0**：原 5 项（环境、控制器接口、订单多样性、六菜、B1 反馈）与新增 `presentation.b2_feedback`。新增用例检查重复事件序号、1.30 秒消息淡入淡出、有界合并和优先级、有效单不到一秒不显示零、同一烹饪周期只在阈值发一次警告、急单按 ID、状态角标与工位提示/按键对齐。仍有原引擎/Bullet 警告，不阻塞生成。
- 最终 EXE 的 **19 个窗口验收入口均 exit 0**。覆盖主菜单、选关、两张正式地图、帮助、暂停、普通教学、烧焦恢复教学、教程冷菜交付及正式关即时补单。两个教学实录均为 `PASS completed=2 remaining=150 initial=150 expired=0`，经真实游戏按键处理/控制器执行，没有伪造分数。
- 使用独立测试写入目录验证声音设置：菜单背景音已向 Windows 音频后端提交；第一进程保存主音量 60%、BGM 35%、SFX 20% 和静音，第二进程读回并确认未打开新的声音。未修改玩家的实际本地设置。未逐个通过实体扬声器确认响度和音色。
- 人工审阅最终 GPU 截图：680×420 小窗/同帧超时（记录路径 `../build/b2-final/smoke-b2_small.png`）、1360×760 宽窗/三张活动卡（记录路径 `../build/b2-final/smoke-b2_wide.png`）、交付和即时补单（记录路径 `../build/b2-final/smoke-ui_refill.png`）、烧焦预警（记录路径 `../build/b2-final/smoke-b2_warning.png`）、急单金边（记录路径 `../build/b2-final/smoke-b2_rush.png`）、重启读回音量（记录路径 `../build/b2-final/smoke-b2_audio_load.png`）。小窗和宽窗使用完整帧缓冲；引擎自带截图会按视口尺寸从原点截取，非 16:9 时曾漏掉顶部，这是截图偏移，不是更改游戏缩放规则。
- 失焦测试走 Cocos 的聚焦/失焦事件，模拟按住 D，恢复后确认按键集合清空且角色不漂移，也确认不触发关卡暂停。实际桌面的 Alt+Tab、最小化及拖动改变大小手感还需人工复核，不等同于上述事件测试。

### 建议人工验收

1. 在默认窗口与小窗各从菜单进入两关。比较急单金边与普通单；等最后 1 秒，仍有效时应显示 00:01，超时后即补单。观察离场卡是否留在活动卡左侧、不会挡住新单。
2. 用教学完成一次沙拉交付，看顶部绿色成功标识、真实加分和单次提示。切配前三种食材，切换槽位核对「切」标。到炉灶只放部分食材，再按 F；对照同一高亮工位的缺料提示和 R 撤回。
3. 做煎蛋，确认炉灶进度、就绪闪光、5 秒可取时间与最后 2 秒单次警告。故意烧焦，取走并切换选中格，观察焦菜丢弃提示同步；向错误工位操作不得吞物。
4. 在有通知或正在加热时暂停、恢复、重开；通知和加工应冻结、恢复不重播、重开不残留。按住 WASD 后 Alt+Tab，松键再返回时不应继续移动；本轮没有把失焦改为自动暂停。
5. 在主菜单和暂停菜单打开声音设置，拖动三个滑杆、试听开关，重启核对持久化；从暂停菜单重开或返回时注意旧厨房音轨是否停止。分别试听成功、错误、加工完成和烧焦预警，记录占位音是否需要降音量或替换。

Release、便携包、其他平台与正式素材均未验收；待补资源见 [B2_ASSET_GAPS.md](art/B2_ASSET_GAPS.md)。

## B2.1-A · 试玩反馈回归

- 复用 B0.1 的 VS2026 Win32 Debug 构建和全部 **6 项 CTest**；构建与测试 exit 0。第一次指定的输出参数未写入缓存，旧 B2 正在运行，链接报 LNK1168。未关闭旧版；改用带引号的 `'-DRESTAURANT_APP_OUTPUT_SUBDIR=TakeItEasy-B21A'`，输出到独立目录。
- 主菜单（记录路径 `../build/b21a-smoke/smoke-menu.png`） 为实际 GPU 截图；四个按钮等宽、等高、等距，同一素材及字号，沿用同一点击组件。未逐一人工点测按钮边缘。
- 正式关炉灶（记录路径 `../build/b21a-smoke/smoke-b2_warning.png`） 无额外工位边框和就绪闪光，E 提示及烧焦进度保留。验收走真实按键处理：E 取蛋、E 投料、R 撤回后再 E 投料、F 开火，日志为 `B2.1 E/F/R PASS`。普通教学及烧焦恢复均完成两单。
- 表现层 CTest 验证交付 2.50 秒、超时 3.00 秒，及合并队列的优先顺序。交付后 0.65 秒（记录路径 `../build/b21a-smoke/smoke-ui_refill.png`） 的旧卡仍在活动区域外缩小淡出，而控制器交付后马上仍有两张活动订单，已结算得分。小窗超时（记录路径 `../build/b21a-smoke/smoke-b2_small.png`） 也保留新单和独立旧卡。
- 无静音设置的新进程启动菜单后未检测到播放；测试用单独目录跨进程保存并读回主音量、BGM、SFX 和静音，未改玩家偏好。未构建 Release 或新便携包，未引入新音频。
- 新版：TakeItEasy.exe（记录路径 `../build/b01-host64/bin/TakeItEasy-B21A/Debug/TakeItEasy.exe`），需保留同目录的 DLL 和 `Resources/`。

## B2.1-B · 正式资源、音乐与切配图验收

- 复用 VS2026 Win32、x64 宿主，以 `-DRESTAURANT_APP_OUTPUT_SUBDIR=TakeItEasy-B21B` 构建 Debug 全目标：exit 0；全部 CTest **6/6 通过，0 失败**。
- 将运行目录复制到 独立运行目录（记录路径 `../build/b21b-isolated/runtime/`），从异于源码及运行目录的工作目录实际启动，使用独立测试设置。九个冒烟入口 exit 0：音乐路由、菜单、两关、切配、正常教学、烧焦恢复教学、保存音量、跨进程载入。正常和烧焦恢复教学均完成两单。
- 音乐流程记录为菜单/选关共一次 `menu.wav`，教学 `kitchen.wav`，离场再进第一关新启 `kitchen.wav`，第二关 `kitchen_level2.wav`，结算无音乐。厨房暂停/继续未新增启动记录；XAudio2 实际声部在菜单、选关、厨房有活动缓冲，结算无。结算 SFX 事件仍保留但缺文件静默。
- 隔离设置测试确认三类音量和静音保存/读回；XAudio2 的 BGM 声部读回 60% × 35% = **0.21**，静音读回 **0**。SFX 音量滑杆存档验证通过，但未取得音效，无法验证其可听响度。
- 三个 WAV 文件头实测 `RIFF/WAVE`、格式标签 1、双声道、44,100 Hz、16 bit；PCM 分析未达到满幅，循环边界采样相接。XAudio2 配置整段无限循环，未通过实体扬声器听完整循环，接缝的节奏自然度尚需试听。
- 切配实机截图（记录路径 `../build/b21b-isolated/evidence/smoke-b2_chopped.png`） 可见背包内三个新图、手持切片蘑菇和锅内切片蘑菇，原料订单图仍在。另有 [原料与切配对照](art/b21b-food-states-comparison.png)。复用 B2.1-A 的按钮和通知时序测试。
- 独立运行目录只有这三份 WAV；无 MP3、Kenney 未验证文件或旧占位音。已检查现有 CMake 资源同步、便携资源白名单和单文件打包脚本；本轮没有运行 Release 打包或在另一台实体电脑验证。
- 产物：TakeItEasy.exe（记录路径 `../build/b01-host64/bin/TakeItEasy-B21B/Debug/TakeItEasy.exe`），同目录 DLL 和 `Resources/` 不可拆开。

建议人工试听：从主菜单进设置/选关，确认同一首不从头；分别进教学及两关，暂停、重开、返回菜单观察音轨是否叠加。将音乐滑杆分别拉到 0% 和正常值，再开关静音；保持第一关约 84 秒试听第一处循环。逐一切配番茄、生菜、蘑菇，在九格栏、手持和工位辨认。正式音效的 12 项需取得 [三个官方 ZIP](art/B2_ASSET_GAPS.md) 后另行试听。

## 阶段 A · 正式音效验收
- Debug exit 0、CTest 6/6，独立目录验收五个入口均 exit 0。XAudio2 实际创建了十二个目标音效的声部；教程、结算等正常入口另验证真实事件，原两级音量/静音持久化回归通过。音色、预警与 BGM 混响比例待人工试听。
- 阶段 A EXE（记录路径 `../build/b01-host64/bin/TakeItEasy-StageA/Debug/TakeItEasy.exe`），同目录资源和 DLL 必需；运行目录不依赖候选文件。

## 阶段 B3 · 计分展示验收
- Debug exit 0、CTest 7/7：新增 B3 阈值、12 秒边界、奖励封顶、累计统计，另用真实控制器验证暂停、同帧超时再急单交付、错误交付和重开。独立目录六个窗口入口 exit 0，含两条教学线。
- 经营 HUD（记录路径 `../build/stage-B3/evidence/smoke-ui_refill.png`）、真实星级（记录路径 `../build/stage-B3/evidence/smoke-ui_win.png`）、未达标结算（记录路径 `../build/stage-B3/evidence/smoke-ui_loss.png`）。一次实际 640/500 结算为一星、距二星 10 分，不是三星。
- 阶段 B3 EXE（记录路径 `../build/b01-host64/bin/TakeItEasy-B3/Debug/TakeItEasy.exe`）。

## 阶段 B4 · 双人及音效补充验收

- 最终 Debug 全目标 exit 0；CTest **8/8、0 失败**。新增 `core.b4_coop` 覆盖无限架共享、相同工位竞争、失效取物意图、装盘接力、满格失败不吞物、同帧交付互斥与即时补单、团队连击、暂停、重开、模式切换及选槽隔离；B1 桥接增加生菜显示回归。实施中双人 HUD 有一次残留旧快照变量导致的编译失败，已修复并重新执行全部测试。
- 候选目录迁出后，从独立复制的运行目录启动，**16 个窗口入口 exit 0**。两张地图均通过可达性脚本（11/12 个工位，2900/2189 个可达样点）；第二出生点直连原点，两人启动后均经场景按键入口移动和独立选槽。使用工位交互点定位驱动真实 E/J/F/K 流程，在两关由双方分别准备材料、确认并成功出餐。另验收共享暂停冻结、引擎失焦消息清键、重开两个背包清空、返回菜单再进单人、两条教程线及补单。不是两人实体键盘完整试玩。
- 结算音效经真实星级计算夹具及真实结算场景断言：0 星仅 `fail.wav`；1/2 星各仅 `success.wav`；3 星仅 `victory_3star.wav`，无结算 BGM。双人和单人出餐冒烟均提交新的 `serve.wav`；分类音量/静音存档回归通过。实体扬声器听感、真实 Alt+Tab / 多键矩阵仍待人工复核。
- 运行目录实有 **16 个 WAV**（3 BGM + 13 SFX）和三份原 Kenney 许可证；没有候选目录、旧占位音或 MP3。核对 Debug 复制与 Release 白名单路径，未制作新的 Release 或单文件包。
- 第一关双人（记录路径 `../build/stage-B4-releasecheck/evidence/smoke-b4_coop1.png`） · 第二关双人（记录路径 `../build/stage-B4-releasecheck/evidence/smoke-b4_coop2.png`） · 返回单人（记录路径 `../build/stage-B4-releasecheck/evidence/smoke-b4_roundtrip.png`） · [人工试玩与试听步骤](B4_COOP.md)。
- 最终 B4 EXE（记录路径 `../build/b01-host64/bin/TakeItEasy-B4/Debug/TakeItEasy.exe`），请保留同目录的 DLL 和 `Resources/`。

## B4.1 · 新星级、数字区输入与单行库存

- 开工前的 B4 恢复点（记录路径 `../build/stage-backups/b41-pre-20261213-211356.zip`） 已检验 ZIP 条目，不含引擎或构建缓存。使用既有 VS2026 Win32 Debug 全目标构建，exit 0；CTest **8/8 通过、0 失败**。
- 从独立复制的运行目录实际运行 **30 个窗口验收入口**，全部 exit 0。重试过选关画面布局：第一次三星目标标签压到卡片边缘，改为与难度同一行并重新全量验收。
- 单元测试通过真实 `GameController` 分别用单/双人验证指定的 15 个分数边界，在进行中和结算均检查星级、是否达标、下一星差额及声音分派；另测奇数目标501的250/251边界。实际运行以核心评分生成同一批结算夹具，核对 XAudio2 音轨日志：0星为 `fail`，1/2星为 `success`，3星为 `victory_3star`。500/500、800/800、640/500均为三星且差额0。旧 B3 历史评分记录不改写。
- 正常制作和交付菜品达到目标后，局中 HUD（记录路径 `../build/stage-B41-delivery/evidence/smoke-ui_goal.png`） 显示“已达成三星目标”，时钟仍继续。结算截图：零星（记录路径 `../build/stage-B41-delivery/evidence/smoke-b41_l1_0.png`）、一星（记录路径 `../build/stage-B41-delivery/evidence/smoke-b41_l1_249.png`）、二星（记录路径 `../build/stage-B41-delivery/evidence/smoke-b41_l1_250.png`）、640/500 三星（记录路径 `../build/stage-B41-delivery/evidence/smoke-b41_l1_640.png`）、800/800 三星（记录路径 `../build/stage-B41-delivery/evidence/smoke-b41_l2_800.png`）。
- Win32 窗口过程注入测试：主键盘与右侧小键盘1–9分别逐键核对。小键盘按 Num Lock 开/关常见的数字/导航两类虚拟键消息配同一组物理扫描码，均经实际 GLFW 和项目分流回调验证通过，不串入 P1 或方向移动。另验收两人同帧移动+选槽+交互、U/O 无效、失焦事件清掉两套按键/队列、暂停冻结、重开、返回单人后的主数字和方向键切槽。没有物理切换 Num Lock 或实体多键键盘，仍请按 [试玩步骤](B4_COOP.md) 复核。
- 实际截图：单人九格（记录路径 `../build/stage-B41-delivery/evidence/smoke-b2_chopped.png`）、双人最小 680×420（记录路径 `../build/stage-B41-delivery/evidence/smoke-b41_coop_min.png`）、双人普通 1024×576（记录路径 `../build/stage-B41-delivery/evidence/smoke-b4_coop1.png`）、双人最大化 2560×1494（记录路径 `../build/stage-B41-delivery/evidence/smoke-b41_coop_max.png`）；双人同一行18格及两种选中框均可见。 选关页（记录路径 `../build/stage-B41-delivery/evidence/smoke-select.png`） 显示三星目标、不限制选择。
- 回归原菜谱、共享厨房、正常/烧焦恢复教学、即时补单、音乐路由和音量/静音持久化。16 个 WAV 与 B4 稳定运行目录逐份 SHA-256 一致，未换音频、未打 Release 包。
- 最新 B4.1 EXE（记录路径 `../build/b01-host64/bin/TakeItEasy-B41/Debug/TakeItEasy.exe`），与同目录 DLL、`Resources/` 一起运行。

## B4.1 收尾 · 指定音效

- VS2026 Win32 Debug 全目标构建通过，CTest **8/8**；独立运行目录 **8 个窗口入口**。以同一播放后端核实出餐与 0–3 星分派，背景音乐路由、音量和静音存档正常。
- 三份 WAV 文件头实测为普通 PCM（格式标签 1）、44,100 Hz、单声道、16 bit；时长 0.470 / 2.064 / 3.814 秒。原两关地图和其他 13 个 WAV 与稳定版逐项核对；音效阶段和最终交付的 WAV 哈希一致。
- 最终回归补测三星结算：声部开始时有效，超过素材长度后自然结束；在短曲仍活跃时分别重开、回主菜单，旧声部均停止。未做实体扬声器听感评价。
- 音效版 EXE（记录路径 `../build/stage-B41-audio/runtime/TakeItEasy.exe`） · 声音日志（记录路径 `../build/stage-B41-audio/evidence/smoke-trace.txt`） · 源代码恢复包（记录路径 `../build/stage-backups/b41-audio.zip`）。

## B5 · 烘焙小馆

- 独立 Debug 全目标构建通过，CTest **9/9**；正式窗口 **10 个入口**通过。最初满背包夹具仍有可接收的一份同 ID 烤番茄，修正夹具后重新跑全量；截图检查后修正第三关标题与烤箱提示，并再次通过全量。
- 核心验证 5 秒就绪、12 秒烧焦、大步长完整推进两次事件、满包不丢失、双人抢取、暂停重开、旧关禁用新菜、缺烘烤台拒绝启动，以及第三关八道菜全流程。D08 反向顺序完成，烤番茄与面包入盘后正确报告缺奶酪。
- 真窗口按键路径验证单人烘烤与装盘、双人接力、烧焦图及切配→烘烤步骤；回归两张旧地图单双人和普通/烧焦恢复教学。第三关 13 工位，2,117 个可达网格点。
- B5 EXE（记录路径 `../build/stage-B5-final/runtime/TakeItEasy.exe`） · 第三关截图（记录路径 `../build/stage-B5-final/evidence/smoke-b5_bake.png`） · 焦番茄（记录路径 `../build/stage-B5-final/evidence/smoke-b5_burn.png`） · B5 恢复包（记录路径 `../build/stage-backups/b5.zip`）。

## B6 · 外卖高峰

- VS2026 Win32 Debug 全目标构建通过，CTest **9/9**。核心覆盖打包时长与暂停、满包与双人抢取、堂食／外带并行、错口、焦菜、同帧到期优先、旧包装交新匹配订单、D01 冷菜和 D03 热菜，以及 500 轮补单压力测试。D02 外带急单第二连击实测 285 分。
- 独立目录本轮覆盖 **26 个窗口入口**，包括单人外带、双人接力、包装菜和两种错口反馈、烘焙回归、原两关、双人最小窗口、两条教学、出餐、星级和声音。根据窗口截图把出餐口标牌移出玩家站位后，交付版重跑全部 9 组 CTest 和 7 个相关窗口入口。窗口测试通过正式按键回调与工位交互点定位，不等同于实体键盘完整试玩。
- 四图工位数 **11 / 12 / 13 / 14**，均可达；旧图 SHA-256 与 B4.1 稳定包相同。最终独立目录检查了 4 张地图、14 个 TSX 引用、150 个图片引用和两种厨师头像。便携打包清单已更新，本轮未重新生成 Release 和单文件 EXE。
- 交付 EXE（记录路径 `../build/stage-B6-delivery/runtime/TakeItEasy.exe`）（同目录 DLL、`Resources/` 必需） · 包装与错口（记录路径 `../build/stage-B6-delivery/evidence/smoke-b6_packed.png`） · 双人外带（记录路径 `../build/stage-B6-delivery/evidence/smoke-b6_coop.png`） · 完整窗口回归日志（记录路径 `../build/stage-B6-verified/evidence/smoke-trace.txt`） · B6 恢复包（记录路径 `../build/stage-backups/b6.zip`）。

## B6.1 · 结算与关卡体验回归

- VS2026 Win32 Debug 增量构建成功，CTest 9/9。扩展测试验证低于半目标、半目标和满目标三个边界。
- 独立运行目录共 12 个关键窗口入口通过：单双人选关、四张地图（烘烤／外带流程断言通过）、六组结算。烘焙 0／324／325／650 分分别为 0／1／2／3 星；外带 375／750 分为 2／3 星。日志确认零星 fail、一二星 success、三星 victory_3star，分差与目标正确。
- 交付 EXE（记录路径 `../build/stage-B61/runtime/TakeItEasy.exe`） · 双人选关（记录路径 `../build/stage-B61/evidence/smoke-select_coop.png`） · 二星结算（记录路径 `../build/stage-B61/evidence/smoke-b41_l4_325.png`） · 窗口日志（记录路径 `../build/stage-B61/evidence/smoke-trace.txt`）

## B6.2 · 外带工位美术回归

- VS2026 Win32 Debug 增量构建成功，CTest **9/9**，第五关 **6 个重点窗口入口**通过：单人及双人外带、取包后错口、打包中、打包完成和帮助。进度条、成品、包装角标、文字标签和新版订单流程图标均可见。正式画面没有新增工位高亮。
- 对比 B6.1 的第五关 TMX：功能工位、碰撞、交互点及出生点 XML 完全相同，仅改变打包／外带工位的美术对象绘制框。三个原工位 PNG 的 SHA-256 不变，独立运行目录中的两个新 PNG 与正式源文件一致。
- 交付 EXE（记录路径 `../build/stage-B62/runtime/TakeItEasy.exe`） · [素材对比](art/b62-counter-comparison.png) · 打包中（记录路径 `../build/stage-B62/evidence/smoke-b62_processing.png`） · 打包完成（记录路径 `../build/stage-B62/evidence/smoke-b62_ready.png`） · 窗口日志（记录路径 `../build/stage-B62/evidence/smoke-trace.txt`）

## B6.2 补充 · 烘焙美术和关卡音乐验收

- VS2026 Win32 Debug 增量构建成功，CTest **9/9**。独立运行目录 **10 个窗口入口**通过；实际动作断言通过烘焙单人、双人接力、烧焦、打包取回、错口、单人外带及双人外带。堂食、外带奖分与配方继续由核心用例覆盖。
- 窗口实际验证 XAudio2 路由：菜单／选关共用 menu.wav；教学、第一关使用 kitchen.wav；第二关使用 kitchen_level2.wav；第四关单人及第五关双人使用同一路径 kitchen_level45.wav。关中暂停／继续没有重复启动声部；结算未启动背景音乐。三星短曲及设置保存／载入通过。第三关只验正式 WAV 及预留映射，未运行。
- 两份正式 WAV 文件头为 RIFF/WAVE、PCM 格式标签 1、44.1 kHz、16-bit、双声道。原 16 份 WAV 哈希均未改；原四眼炉灶和切片番茄 PNG 不变。第四关工位、出生点、碰撞、交互点 XML 不变，第五关地图未改。
- 最新 Debug EXE（记录路径 `../build/stage-B62-polish/runtime/TakeItEasy.exe`） · 第四关窗口（记录路径 `../build/stage-B62-polish/evidence/smoke-b5_bake.png`） · 第五关窗口（记录路径 `../build/stage-B62-polish/evidence/smoke-b6_packed.png`） · 窗口日志（记录路径 `../build/stage-B62-polish/evidence/smoke-trace.txt`）。
- 人工试听：关闭静音，固定主音量和音乐音量，依次进入第一、第二、第四、第五关比较响度；在第四或第五关按 Esc 暂停／继续、重新开始并返回菜单。第四、第五关各 180 秒，先于新曲整段结束；请在播放器开启单曲循环试听正式 WAV 的首尾接缝。Coffee Jazz 只可本地试听 WAV，不从游戏进入。未做实体扬声器听感验收。

## B6.2 补充 · 选关按钮与 D06 美术验收

- VS2026 Win32 Debug 增量构建通过，CTest **9/9**，独立运行目录 **6 个窗口入口**通过。四个选关入口覆盖正常单人、正常双人、680×420 双人和最大化双人；介绍和分数同行，按钮与完整阴影位于边框内。
- 第二关真实制作 D06，并分别捕获炉灶就绪及取走后背包、手持的状态；两次均断言 D06 订单存在且实际成品状态正确。修复了旧窗口夹具重开时订单 ID 相同造成的截图卡片残留；未改正式订单代码。
- EXE（记录路径 `../build/stage-B62-select-final/runtime/TakeItEasy.exe`） · 选关（记录路径 `../build/stage-B62-select-final/evidence/smoke-select.png`） · 最小窗口（记录路径 `../build/stage-B62-select-final/evidence/smoke-select_coop_min.png`） · 最大化（记录路径 `../build/stage-B62-select-final/evidence/smoke-select_coop_max.png`） · 订单与炉灶（记录路径 `../build/stage-B62-select-final/evidence/smoke-v23_dish_ready_6.png`） · 手持与背包（记录路径 `../build/stage-B62-select-final/evidence/smoke-v23_dish_6.png`）

## B6.3 · 菜品审查、资源同步与订单窗口验收

- VS2026 Win32 Debug 增量构建成功，CTest **9/9**。独立运行目录 **6 个窗口入口**通过；真实生成普通、急单、外带、外带急单，另验烤番茄烧焦和外带交付。核对 1024×576 普通窗口、680×420 双人小窗及最大化窗口；闪电、文字、纸袋和计时区域互不重叠。
- 新 PNG 与 Debug 运行资源逐份哈希一致。以 Debug 资源为输入实际执行便携脚本的白名单复制段，校验 4 张地图、14 个 TSX 引用、150 个图片引用和 Slopbot 许可证，并复核四张新 PNG；未构建 Release 或最终安装／便携包。原 Slopbot 文件、四张正式 TMX 和原有 WAV 哈希未变。
- EXE（记录路径 `../build/stage-B63/runtime/TakeItEasy.exe`） · 普通／外带（记录路径 `../build/stage-B63/evidence/smoke-b63_takeaway.png`） · 急单／外带急单（记录路径 `../build/stage-B63/evidence/smoke-b63_rush.png`） · 最小窗口（记录路径 `../build/stage-B63/evidence/smoke-b63_rush_min.png`） · 最大化（记录路径 `../build/stage-B63/evidence/smoke-b63_rush_max.png`）。

## B6.3 补充 · D08 吐司验收

- Win32 Debug 增量构建成功，CTest **9/9**。实际做出 D08 并核对订单／就绪工位、取回后的手持／背包，以及帮助中的图标；烧焦番茄回归通过。急单窗口首次未随机生成两种急单组合，独立目录复跑后确认普通急单和外带急单均出现。
- D08 源图与运行目录 PNG 哈希一致；另外 33 项（其余扩展 PNG、正式地图及全部 WAV）与 B6.3 原版逐项一致。旧图保存在 D08 备份（记录路径 `../build/stage-backups/b63-toast-originals/tomato_toast.png`）。
- 合并版 EXE（记录路径 `../build/stage-B63-toast/runtime/TakeItEasy.exe`） · 订单与工位（记录路径 `../build/stage-B63-toast/evidence/smoke-b5_toast_ready.png`） · 手持与背包（记录路径 `../build/stage-B63-toast/evidence/smoke-b5_toast_held.png`） · 帮助（记录路径 `../build/stage-B63-toast/evidence/smoke-b5_toast_help.png`） · 急单复验（记录路径 `../build/stage-B63-toast/rush-recheck/smoke-b63_rush.png`）

## B7 · 流动厨房

- VS2026 Win32 Debug 全目标成功，CTest **10/10**。核心验证固定种子、三候选不回原位、20/24/27 秒边界、暂停期间不推进、大步长、占位后恢复/取消，及测试隔断的运行时连通性。第四关实际规则表的 D01–D08 各用真实控制器制作并交付。
- 真实窗口烟测由场景代码定位厨师到合法交互点、触发真实 E/F 或 J/K 并推进模拟；非人工从出生点走路。单人／双人均在移动炉灶上完成 D03，并用固定烤箱完成 D07。另测 P2 占目标、暂停、成品保留烧焦时间、拒绝旧位置命令且两人库存无损、焦菜随炉灶移动后可由 P2 取走。A/B/C 加载共用双出生点 BFS。03 使用 Coffee Jazz，04／05 的运行日志确认共享同一 WAV。最小／普通／最大选五关界面已截图检查。
- 运行版与完整恢复点（记录路径 `../build/stage-backups/B7-stable/`） · 窗口证据（记录路径 `../build/stage-B7/evidence/`） · CTest 日志（记录路径 `../build/stage-B7-ctest.log`）。750 分仍需人工路线试玩验证难度。

## B8 · 自定义厨房编辑器

- VS2026 Win32 Debug 全目标构建成功，CTest **11/11**。新增核心用例验证合法场地、缺出生/设施、工位越界/重叠、两侧玩家可达性、烤箱/外带设施、XML 版本/字段/对象/类型、草稿、覆写、参数往返、暂停/重开及正式规则隔离。
- 真实点击记录（记录路径 `../build/stage-B8/evidence/native-ui-022432/native-ui-result.txt`）：从主菜单点进编辑器；将时长改为 95 秒，左键放置、右键删除，保存到隔离槽位。确认清空、重新载入，进入游戏，重开，返回编辑器，取消覆盖；出盘文件核对时长及对象坐标。
- 窗口烟测将示例保存到隔离目录，清空内存后读回同一 XML 再开局。用真实场景输入确认加工与出餐（脚本自动定位到工位附近）：单人煎蛋 100 分、双人接力煎蛋 100 分、烤番茄小碟 125 分、外带煎蛋 125 分，均达示例三星目标；结算可返回编辑器并保留地图。普通 Windows 点击与脚本交单分别验证，不声称人工走完全程。
- 编辑器截图（记录路径 `../build/stage-B8/evidence/b8_editor/smoke-b8_editor.png`） · 保存示例 XML（记录路径 `../build/stage-B8/evidence/b8_solo/custom-levels/kitchen-1.xml`） · 双人试玩（记录路径 `../build/stage-B8/evidence/b8_coop/smoke-b8_coop.png`） · 结算返回原图（记录路径 `../build/stage-B8/evidence/b8_return/smoke-b8_return.png`） · CTest 日志（记录路径 `../build/stage-B8-ctest.log`）。
- 音频原 WAV、原四关 TMX、扩展 PNG 中抽核的 21 项与 B6.3 恢复点 SHA-256 一致。未构建 Release 或新的单文件发布包；未执行 B9。

## B8.1 · 功能验收

- VS2026 Win32 Debug 增量构建、CTest 11/11。测试包含六首/静默配置、旧 XML、未知 ID、四种烘焙交付组合、错口失败、双人交接及八菜双渠道订单池。
- 五图 TMX/TSX/GID/图片校验通过；第五关从 P1 (352,352)、P2 (400,352) 均可经半径 9 BFS 到达烘烤台交互点 (608,192)。
- D07、D08 分别完成堂食和外带，D08 外带使用双人键位。编辑器试听切换旧声部、停止恢复菜单曲、载入 Coffee Jazz 后试玩、选择无背景音乐时仍可听到出餐事件；实际依据为窗口音频运行日志，非主观试听。
- 窗口证据（记录路径 `../build/B81-final-evidence/`） · 恢复点（记录路径 `../build/stage-backups/B81-stable/`）。

## B9.1 · 清理后全新 Win32 构建

- `build/team-preview-win32` 从当前源码、预装 VS2026 Host x64/Target Win32 新建配置。最终 **Debug 11/11、Release 11/11**；Release 定义 NDEBUG，注册测试以显式检查／异常返回结果，不依赖 assert。
- 第一轮在指定 /MP 参数时覆盖了 MSVC 默认 /EHsc，触发 C4530；恢复默认异常处理与平台参数后重建双配置。仍有旧引擎的窄化/符号警告、Debug 预编译 Bullet 的 LNK4099（缺调试 PDB），无构建失败。
- 首次 Windows ZIP 审核发现引擎复制了未被 EXE 导入的 Debug uv.dll；发布改按实际直接导入的 glew32.dll、zlib1.dll 加 x86 应用本地 CRT 装包，不把引擎的网络及旧解码副本列为运行依赖。
- 本机 Debug 原生点击验收（记录路径 `../build/B91-debug-native-104515/native-ui-result.txt`）：从正常菜单进入、试听连续切换/停止、时长编辑、放置/删除、确认清空、恢复 XML，咖啡爵士在试玩与重开两次启动，返回时恢复菜单曲，取消覆盖。
- Release 解压独立验收（记录路径 `../build/B91-zip-evidence/`）：执行文件位于带中文和空格的目录，由普通账户（非管理员令牌）启动；按图形窗口验证菜单、五关选择、两单教学、四单 710 分正式结算、双人重开/往返、03 烘烤、04 动态、05 四种烘焙交付、编辑器 XML 和自定义音乐。五图资源链及烤箱双出生点 BFS 再次通过，PE 导入闭包不含新旧 Debug CRT、VC110 或 VC120。
- 单文件验收（记录路径 `../build/B91-single-verified/`）：12 个独立启动均 exit 0，验证五关、编辑器保存/载入、选曲、静默仍有出餐音、返回编辑器。内嵌 ZIP 的 SHA-256 与 Windows ZIP 一致，临时解包后的子进程日志在退出前采集。普通 ZIP 与单文件的 13 个事件/结算 WAV 均有运行日志依据（不是外放扬声器主观测试）。
- 五首正式 WAV 与 B8 恢复点逐个 SHA-256 相同。尚无其他机器测试、实体键盘双人按键冲突实测与平衡性结论。
- Release 原生点击记录（记录路径 `../build/B91-release-native-105449/native-ui-result.txt`）：实际换曲、试听、保存后重开同曲、确认清空/载入均通过；另用两个 Release 进程实测音量和静音持久化（增益从 0.21 降到 0，重读静音正确）。
- 完整源码 ZIP 的 7,950 个条目已审核；在独立目录实际解压、重新配置/构建 Release，CTest 11/11。解压源码构建出的 EXE 再次通过第五关 D08 堂食窗口测试。
