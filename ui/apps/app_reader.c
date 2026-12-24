/** Reader: paginated plain-text reading with three type sizes. */
#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include <stdio.h>
#include <string.h>

/* Sample chapter ships with the system; on device this is /sdcard/books/*.txt */
static const char *SAMPLE =
    "第 一 章　开源掌上系统为什么要小\n\n"
    "掌上设备一旦变重，最先坏的不是电池，是习惯。\n"
    "一块 3.5 寸的屏幕、一颗 ESP32-S3、两千毫安时，"
    "重量不到两百克，可以一直放在外套口袋里，"
    "想起来就按亮，看完就走。\n\n"
    "这决定了它的软件必须开门见山："
    "不需要登录，不需要等应用商店转圈，"
    "点开一个图标，半秒内看到内容。\n"
    "所有动画都在 60 帧以内收尾，"
    "所有页面都在一屏之内说完一件事。\n\n"
    "Novum Pivot OS 把这个约束写在第一行："
    "原生 320 x 480，不做缩放，不做多分辨率适配，"
    "界面多层都是手写坐标与自绘图形。\n\n"
    "第 二 章　应用该有多小\n\n"
    "计算器 24 KB，秒表 18 KB，单位换算 22 KB。\n"
    "这不是压缩成绩，而是接口清晰的结果："
    "逻辑内核不依赖图形库，可以单独编译、单独测试，"
    "界面只负责把状态画出来。\n\n"
    "当每个应用都这样切分，"
    "换一块屏、换一颗芯片，只需要重写绘制，"
    "逻辑一行都不用改。\n\n"
    "第 三 章　关于慢\n\n"
    "小设备最大的优势是可以慢下来。\n"
    "番茄钟每二十五分钟提醒一次，"
    "闹钟只在需要的时候响，"
    "没有推送，没有红点，没有消息流。\n"
    "你打开它，是因为你想打开它。\n";

static int  g_page;
static int  g_font_px;
static char g_page_text[1400];

static lv_obj_t *rd_body, *rd_pct, *rd_page;

static int rd_pages(void) { return np_reader_pages(SAMPLE, g_font_px); }

static void rd_paint(void)
{
    /* seek to the start of the current page */
    int at = 0, pages = rd_pages();
    if (g_page >= pages) g_page = pages - 1;
    if (g_page < 0) g_page = 0;
    for (int i = 0; i < g_page; i++) {
        int next = np_reader_page(SAMPLE, at, g_font_px, g_page_text, sizeof(g_page_text), 0);
        if (next <= at) break;
        at = next;
    }
    np_reader_page(SAMPLE, at, g_font_px, g_page_text, sizeof(g_page_text), 0);

    if (rd_body && lv_obj_is_valid(rd_body)) lv_label_set_text(rd_body, g_page_text);
    if (rd_pct && lv_obj_is_valid(rd_pct)) {
        char b[16];
        snprintf(b, sizeof(b), "%d%%", np_reader_percent(g_page + 1, pages));
        lv_label_set_text(rd_pct, b);
    }
    if (rd_page && lv_obj_is_valid(rd_page)) {
        char b[24];
        snprintf(b, sizeof(b), "%d / %d", g_page + 1, pages);
        lv_label_set_text(rd_page, b);
    }
}

static void rd_prev_cb(lv_event_t *e) { LV_UNUSED(e); if (g_page > 0) { g_page--; rd_paint(); } }
static void rd_next_cb(lv_event_t *e) { LV_UNUSED(e); if (g_page + 1 < rd_pages()) { g_page++; rd_paint(); } }

static void rd_font_cb(lv_event_t *e)
{
    int px = (int)(intptr_t)lv_event_get_user_data(e);
    g_font_px = px;
    g_page = 0;
    const lv_font_t *f = px <= 12 ? NP_F_XS : (px <= 14 ? NP_F_S : NP_F_B);
    if (rd_body && lv_obj_is_valid(rd_body)) lv_obj_set_style_text_font(rd_body, f, 0);
    rd_paint();
}

void app_reader(lv_obj_t *c)
{
    if (!g_font_px) g_font_px = 14;

    lv_obj_t *head = np_box(c);
    lv_obj_set_size(head, lv_pct(100), 20);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    np_label(head, "Pocket Notes / ch.1-3", NP_F_XS, NP_C_T2);
    rd_pct = np_label(head, "0%", NP_F_XS, NP_C_ACC);

    lv_obj_t *page = np_card(c);
    lv_obj_set_size(page, lv_pct(100), 258);
    lv_obj_set_style_pad_all(page, 14, 0);
    rd_body = np_label(page, "", g_font_px <= 12 ? NP_F_XS : (g_font_px <= 14 ? NP_F_S : NP_F_B),
                       NP_C_T1);
    lv_obj_set_width(rd_body, lv_pct(100));
    lv_obj_set_style_text_line_space(rd_body, 2, 0);
    lv_label_set_long_mode(rd_body, LV_LABEL_LONG_WRAP);

    /* footer: page nav + type size */
    lv_obj_t *bar = np_box(c);
    lv_obj_set_size(bar, lv_pct(100), 38);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *prev = np_btn(bar, LV_SYMBOL_LEFT, false);
    lv_obj_set_size(prev, 46, 34);
    lv_obj_add_event_cb(prev, rd_prev_cb, LV_EVENT_CLICKED, NULL);

    rd_page = np_label(bar, "", NP_F_XS, NP_C_T2);

    lv_obj_t *next = np_btn(bar, LV_SYMBOL_RIGHT, false);
    lv_obj_set_size(next, 46, 34);
    lv_obj_add_event_cb(next, rd_next_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *sizes = np_box(c);
    lv_obj_set_size(sizes, lv_pct(100), 34);
    lv_obj_set_flex_flow(sizes, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(sizes, 6, 0);
    const int px[] = {12, 14, 16};
    const char *lab[] = {"A-", "A", "A+"};
    for (int i = 0; i < 3; i++) {
        lv_obj_t *b = np_btn(sizes, lab[i], false);
        lv_obj_set_flex_grow(b, 1);
        lv_obj_set_height(b, 32);
        lv_obj_add_event_cb(b, rd_font_cb, LV_EVENT_CLICKED, (void *)(intptr_t)px[i]);
    }

    rd_paint();
}
