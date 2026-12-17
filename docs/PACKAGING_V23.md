# V2.3 Windows 交付包

制作日期：2026-12-12。打包来源是 `build/vs2026-win32/bin/TimedRestaurantV29/Release/TimedRestaurant.exe`，对应订单卡“汇合入盘／汇合入锅”版本。交付文件位于 `dist/`；没有创建 Git commit 或推送。

## 交付文件

- **单文件**：`dist/TimedRestaurant-20261212-win32-onefile.exe`，4,640,113 字节，SHA-256 `A169870A3B2972865B9055E114D72A6343560B464C03722763AA898F30C831C9`。把这一个文件复制到另一台 Windows 电脑后双击运行。
- **备用 ZIP**：`dist/TimedRestaurant-20261212-win32.zip`，4,432,225 字节，SHA-256 `287CD2976A7A316F943CF18AA0B0E84BBAEF5BFE1548C52293C6AC18BB185FAA`。解压后运行同目录的 `TimedRestaurant.exe`，保留 `Resources/` 和 DLL。
- **可检查的文件夹**：`dist/TimedRestaurant-20261212-win32/`，内容与 ZIP 一致。

单文件 EXE 由静态链接 MSVC 运行库的小型 Windows 启动器和上述 ZIP 组成。启动器把文件解到用户临时目录，启动真正的游戏并等待退出，正常退出后清理临时目录。游戏本体附带 x86 MSVC 运行库 DLL、Cocos 第三方 DLL、两张正式 TMX、所需 TSX/PNG 和素材许可文件。历史地图备份与未使用的 Cozy 素材未进入交付包。

## 复现命令

在 Visual Studio Developer PowerShell 中执行；打包脚本使用 PowerShell 7：

```powershell
cmake --build --preset vs2026-release --target TimedRestaurant restaurant_self_extractor --parallel 1
pwsh -NoProfile -File tools/package-windows.ps1 -PackageName TimedRestaurant-20261212-win32
pwsh -NoProfile -File tools/build-single-exe.ps1 -PackageName TimedRestaurant-20261212-win32
```

若同名交付文件已经存在，脚本会拒绝覆盖；指定新的 `-PackageName`。单文件打包格式为 `[启动器][ZIP][TRSFX001][8 字节 ZIP 长度]`，构建脚本和启动器源码分别在 `tools/build-single-exe.ps1` 与 `tools/packaging/self_extract.cpp`。

## 验收结果

- `dumpbin /dependents`：单文件启动器仅依赖系统 `USER32.dll`、`KERNEL32.dll`。交付文件夹的游戏 exe 哈希与 V29 Release exe 完全一致。
- 从交付文件夹启动两关、两个新增食材架视图及六道成品视图，全部由游戏 GPU 成功截图。
- 从单文件 EXE 实际启动主菜单、第一关、第二关与岛台场景；截图见 `docs/acceptance/input_hover_on.png`、`docs/acceptance/island_before.png`。
- 单文件 EXE 正常关窗返回退出码 0，测试命令 `python tools/validation/check_single_exe.py` 确认临时目录已清理。
- `python tools/validation/check_portable_assets.py dist/TimedRestaurant-20261212-win32`：两张 TMX、六个 TSX 引用和 72 个图片引用均存在。
- 单文件 EXE 内的 ZIP 共有 106 个归档条目，`zipfile.testzip()` 未发现 CRC 错误。

本机实际运行环境是 Windows 11 x64。其他电脑尚未现场测试；目标机器需要 Windows 10/11 x64、可用的 OpenGL 显卡驱动和系统自带的 `tar.exe`。交付程序尚未做代码签名，Windows 可能显示来源确认提示。强制结束单文件启动器时，临时目录可能来不及清理；正常退出已验证可清理。
