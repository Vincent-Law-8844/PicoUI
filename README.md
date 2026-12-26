# PicoUI

面向嵌入式小屏幕的 LVGL 设计系统与组件库。PicoUI 参考 [Google Material Design 3](https://m3.material.io/)，为菜单、设置等多页面界面提供统一的颜色、排版、控件状态和触摸反馈。

**当前进度**　可在 macOS 上运行英文控件图鉴，使用 LVGL 9.6.0、SDL2 和 RGB565。当前实现浅色主题，所有交互仅影响窗口内的演示状态。退出后不保存，也不会播放音频、写入文件或改变系统设置。

| Buttons | Selection | Levels |
| --- | --- | --- |
| ![Buttons](docs/buttons.png) | ![Selection](docs/selection.png) | ![Levels](docs/levels.png) |

## 在 Mac 上运行

准备 C/C++ 编译器、CMake 3.24 或更高版本、Ninja、Git 和 SDL2。首次构建需要联网获取 [LVGL 官方 v9.6.0](https://github.com/lvgl/lvgl/tree/v9.6.0)，源码只放在被忽略的 `build/_deps/` 中。进入项目根目录后运行以下命令。

```sh
./run.sh
```

默认以 **320 × 480** 打开 Buttons 页。可以用 `--size` 设置宽高，用 `--page` 选择启动页。宽高均以像素为单位，范围为 240 到 1024。修改代码后关闭窗口，重新运行脚本即可增量编译。

```sh
./run.sh --size 240x240 --page selection
./run.sh --size 240x320 --page levels
./run.sh --size 480x320 --page buttons
```

按住鼠标左键向左或向右拖动翻页，或点击底部的 **Prev / Next**。首尾循环，换页时保留控件状态。在滑条上开始拖动只调数值，不触发翻页。

| 页面 | 可以尝试的操作 |
| --- | --- |
| Buttons | 点击填充、浅色、描边、图标按钮，观察文字和图标变化 |
| Selection | 切换开关、复选框和筛选标签，试试 A/B 互斥选择 |
| Levels | 拖动滑条或按加减键，查看进度条和百分比联动。点击重置按钮回到 65% |

### 无窗口截图与交互测试

```sh
./run.sh --page levels --snapshot build/levels.bmp
cmake --build build --target test_showcase
ctest --test-dir build --output-on-failure
```

测试通过 SDL2 注入鼠标事件，覆盖 240 × 240、240 × 320、320 × 480 和 480 × 320。图鉴使用 LVGL 内置的 Montserrat 字体与符号，当前只提供英文界面。

## 从哪里开始改

| 修改内容 | 入口 |
| --- | --- |
| 主题配色 | [src/theme/palette.c](src/theme/palette.c) |
| 基础控件样式与构造函数 | [src/components/controls.c](src/components/controls.c) 和 [公开头文件](include/picoui/picoui.h) |
| 页眉、行距、导航与手势 | [showcase/showcase.c](showcase/showcase.c) |
| 各页控件与回调 | [buttons.c](showcase/pages/buttons.c)、[selection.c](showcase/pages/selection.c)、[levels.c](showcase/pages/levels.c) |
| 启动参数与窗口 | [simulator/main.c](simulator/main.c) 和 [lv_conf.h](simulator/lv_conf.h) |

当前图鉴按单窗口、单实例组织。图鉴通过公开接口创建控件，应用自己决定控件位置和事件行为。以下示例在已初始化 LVGL 的空白页面上放置一个按钮。

```c
#include "picoui/picoui.h"

void build_page(lv_obj_t *screen)
{
    lv_obj_t *button = pico_button(screen, PICO_FILLED, "Start");
    lv_obj_center(button);
}
```

## 想解决的问题

同一个“深色模式”开关，可能出现在首次设置、显示设置和快捷菜单里。应用只需要提供标题、当前状态和切换后的行为。开关的外观、文字间距、按压反馈和触摸范围应当能在多个页面复用。

小屏适配也需要保留操作空间。以设置列表为例，屏幕从 320 × 480 换到 240 × 240 时，优先调整页边距、可见行数和长文字处理方式，保留可点按的整行区域。触摸舒适度还需要用实际屏幕验证。

## 首版目标（部分待实现）

| 项目 | 约定 |
| --- | --- |
| 核心 | C 语言，固定使用 [LVGL 官方 v9.6.0](https://github.com/lvgl/lvgl/tree/v9.6.0)，通过构建系统引用，不将 LVGL 源码复制进仓库 |
| 设计基础 | 颜色角色、字体层级、圆角、间距、控件尺寸、状态与动效 |
| 显示 | RGB565，浅色和深色主题。以 320 × 480 为基准，另测 240 × 320 和 240 × 240 |
| 模拟器 | 先在 macOS 上使用 SDL2，启动时选择屏幕宽高和示例，鼠标模拟触摸。Windows 后续验证 |
| 页面模板 | 菜单、设置列表。用两个页面验证样式与交互复用 |

### 基础组件

沿用 [Material 3 组件目录](https://m3.material.io/components/) 的用途分类，首版选取 10 种常用组件。

| 类别 | 首版组件 |
| --- | --- |
| 操作 | 按钮、图标按钮 |
| 选择 | 开关、滑动条、复选框 |
| 容器与内容组织 | 卡片、分割线、列表项 |
| 信息反馈 | 线性进度条 |
| 导航 | 顶部应用栏 |

后续计划通过 LVGL 的 `lv_theme_t` 和共享的 `lv_style_t` 为原生控件设置样式。需要组合多个对象或统一交互时，再提供 PicoUI 组件接口。页面通过公开接口使用这些能力，避免在每一页重复设置颜色和尺寸。

## 目录与分工（含预留目录）

```text
picoui/
├── include/
│   └── picoui/          对外头文件，定义应用可以使用的类型、配置和函数
├── src/                 可移植的组件库实现
│   ├── foundation/      设计参数，如颜色角色、字号层级、间距和圆角
│   ├── theme/           将设计参数转为 LVGL 样式，管理主题和控件状态样式
│   ├── components/      单个可复用控件及其交互，如图标按钮和开关列表项
│   └── patterns/        组合控件，提供可填入业务数据的菜单、设置列表等模板
├── simulator/           桌面程序入口，管理 SDL2 窗口、输入、分辨率和示例选择
├── showcase/
│   └── pages/           交互式图鉴的各个页面，集中展示组件变体、状态和主题
├── examples/            独立用法示例，演示应用如何调用公开接口构建具体页面
├── tests/               自动化检查，如控件状态切换、不同尺寸下的布局检查
├── docs/                设计规范、组件说明、移植约定和测试记录
└── README.md            项目目标、目录约定与首版验收标准
```

**依赖边界**　`include/picoui/` 和 `src/` 组成可移植的库，只依赖 LVGL 公共接口和 C 标准库。SDL2 与桌面平台代码放在 `simulator/`。展示页和示例使用同一套公开接口，便于以后在开发板上复用。

### 以“显示设置”页为例

| 想做的改动 | 应该改哪里 |
| --- | --- |
| 统一调整小屏的行高和左右留白 | `src/foundation/` 中的尺寸参数 |
| 修改所有开关在选中、按下或禁用时的颜色 | `src/theme/` 中的状态样式 |
| 让标题和开关组成一个可整行点按的列表项 | `src/components/`，对外声明放在 `include/picoui/` |
| 把标题栏、分组和列表项组织成通用设置页 | `src/patterns/` |
| 并排查看开关的开启、关闭和禁用状态 | `showcase/pages/` |
| 用亮度滑条和深色模式开关做一个可操作的显示设置示例 | `examples/` |
| 让同一示例以不同的窗口分辨率启动 | `simulator/` |

## 首版验收

- [x] 在 macOS 上启动模拟器，能选择分辨率和图鉴初始页。
- [x] 点击和滑动翻页，进度条、滑条、步进器联动，换页后状态保留。
- [ ] 分别打开菜单和设置示例。
- [ ] 在图鉴中查看 10 种基础组件，并操作各自适用的按下、选中、禁用等状态。
- [ ] 切换浅色与深色主题，检查两个示例页面中的同类控件是否同步更新。
- [ ] 在三种分辨率下检查文字、布局和点击范围，确保内容可访问，相邻控件不会误触。
- [ ] 关闭桌面模拟器构建后，组件库可在提供 LVGL 9.6.0 的工程中独立编译，无需 SDL2。

## 后续方向

Windows 模拟器、单色显示、像素风格与其他 LVGL 版本留待后续验证。硬件驱动、相机采集、应用生命周期管理和打包安装由宿主平台负责。
