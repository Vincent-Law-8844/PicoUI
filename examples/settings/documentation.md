# Settings · 小屏设置菜单

[案例概览](#案例概览) · [控件实图](#控件实图) · [交互设计](#交互设计) · [屏幕预设](#屏幕预设) · [页面组装与配色](#页面组装与配色)

## 案例概览

Settings 用一个可操作的设备设置菜单，演示如何把 PicoUI 的图标、分组列表和基础控件组合成多页应用。首页把 **22 个入口分成 8 组**。标题告诉用户能改什么，下一行直接显示当前值。进入详情修改后，返回首页还能看到原来的滚动位置和更新后的摘要。

| 设置清单 · Accounts & backup | 快捷操作 · Quick settings | 数据概览 · Device activity |
| --- | --- | --- |
| ![带分区标题的账号与备份页](images/backup.png) | ![含四种尺寸的九个快捷开关](images/quick.png) | ![圆环和两块并排的统计卡](images/activity.png) |
| 同类条目相邻，跨组留白 | 常用操作一键切换 | 总量居中，同级数字并排 |

所有图片均由 **LVGL 9.6.0 + SDL2** 实际渲染。除屏幕对照外，截图基于 320 × 480 竖屏、RGB565 和英文界面。网络、设备、文件和故障都是演示数据。修改保存在当前 Settings 实例中，退出后重置。

### 跑一次看看

按[项目运行说明](../../README.md#在-mac-上运行)准备好环境，在仓库根目录执行任意一条命令。

```sh
./run.sh
./run.sh --size 320x480 --page quick
./run.sh --size 480x320 --page theme
./run.sh --help
```

按住鼠标左键上下拖动或使用滚轮浏览。点整行进入详情，点左上角箭头返回。返回按钮随内容滚动，在长页面底部需要先滚回顶部。

### 从首页直达各页

`--page` 后接下表中的英文参数。默认入口为 `home`。分组名称用于说明首页次序，界面里通过间距区分这些组。

| 首页分组 | 入口与参数 | 适合观察的细节 |
| --- | --- | --- |
| 连接 | Wi-Fi `wifi`、Bluetooth `bluetooth` | 连接、断开、离线警告 |
| 外观与快捷操作 | Theme `theme`、Device status `status`、Quick settings `quick` | 主题预览、四类提示、快捷开关 |
| 显示与声音 | Display `display`、Color contrast `contrast`、Sound `sound` | 亮度、对比度预览、音量 |
| 活动与提醒 | Device activity `activity`、Notifications `notifications` | 统计卡、提醒方式 |
| 语言与服务 | Live Translate `translate`、Device services `services` | 添加语言、切换卡片和列表 |
| 硬件与资源 | Battery `battery`、Storage `storage`、Sensors `sensors` | 电量、容量、采样率 |
| 系统偏好 | Date & time `date`、Accounts & backup `backup`、Security `security`、Accessibility `accessibility` | 时区、备份、锁屏、触摸设置 |
| 系统信息 | Developer options `developer`、Software update `update`、About device `about` | 日志级别、版本、设备参数 |

## 控件实图

下面按用户看到的功能整理。左列是模拟器里对应区域的截图，右列给出实现入口。多个外观可以共用同一个基础控件。

### 导航和列表

| 实际外观 | 在哪里用，怎样操作 | 代码入口 |
| --- | --- | --- |
| ![返回键和大标题](images/controls/navigation.png) | **返回和页标题** · 详情页上方放 38 px 圆形返回键，点击范围外扩 5 px。大标题另起一行。 | [菜单模板](../../src/patterns/menu.c) · `pico_menu_back`、`pico_menu_list` |
| ![两条相邻菜单行和右侧滚动条](images/controls/group.png) | **滚动分组** · 主图标、标题、可选摘要和尾部内容。溢出时右侧出现 3 px 滚动条。 | [菜单模板](../../src/patterns/menu.c) · `pico_menu_group`、`pico_menu_row` |
| ![Accounts 分区标题和两种行](images/controls/section.png) | **分区标题** · Accounts & backup 用小标题说明接下来的一组。组内可混排信息行和操作行。 | [设置页](settings.c) · `section`、`backup_page` |
| ![Wi-Fi 开关行](images/controls/switch.png) | **开关行** · 点图标、文字或开关都只切换一次。46 × 28 的开关显示状态，整行接收点击。 | [开关](../../src/components/controls.c) · `pico_switch_with_palette` → [`switch_row`](settings.c) |
| ![提醒模式单选列表](images/controls/radio.png) | **单选行** · Notifications 只给当前提醒方式打勾。时区、采样率和日志级别沿用相同结构。 | [设置页](settings.c) · `options`、`select_option` |
| ![屏幕超时循环选项](images/controls/cycle.png) | **点击轮换** · 点 Screen timeout 在 15 秒、30 秒、1 分钟、5 分钟之间轮换。目标语言也用这个方式。 | [设置页](settings.c) · `next_timeout`、`next_target` |
| ![SD 卡和右侧 Eject 操作](images/controls/sd.png) | **行尾操作** · Storage 的 SD card 行显示 Eject 或 Mount。整行可点，切换模拟挂载状态。 | [设置页](settings.c) · `storage_page`、`toggle_sd` |

### 调节、反馈和卡片

| 实际外观 | 在哪里用，怎样操作 | 代码入口 |
| --- | --- | --- |
| ![亮度滑条和百分比](images/controls/slider.png) | **数值滑条** · 在 Display 或 Sound 中拖动滑块，百分比实时变化。返回首页可看到新数值。 | [滑条](../../src/components/controls.c) · `pico_slider_with_palette` → [`level_row`](settings.c) |
| ![存储用量与进度条](images/controls/capacity.png) | **只读进度条** · Storage 用大数字说明已用容量，进度条表示占比。Battery 和备份卡也使用它。 | [进度条](../../src/components/controls.c) · `pico_progress_with_palette` |
| ![四段圆环及中央总时长](images/controls/ring.png) | **圆环摘要** · Device activity 叠放四段静态圆弧，中心显示当天总时长。 | [设置页](settings.c) · `activity_page`、`lv_arc_create` |
| ![解锁和通知统计卡](images/controls/pair.png) | **并列数字卡** · 解锁次数和通知数放在两张等宽卡片中，先读数值，再看含义。 | [设置页](settings.c) · `columns`、`activity_page` |
| ![紧凑的添加语言按钮](images/controls/add.png) | **短按钮** · Live Translate 的 Add language 按内容定宽。选一种语言后回到来源列表，滚到新增且已启用的语言。 | [设置页](settings.c) · `action`、`add_language` |
| ![推荐和全部服务的选项切换](images/controls/tabs.png) | **分段选择** · 在 Recommended 与 All services 之间切换，两个视图共享开关值。 | [设置页](settings.c) · `service_tabs`、`select_tab` |
| ![两列服务卡片和右下角的文字按钮](images/controls/cards.png) | **双列服务卡** · 上方放图标和标题，说明文字在中间，右下角的 Set up 或 Turn off 执行动作。 | [设置页](settings.c) · `services_page`、`service_action` |

### 外观和快捷操作

| 实际外观 | 在哪里用，怎样操作 | 代码入口 |
| --- | --- | --- |
| ![两格宽的 Wi-Fi 与蓝牙快捷开关](images/controls/tiles.png) | **快捷开关** · 四列网格中点按切换。颜色和 On / Off 表示状态，外框与图标底座的形状固定。 | [快捷设置](quick_settings.c) · `tiles`、`draw_tile` |
| ![三档对比度和选中描边](images/controls/choices.png) | **图形单选卡** · 点 Default、Medium 或 High。选中项同时显示描边与对勾。 | [设置页](settings.c) · `contrast_page`、`select_contrast` |
| ![六个主题色和当前色名](images/controls/swatches.png) | **主题色选择器** · 色点周围保留点击区域。选中项显示外圈和勾，右上角显示色名。 | [主题页](appearance.c) · `swatches`、`select_color` |
| ![重置和应用按钮](images/controls/apply.png) | **成对操作** · Reset 恢复默认草稿，Apply 将草稿应用到本次运行的所有 Settings 页面。 | [主题页](appearance.c) · `reset_draft`、`apply_draft` |

**从源码区分层次。** Settings 实际创建了 8 种 LVGL 基础对象，包括容器、标签、图像、按钮、开关、滑条、进度条和圆弧。返回键使用原生按钮。短按钮、服务卡和选中勾由容器、文字与图像组合。图鉴中的 `pico_card`、`pico_button` 和 `pico_checkbox` 在这个案例中没有直接调用。

## 交互设计

### 先预览，再应用

在 Theme 页从 **Dark / Teal** 切到 **Light / Red**。第一眼看上方预览卡，再看下方按钮。中间这一步，预览卡已经变亮，页面背景和 Apply 按钮仍然保留原来的深青色。

| ① 当前主题 | ② 选择 Light 和 Red | ③ 点 Apply |
| --- | --- | --- |
| ![默认深青色的主题页](../../docs/theme.png) | ![浅红色草稿仅改变预览卡，外层仍为深色](images/draft.png) | ![应用后整页使用浅色背景与红色主按钮](images/applied.png) |
| 打开页面，预览与当前主题相同 | 模式、色名和勾选标记跟随草稿 | 本页和其他设置页使用新色板 |

[`settings_t`](settings.c) 保留两份选择。`applied` 记录已应用的主题，`draft` 记录正在尝试的主题。每次进入 Theme，草稿从当前主题开始。

- **选颜色或明暗模式** 时，[`preview`](appearance.c) 根据草稿单独生成一份色板。卡片里的亮度条和快捷按钮只是预览样本，不接收触摸。
- **点 Apply** 时，[`change_appearance`](settings.c) 更新 `applied` 和公用色板。返回首页，Theme 摘要会变成 `Light / Red`。
- **直接返回** 会丢弃未应用的选择。**Reset** 将草稿设为 Dark / Teal，仍需点 Apply 才会恢复整个案例的默认配色。

### 什么时候可以立即改变

拖动音量、点击开关、选择通知方式，效果和操作对象都在同一行，直接反馈即可。改变整套配色会影响所有页面，所以留一步确认。还有一种情况是只让用户比较视觉差异。

| Color contrast · Default | Color contrast · High |
| --- | --- |
| ![默认对比度的示例卡](images/contrast.png) | ![高对比度下蓝牙设备卡的底色和文字变化](images/high.png) |

点下方的眼睛卡片，上方 Desk speaker 样例立刻改变。当前档位会写入首页摘要，影响范围限于这张样例卡。卡里的 Disconnect 用来比较文字和按钮的对比度，不会断开设备。

### 多个入口共享一个值

| 推荐视图 | 全部服务 |
| --- | --- |
| ![推荐页的备份卡、用量和并排服务卡](images/services.png) | ![所有服务视图的分组开关](images/all-services.png) |

试着在 **Device services → Recommended** 点备份卡的 Turn off，再切到 **All services**。Auto backup 已关闭，回到 **Accounts & backup** 也能看到同样的状态。这几个入口都读写 `settings_t.backup`。

快捷区也按这个原则组织。九块按钮按**行数 × 列数**分成四种规格。点按时只改变颜色、状态文字和按压反馈。这里的开关控制模拟值，不访问硬件。

| 规格 | 320 × 480 下的尺寸 | 示例 | 交互要点 |
| --- | --- | --- | --- |
| 1 × 1 | 65 × 65 px | 勿扰、旋转、手电筒、投屏 | 只显示图标，始终为圆形。退出勿扰会恢复上次的提醒方式 |
| 1 × 2 | 142 × 65 px | Wi-Fi、Bluetooth | 左侧图标，右侧名称和状态，与首页和详情同步 |
| 2 × 2 | 142 × 142 px | Battery saver | 图标靠上，底部显示名称和状态，与 Battery 共用状态 |
| 1 × 4 | 296 × 65 px | Motion sensor、Sync settings | 标题靠左，开关状态靠右，分别对应 Sensors 和 Accounts & backup |

## 屏幕预设

模拟器只在**启动时**选择固定尺寸。`--size` 用小写字母 `x` 连接宽和高，单位为像素。省略该参数会打开 ESP32-P4 使用的 **320 × 480** 竖屏。切换方向时重新启动，方屏只列一次。未列出的尺寸会得到错误提示和可用清单。

```sh
./run.sh --list-sizes
./run.sh --size 240x240
./run.sh --size 320x480 --page quick
./run.sh --size 480x320 --page quick
./run.sh --size 800x480 --page theme
./run.sh --size 480x800 --page theme
```

在 Xcode 中也可以选择 `picoui_sim` 的 **Edit Scheme → Run → Arguments**，把 `--size` 和 `800x480` 作为启动参数。可在 Display 页查看当前分辨率。预设限制只作用于[桌面模拟器](../../simulator/main.c)，板端尺寸仍由屏幕驱动提供。

### 同一首页的八种首屏

所有截图都从列表顶部开始。点击图片查看原始像素尺寸。页面底部若露出半行，沿竖向滚动即可读完。

| 屏幕 | 竖屏 / 小方屏 | 横屏 / 大方屏 |
| --- | --- | --- |
| **方屏** | [<img src="images/screens/home-240x240.png" alt="240 × 240 方形菜单" width="200">](images/screens/home-240x240.png)<br>`240x240` · 紧凑模式，前三项完整可见 | [<img src="images/screens/home-480x480.png" alt="480 × 480 方形菜单" width="270">](images/screens/home-480x480.png)<br>`480x480` · 默认字号，能看到亮度摘要 |
| **小型 LCD** | [<img src="images/screens/home-240x320.png" alt="240 × 320 小竖屏菜单" width="200">](images/screens/home-240x320.png)<br>`240x320` · 首屏可读到 Quick settings | [<img src="images/screens/home-320x240.png" alt="320 × 240 小横屏菜单" width="267">](images/screens/home-320x240.png)<br>`320x240` · 标题占比增加，更多内容需要滚动 |
| **ESP32-P4 参考屏** | [<img src="images/screens/home-320x480.png" alt="320 × 480 默认竖屏菜单" width="220">](images/screens/home-320x480.png)<br>`320x480` · 默认预设，主题和快捷设置各自一屏放下 | [<img src="images/screens/home-480x320.png" alt="480 × 320 横屏菜单" width="330">](images/screens/home-480x320.png)<br>`480x320` · 行宽增加，详情页下方的操作可滚动查看 |
| **大屏 LCD** | [<img src="images/screens/home-480x800.png" alt="480 × 800 大竖屏菜单" width="216">](images/screens/home-480x800.png)<br>`480x800` · 首页可读到 Live Translate | [<img src="images/screens/home-800x480.png" alt="800 × 480 大横屏菜单" width="360">](images/screens/home-800x480.png)<br>`800x480` · 仍是单列，列表行随可用宽度展开 |

### 两个值得留意的边界

| 320 × 240 · Theme | 800 × 480 · Quick settings |
| --- | --- |
| [![小横屏先显示返回键、标题和主题预览](images/screens/theme-320x240.png)](images/screens/theme-320x240.png) | [![大横屏的快捷网格保持居中，左右留白](images/screens/quick-800x480.png)](images/screens/quick-800x480.png) |
| 向上滑动才能看到模式、色点和 Apply。需要反复比较时，预览和选项无法同时完整显示。 | 单格最大 65 px，整个网格保持 296 px 宽。标题靠左，网格居中，左右空间没有用来排更多列。 |

这些是模拟器的固定画布对照。当前设计以矩形屏幕为范围，尚未实现圆屏裁剪、按物理像素密度换算尺寸或宽屏双栏。

### 复现截图

`--snapshot` 使用 SDL2 的无窗口模式保存初始画面，完成后自动退出。需要观察点按后的状态时，去掉这个参数，按上面的步骤操作。

```sh
./run.sh --size 320x480 --page home --snapshot build/home-320x480.bmp
./run.sh --size 800x480 --page quick --snapshot build/quick-800x480.bmp
```

## 页面组装与配色

### 从一个入口读懂调用关系

接入已有 LVGL 工程时，先初始化显示和输入，再调用 [`settings_create`](settings.h)。父对象决定可用区域。下面两种用法分别适合直接运行整个案例，以及只复用其中的菜单模板。

```c
#include "settings.h"

void open_settings(void)
{
    settings_create(lv_screen_active(), SETTINGS_HOME);
}
```

如果应用只需要自己的设备信息页，可以把现成的 `pico_menu_style_t` 传给下面的函数。列表和分组负责滚动、圆角与行间距，调用方只填入图标和文案。

```c
#include "picoui/menu.h"

lv_obj_t *device_info(lv_obj_t *parent, const pico_menu_style_t *style)
{
    lv_obj_t *list = pico_menu_list(parent, style, "About device");
    lv_obj_t *group = pico_menu_group(list);
    pico_menu_row(group, style, PICO_ICON_CHIP, "Processor", "ESP32-P4");
    pico_menu_row(group, style, PICO_ICON_MEMORY, "PSRAM", "32 MB");
    return list;
}
```

给返回的行加上 `pico_menu_on_click` 就能接入应用回调。要加开关，可参考 `switch_row`，把开关放在行尾并关闭它自己的点击处理，避免点一次切换两次。

| 要修改的内容 | 对应位置 |
| --- | --- |
| 页面标识、首页顺序、分组、摘要与点击行为 | [settings.h](settings.h) 和 [settings.c](settings.c) 的 `pages`、`home`、`render` |
| 页标题、滚动、分组和行布局 | [公共菜单接口](../../include/picoui/menu.h) 与 [模板实现](../../src/patterns/menu.c) |
| 图标、开关、滑条和进度条 | [icons.c](../../src/components/icons.c) 与 [controls.c](../../src/components/controls.c) |
| 默认色板、从主题色生成各颜色 | [色板接口](../../include/picoui/picoui.h) 与 [palette.c](../../src/theme/palette.c) |
| 主题预览、色点、状态提示 | [appearance.c](appearance.c) |
| 快捷区的位置、尺寸、形状与状态 | [quick_settings.c](quick_settings.c) 排列按钮，[settings.c](settings.c) 的 `quick_value` 和 `toggle_quick` 连接状态 |

**状态归属。** [`settings_create`](settings.c) 创建根容器、样式和 `settings_t`。`render` 根据页面标识清理旧内容并构建当前列表，所以跨页需要保留的值都存在 `settings_t` 中。滑条会直接更新百分比标签，快捷开关目前仍会重建该页。删除根容器时释放实例状态。

### 让用户先读到最重要的内容

首页先显示功能名，再显示当前值。Storage 把已用容量放大到 40 号，旁边留给单位和总量。Device activity 把总时长放在圆心，把同级指标并排放在下方。Theme 把变化发生的位置放在选择项上方，主操作 Apply 放在最后。

创建页面时，根容器宽度小于 320 px 会使用紧凑样式。高度影响首屏可读行数，窗口在运行期间保持固定。以下数值来自 [`settings_create`](settings.c) 和 [菜单模板](../../src/patterns/menu.c)，单位为像素。

| 排版项 | 紧凑 · 宽 240 | 常规 · 宽度至少 320 |
| --- | ---: | ---: |
| 大标题 / 行标题 / 摘要字号 | 24 / 16 / 12 | 32 / 16 / 14 |
| 列表左右边距 | 8 | 12 |
| 普通菜单行最小高度 | 52 | 60 |
| 同组行间距 / 默认组间距 | 2 / 10 | 2 / 14 |
| 分组外圆角 / 单行圆角 | 20 / 4 | 20 / 4 |

较长的 Accounts & backup 和 Developer options 标题各降一档。组内只留一道窄缝，跨组用更大的间距。需要说明类别时才加小标题。单色图标用于辨认功能，不为每个入口另外分配颜色。

### 主题色控制层次，状态色表达含义

[`pico_theme_make(seed_rgb, dark)`](../../src/theme/palette.c) 接收一个 RGB 颜色和明暗模式。示例提供 Teal、Blue、Purple、Red、Amber、Green 六个色点。默认的深色 Teal 直接使用 `pico_dark`，其余组合按 RGB 通道差和加权亮度做整数计算。背景仅带少量色调，选中项和主操作使用更明显的颜色。浅色模式的卡片保持白色。

| 色板角色 | 深色 Teal 示例 | 在画面中的作用 |
| --- | --- | --- |
| `surface` / `panel` | `#121A1D` / `#242E31` | 页底和分组卡片，先用明暗分层 |
| `text` / `muted` | `#E3EDEF` / `#B3C1C4` | 主要内容与辅助说明，普通图标跟随次要色 |
| `primary` / `on_primary` | `#9ED4DE` / `#00363D` | Apply、选中开关、数值强调及主色底上的文字 |
| `tonal` / `on_tonal` | `#294347` / `#C0E9EE` | 已开启的大块快捷按钮及其标题 |
| `divider` / `outline` | `#354448` / `#879499` | 次级底色、边界与描边 |

下面两张 Device status 截图采用不同的主题色和明暗模式。观察右侧 Wi-Fi 页，只有已连接但无互联网的 Guest 行需要警告色。

| 深色 Teal | 浅色 Red | Wi-Fi → Guest |
| --- | --- | --- |
| ![默认深色下的成功、信息、警告与错误](../../docs/status.png) | ![改用浅红主题后四类提示仍保持含义](images/applied-status.png) | ![只有 Guest 的无互联网提示和勾变为橙黄](images/guest.png) |

| 语义 | 深色 / 浅色 | 含义与实例 |
| --- | --- | --- |
| `success` · 绿 | `#57D589` / `#146338` | 成功或状态正常，Up to date |
| `info` · 蓝 | `#95CAFF` / `#15549D` | 值得查看的信息，Report ready |
| `warning` · 橙黄 | `#FFBA78` / `#8A460B` | 功能受限，Wi-Fi 已连接但 No internet |
| `error` · 红 | `#FFAAAA` / `#A52B39` | 操作失败，Backup failed |

语义色只随明暗模式调整。即使用户选了红色主题，成功仍然用绿色。错误还会配图标和明确的失败文案。Device status 集中展示全部四种情况，其他页面只突出当前需要关注的一项。

[返回案例概览](#案例概览) · [项目首页](../../README.md)
