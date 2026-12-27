# 限时餐厅正式地图素材来源（V0.3）

## B2.1-B 正式音乐与切配图

- 三首背景音乐及正式音效的作者、原文件、用途、许可和转换参数见 [B2_ASSET_GAPS.md](B2_ASSET_GAPS.md) 和游戏随附 [音频许可](../../resources/assets/audio/LICENSE.txt)。现行出餐和成功结算用 Pixabay Content License；其余正式音效沿用 Kenney CC0。旧合成占位音不发包。
- 切配番茄、生菜、蘑菇三张透明图由本项目 [像素绘制脚本](../../tools/art/b21b-food-states.py) 原创绘制（AI 辅助），配色参考原游戏，不复制原始生食精灵。三张新图可随项目和游戏复制、修改与分发；并排图左列 Slopbot 原料图仍适用原包许可。

## B2 状态标记和占位声音

- 状态角标、订单描边及提示栏由项目使用已有字库和 UI 资源绘制，不引入新图片或外部采样。
- 音频由本项目 [生成脚本](../../tools/art/b2-placeholder-audio.cjs) 自制合成（AI 辅助），可随工程分发，见 [占位音许可](../../resources/assets/audio/LICENSE.txt)。正式替换和待补图片见 [B2 素材缺口](B2_ASSET_GAPS.md)。

## V2.2 物品与效果：Slopbot Pixel Quest Cooking & Food Vol. 19

- 用户提供的原包：`E:/Slopbot-Pixel-Quest-Cooking-Vol19.zip`。
- 仅将实际运行使用的 4 种食材图、4 种菜品/烧焦图、3 件工具图、蒸汽、锅具、炉火、烟雾和完成闪光动画帧，以及原始 `LICENSE.txt`、`README.txt` 放入 `resources/assets/slopbot-cooking/`。V2.2 补入原包的 `pot_boiling_00..03.png`，没有引用不存在的分状态图。
- 番茄、生菜、蘑菇、鸡蛋的原始图用于物品栏与工位；切配和熟制状态共用对应基础图，并用中文状态文字及独立 itemId 辨识。烧焦状态使用包内 `burnt_mess.png`。烟雾、火焰、蒸汽、完成闪光使用包内动画帧；进度条按游戏尺寸绘制。
- 包内许可允许在免费或商业游戏中使用、编辑素材，禁止将素材单独作为素材包转售或重新分发。原始许可全文见 `resources/assets/slopbot-cooking/LICENSE.txt`。作者署名建议为 “Art by Slopbot”，官方商店地址见原包 README。

## 当前正式地图：Corner Cafe & Bookshop

- 作者：hopefulsham；官方页面：<https://hopefulsham.itch.io/corner-cafe-free-tileset>。
- Almond 提供的原包：`E:\CornerCafe.zip`，SHA-256 `7595998A2B87025B58B985ABC152AD64FD39152E411BA7A725494FC39A56EEBF`。
- 原包 LICENSE、README、未修改的 `corner_cafe_tiles.tsx` 与 `tileset_1x1.png` 保存在 `resources/assets/third_party/corner_cafe/source/`。作者原始 ZIP 保留在 `E:\`，没有复制到项目。
- `floor_wood_a.png` 与 `floor_checker.png` 作为低对比木地板和奶油色地板的纹理／调色来源。样板房生成脚本只在项目 `resources/assets/selected/style_test/` 生成衍生 PNG，不修改作者原图。原包九宫格地毯已按 Almond 意见移除，当前地图不使用。
- 墙、窗、菜单、展示架、桌椅、植物、九个工位、柜体与第二关岛台为本项目自制正交俯视补充图块。`resources/assets/selected/formal_maps/lunch_island.png` 只用于第二关。两张地图的 `StationArt` 分别将其与原有九个逻辑工位 ID 关联。
- 因原包许多家具显示明显正面立面，正式地图未采用这些家具；逐项筛选过程见 `style_test/ASSET_AUDITION.md`。

包内 LICENSE 允许商业及非商业游戏、应用、视频使用和修改素材，并允许编译形式或作为项目源码的一部分包含；署名受欢迎但非强制。禁止将原始或修改的素材单独或作为另一个素材包转售、重新分发或发布。本轮没有向 GitHub 上传素材或项目。正式发布前需按实际打包方式再核对许可。作者许可原文见 `resources/assets/third_party/corner_cafe/source/LICENSE.txt`。

## 历史备份：Cozy Interiors

`resources/maps/backups/pre_v03/` 保留 V0.2 地图原样，旧地图的 `sourceSprite` 属性也原值保留。它们引用了此前的 Cozy Interiors 图集；**V0.3 当前正式地图视觉不再使用该包**。历史授权和原包清单见 `resources/assets/third_party/cozy_interiors/extracted/LICENSE.txt` 与旧预览。原始 ZIP 和旧图集仍按 `.gitignore` 规则避免单独上传。两种素材没有在 V0.3 正式地图画面中混用。

### 阶段 A 音效导入
- [原包许可证](../../resources/assets/audio/licenses/) 原样随游戏复制。所有选用的 Kenney 音效、CC0、来源及转换结果见 [素材登记](B2_ASSET_GAPS.md)。

### V2.4 扩展美术

- [扩展素材目录](../../resources/assets/selected/expansion/) 的烘烤台、烤番茄、焦番茄、烤番茄小碟及芝士吐司为项目自制（AI 辅助），以 16 像素网格最近邻放大到 64×64。可随项目复制、修改和分发，无新增第三方图片。
- 烘焙小馆沿用项目现有地砖、家具和动画，新增工位使用独立 TMX 及扩展图集；原有第三方美术许可不变。
- 外卖高峰的纸袋、木色打包台和蓝绿色外带口同为项目自制（AI 辅助），复用上述图集和许可；包装栏仍保留原菜图识别菜品。

### B6.2 外带工位

[打包台和外带口](../../resources/assets/selected/expansion/) 分别复用项目自制的切菜板与堂食口底座；纸袋、贴纸与箭头为本项目像素图案（AI 辅助），无新增第三方素材。[前后对比](b62-counter-comparison.png) · [Pillow 生成脚本](../../tools/art/b62-takeaway-counters.py) · 旧素材（记录路径 `../../build/stage-backups/b62-originals/`）。

从工程根目录运行 `python tools/art/b62-takeaway-counters.py --comparison build/stage-backups/b62-originals docs/art/b62-counter-comparison.png` 可重生成对比图及正式素材；不加参数则只更新两个正式 PNG。

### B6.2 烘焙图标补充

烘烤台直接复用原四眼炉灶框架，改用低饱和灰蓝控制面板、旋钮、指示灯与烤箱门。烤番茄、D07 米白盘和 D08 芝士吐司为项目自制像素图案（AI 辅助）；旧切片番茄、焦番茄不动。[生成脚本](../../tools/art/b62-bakery-art.py) · 旧图（记录路径 `../../build/stage-backups/b62-polish-originals/`）。

### B6.2 蘑菇芝士烘蛋（D06）

项目自制像素图（AI 辅助）：米白盘、金黄烘蛋、少量芝士和三个蘑菇切片，16×16 母图经最近邻放大为 64×64 透明 PNG。原 Slopbot 派图保留原许可，不再映射为 D06。[对比图](b62-omelette-comparison.png)；运行 [既有绘图脚本](../../tools/art/b62-bakery-art.py) 并传入 --omelette-only 可复现，只生成 D06 和对比图。

### B6.3 Slopbot 菜图改绘

蔬菜汉堡、平底锅蘑菇披萨、蘑菇汤分别从 Slopbot 的 burger、pizza、soup 原 PNG 的 16×16 母图局部改绘，仍遵守 [Slopbot 原许可](../../resources/assets/slopbot-cooking/LICENSE.txt)，不是完全原创或 CC0。烧焦番茄使用本项目烤番茄切片轮廓和焦边色板。原第三方图保留，不覆盖。[正式映射](../../resources/assets/README.md) · [改绘脚本](../../tools/art/b63-food-art.py)。

### B6.3 D08 吐司重绘

参考 Slopbot 原面包、奶酪、番茄和汉堡的比例、描边及色板；重新绘制像素轮廓，不贴用原图像素。旧项目图留在 D08 备份（记录路径 `../../build/stage-backups/b63-toast-originals/tomato_toast.png`）。运行 [绘图脚本](../../tools/art/b62-bakery-art.py) 的 `--toast-only <旧PNG>` 可重生成正式 D08 和对比图；[B6.3 总览脚本](../../tools/art/b63-food-art.py) 的 `--gallery-only` 只更新八道菜总览。
