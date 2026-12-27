# B9.1 工程审查与归档

## A–G 分类

- **A 正式运行必需**：Win32 启动、AppDelegate、RestaurantScene／LevelEditorScene、FormalMapView、LivePresentationBridge、AudioManager；五张 TMX、它们引用的 TSX／PNG、编辑器素材表、动态拼接的物品／动画图、UI 字体、样式、角色、五首 WAV 和 13 个事件音效。运行 ZIP 只装独立 EXE、DLL、白名单 Resources 与说明。
- **B 构建与测试必需**：CMake 与 presets、游戏 src、RestaurantRules、Win32 RC/图标、打包脚本、11 个 CTest 入口。旧 CSV 解析器（KitchenLayout）仍被 EnvironmentInfoTests 引用，未按灰盒目录一并移出。
- **C 第三方及许可**：单独的 Cocos2d-x 4.0、预编译依赖及 licenses；Corner Cafe、Slopbot、字体／控件、音频许可。Cozy 原始下载和旧衍生 atlas 不进入包，许可保留。运行资源中的目录名 style_test 仍含正式地图和编辑器依赖，明确保留。
- **D 文档和证据**：现行规格、正式玩法、架构、素材、测试、AI 辅助和课程核对；保留历史截图与教师要求抽取证据。稳定恢复点不写入发布包。
- **E 可重建**：Visual Studio 探测目录、旧 CMake/MSBuild、独立发行版的 staging 和临时测试证据。已归档旧构建；后续 B91 构建重新生成，不计清理前后原始差值。
- **F 确认退役**：旧 SmokeScene 不在 CMake；灰盒 MainMenuScene→KitchenScene 与旧 PlayerController/HUD 形成自闭链，AppDelegate 不调用。旧 InventoryV21Tests、RestaurantGameplayTests 未注册，实跑因旧配方／工位夹具失败；有效测试入口未删。退役旧 Cozy 地图生成链与占位资源在归档中可恢复。
- **G 保留待判定**：历史地图备份、调色板、第三方引擎示例和历史验证工具；有研究、教学或开发证据用途，不能按名称判定无用。历史地图备份与示意图不进入正式 Resources 包。

## 验证方式

1. 核对实际入口、CMake 目标/CTest 注册、包含图和脚本。检查五图 TMX→TSX→GID→PNG；检查编辑器目录、SFX 路由、按帧拼装动画及白名单目录，不能只看静态字符串。
2. B8.1 地图校验发现中间生成版重复对象层；修复后 PowerShell 审核拒绝重复 object ID，五图逐一加载。烘烤台使用新位置的半径 9 BFS，单双出生点均可达。
3. Win32 项目中，11 个有效测试使用显式条件和错误返回/异常（未发现 assert 依赖），Release 定义 NDEBUG 后检查仍执行。旧无效测试与可运行核心测试严格分开。
4. 已核对路径和生命周期：自定义音频按稳定 ID；正式关不读取用户 XML，编辑器和音量写 Cocos 可写路径。原子替换失败不覆盖存档；BGM 单声部。动态工位使用位置修订号，交付失败不扣菜。复杂的正式场景仍有显示和自动验收逻辑混合，可后续分离，本轮未重构玩法。

## 归档与恢复

- 归档根：本机备份目录的 `archived_unused/TeamPreview1-initial` 和 `archived_unused/TeamPreview1`。每批内部按原相对路径存放，逐文件登记在各自 `ARCHIVE_CONTENTS.csv`。
- 首批清单（记录路径 `ARCHIVED_ITEMS_INITIAL.csv`） 为探测缓存、临时试听及诊断；第二批清单（记录路径 `ARCHIVED_ITEMS.csv`） 包含旧构建、灰盒和历史资源。
- 从 CSV 确认目标路径，再把需要的条目复制回工程的同一相对路径；不要覆盖新文件。若恢复旧工程用于复现，优先在独立工作区配对历史 CMake、源码和资源。整个旧构建目录归档后原链接可能打不开，不代表文件丢失；复用旧缓存时仍需还原到原路径。
- 实际归档 6,913 个文件、4,896,107,668 字节。清理前第一次扫描为 10,173,893,912 字节，第二次归档后为 5,277,691,605 字节（两批之间仍有少量编辑写入）。移出同一磁盘不等于释放磁盘空间，只缩小开发工程。独立稳定点和历史窗口证据未删除。
