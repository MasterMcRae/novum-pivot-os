#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include "ui_i18n.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static int g_y, g_m;         /* g_m: 1..12 */
static int g_today_y, g_today_m, g_today_d;


static void cal_shift(int delta)
{
    g_m += delta;
    if (g_m < 1) { g_m = 12; g_y--; }
    if (g_m > 12) { g_m = 1; g_y++; }
    ui_refresh();
}

static void prev_cb(lv_event_t *e) { LV_UNUSED(e); cal_shift(-1); }
static void next_cb(lv_event_t *e) { LV_UNUSED(e); cal_shift(1); }

static void nav_btn(lv_obj_t *p, const char *sym, lv_event_cb_t cb)
{
    lv_obj_t *b = lv_button_create(p);
    lv_obj_set_size(b, 34, 30);
    lv_obj_set_style_bg_opa(b, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, sym);
    lv_obj_set_style_text_font(l, NP_F_S, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(NP_C_T2), 0);
    lv_obj_center(l);
}

void app_calendar(lv_obj_t *c)
{
    np_time_ymd(&g_today_y, &g_today_m, &g_today_d);
    if (!g_y) { g_y = g_today_y; g_m = g_today_m; }

    static const char *MON[] = {"JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
                                "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};

    lv_obj_t *head = np_box(c);
    lv_obj_set_size(head, lv_pct(100), 30);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    nav_btn(head, LV_SYMBOL_LEFT, prev_cb);

    char title[32];
    if (np_is_zh()) snprintf(title, sizeof(title), "%d 年 %d 月", g_y, g_m);
    else            snprintf(title, sizeof(title), "%s %d", MON[g_m - 1], g_y);
    lv_obj_t *tl = np_label(head, title, NP_F_B, NP_C_T1);
    lv_obj_set_style_text_letter_space(tl, 1, 0);

    nav_btn(head, LV_SYMBOL_RIGHT, next_cb);

    /* weekday header, Monday first */
    lv_obj_t *wd = np_box(c);
    lv_obj_set_size(wd, lv_pct(100), 16);
    lv_obj_set_flex_flow(wd, LV_FLEX_FLOW_ROW);
    const char *wns[] = {"M", "T", "W", "T", "F", "S", "S"};
    if (np_is_zh()) { static const char *zw[] = {"一", "二", "三", "四", "五", "六", "日"};
        for (int i = 0; i < 7; i++) wns[i] = zw[i]; }
    for (int i = 0; i < 7; i++) {
        lv_obj_t *l = np_label(wd, wns[i], NP_F_XS, NP_C_T3);
        lv_obj_set_width(l, 40);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    }

    int lead = np_cal_first_wd(g_y, g_m);
    int dim = np_cal_days(g_y, g_m);
    int day = 1 - lead;

    for (int row = 0; row < 6; row++) {
        lv_obj_t *r = np_box(c);
        lv_obj_set_size(r, lv_pct(100), 34);
        lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_column(r, 0, 0);
        for (int col = 0; col < 7; col++, day++) {
            lv_obj_t *cell = np_box(r);
            lv_obj_set_size(cell, 40, 32);
            if (day < 1 || day > dim) continue;

            bool today = (day == g_today_d && g_m == g_today_m && g_y == g_today_y);
            if (today) {
                lv_obj_set_style_bg_color(cell, lv_color_hex(NP_C_ACC), 0);
                lv_obj_set_style_bg_opa(cell, LV_OPA_COVER, 0);
                lv_obj_set_style_radius(cell, 10, 0);
            }
            char d[12];
            snprintf(d, sizeof(d), "%d", day);
            lv_obj_t *l = np_label(cell, d, NP_F_S, today ? NP_C_ON_ACC : NP_C_T1);
            lv_obj_center(l);
        }
    }

    /* today card */
    lv_obj_t *card = np_card(c);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_style_pad_all(card, 10, 0);
    char date[32];
    np_time_date(date, sizeof(date));
    np_lbl_fill(card, date, NP_F_S, NP_C_T1);
    np_lbl_fill(card, "No events today / calendar reads the system clock", NP_F_XS, NP_C_T3);
}
