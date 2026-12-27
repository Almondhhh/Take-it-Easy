# 第三方组件与素材

- [Cocos2d-x 4.0](https://github.com/cocos2d/cocos2d-x/tree/cocos2d-x-4.0)，本地 tag 与 HEAD 文本均记载 `e3438ed3fd10a304b7ca2cd3dad9b29fead818d2`。源在 `external/cocos2d-x/`，团队源码在 `src/`。负责渲染、资源、输入和窗口；MIT 许可及依赖声明（记录路径 `../../external/cocos2d-x/licenses/`）随引擎源码和运行包。团队主仓 Git 子模块指针须等远端核对。
- 引擎 Win32 依赖由[安装脚本](../../tools/bootstrap-engine.ps1)补齐；运行包保留实际导入用的 GLEW、zlib 和 VS x86 CRT 可再发行 DLL。关卡 XML 使用引擎分发的 tinyxml2，游戏音频用 Windows XAudio2，不另行打包系统 API。
- [视觉素材来源](../art/ASSET_CREDITS.md)、[资源用途与文件映射](../../resources/assets/README.md)及[音轨与音效许可](../../resources/assets/audio/LICENSE.txt)列出 Corner Cafe、Slopbot、Cream Cozy、Fusion Pixel Font、Kenney、Pixabay 等原始素材及用途。改绘不改变原素材许可；不单独发布原素材或音轨。
- 教师给出的 Cooked Over 和《胡闹厨房》属于选题玩法参考，不作为引入其代码的声明。作品中的地图设计、素材许可与成员实际贡献是不同的证据，应分别陈述。
