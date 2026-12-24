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

## .pva 应用包格式（D3 落地）

ESP32 上没有 ELF 动态装载，所以 `.pva` **不是原生代码包**，而是「声明 + 数据」包：
固件内置渲染器（renderer），包负责声明用哪个渲染器、带什么数据。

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

- 安装器启动时扫 `/sdcard/pva/*/manifest.json`，校验 `id` / `name` / `version` 三键齐全，
  通过则把目录挪到 `/data/apps/<id>/` 并写 NVS 的 `installed` 行。
- `entry` 指向固件里的 renderer id；未知 entry 只登记不显示，避免装了打不开。
- 校验与解析已经实现且可测：`np_store_manifest_valid()` / `np_store_manifest_get()`，
  不引入 JSON 解析器（不占 RAM，也没有递归深度问题）。

## 新增一个应用要改哪里

1. 逻辑写进 `ui/core/np_xxx.c`（纯 C，不 include LVGL），在 `ui/core.h` 声明，在 `ui_selftest.c` 加用例。
2. 界面写进 `ui/apps/app_xxx.c`，函数签名 `void app_xxx(lv_obj_t *c)`，在 `ui/ui.h` 声明。
3. 商店目录加一条 `CAT[]` 记录；`builder_for(id)` 加一行映射；`ui_launcher.c` 的 `PKG_TILES[]` 加一行（决定桌面图标与入口）。
4. 文案进 `ui/ui_i18n.c` 的 `TBL[]`，然后 `./tools/gen_fonts.sh` 重生成字库。
5. `./sim/build.sh third_party/lvgl && ./sim/out/np_sim --test`，全绿后 `./sim/out/np_sim shots` 出图。

## 本次新增的四个应用

| 应用 | 内核 | 关键行为 |
|---|---|---|
| 番茄钟 | `core/np_pomo.c` | 25/5/15 分钟三阶段；每 4 个专注进长休息；完成数累计；可跳过、可重置；弧线进度 |
| 贪吃蛇 | `core/np_snake.c` | 16×18 网格；禁止 180° 反向；吃食 +10 分并加速（320ms → 90ms 下限）；撞墙/撞己结束 |
| 阅读器 | `core/np_reader.c` | UTF-8 分页（汉字按 1 格、ASCII 按半格折算）；三档字号；页码与百分比 |
| 画板 | 仅界面 | 298×252 画布，三色墨水 + 橡皮 + 清空，按下/拖动采样连线 |

注意：画布是 ARGB8888，约占 300 KB，模拟器 `LV_MEM_SIZE` 因此提到 2 MB；
真机上这块走 PSRAM（8 MB octal），不需要改 tlsf 池。
