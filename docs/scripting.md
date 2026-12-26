# 脚本应用：给 Novum Pivot OS 写第三方 App

现在 `.pva` 包**真的能跑任意应用**了：固件里内置了一个 Lua 5.4 解释器（`ui/core/np_vm.c`），
包里的 `main.lua` 在沙箱里跑，界面用「返回一棵 UI 树」的方式声明，固件负责渲染。
第三方作者不需要编译器、不需要烧固件、不接触任何原生指针。

## 一个包长什么样

```
/sdcard/pva/<任意目录名>/
├─ manifest.json     必需
└─ main.lua          必需（entry 指向的文件）
```

`manifest.json`（扁平对象，安装器只认这几个键）：

```json
{
  "id": "dice",
  "name": "Dice",
  "version": "1.0.0",
  "category": "game",
  "icon": "game",
  "desc": "Roll one to three dice, keep the history.",
  "entry": "script:main.lua",
  "perm": ["store"]
}
```

| 键 | 说明 |
|---|---|
| `id` | 唯一，安装目录为 `/data/apps/<id>/` |
| `name` | 显示名，商店与导航栏用 |
| `version` | 版本号，商店显示 `v1.0.0` |
| `category` | `focus` / `tool` / `game` / `system`，决定商店分类 |
| `icon` | 图标 token：`note calc music game weather files device camera clock settings store ai timer about todo calendar stopwatch convert pomo book sketch` |
| `entry` | `script:<文件名>`，目前只支持 Lua 脚本 |
| `perm` | 能力清单，见「权限」 |

放进 `/sdcard/pva/` 后，商店列表底部的「第三方应用 / .pva」会直接出现它（重启后扫描；
模拟器里读 `sdcard/pva/`），点「获取」把目录复制到 `/data/apps/<id>/` 即安装，点「卸载」删掉。

## main.lua 的四个入口

```lua
function view()          -- 必需：返回一棵 UI 树
function on_action(a)    -- 可选：按钮/行的 action 字符串会送到这里
np.every(ms, fn)         -- 可选：定时器，fn 到点执行
np.refresh()             -- 可选：告诉固件重画（view 会被重新调用）
```

脚本加载时会执行一次文件顶层，适合读持久化状态、算初始值。

## UI 树

节点都是 table，用 `np.ui.<kind>{...}` 造出来。嵌套用 `children = {...}`。

```lua
function view()
  return np.ui.frame{ children = {
    np.ui.sect{ text = "骰子" },
    np.ui.card{ children = {
      np.ui.label{ text = "6", size = 28, align = "center", color = "acc" },
      np.ui.kv{ label = "掷了几次", value = "12" },
    } },
    np.ui.btn{ text = "掷骰子", action = "roll", primary = true },
    np.ui.row{ text = "历史", sub = "最近 5 次", action = "hist" },
    np.ui.arc{ value = 40, size = 150, text = "4s", sub = "吸气" },
    np.ui.pill{ text = "新", color = "ok" },
    np.ui.grid{ cols = 3, children = { ... } },
    np.ui.space{ size = 12 },
    np.ui.icon{ icon = "dice", size = 46 },
  } }
end
```

| kind | 字段 | 变成什么 |
|---|---|---|
| `frame` | `children` | 透明纵向容器（根节点用它） |
| `card` | `children` | 圆角面板卡片，纵向排列 |
| `row` | `text` `sub` `action` | 列表行，有 action 时右侧出现箭头并可点 |
| `label` | `text` `size`(12/14/16/20/24/28) `color` `align`(left/center/right) | 自动换行文本 |
| `h1` | `text` | 大标题 |
| `sect` | `text` | 小节标题（灰色小字） |
| `btn` | `text` `action` `primary` | 通栏按钮，primary 为填充色 |
| `pill` | `text` `color` | 小标签 |
| `kv` | `label` `value` `color` | 左右两列一行 |
| `arc` | `value`(0-100) `size` `text` `sub` | 圆环进度 + 中心大字 |
| `grid` | `cols` `children` | 横向自动换行栅格 |
| `space` | `size` | 空白 |
| `icon` | `icon` `size` | 程序化图标 |

颜色 token：`t1` 主文字 / `t2` 次文字 / `t3` 弱文字 / `acc` 强调 / `ok` `warn` `err` `info`。

## 能用的 API

| API | 作用 |
|---|---|
| `np.log(...)` | 打到串口日志（调试用） |
| `np.now()` | Unix 秒 |
| `np.every(ms, fn)` | 定时器，最多 6 个，最小 100 ms |
| `np.refresh()` | 请求重画 |
| `np.store.get(key)` / `np.store.set(key, value)` | 每应用独立 KV（最多 12 键，值 48 字节），需要 `store` 权限 |

Lua 标准库：`string` `table` `math` `utf8` `coroutine`。**没有** `io` `os` `package` `debug`
`load` `dofile` `require` `collectgarbage` `print`（用 `np.log` 代替）。

## 沙箱与资源上限

| 约束 | 值 | 超了会怎样 |
|---|---|---|
| 单应用内存 | 192 KB（自定义 allocator 记账） | `not enough memory`，退到错误页 |
| 单次入口步数 | 40 万条指令（`lua_sethook` 计数） | `script ran too long`，退到错误页 |
| 定时器 | 6 个 | 多注册的忽略 |
| 嵌套深度 | UI 树 8 层、72 个节点 | 多出的截断 |
| 文本 | 单节点 80 字节（按 UTF-8 边界截断） | 截断 |

出错不会死机：`view()` 抛错时，屏幕显示「应用运行出错」+ 具体消息，返回键照常可用。
`np_vm_close()` 在离开应用时调用，整个 `lua_State` 释放，不残留堆。

## 图标与字体的边界（务必知道）

字体是**离线生成的子集**（`tools/gen_fonts.sh` 扫 `ui/**/*.c`、`sdcard/pva/**/*.lua`、`docs/**/*.md`
里的汉字，共 690 个字形，六个字号共 5.4 MB）。所以：

- 你写的新汉字如果不在子集里，屏上会是方框。
- 修法：把文案写进包，然后重跑 `./tools/gen_fonts.sh /tmp/NotoSansSC-Regular.otf` 重新打包固件——
  这是当前唯一口径，因为 16 MB flash 装不下完整 CJK 字库（全字库 20k 字形约 30 MB）。
- 纯英文界面不受影响。

## 随包示例（`sdcard/pva/`，共 23 个）

### 三个教学样例

| 包 | 演示了什么 | 行数 |
|---|---|---|
| `dice` | 按钮、随机数、`np.store` 持久化、栅格按钮 | ~85 |
| `breathe` | `np.every` 定时器、逐秒重绘、`arc` 进度环 | ~50 |
| `minitodo` | 动态列表、字符串键值、状态机（空位→填示例→完成） | ~70 |

### 21 个上架应用（同时作为「内存卡应用生态」的样本）

| 分类 | 包 |
|---|---|
| game | `tictactoe` 井字棋、`guess` 猜数字、`coin` 抛硬币、`picker` 随机点名 |
| focus | `countdown` 倒计时、`metronome` 节拍器、`flashcard` 记忆卡、`habit` 习惯打卡、`mathdrill` 口算练习 |
| tool | `worldclock` 世界时钟、`passgen` 随机密码、`wordcount` 文本统计、`bases` 进制转换、`checklist` 清单、`budget` 记账本、`splitbill` 分账、`bmi` 健康指数、`currency` 汇率换算、`anniversary` 纪念日、`water` 喝水打卡、`ikuai` 爱快仪表 |

每个 `btn` 的 `action` 会被宿主抄进控件 user_data，点击时原样交给 `on_action`；
`ui_selftest.c` 的「script buttons」三条断言覆盖这条链路（含点 tab 换页）。

这 21 个包全部只用沙箱允许的 node（`frame/card/row/label/h1/sect/btn/pill/kv/arc/space/grid/icon`），
没有任何外部依赖：清单写在 `manifest.json`，界面逻辑写在 `main.lua`，可直接拷到 TF 卡使用。

`./sim/out/np_sim --test` 里有 13 条针对包管理、VM 与沙箱的断言，包括「死循环被步数预算掐断」
和「内存超额干净报错」两个对抗用例。
