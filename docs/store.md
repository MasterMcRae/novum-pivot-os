# 应用商店与应用包（Store v2 / .pva）

V2 把商店从「编译期写死的 5 条目录」做成一套**可扩展的应用目录 + 安装状态 + 应用包格式**：
界面只消费 `ui/core/np_store.c` 里的表，清单、安装、卸载、持久化都在纯 C 内核里，可单测。

## 目录表（catalog）

`ui/core/np_store.c` 的 `CAT[]` 是唯一事实来源，一条记录长这样：

```c
{ id, name(en), version, category, size_kb, icon, desc(en), flags, installed }
```

| 字段 | 说明 |
|---|---|
| `id` | 唯一标识，也是 `/data/apps/<id>` 的目录名与 `.pva` manifest 里的 `id` |
| `name` | 英文原文，界面统一走 `np_t()` 出中文；不要在这里写两种语言 |
| `version` | 语义化版本，详情页与文件页都会显示 `v1.0.0` |
| `category` | `NP_CAT_FOCUS / TOOL / GAME / SYSTEM`，商店顶部分类 chips 用它过滤 |
| `size_kb` | 安装体积，商店头部的「占用 KB」由已安装项求和 |
| `icon` | `NP_ICON_*`，图标在 `ui_theme.c` 里用矩形/圆环程序化画出来，不依赖图标字体 |
| `flags` | `NP_PKG_BUILTIN` = 系统应用（不可卸载）；`NP_PKG_UPDATE` 预留给 OTA |
| `installed` | 运行期状态，出厂时 builtin 为 true |

V1.x 现有 10 条：4 个系统应用（计算器 / 笔记 / 天气 / 文件）+ 6 个可安装应用
（秒表 / 单位换算 / 番茄钟 / 贪吃蛇 / 阅读器 / 画板）。

## 安装状态与持久化

```c
np_store_install("pomo");     // 装
np_store_uninstall("pomo");   // 卸（builtin 返回 false）
np_store_toggle("pomo");      // 装/卸一键切换
np_store_installed("pomo");   // 查询
np_store_total_installed();   // 已装总数（含系统应用）
np_store_disk_kb();           // 已占体积
```

状态不是靠文件系统，而是**一行 CSV**：

```c
char csv[128];
np_store_export(csv, sizeof(csv));   // "pomo,reader"
np_store_reset();                    // 恢复出厂（builtin 仍在）
np_store_import(csv);                // 开机时读回
```

设备上这行字符串写 NVS（`np_store` 命名空间，键 `installed`），模拟器里留在内存。
导出/导入是纯函数，自检里有一组 `export -> reset -> import` 往返用例。

## 界面行为

- **商店列表**：头部显示「已安装 N 个应用 / 占用 M KB」与「还有 K 个可安装」；
  五个分类 chips（全部 / 专注 / 工具 / 游戏 / 系统）；每行是图标 + 名称 + `v1.0.0 / 21 KB` + 动作按钮。
  动作按钮：系统应用与已安装项显示「打开」，未安装显示「获取」。列表可上下滚动。
- **详情页**：点任意一行进入。图标 + 名称 + `v版本 / 分类 / 体积`、简介、主按钮（安装 / 打开）、
  用户应用多一个「卸载」、底部是应用包信息（入口、安装路径、是否可卸载）。
- **安装 / 卸载后**：详情页原地重建，返回列表状态同步，桌面第 2 页的「我的应用」按目录状态自动增删。
- **桌面第 2 页**：不再写死 stopwatch/conv，而是遍历 `PKG_TILES[]` 与 `np_store_installed(id)`。

## .pva 应用包格式（已落地：Lua 沙箱）

完整的第三方应用能力已经接上：固件内置 Lua 5.4 解释器，包里的 `main.lua` 在沙箱里运行，
界面由脚本返回 UI 树、固件渲染。API、权限、资源上限见 **docs/scripting.md**。

ESP32 上没有 ELF 动态装载，所以 `.pva` 仍然**不是原生代码包**——但它是真应用，不是数据壳：
脚本能算、能存、能定时、能画。

```
/sdcard/pva/pomodoro/
├─ manifest.json        # 必须有
├─ icon.png             # 可选，缺省用 renderer 的内置图标
└─ data/…               # 可选，词库 / 预设 / 文本等
```

`manifest.json`（扁平对象，安装器只认四个键）：

```json
{
  "id": "pomo",
  "name": "Pomodoro",
  "version": "1.0.0",
  "entry": "native:pomodoro"
}
```

- 商店每次刷新都会扫 `/sdcard/pva/*/manifest.json`（`np_pkg_scan_src`），校验 `id` / `name` /
  `version` 齐全且 entry 指向的文件存在，通过就以「第三方应用 / .pva」分组列出来。
- 「获取」= 把目录复制到 `/data/apps/<id>/`（`np_pkg_install`），「卸载」= 删目录（`np_pkg_remove`）；
  安装状态就是文件是否存在，不需要额外记账。
- `entry` 形如 `script:main.lua`，运行时由 `np_vm_open()` 加载并沙箱执行。
- 校验与解析已经实现且可测：`np_store_manifest_valid()` / `np_store_manifest_get()`，
  不引入 JSON 解析器（不占 RAM，也没有递归深度问题）。

## 新增一个应用要改哪里

1. 逻辑写进 `ui/core/np_xxx.c`（纯 C，不 include LVGL），在 `ui/core.h` 声明，在 `ui_selftest.c` 加用例。
2. 界面写进 `ui/apps/app_xxx.c`，函数签名 `void app_xxx(lv_obj_t *c)`，在 `ui/ui.h` 声明。
3. 商店目录加一条 `CAT[]` 记录；`builder_for(id)` 加一行映射；`ui_launcher.c` 的 `PKG_TILES[]` 加一行（决定桌面图标与入口）。
4. 文案进 `ui/ui_i18n.c` 的 `TBL[]`，然后 `./tools/gen_fonts.sh` 重生成字库。
5. `./sim/build.sh third_party/lvgl && ./sim/out/np_sim --test`，全绿后 `./sim/out/np_sim shots` 出图。

## 内存卡上的第三方生态

`sdcard/pva/` 现在装 24 个包（3 个教学样例 + 21 个上架应用）。商店把它们和内置应用放在同一张
列表里，`DYN_MAX = 26` 是第三方包的上限（每包 `np_pkg_t` 约 364 B，26 个静态放进 RAM 而不是栈）。
扫描结果按「分类 → 名称」插入排序后再把 `app.id/name/version/desc` 指针指回自己的缓冲区，避免
结构体搬家后指针悬空。装入 `/data/apps/<id>/`，卸载删目录，桌面第 2 页在 12 格外再放一格
`N apps` 的商店入口，装了 20 个也不会「无处可去」。

## 本次新增的四个应用

| 应用 | 内核 | 关键行为 |
|---|---|---|
| 番茄钟 | `core/np_pomo.c` | 25/5/15 分钟三阶段；每 4 个专注进长休息；完成数累计；可跳过、可重置；弧线进度 |
| 贪吃蛇 | `core/np_snake.c` | 16×18 网格；禁止 180° 反向；吃食 +10 分并加速（320ms → 90ms 下限）；撞墙/撞己结束 |
| 阅读器 | `core/np_reader.c` | UTF-8 分页（汉字按 1 格、ASCII 按半格折算）；三档字号；页码与百分比 |
| 骰子（.pva） | `sdcard/pva/dice` | Lua 包：按钮 + 随机数 + 键值持久化 |
| 呼吸（.pva） | `sdcard/pva/breathe` | Lua 包：`np.every` 定时器 + 逐步重绘 + 圆弧 |
| 迷你待办（.pva） | `sdcard/pva/minitodo` | Lua 包：动态列表 + 字符串 KV |
| 画板 | 仅界面 | 298×252 画布，三色墨水 + 橡皮 + 清空，按下/拖动采样连线 |
| 爱快仪表（.pva） | `sdcard/pva/ikuai` | 从 iKuai Vision 固件移植：概览（单弧速率 + CPU/内存/终端/连接数 2×2 磁贴）、流量（双色 sparkline + 累计）、终端（在线列表）、系统（6 项 kv）；四个 tab 用 `action = "tab:xx"` 切换，1 秒随机游走刷新，底部标「演示数据」 |

注意：画布是 ARGB8888，约占 300 KB，模拟器 `LV_MEM_SIZE` 因此提到 2 MB；
真机上这块走 PSRAM（8 MB octal），不需要改 tlsf 池。
