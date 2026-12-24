#include "ui_i18n.h"
#include <string.h>

static np_lang_t s_lang = NP_LANG_ZH;

void      np_lang_set(np_lang_t l) { s_lang = (l == NP_LANG_EN) ? NP_LANG_EN : NP_LANG_ZH; }
np_lang_t np_lang_get(void) { return s_lang; }
bool      np_is_zh(void) { return s_lang == NP_LANG_ZH; }
const char *np_lang_name(void) { return np_is_zh() ? "中文" : "English"; }

typedef struct { const char *en; const char *zh; } entry_t;

static const entry_t TBL[] = {
    /* ---- app + tile names ---- */
    { "Notes", "笔记" },
    { "Calculator", "计算器" },
    { "To-Do", "待办" },
    { "Calendar", "日历" },
    { "Weather", "天气" },
    { "Clock", "时钟" },
    { "Timer", "计时器" },
    { "Music", "音乐" },
    { "Files", "文件" },
    { "Settings", "设置" },
    { "Store", "商店" },
    { "AI", "助手" },
    { "About device", "关于设备" },
    { "Stopwatch", "秒表" },
    { "Unit converter", "单位换算" },
    { "Note", "笔记" },
    { "Games", "游戏" },
    { "Devices", "设备" },
    { "Camera", "相机" },
    { "Network", "网络" },
    { "Peripherals", "外设" },
    { "Storage", "存储" },

    /* ---- sections ---- */
    { "YOUR APPS", "我的应用" },
    { "RESERVED SLOTS", "预留位置" },
    { "INSTALLED + RESERVED", "已安装 / 预留" },
    { "FEATURED", "精选" },
    { "LOCAL PACKAGES / .pva", "本地应用包 / .pva" },
    { "DISPLAY & THEME", "显示与主题" },
    { "CONNECTIVITY", "网络连接" },
    { "HARDWARE", "硬件" },
    { "SYSTEM", "系统" },
    { "RUNTIME", "运行状态" },
    { "LANGUAGE", "语言" },
    { "ALARMS", "闹钟" },
    { "MOUNTS", "挂载点" },
    { "NEXT 3 DAYS", "未来三天" },
    { "PLAYLIST / 3 LOCAL TRACKS", "播放列表 / 3 首本地曲目" },
    { "LAPS", "计圈" },
    { "ON THE BUS", "总线设备" },
    { "SUGGESTED", "试试这些" },
    { "EMPTY SLOTS", "空槽位" },

    /* ---- buttons ---- */
    { "Start", "开始" },
    { "Start / pause", "开始 / 暂停" },
    { "Reset", "重置" },
    { "Lap", "计圈" },
    { "Backspace", "退格" },
    { "GET", "获取" },
    { "OPEN", "打开" },
    { "Launch", "打开" },
    { "OK", "好" },
    { "Stop", "停止" },
    { "PLAY", "播放" },
    { "PAUSE", "暂停" },
    { "+  New note", "新建笔记" },
    { "+  Add task", "添加待办" },
    { "Get more in Store", "去商店获取" },
    { "Open the store", "打开商店" },
    { "unit", "单位" },
    { "Length", "长度" },
    { "Mass", "质量" },
    { "Converter", "换算器" },
    { "INTERNAL FLASH / 2.1 OF 4.0 MB", "内部 FLASH / 已用 2.1 / 共 4.0 MB" },
    { "Temp", "温度" },
    { "Today", "今天" },

    /* ---- home / shelf ---- */
    { "Shelf is empty", "书架还是空的" },
    { "Apps you install from the Store appear here, "
      "next to the reserved slots below.",
      "从商店装好的应用会出现在这里，下面一排是预留位置。" },
    { "Swipe right / tap the dots to go back", "右滑或点圆点返回" },
    { "Not installed", "未安装" },
    { "Reserved slot. This module ships in a later drop.", "预留位置，该模块将在后续版本提供。" },
    { "Chengdu  12°", "成都 12°" },

    /* ---- notes ---- */
    { "All notes", "全部笔记" },
    { "24 Dec / tap to open", "12月24日 / 点击打开" },
    { "24 Dec / note body stored in /data/notes", "12月24日 / 正文存于 /data/notes" },
    { "Bring-up / first power", "首次上电" },
    { "Panel timing notes", "屏时序记录" },
    { "Peripheral list v1", "外设清单 v1" },

    /* ---- to-do ---- */
    { "%d left", "剩 %d 项" },
    { "New task %d", "新任务 %d" },
    { "Untitled note %d", "未命名笔记 %d" },
    { "Flash the V1 board", "烧写 V1 板子" },
    { "Calibrate GT911 rotation", "校准 GT911 方向" },
    { "Write the D2 roadmap", "写 D2 路线图" },
    { "Order the 3.5 inch panels", "下单 3.5 寸屏" },

    /* ---- calendar ---- */
    { "No events today / calendar reads the system clock", "今天没有日程 / 日历读取系统时间" },
    { "No events today", "今天没有日程" },

    /* ---- timer / stopwatch ---- */
    { "1 min", "1 分钟" },
    { "5 min", "5 分钟" },
    { "10 min", "10 分钟" },
    { "25 min", "25 分钟" },
    { "Ready", "就绪" },
    { "No laps yet", "还没有计圈" },

    /* ---- converter ---- */
    { "Tap a unit chip to cycle units. Values convert live.", "点单位切换，结果实时换算。" },

    /* ---- store ---- */
    { "System / 24 KB", "系统 / 24 KB" },
    { "System / 31 KB", "系统 / 31 KB" },
    { "System / 40 KB", "系统 / 40 KB" },
    { "Utility / 18 KB", "工具 / 18 KB" },
    { "Utility / 22 KB", "工具 / 22 KB" },
    { "Drop a .pva into /apps and it installs on next boot (D3).",
      "把 .pva 放进 /apps，下次启动即安装（D3）。" },

    /* ---- settings ---- */
    { "Light theme", "浅色主题" },
    { "Paper / soft shadows", "纸感 / 柔和阴影" },
    { "Dark / standard size", "深色 / 标准字号" },
    { "Language", "语言" },
    { "Interface language", "界面语言" },
    { "Novum Pivot-5G / connected", "Novum Pivot-5G / 已连接" },
    { "3 modules / 4.6 mA", "3 个模块 / 4.6 mA" },
    { "2.1 / 4.0 MB / SD ready", "2.1 / 4.0 MB / SD 就绪" },
    { "V1 / ESP32-S3 / 3.5\"", "V1 / ESP32-S3 / 3.5 寸" },

    /* ---- network / peripherals / storage pages ---- */
    { "studio-2.4G", "studio-2.4G" },
    { "Auto-join / last used 2 d ago", "自动连接 / 2 天前使用" },
    { "Saved / out of range", "已保存 / 超出范围" },
    { "Connected / -52 dBm / WPA2", "已连接 / -52 dBm / WPA2" },
    { "Wi-Fi credential storage arrives with the settings service (D2).",
      "Wi-Fi 凭据存储随设置服务一起提供（D2）。" },
    { "0x44 / temp + RH / 1.2 mA", "0x44 / 温度 + 湿度 / 1.2 mA" },
    { "0x5D / touch / 0.9 mA", "0x5D / 触摸 / 0.9 mA" },
    { "0x34 / PMIC / gauge", "0x34 / 电源管理 / 电量计" },
    { "OLED slot / idle", "OLED 槽 / 空闲" },
    { "Dual MEMS / muted", "双 MEMS / 已静音" },
    { "I2S mic", "I2S 麦克风" },
    { "littlefs / mounted", "littlefs / 已挂载" },
    { "FAT / mounted", "FAT / 已挂载" },
    { "not mounted", "未挂载" },
    { "OTA slots 4 MB each / littlefs 6 MB / apps 1.75 MB",
      "OTA 各 4 MB / littlefs 6 MB / 应用 1.75 MB" },
    { "Internal flash  2.1 / 4.0 MB", "内部 flash  2.1 / 4.0 MB" },
    { "5 packages / 1.2 MB", "5 个包 / 1.2 MB" },
    { "3 files / 2.4 KB", "3 个文件 / 2.4 KB" },
    { "2 files / 18 KB", "2 个文件 / 18 KB" },
    { "SD CARD / NOT MOUNTED", "SD 卡 / 未挂载" },
    { "Insert a microSD card", "插入 microSD 卡" },
    { "SDIO 1-bit / hot-plug ready", "SDIO 1 位 / 支持热插拔" },

    /* ---- weather ---- */
    { "Chengdu / Qingyang", "成都 / 青羊" },
    { "Cloudy / feels 10° / 72% RH", "多云 / 体感 10° / 湿度 72%" },
    { "SAMPLE", "示例" },
    { "Static sample until the HTTP fetch service ships.", "联网服务上线前为固定示例数据。" },
    { "Cloudy", "多云" },
    { "Light rain", "小雨" },
    { "Overcast", "阴" },
    { "Sunny", "晴" },

    /* ---- clock / music / AI / about ---- */
    { "Local / UTC+8", "本地 / UTC+8" },
    { "06:30  Weekdays", "06:30  工作日" },
    { "22:30  Daily", "22:30  每天" },
    { "Weekdays", "工作日" },
    { "Daily", "每天" },
    { "Alarms write to NVS once the settings service lands.", "设置服务上线后闹钟写入 NVS。" },
    { "Boot sequence", "启动序列" },
    { "Tea room", "茶馆" },
    { "Free RTOS heap", "空闲堆" },
    { "PSRAM used", "PSRAM 已用" },
    { "Uptime", "运行时长" },
    { "Night shift", "夜班" },
    /* ---- store v2 ---- */
    { "Pomodoro", "番茄钟" },
    { "Snake", "贪吃蛇" },
    { "Reader", "阅读器" },
    { "Sketch", "画板" },
    { "All", "全部" },
    { "Focus", "专注" },
    { "Tools", "工具" },
    { "System", "系统" },
    { "Install", "安装" },
    { "Remove", "卸载" },
    { "Open", "打开" },
    { "ALL APPS", "全部应用" },
    { "CATEGORY", "分类" },
    { "THIRD-PARTY / .PVA", "第三方应用 / .pva" },
    { "LOCAL PACKAGES / .pva", "本地应用包 / .pva" },
    { "Lua package / sandboxed / removable", "脚本包 / 沙箱运行 / 可卸载" },
    { "Package not installed", "未安装该应用" },
    { "Package failed to run", "应用运行出错" },
    { "Packages in /sdcard/pva show up here. Each one is a sandboxed Lua app with its own memory cap and step budget; no dynamic native code.",
      "放进 /sdcard/pva 的应用包会出现在这里。每个包都是沙箱里的 Lua 应用，各自有内存上限和步数预算，不加载原生代码。" },
    { "PACKAGE", "应用包" },
    { "Entry", "入口" },
    { "Install path", "安装路径" },
    { "System app / cannot be removed", "系统应用 / 不可卸载" },
    { "User package / removable", "用户应用 / 可卸载" },
    { "%d apps installed / %d KB used", "已安装 %d 个应用 / 占用 %d KB" },
    { "%d available to install", "还有 %d 个可安装" },
    { "Four-function calculator with percent, sign flip and 11-digit entry.",
      "四则计算器：百分号、正负翻转、11 位输入。" },
    { "Plain-text notes kept in /data/notes, newest first.",
      "纯文本笔记，存于 /data/notes，最新在前。" },
    { "Three-day outlook; sample data until the HTTP fetch service ships.",
      "未来三天预报；联网服务上线前为示例数据。" },
    { "Browse internal flash and microSD mounts, see free space.",
      "浏览内部 FLASH 与 microSD 挂载点，查看剩余空间。" },
    { "Millisecond stopwatch with five rolling laps.",
      "毫秒级秒表，保留最近 5 次计圈。" },
    { "Length, mass and temperature, live conversion while you type.",
      "长度、质量、温度，输入即换算。" },
    { "25/5 focus cycles with long breaks and a daily completion count.",
      "25/5 专注循环，长休息与当日完成计数。" },
    { "Classic 16x18 grid snake, D-pad or on-screen keys, score in session.",
      "经典 16x18 网格贪吃蛇，方向键或屏幕按键，本局计分。" },
    { "Paginated plain-text reader for books dropped into /sdcard/books.",
      "分页纯文本阅读器，读取 /sdcard/books 里的书。" },
    { "Finger sketching on a 320x300 canvas with three ink colours.",
      "320x300 画布手指作画，三种颜色。" },

    /* ---- pomodoro ---- */
    { "Pause", "暂停" },
    { "Skip", "跳过" },
    { "Short break", "短休息" },
    { "Long break", "长休息" },
    { "%d done today", "今日完成 %d 个" },
    { "FOCUS LENGTH", "专注时长" },
    { "SESSION", "本次统计" },
    { "Every 4 focus sessions earn a long break.", "每完成 4 个专注时段进入长休息。" },

    /* ---- snake ---- */
    { "Game over", "游戏结束" },
    { "Play again", "再来一局" },
    { "SCORE  000", "得分  000" },
    { "16 x 18", "16 x 18 网格" },

    /* ---- reader ---- */
    { "Pocket Notes / ch.1-3", "口袋笔记 / 第 1-3 章" },
    { "A-", "小" },
    { "A+", "大" },

    /* ---- sketch ---- */
    { "Canvas 298 x 300", "画布 298 x 300" },
    { "Finger / stylus", "手指 / 触控笔" },
    { "Erase", "橡皮" },
    { "Clear", "清空" },

    /* ---- round 3: dynamic labels ---- */
    { "Running", "计时中" },
    { "Paused", "已暂停" },
    { "Wake / gentle ramp", "唤醒 / 渐亮" },
    { "Night / dim to 5%", "夜间 / 降至 5%" },
    { "Thu 25", "25日 周四" },
    { "Fri 26", "26日 周五" },
    { "Sat 27", "27日 周六" },

    { "Now selected", "已选中" },
    { "Ask Novum", "问问 Novum" },
    { "Message...", "输入消息..." },
    { "Voice or text. Answers arrive from the configured gateway.",
      "语音或文字提问，答案来自已配置的网关。" },
    { "Summarise today's notes", "总结今天的笔记" },
    { "3 notes / quick", "3 条笔记 / 快速" },
    { "What modules are online?", "哪些模块在线？" },
    { "PAL query", "PAL 查询" },
    { "V1 / build 0.2.0 / 2026-12", "V1 / 版本 0.2.0 / 2026-12" },
    { "16 MB flash / 8 MB octal PSRAM", "16 MB flash / 8 MB 八线 PSRAM" },
    { "3.5\" 320x480 IPS / ST7796U i80", "3.5 寸 320x480 IPS / ST7796U 并口" },
};

const char *np_t(const char *en)
{
    if (!en || !en[0]) return en ? en : "";
    if (s_lang == NP_LANG_EN) return en;
    for (size_t i = 0; i < sizeof(TBL) / sizeof(TBL[0]); i++)
        if (!strcmp(TBL[i].en, en)) return TBL[i].zh;
    return en;
}
