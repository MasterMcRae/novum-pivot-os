# Novum Pivot OS — 固件工程（V1 · 可跑骨架 + 自检）

硬件基线唯一锁定：**ESP32-S3-WROOM-1-N16R8（16 MB flash / 8 MB octal PSRAM）+ 3.5″ 320×480 IPS（ST7796U，8 位 8080 并口）**，
接口语言与《Novum Pivot OS 设计手册 V1.9》一致：状态栏 26 / 导航 45 / Dock 51 / 边距 11 / 行高 53-54 / 最小热区 43 / 字阶 28·24·20·16·14·12。

## 目录

```
novum-pivot-os/
├─ boards/v1_s3/board.json        板级描述（引脚、屏、触摸、音频、电源、存储）
├─ boards/v1_s3/peripheral.json   PAL 外设挂载表（Dock / 传感器）
├─ ui/                            与平台无关的界面层（LVGL 9，只在 320×480 原生坐标里画）
│  ├─ ui_theme.c                  运行时调色板（dark / light）+ 18 种矢量图标 + 开关/标签工具
│  ├─ ui_shell.c                  状态栏（活时钟）/ 导航栏 / 内容区 / Dock + 6 层路由栈
│  ├─ ui_launcher.c               桌面分页：page1 12 宫格 + 天气挂件，page2 已装应用 + 保留位
│  ├─ ui_i18n.c / .h              中英双语表 + np_t()，默认中文，设置页可切换
│  ├─ fonts/np_font_{12..28}.c    Noto Sans SC 子集（ASCII + 302 汉字，bpp4，带 Montserrat 符号回退）
│  ├─ ui_selftest.c               自检套件：纯逻辑 + 真实控件点击（127 项，含双语与商店用例）
│  ├─ core.h / core/              纯 C 逻辑内核，不依赖 LVGL，可单独测
│  │  ├─ np_calc.c                计算器状态机（四则、%、退格、小数点、错误态）
│  │  ├─ np_conv.c                单位换算（长度 7 / 质量 6 / 温度 3）
│  │  ├─ np_todo.c                待办模型
│  │  ├─ np_store.c               商店目录与安装状态
│  │  ├─ np_vm.c                  内置 Lua 沙箱（第三方脚本应用）
│  │  ├─ np_pkg.c                 .pva 目录扫描 / 安装 / 卸载
│  │  ├─ np_pomo.c                番茄钟状态机（25/5/15，4 轮进长休息）
│  │  ├─ np_snake.c               贪吃蛇逻辑（16×18 网格、加速、碰撞）
│  │  ├─ np_reader.c              UTF-8 分页阅读（汉字 1 格 / ASCII 半格）
│  │  └─ np_time.c                时间格式化 + 月历数学
│  └─ apps/                       19 个界面（含商店列表与详情页）
│     ├─ apps.c                   Notes / Calculator / Settings / About / Weather / Clock / Timer / Files / Music / Store / AI
│     ├─ app_todo.c               To-Do
│     ├─ app_calendar.c           日历（月历 + 今日卡）
│     ├─ app_stopwatch.c          秒表（商店可装）
│     └─ app_conv.c               单位换算（商店可装）
├─ firmware/                      ESP-IDF 工程
│  ├─ main/main.c                 启动顺序：NVS → board.json → 屏 → 触摸 → PMIC → 音频 → LVGL → UI
│  ├─ main/board_profile.c        cJSON 解析内嵌 board.json，固件里不写死任何引脚
│  ├─ main/bsp/lcd_st7796.c       i80 总线 + DMA 完成信号量 + 厂商初始化序列 + 背光 PWM
│  ├─ main/bsp/touch_gt911.c      GT911 轮询 + LVGL 输入设备
│  ├─ main/bsp/audio_es8311.c     ES8311 I2S 通道（静音待音频服务）
│  ├─ main/bsp/pmic_axp2101.c     AXP2101 轨使能（桩，待实板核）
│  ├─ main/lvgl_port.c            LVGL 9 双 PSRAM 缓冲，40 行带状刷新
│  └─ components/np_ui/           把 ui/ + ui/core/ 编成 IDF 组件
├─ sim/                           桌面模拟器：无需硬件即可渲染真实 LVGL 画面
└─ shots/                         32 张 320×480 截图（含 3 张英文界面）+ contact_sheet.png 拼图
```

## 仓库与在线预览

| 入口 | 地址 |
|---|---|
| 仓库 | https://gitee.com/mr-zhang37309651/novum-pivot-os |
| 设计手册（仓库内单文件） | `manual-v1.9.html` |
| 网页预览（落地页 + 手册 + 截图） | https://gicp.fun/s/febjvx |
| 设计手册（公网免登，单文件） | https://gicp.fun/s/jzgkwo/ |
| 界面总览 | `shots/contact_sheet.png` |

仓库根目录的 `index.html` 是落地页，`manual-v1.9.html` 是设计手册单文件；
Gitee Pages 开启后（仓库 → 服务 → Gitee Pages → 部署 `main` 分支）即为站点首页。

## 快速开始

**1) 先跑自检（不需要板子）**

```bash
git clone --depth 1 --branch v9.2.2 https://github.com/lvgl/lvgl.git third_party/lvgl
./sim/build.sh                 # 或 ./sim/build.sh /path/to/lvgl
./sim/out/np_sim --test        # 127 项自检，末行 ALL GREEN 才算过
```

`--test` 覆盖：计算器 13 例（含 `0.1+0.2=0.3`、除零、11 位截断）、换算 7 例、待办、商店、
时间与月历（2026-12 / 2024-02 闰年 / 2026-02）、秒表格式化、路由与双主题，以及一组**真实交互**：
用合成指针逐屏点真实控件（7+8=、+ 新建笔记、勾选待办、1 分钟预设、商店获取→第 2 页出现图标、
设置里切主题两趟、设置里切中英双语两趟、Music 播放/暂停），最后 15 屏全建全退，验证没有野指针。

**2) 看界面**

```bash
./sim/out/np_sim shots         # 导出 shots/*.bmp（32 张 320×480）
./tools/gen_fonts.sh /path/to/NotoSansSC.otf   # 改了中文文案后重生成字库（否则新字变方框）
python3 tools/contact_sheet.py shots/contact_sheet.png
```

**3) 上板（ESP-IDF 5.1+）**

```bash
cd firmware
idf.py set-target esp32s3
idf.py build flash monitor
```

## 当前状态

| 项 | 状态 |
|---|---|
| 320×480 界面语言（15 屏 + 双主题） | 模拟器逐屏跑通并截图 |
| 中英双语（默认中文，设置页切换） | 完成：词表 + 字库 + 日期/日历本地化 + 3 张英文截图 |
| 应用商店 V2 | 完成：10 条目录、5 个分类、详情页、安装/卸载、状态导出导入、`.pva` manifest 校验 |
| 新增应用 | 番茄钟 / 贪吃蛇 / 阅读器 / 画板，逻辑内核纯 C 且全部有自检 |
| 第三方脚本应用 | 内置 Lua 5.4 沙箱（192 KB 内存上限、40 万步预算、无 io/os），3 个示例包 |
| 桌面分页 / 路由 / Dock / 活时钟 | 完成，全部按钮有回调 |
| 逻辑内核（计算器 / 换算 / 待办 / 商店 / 时间） | 完成，纯 C 可测 |
| 自检 | 127 项全绿（含真实控件点击、双语、商店安装/卸载、脚本沙箱对抗用例） |
| ST7796U i80 驱动 | 已写，DMA 完成回调 + 字节交换；待实板校验时序（偏色先降 pclk 到 30 MHz） |
| GT911 触摸 | 已写，待实板校验坐标方向 |
| AXP2101 / ES8311 | 桩，下一版接电源服务与音频服务 |
| 应用包（.pva）真加载 | 完成：内置 Lua 5.4 沙箱，脚本返回 UI 树，扫描/安装/卸载/权限/资源上限全通，见 docs/scripting.md |

> 说明：本仓库固件侧只做过 `-Wall -Wextra` 语法级检查（用 IDF 桩头文件），
> 真实编译与上板需要 ESP-IDF 工具链，属于下一步。

详细说明：`docs/architecture.md`、`docs/store.md`、`docs/scripting.md`、`docs/build.md`、`docs/pinmap.md`、`docs/roadmap.md`。
