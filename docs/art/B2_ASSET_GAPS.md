# B2 素材缺口与替换约定

> 当前状态以文末 B4.1 收尾为准；之前的占位、停播、网络失败和 Kenney 替换均为历史记录。

## 食材和成品

现有 Slopbot 包有七种基础食材、六个成品、通用焦菜、锅具、炉火、切配蒸汽、烹饪、就绪闪光和烧焦烟雾。B2 复用这些素材，不改正交俯视厨房地图。许可见 [Slopbot LICENSE](../../resources/assets/slopbot-cooking/LICENSE.txt)；已有美术的尺寸不应作为碰撞尺寸。

- **切片番茄 · `CHOPPED_TOMATO`**：建议 `resources/assets/selected/food_states/chopped_tomato.png`。红色片与籽，不画完整蒂；现用原番茄图 + 绿色「切」标，尚无独立成图。
- **切配生菜 · `CHOPPED_LETTUCE`**：建议 `resources/assets/selected/food_states/chopped_lettuce.png`。切丝/碎叶，轮廓明显区别整棵；现用原生菜图 +「切」标。
- **蘑菇片 · `CHOPPED_MUSHROOM`**：建议 `resources/assets/selected/food_states/chopped_mushroom.png`。两三片带褐边的浅色切片；现用原蘑菇图 +「切」标。
- 上述三个建议 **64×64 透明 PNG**（16×16 像素母图 4×最近邻），主体居中、约 48×48、保留 6–8 px 透明留白；同原包像素密度、阴影方向和深色轮廓，禁透明模糊边。验收缩到 26–36 px 仍能辨认。
- **焦菜 D01–D06**：共享原包 `dishes_4x/burnt_mess.png`，配红色「焦」、烟雾和持续文字，与各正常菜区分；不强制画六个焦菜版本。鸡蛋用已有生蛋和煎蛋图，没有虚构切配鸡蛋。D06 沿用 `pie.png`；如团队希望改成更像芝士烘蛋的成图，建议 `resources/assets/selected/food_states/omelette.png`，规格与上相同，当前不阻塞交付。
- 订单要求图刻意展示可去货架取得的**原料**；切配步骤图与悬浮状态名说明加工要求。物品栏、手持和工位显示实际状态角标。未登记的物品显示「?」，不会回退成番茄。

## 音频

原项目未发现可复用的音乐或音效。B2 当前使用 [程序自制 PCM 占位](../../resources/assets/audio/LICENSE.txt)，无需联网。Windows 当前音频后端读取 **16-bit PCM WAV**，建议正式替换同名文件：音效用单声道、约 0.12–0.6 秒、无爆音；音乐用无缝循环的 WAV。OGG/MP3 需另外实现并验证解码，不能只换扩展名。不要使用仅允许收听或授权不明的录音。要求项目成员自作或有明确版权及随游戏分发权限的素材，必须记录作者、来源、许可文本、用途及修改。

- `resources/assets/audio/bgm/menu.wav`：菜单与选关，轻柔、不抢提示音；`kitchen.wav`：关卡/教学，节奏略快。当前均为简短合成循环，正式编曲未完成。
- `resources/assets/audio/sfx/ui_click.wav`：按钮反馈；`pickup.wav`：取料、入料、取回、撤回或丢弃；`cook_start.wav`：切配或烹饪起步。当前是短音占位，可换为木质点按和厨具声。
- 同目录 `serve.wav`：出餐成功；`ready_chime.wav`：切配、装盘或烹饪完成；`error_soft.wav`：无效动作；`expired.wav`：订单超时；`rush.wav`：新急单。正式版需能仅凭声音辨别成功与失败。
- 同目录 `burn_warning.wav`：最后 2 秒危险预警；`burn.wav`：已烧焦；`success.wav` / `fail.wav`：结算。预警须短促但不过响，不能替代屏幕提示。

## B2.1-A · 正式音频导入

**占位音已全局停播。** [AudioManager.cpp](../../src/presentation/audio/AudioManager.cpp) 的 `playGameAudio` 当前为 `false`，同时拦截 BGM、SFX，不更改玩家的静音键和音量存档。正式素材全部替换后，把它改成 `true` 并重新构建。无需生成新占位文件。

在 [音频源目录](../../resources/assets/audio/) **按原名覆盖**：

- `bgm/menu.wav`：主菜单及选关循环；`bgm/kitchen.wav`：正式关及教学循环。结算不启动 BGM。
- `sfx/ui_click.wav`：声音已接线的按钮；`sfx/serve.wav`：订单交付成功；`sfx/error_soft.wav`：非重复的操作拒绝。
- `sfx/ready_chime.wav`：切配、烹饪完成或确认装盘；`sfx/expired.wav`：一批订单超时；`sfx/rush.wav`：新急单。
- `sfx/burn_warning.wav`：首次进入最后 2 秒；`sfx/burn.wav`：食材/菜品烧焦。
- `sfx/pickup.wav`：普通成功交互如取料、入料、撤回、取回、丢弃；`sfx/cook_start.wav`：切配开始或确认开火。
- `sfx/success.wav`、`sfx/fail.wav`：达标和未达标结算。

**实际读取约束：** Windows XAudio2 后端只接受小端 RIFF/WAVE、具有 `fmt ` 和非空 `data` 块、格式标签为普通 PCM（`0x0001`）、16-bit 整数。不要导出为浮点、压缩 WAV 或 `WAVE_FORMAT_EXTENSIBLE` 封装。代码不锁定采样率或声道；原值交给 XAudio2 验证（本机 SDK 声明采样率范围 1,000–200,000 Hz，最终以设备和声道配置为准）。正式交付建议 **44,100 或 48,000 Hz**，BGM 双声道、SFX 单声道。现有占位为 22,050 Hz 单声道。BGM 整段无限循环，不读取循环标记；首尾需自行剪到无爆音。

**复制路径：** [CMakeLists.txt](../../CMakeLists.txt) 的 `cocos_copy_target_res` 用引擎资源同步脚本将源 `resources/` 复制到 EXE 旁的 `Resources/`，包含整个 `assets/audio/`。[package-windows.ps1](../../tools/package-windows.ps1) 从 Release 输出的 `Resources` 递归复制 `assets/audio`（含说明与许可证）到便携目录并打 ZIP；[build-single-exe.ps1](../../tools/build-single-exe.ps1) 嵌入该 ZIP，不单独重新查找音频。替换后应更新音频许可证与素材署名记录。

## B2.1-B · 正式音乐、切配图与剩余缺口

已恢复播放。三首用户提供的 MP3 通过 FFmpeg 解码为 **RIFF/WAVE 普通 PCM（0x0001）、16-bit、44,100 Hz、双声道**。按 10 ms 块裁掉低于约 −57 dBFS 的首尾，做 70 ms 循环交叉淡化及最后 1 ms 边界修整，再将峰值限制到 11,000/32,767。程序测得循环相邻边界采样差为 0、无满幅削波；音乐句尾听感待人工试听。

- `menu_bgm.mp3` → `bgm/menu.wav`：主菜单、设置、选关；alex-morgan，[Jazz Cocktail Bar Music](https://pixabay.com/music/modern-jazz-jazz-cocktail-bar-music-556247/)。158.00 s，首部约裁 0.11 s，约 −9.5 dB。
- `game_bgm1.mp3` → `bgm/kitchen.wav`：第一关与教学；GoldenSoundLabs，[Baking Time](https://pixabay.com/music/happy-childrens-tunes-baking-time-217441/)。84.07 s，没有额外整块首尾裁剪，约 −8.9 dB。
- `game_bgm2.mp3` → `bgm/kitchen_level2.wav`：第二关；SunnyVibesAudio，[Cute - Funny Kids Music](https://pixabay.com/music/happy-childrens-tunes-cute-funny-kids-music-247318/)。108.83 s，首尾约裁 0.02/0.01 s，约 −9.5 dB。**Content ID Registered**，上传演示视频可能需要出示下载许可证明。
- 三首均为 [Pixabay Content License](https://pixabay.com/service/license-summary/)，不是 CC0，不作为独立音频素材分发。随游戏复制的 [LICENSE.txt](../../resources/assets/audio/LICENSE.txt) 保留来源与处理记录。

**音效尚缺。** 官方旧下载链接返回 HTML，当前签名下载接口返回 HTTP 403。没有取得可解压压缩包或包内原始许可证，因此没有选用任何实际 Kenney 文件。请从下列官方页面各下载一个 ZIP，放入候选目录；目标文件和触发事件沿用上节完整清单，当前 12 项均静默。旧占位音已移到项目候选目录，不参与复制和打包。

- [Interface Sounds](https://kenney.nl/assets/interface-sounds)：`kenney_interface-sounds.zip`，点击、拾取、错误、预警。
- [Music Jingles](https://kenney.nl/assets/music-jingles)：`kenney_music-jingles.zip`，出餐、奖励与结算。
- [RPG Audio](https://kenney.nl/assets/rpg-audio)：`kenney_rpg-audio.zip`，切配或柔和厨具补充。

以上为 Kenney 官方标注 CC0 的候选包，不是已入库素材。

**切配图已补齐。** Slopbot 当前项目资源无独立切片图。三张新增图以 16×16 透明母图手工绘制、最近邻放大为 64×64，注册到现有三个切配 ID，去除对应「切」角标；其他贴图和 ID 不变。原料图保持原样，素材包许可证沿用。[绘制脚本](../../tools/art/b21b-food-states.py) · [原料/切配对照（含 32 px 尺寸）](b21b-food-states-comparison.png)。

## 阶段 A · 连续开发正式音效收尾

用户补齐三个 Kenney 官方 ZIP，离线验证包内原始许可证并保存在 [licenses](../../resources/assets/audio/licenses/)。下列均为 Kenney、CC0；依据原文件类别、实长和波形初选，音色待人工试听。

- [Interface Sounds](https://kenney.nl/assets/interface-sounds)：点击 ui_click ← click_001.ogg（0.048 s）；成功交互 pickup ← pluck_002.ogg（0.138 s）；加工完成 ready_chime ← confirmation_002.ogg（0.538 s）；拒绝 error_soft ← error_004.ogg（0.104 s）；超时 expired ← minimize_004.ogg（0.410 s）；急单 rush ← maximize_005.ogg（0.500 s）；烧焦预警 burn_warning ← bong_001.ogg（0.120 s）；已烧焦 burn ← close_004.ogg（0.323 s）。
- [RPG Audio](https://kenney.nl/assets/rpg-audio)：切配或开火 cook_start ← chop.ogg（0.240 s）。
- [Music Jingles](https://kenney.nl/assets/music-jingles)：出餐 serve ← jingles_PIZZI02.ogg（0.880 s）；达标 success ← jingles_PIZZI07.ogg（1.324 s）；未达标 fail ← jingles_STEEL12.ogg（1.256 s）。
- 所有目标扩展名为 WAV；[转换脚本](../../tools/art/import-kenney-sfx.py) 解码为 44.1 kHz 单声道 16-bit PCM，采用实际波形裁剪、淡入淡出与峰值降低。最终峰值 2401–8500/32767，无满幅削波；预警独立使用较高峰值预算，原音效并发上限与错误节流保留。三个 Pixabay BGM 和切配图未重新处理。

## B4 补充：出餐与星级结算音效

仅替换以下同名目标并增加三星声音；三首 BGM 和其他 SFX 原样保留。源文件均来自 [Kenney Music Jingles](https://kenney.nl/assets/music-jingles)，CC0。仍解码为 44.1 kHz 单声道 16-bit PCM，首尾波形裁剪/淡化，峰值 8500/32767。

- 出餐 `serve.wav` ← `jingles_PIZZI03.ogg`（1.142 s、约 −7.6 dB）。
- 一/二星 `success.wav` ← `jingles_STEEL03.ogg`（1.387 s、约 −10.3 dB）。
- 三星 `victory_3star.wav` ← `jingles_STEEL07.ogg`（1.555 s、约 −9.2 dB）。
- 零星仍为 `fail.wav` ← `jingles_STEEL12.ogg`，未重转。

已测完整 Music Jingles 包 85 个可用音轨，最长约 1.758 s，没有 2.5–4 s 原曲；选较长的原装拨弦/钢制打击类短曲，不循环拼接或假称已试听。候选：Steel03（记录路径 `../../build/b4-audio-audition/jingles_STEEL03.wav`）、Steel07（记录路径 `../../build/b4-audio-audition/jingles_STEEL07.wav`）、Pizzi07（记录路径 `../../build/b4-audio-audition/jingles_PIZZI07.wav`）。被替换的两个旧 WAV 保留在 旧音效备份（记录路径 `../../build/stage-backups/20261213-183242/old-B4-audio/`）。

原候选素材移至 `D:/TakeItEasy_Backup/audio_candidates`。源码运行、CMake 资源同步和 Release 打包仅访问正式 `resources/`；候选目录只供离线生成工具使用。以后如需再转指定两类短曲，使用 `python tools/art/import-kenney-sfx.py --victory --candidates D:/TakeItEasy_Backup/audio_candidates`。

## B4.1 收尾 · 指定 Pixabay 音效

- 出餐：[Retro Coin 3](https://pixabay.com/sound-effects/film-special-effects-retro-coin-3-236679/)，Driken5482，`serve.mp3` → `serve.wav`，0.470 秒。
- 一/二星：[Level Passed](https://pixabay.com/sound-effects/film-special-effects-level-passed-143039/)，Universfield，`success.mp3` → `success.wav`，2.064 秒。
- 三星：[Victory Fanfare](https://pixabay.com/sound-effects/musical-victory-fanfare-152480/)，Universfield，`victory_3star.mp3` → `victory_3star.wav`，3.814 秒。

三份均齐备，使用 [Pixabay Content License](https://pixabay.com/service/license-summary/)（不是 CC0）。复用本机 FFmpeg，`-vn -ac 1 -ar 44100 -c:a pcm_s16le`，保留全长，不循环。零星、其他 SFX 和三首音乐未变。原 MP3 保留在用户候选目录，另将 MP3 和替换前 WAV 一起存入 备份目录（记录路径 `../../build/stage-backups/b41-audio-originals/`），不随游戏分发。正式资源使用 [音频许可证与署名](../../resources/assets/audio/LICENSE.txt)。

## B6.2 补充 · 扩展关背景音乐

- [Coffee Jazz - Coffee Shop Music](https://pixabay.com/music/modern-jazz-coffee-jazz-coffee-shop-music-564274/)，alex-morgan，实际输入 game_bgm3.mp3，输出 kitchen_level3.wav（174.77 秒）。AI generated、Content ID Registered；仅预留给「流动厨房」，当前不可进入。
- [Still smells like summer](https://pixabay.com/music/funk-still-smells-like-summer-504782/)，Chill-music-smeraldelion，实际输入 game_bgm45.mp3，输出 kitchen_level45.wav（239.94 秒）。AI generated；第四、第五关共用。
- 两首均为 Pixabay Content License，非 CC0；[游戏随附署名及许可](../../resources/assets/audio/LICENSE.txt)。用 [现有 FFmpeg 处理脚本](../../tools/art/b21b-import-audio.py) 的 --expansion 参数，仅转换新曲；原 MP3 留在用户候选目录，既有音效和音乐不重编码。
- 新曲均为 44.1 kHz 双声道 16-bit 整数 PCM，实测 RMS 2340 / 32767，首尾相邻采样差为零；自然节拍接缝仍以人工试听为准。
