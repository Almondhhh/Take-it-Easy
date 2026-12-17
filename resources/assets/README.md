# 正式素材目录与映射

## 目录与发布

- [slopbot-cooking](slopbot-cooking/)：Slopbot 第三方原包的选用文件；`ingredients_4x/` 为七种食材，`dishes_4x/` 为原菜图，`anim_4x/` 与 `tools_4x/` 为效果、厨具。保留[原许可](slopbot-cooking/LICENSE.txt)与原 PNG，不原位覆盖。
- [selected](selected/)：项目选用或制作的素材；`food_states/` 为切配图，`expansion/` 为新增菜图、改绘菜图、烤／焦番茄、纸袋及扩展工位。改绘菜与原图分开便于追溯许可；程序只登记一张正式图，不同时加载新旧菜图。`style_test/` 与 `formal_maps/` 含正式 TMX 采用的底座、家具及 TSX；旧 Cozy `tilesets/` 已归档，未列入便携白名单。
- [third_party](third_party/)：来源或保留包。正式地图依赖 [Corner Cafe 原始 TSX 和资源](third_party/corner_cafe/source/)（hopefulsham，[许可](third_party/corner_cafe/source/LICENSE.txt)）；`cozy_interiors/` 仅保留历史说明与许可，原始下载已归档且不随包分发。
- [ui](ui/)：界面（含 `limited_menu/`）、按键图、字体及许可；[characters](characters/)：两种厨师熊头像；[audio](audio/)：`bgm/` 为五首正式背景音乐（03 烘焙用 Coffee Jazz，04 流动厨房与 05 外带共用 Still smells like summer），`sfx/` 为事件音效，作者、用途与 Kenney／Pixabay 的各自许可见[音频说明](audio/LICENSE.txt)和[原始许可目录](audio/licenses/)。
- 正式构建由 [CMakeLists.txt](../../CMakeLists.txt) 同步资源至运行目录；便携包由脚本收录正式 TMX、TSX 和依赖图片、角色、界面、Slopbot、声音和许可证。Slopbot 原目录目前整体随游戏复制；原汤、汉堡、披萨和派 PNG 虽仍在目录中，但不作为 D02／D04／D05／D06 显示。不将原图或改绘图作为独立素材包分发。
- 新的状态图放 `selected/food_states/`，扩展或改绘菜图、扩展工位放 `selected/expansion/`。菜图与物品更新 [正式场景的 itemIcon 映射](../../src/presentation/scenes/RestaurantScene.cpp)，工位更新对应 TMX／TSX；查验 Debug 资源同步及便携白名单。记录作者、原路径、用途、修改和原许可至[素材署名](../../docs/art/ASSET_CREDITS.md)；音乐另更新音频许可。项目改绘沿用原素材适用许可，不改称原创或 CC0。

## 自定义地图

编辑器与自定义试玩共用正式浅色地板、木地板、墙体、工位和食材 PNG；示例布局不增加图像资源。出生标记仅供编辑；正式运行仍采用两种厨师头像。五首正式 WAV 亦供编辑器试听和自定义关卡复用，路径和音频未变。自定义地图是另存 XML，不修改正式 TMX 或素材。

## 物品映射

路径均相对于本目录。**S** = `slopbot-cooking/`（Slopbot，[原许可](slopbot-cooking/LICENSE.txt)）；**E** = `selected/expansion/`；**F** = `selected/food_states/`。项目自制条目无第三方原图，来源见[项目素材记录](../../docs/art/ASSET_CREDITS.md)。

| ID | 中文名 | 正式路径 | 原始路径 | 来源／许可 | 场景 |
|---|---|---|---|---|---|
| RAW_TOMATO | 生番茄 | S/ingredients_4x/tomato.png | 同正式路径 | Slopbot 原图 | 食材架、物品、订单原料 |
| RAW_LETTUCE | 生菜 | S/ingredients_4x/lettuce.png | 同正式路径 | Slopbot 原图 | 同上 |
| RAW_MUSHROOM | 生蘑菇 | S/ingredients_4x/mushroom.png | 同正式路径 | Slopbot 原图 | 同上 |
| RAW_EGG | 生鸡蛋 | S/ingredients_4x/egg.png | 同正式路径 | Slopbot 原图 | 同上 |
| MILK | 牛奶 | S/ingredients_4x/milk.png | 同正式路径 | Slopbot 原图 | 同上 |
| BREAD | 面包 | S/ingredients_4x/bread.png | 同正式路径 | Slopbot 原图 | 同上 |
| CHEESE | 奶酪 | S/ingredients_4x/cheese.png | 同正式路径 | Slopbot 原图 | 同上 |
| CHOPPED_TOMATO | 切好番茄 | F/chopped_tomato.png | — | 项目自制 | 工位、手持、背包 |
| CHOPPED_LETTUCE | 切好生菜 | F/chopped_lettuce.png | — | 项目自制 | 同上 |
| CHOPPED_MUSHROOM | 切好蘑菇 | F/chopped_mushroom.png | — | 项目自制 | 同上 |
| BAKED_TOMATO | 烤好番茄 | E/baked_tomato.png | — | 项目自制 | 同上 |
| BURNT_TOMATO | 烧焦番茄 | E/burnt_tomato.png | E/baked_tomato.png（重着色） | 项目自制衍生 | 同上；无餐盘 |
| DISH_D01 | 番茄生菜沙拉 | S/dishes_4x/salad.png | 同正式路径 | Slopbot 原图 | 订单、手持、背包、工位、离场卡 |
| DISH_D02 | 蘑菇汤 | E/mushroom_soup.png | S/dishes_4x/soup.png | 项目改绘／Slopbot 许可 | 同上 |
| DISH_D03 | 煎蛋 | S/dishes_4x/fried_egg.png | 同正式路径 | Slopbot 原图 | 同上 |
| DISH_D04 | 蔬菜汉堡 | E/vegetable_burger.png | S/dishes_4x/burger.png | 项目改绘／Slopbot 许可 | 同上 |
| DISH_D05 | 平底锅蘑菇披萨 | E/mushroom_pizza.png | S/dishes_4x/pizza.png | 项目改绘／Slopbot 许可 | 同上 |
| DISH_D06 | 蘑菇芝士烘蛋 | E/mushroom_omelette.png | —（旧派图不是绘制底稿） | 项目自制 | 同上 |
| DISH_D07 | 烤番茄小碟 | E/tomato_plate.png | — | 项目自制 | 同上 |
| DISH_D08 | 烤番茄芝士吐司 | E/tomato_toast.png | —（旧版项目图另存） | 项目自制，参考 Slopbot 的像素比例和色板 | 订单、手持、背包、工位、离场卡、烘焙关帮助 |
| BURNT_DISH_D02／D03／D05／D06 | 烧焦成品 | S/dishes_4x/burnt_mess.png | 同正式路径 | Slopbot 原图 | 炉灶、取回、持有；D01／D04 另有兼容映射，正常流程不烧焦 |
| PACKED_DISH_D01…D08 | 已打包成品 | 对应 DISH_Dxx +「包」角标 | 对应菜图 | 沿用菜图许可 | 打包台、手持、背包；第五关可产出 D01–D08；自定义外带预设保持六菜 |
| COOKED_EGG | 熟鸡蛋（兼容映射） | S/dishes_4x/fried_egg.png | 同正式路径 | Slopbot 原图 | 正式炉灶产出 DISH_D03，不单独产出此状态 |

## 工位与订单标记

下表 **T** = `selected/style_test/`；项目底座与改绘记录见[素材署名](../../docs/art/ASSET_CREDITS.md)。地图对象由 TSX 的 GID 引用提供，不能只改工位的显示名称属性。

| 工位类型 | 中文名 | 正式资源 | 原始路径 | 分类／来源 | 场景 |
|---|---|---|---|---|---|
| IngredientShelf | 食材架 | T/prep_counter.png + 对应基础食材图 | 食材原图见上表 | 项目台面 + Slopbot 食材 | 五张正式地图的食材架 |
| CuttingBoard | 切菜板 | T/cutting_board.png | — | 项目工位图 | 地图、订单步骤 |
| CookingStove | 炉灶 | T/stove.png | — | 项目工位图 | 地图、订单步骤 |
| PlatingCounter | 装盘台 | T/plating.png | — | 项目工位图 | 地图、订单步骤 |
| ServingCounter | 堂食出餐口 | T/serving.png | — | 项目工位图 | 地图、堂食步骤 |
| TrashBin | 垃圾桶 | T/trash.png | — | 项目工位图 | 地图 |
| Oven | 烘烤台 | E/oven.png | T/stove.png | 项目工位底座改绘 | 地图、步骤、帮助 |
| PackagingCounter | 打包台 | E/packaging_counter.png | T/cutting_board.png | 项目工位底座改绘 | 地图、步骤、帮助 |
| TakeawayServingCounter | 外带口 | E/takeaway_counter.png | T/serving.png | 项目工位底座改绘 | 地图、步骤、帮助 |
| Takeaway | 外带纸袋 | E/paper_bag.png | — | 项目自制 | 订单标题与离场卡；不替换包装菜图 |

菜品和加工状态对比见[审查总览](../../docs/art/b63-dishes.png)、[三菜前后对比](../../docs/art/b63-redraw.png)、[番茄状态](../../docs/art/b63-tomato-states.png)。复现：在工程根目录运行 `python tools/art/b63-food-art.py`（Pillow）。
