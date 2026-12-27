# 本轮证据索引

- [Debug CTest](ctest-Debug.txt)、[Release CTest](ctest-Release.txt)、[独立解包 CTest](ctest-independent.txt)，均为 11/11；[源码与音频同一性](source-and-audio-check.txt)、[便携资源](portable-assets.txt)、[单文件启动与清理](single-exe.txt)及 [EXE 校验](executable-sha256.txt)。
- [同尺寸修改前](相邻底边-修改前.png)、[同尺寸修改后](相邻底边-修改后.png)、[最小窗口](相邻底边-最小窗口.png)、[最大化](相邻底边-最大窗口.png)。前者为历史包原生鼠标实际放置，当次旧程序输出；后三张由最终程序在真实 Cocos 窗口中自动放置、存档、删除、重载并截图。坐标同为相邻最底两格 (8,0)/(9,0)，未用 Photoshop 合成。最小窗口用角色色标加左栏图例避免微型字。
- [窗口套件摘要](windows-summary.txt)记录本轮完整应用探针；[最终二进制复核](release-windows-summary.txt)另有出生点三尺寸、六种配乐、双人试玩、结算返回、扩展音频路由和第五关外带。实际教学双单[结果](tutorial-flow.txt)，动态等待与旧命令[日志](b7_safety.txt)，静音中保留 SFX [日志](b8_silent.txt)。
- [文件/函数行号](code-index.txt)、[冻结改动文件](source-changes.txt)及 [V2.3 到最终树的散列差异](v23-final-team-diff.csv)。后续远端核验与集成见[课程与 Git](../../COURSE_AND_GIT.md)。
- 仅列出可以证明有另一份同哈希历史 EXE 的 17 个清理候选（记录路径 `duplicate-exe-candidates.csv`），逻辑长度约 179 MB；硬链接可能使 NTFS 实际可释放空间不同。经用户确认，已删除 17 份冗余路径；同盘 NTFS 可用空间无变化，保留的同哈希副本仍在。另清理 15,931 个本轮可重建临时文件，D 盘实测可用增加 6,204,747,776 字节。原交付 ZIP 为已验收快照，仍保持原校验值。旧 ZIP、引擎 Git 元数据、手工原始素材、AI 记录和许可证仍在原位；本轮临时缓存未打包。
