# 架构（第一版落地范围）

设计手册里的八层是目标形态；这一版只落地能上板验证的三层，其余先留契约。

```
应用层 ui/apps/ —— 15 个界面（编译进固件）
  ↓
逻辑内核 ui/core/ —— 计算器 / 换算 / 待办 / 商店 / 时间，纯 C，不含 LVGL
  ↓
UI 壳层 ui/ —— 主题调色板 / 状态栏 / 导航 / Dock / 路由，只认 320×480 原生坐标
  ↓
平台层 firmware/main —— board.json → BSP → LVGL 端口
```

**为什么要单独一层 `ui/core/`**：把「算得对不对」和「画得对不对」拆开。核心层不认识 LVGL，
所以能在模拟器里用纯 C 一秒跑完几十条断言；界面层只负责把内核的状态搬到屏幕上。
`ui_selftest.c` 再往上加一层——用合成指针去点真实控件，验证回调真的接上了。

**主题是运行时的**：调色板 `np_pal_t g_pal` 不是编译期宏，`np_theme_set(true/false)` 换一整套值后
`ui_rebuild()` 从路由栈顶重画，所以浅色主题不需要两套界面代码。新增一处颜色时，
只加 `g_pal` 字段，别在应用里写死十六进制。

**为什么先这样切**：界面的最大风险是“设计稿好看、上板发灰、字挤在一起”。把 `ui/` 做成
不含任何 ESP 头文件的纯 LVGL 代码，就能在电脑上逐屏渲染出真实像素（就是 `shots/`），
再原样编进固件——模拟器与实板看到的是同一份绘制代码。

**启动顺序**：`app_main` → NVS → `board.json` → 屏 → PMIC → 音频 → 触摸 → LVGL → `ui_init()`。
任何一步失败都停在日志里，不静默降级。

**内存口径（预算，非实测）**：
- 两片 320×40×2 B 绘制缓冲 = 50 KB，放 PSRAM
- LVGL 堆 96 KB（`lv_conf.h`），字体只保留 12/14/16/20/24/28 六档
- 应用层无动态包加载，代码全在 flash，PSRAM 余量留给下一版的应用包解释器

**下一步的边界**：`.pva` 包（JSON 描述界面）与商店安装是第 3 个交付点；
在那之前不引入任何动态内存里的脚本运行时，避免把首版稳定性赌在没验证过的解释器上。

## 多语言（i18n）

界面文案不写死在调用点：所有可见字符串以**英文原文为键**，经 `np_t()` 查表
（`ui/ui_i18n.c` 的 `TBL[]`）返回当前语言文本，默认 `NP_LANG_ZH`（中文）。

- 覆盖层面：`np_label()` / `np_btn()` 内部已调用 `np_t()`，所以 `np_sect / np_row / np_pill /
  np_lbl_fill` 全部自动翻译；导航标题在入栈时存英文原文，`render_depth()` 出栈时再翻译，
  切换语言后 `ui_rebuild()` 重新入栈即可整屏换语言。
- 格式化串同样入表（如 `"%d left"` → `"剩 %d 项"`），调用点写成
  `snprintf(buf, sizeof buf, np_t("%d left"), n)`。
- 日期与月历由 `core/np_time.c` 与 `app_calendar.c` 按语言分支：中文 `12月24日 周四` /
  `2026 年 12 月` / 表头 `一二三四五六日`；英文 `THU / 24 DEC 2026` / `DECEMBER 2026`。
- 字库：Montserrat 无 CJK，故用 `tools/gen_fonts.sh` 从 Noto Sans SC 抽出
  **ASCII + 302 个实际用到的汉字**，生成 12/14/16/20/24/28 六档 `bpp4` 字体
  （`ui/fonts/np_font_*.c`）；`ui_theme.c` 里复制一份运行时可写字体并把 `fallback`
  指向同号 Montserrat，以保证 `LV_SYMBOL_*` 图标照常显示。
  **新增中文文案后必须重跑 `./tools/gen_fonts.sh`**，否则新汉字会渲染成方框。
- 切换入口：设置 → 语言 → 界面语言（中文 / English），切换后整屏重建，无需重启。


## 应用商店与应用层（V2）

商店不再写死在界面里：`ui/core/np_store.c` 的 `CAT[]` 是目录唯一来源，
界面（列表 + 详情页）、桌面第 2 页、文件页的 `/apps` 视图都读同一份数据。

- **分类**：`NP_CAT_ALL / FOCUS / TOOL / GAME / SYSTEM`，`np_store_category_count/at()` 负责过滤。
- **安装状态**：`np_store_install / uninstall / toggle / installed`，系统应用（`NP_PKG_BUILTIN`）不可卸载。
- **持久化**：`np_store_export()` 输出 `"pomo,reader"` 一行 CSV，`np_store_import()` 读回；
  设备上写 NVS，模拟器留内存。出厂恢复 = `np_store_reset()`。
- **`.pva` 包**：ESP32 无 ELF 装载器，所以包是「声明 + 数据」，`manifest.json` 只要
  `id / name / version` 三键齐全即视为有效（`np_store_manifest_valid/get` 已实现且可测），
  `entry` 指向固件内置 renderer。详见 `docs/store.md`。
- **新增应用四件套**：`core/np_xxx.c`（纯逻辑）→ `apps/app_xxx.c`（界面）→ `CAT[]` + `builder_for()`
  → `ui_launcher.c` 的 `PKG_TILES[]`；文案进 `ui_i18n.c` 后跑 `tools/gen_fonts.sh`。

新增内核：`np_pomo.c`（番茄钟状态机）、`np_snake.c`（16×18 网格、加速与碰撞）、
`np_reader.c`（UTF-8 分页）。三者都不 include LVGL，自检里各有 5–9 条用例。


## 脚本运行时（第三方应用）

`ui/core/np_vm.c` 内置 Lua 5.4（`third_party/lua`，MIT），为每个应用开一个独立 `lua_State`：

- **内存**：自定义 allocator + 192 KB 硬上限，超限是普通 Lua 错误，界面转错误卡，不重启。
- **CPU**：`lua_sethook` 每 1000 条指令计数，单次入口 40 万步；`while true do end` 会被掐断。
- **能力**：只暴露 `np.*`（`log/now/every/refresh/store` + `np.ui` 节点构造器）；
  `io os package debug load dofile require collectgarbage print` 全部移除。
  `np.store` 需要 manifest 里的 `"perm": ["store"]`。
- **界面**：脚本不碰控件，`view()` 返回节点 table，C 侧展开成 `np_node_t[]`（72 节点上限），
  `apps/app_script.c` 把它映射成 LVGL 控件；点击带 `action` 的节点 → `on_action(name)` → 重画。
- **重画**：`np.refresh()` / `np.every` 定时器 / 点击都会置 dirty，宿主用 `lv_async_call` 延迟到
  事件循环外重建，避免在事件回调里删除正在处理的对象。
- **包管理**：`ui/core/np_pkg.c` 扫 `samples/pva`（模拟器）或 `/sdcard/pva`（设备），
  安装 = 复制到 `/data/apps/<id>`，卸载 = 删目录；商店把扫到的包并入目录，带 `NP_PKG_SCRIPT` 标记。
