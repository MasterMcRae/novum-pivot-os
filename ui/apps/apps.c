#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ============================ Notes ============================ */
#define NOTES_MAX 8
static char  g_notes[NOTES_MAX][40];
static int   g_notes_n;
static int   g_note_sel;

static void notes_seed(void)
{
    if (g_notes_n) return;
    const char *t[] = {"Bring-up / first power", "Panel timing notes", "Peripheral list v1"};
    for (int i = 0; i < 3; i++) snprintf(g_notes[i], sizeof(g_notes[i]), "%s", t[i]);
    g_notes_n = 3;
}

static void note_detail(lv_obj_t *c)
{
    lv_obj_t *card = np_card(c);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_style_pad_all(card, 14, 0);
    np_lbl_fill(card, g_notes[g_note_sel], NP_F_B, NP_C_T1);
    lv_obj_t *meta = np_lbl_fill(card, "24 Dec / note body stored in /data/notes", NP_F_XS, NP_C_T3);
    lv_label_set_long_mode(meta, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(meta, lv_pct(100));

    lv_obj_t *body = np_card(c);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_style_pad_all(body, 14, 0);
    lv_obj_t *p = np_lbl_fill(body,
        "Editing lands with the storage service. This page proves the note model, "
        "the routing and the text metrics at 320 px.", NP_F_XS, NP_C_T2);
    lv_label_set_long_mode(p, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(p, lv_pct(100));
}

static void note_open_cb(lv_event_t *e)
{
    g_note_sel = (int)(intptr_t)lv_event_get_user_data(e);
    np_nav_push("Note", note_detail);
}

static lv_obj_t *g_notes_content;

static void note_add_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (g_notes_n < NOTES_MAX) {
        snprintf(g_notes[g_notes_n], sizeof(g_notes[0]), np_t("Untitled note %d"), g_notes_n + 1);
        g_notes_n++;
    }
    lv_obj_t *c = g_notes_content;
    lv_obj_clean(c);
    app_notes(c);
    lv_obj_update_layout(c);
}

void app_notes(lv_obj_t *c)
{
    notes_seed();
    g_notes_content = c;

    lv_obj_t *head = np_box(c);
    lv_obj_set_size(head, lv_pct(100), 20);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    np_label(head, "All notes", NP_F_S, NP_C_T2);
    lv_obj_t *sp = np_box(head); lv_obj_set_flex_grow(sp, 1);
    char cnt[4]; snprintf(cnt, sizeof(cnt), "%d", g_notes_n);
    np_pill(head, cnt, NP_C_ACC);

    for (int i = 0; i < g_notes_n; i++) {
        lv_obj_t *card = np_card(c);
        lv_obj_set_size(card, lv_pct(100), 66);
        lv_obj_set_style_pad_all(card, 13, 0);
        lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        np_lbl_fill(card, g_notes[i], NP_F_B, NP_C_T1);
        np_lbl_fill(card, "24 Dec / tap to open", NP_F_XS, NP_C_T3);
        lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(card, note_open_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }

    lv_obj_t *btn = np_btn(c, "+  New note", true);
    lv_obj_set_width(btn, lv_pct(100));
    lv_obj_add_event_cb(btn, note_add_cb, LV_EVENT_CLICKED, NULL);
}

/* ============================ Calculator ============================ */
static np_calc_t g_calc;
static lv_obj_t *calc_disp;

static void calc_key_cb(lv_event_t *e)
{
    const char *k = (const char *)lv_event_get_user_data(e);
    np_calc_press(&g_calc, k);
    if (calc_disp && lv_obj_is_valid(calc_disp)) {
        lv_label_set_text(calc_disp, g_calc.disp);
        lv_obj_set_style_text_color(calc_disp, lv_color_hex(g_calc.error ? NP_C_ERR : NP_C_T1), 0);
    }
}

void app_calc(lv_obj_t *c)
{
    static bool seeded;
    if (!seeded) { np_calc_init(&g_calc); seeded = true; }

    lv_obj_t *disp = np_card(c);
    lv_obj_set_size(disp, lv_pct(100), 70);
    lv_obj_set_style_pad_all(disp, 14, 0);
    lv_obj_set_flex_align(disp, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    calc_disp = np_label(disp, g_calc.disp, NP_F_H1, g_calc.error ? NP_C_ERR : NP_C_T1);
    lv_obj_set_style_text_font(calc_disp, &lv_font_montserrat_28, 0);

    static const char *keys[20] = {
        "C", "DEL", "%", "/",
        "7", "8", "9", "x",
        "4", "5", "6", "-",
        "1", "2", "3", "+",
        "+/-", "0", ".", "=",
    };
    static const char *lbl[20] = {
        "C", LV_SYMBOL_BACKSPACE, "%", "/",
        "7", "8", "9", "x",
        "4", "5", "6", "-",
        "1", "2", "3", "+",
        "+/-", "0", ".", "=",
    };

    lv_obj_t *g = np_box(c);
    lv_obj_set_width(g, lv_pct(100));
    lv_obj_set_height(g, 284);
    lv_obj_set_flex_flow(g, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_row(g, 6, 0);
    lv_obj_set_style_pad_column(g, 6, 0);

    for (int i = 0; i < 20; i++) {
        bool accent = !strcmp(keys[i], "=");
        bool op = (i % 4 == 3) || i < 3;
        lv_obj_t *b = lv_button_create(g);
        lv_obj_set_size(b, 70, 52);
        lv_obj_set_style_radius(b, 12, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        if (accent) {
            lv_obj_set_style_bg_color(b, lv_color_hex(NP_C_ACC), 0);
            lv_obj_set_style_text_color(b, lv_color_hex(NP_C_ON_ACC), 0);
        } else {
            lv_obj_set_style_bg_color(b, lv_color_hex(op ? NP_C_PANEL2 : NP_C_PANEL), 0);
            lv_obj_set_style_text_color(b, lv_color_hex(op ? NP_C_ACC : NP_C_T1), 0);
        }
        lv_obj_set_style_text_font(b, NP_F_T20, 0);
        lv_obj_add_event_cb(b, calc_key_cb, LV_EVENT_CLICKED, (void *)keys[i]);
        lv_obj_t *l = lv_label_create(b);
        lv_label_set_text(l, lbl[i]);
        if (!strcmp(keys[i], "DEL")) lv_obj_set_style_text_font(l, NP_F_B, 0);
        lv_obj_center(l);
    }
}

/* ============================ Settings ============================ */
static void open_about(lv_event_t *e) { LV_UNUSED(e); np_nav_push("About device", app_about); }

static void page_network(lv_obj_t *c)
{
    lv_obj_t *card = np_card(c);
    lv_obj_set_width(card, lv_pct(100));
    np_lbl_fill(card, "Novum Pivot-5G", NP_F_B, NP_C_T1);
    np_lbl_fill(card, "Connected / -52 dBm / WPA2", NP_F_XS, NP_C_T3);
    np_sect(c, "SAVED");
    np_row(c, "studio-2.4G", "Auto-join / last used 2 d ago", false);
    np_row(c, "PivotLab", "Saved / out of range", false);
    lv_obj_t *hint = np_lbl_fill(c, "Wi-Fi credential storage arrives with the settings service (D2).",
                                 NP_F_XS, NP_C_T3);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hint, lv_pct(100));
}

static void page_periph(lv_obj_t *c)
{
    np_sect(c, "ON THE BUS");
    np_row(c, "SHT30", "0x44 / temp + RH / 1.2 mA", false);
    np_row(c, "GT911", "0x5D / touch / 0.9 mA", false);
    np_row(c, "AXP2101", "0x34 / PMIC / gauge", false);
    np_sect(c, "EMPTY SLOTS");
    np_row(c, "I2C 0x3C", "OLED slot / idle", false);
    np_row(c, "I2S mic", "Dual MEMS / muted", false);
}

static void page_storage(lv_obj_t *c)
{
    lv_obj_t *card = np_card(c);
    lv_obj_set_width(card, lv_pct(100));
    np_lbl_fill(card, "Internal flash  2.1 / 4.0 MB", NP_F_S, NP_C_T1);
    lv_obj_t *bar = lv_bar_create(card);
    lv_obj_set_size(bar, lv_pct(100), 8);
    lv_bar_set_range(bar, 0, 100);
    lv_bar_set_value(bar, 52, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar, lv_color_hex(NP_C_PANEL2), LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, lv_color_hex(NP_C_ACC), LV_PART_INDICATOR);
    np_lbl_fill(card, "OTA slots 4 MB each / littlefs 6 MB / apps 1.75 MB", NP_F_XS, NP_C_T3);

    np_sect(c, "MOUNTS");
    np_row(c, "/data", "littlefs / mounted", false);
    np_row(c, "/apps", "FAT / mounted", false);
    np_row(c, "/sdcard", "not mounted", false);
}

static void open_network(lv_event_t *e) { LV_UNUSED(e); np_nav_push("Network", page_network); }
static void open_periph(lv_event_t *e)  { LV_UNUSED(e); np_nav_push("Peripherals", page_periph); }
static void open_storage(lv_event_t *e) { LV_UNUSED(e); np_nav_push("Storage", page_storage); }

static void theme_toggle_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    np_theme_set(!np_theme_is_light());
    ui_rebuild();
}

static void lang_toggle_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    np_lang_set(np_is_zh() ? NP_LANG_EN : NP_LANG_ZH);
    ui_rebuild();
}

void app_settings(lv_obj_t *c)
{
    np_sect(c, "DISPLAY & THEME");

    lv_obj_t *r1 = np_row(c, "Light theme", np_theme_is_light() ? "Paper / soft shadows" : "Dark / standard size", false);
    lv_obj_add_flag(r1, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(r1, theme_toggle_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *sw = np_switch(r1, np_theme_is_light());
    lv_obj_add_flag(sw, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(sw, LV_ALIGN_RIGHT_MID, 0, 0);

    np_sect(c, "LANGUAGE");
    lv_obj_t *rl = np_row(c, "Interface language", np_lang_name(), false);
    lv_obj_add_flag(rl, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(rl, lang_toggle_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *chev = np_label(rl, LV_SYMBOL_RIGHT, NP_F_S, NP_C_T3);
    lv_obj_add_flag(chev, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(chev, LV_ALIGN_RIGHT_MID, 0, 0);

    np_sect(c, "CONNECTIVITY");
    lv_obj_t *rn = np_row(c, "Network", "Novum Pivot-5G / connected", true);
    lv_obj_add_flag(rn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(rn, open_network, LV_EVENT_CLICKED, NULL);

    np_sect(c, "HARDWARE");
    lv_obj_t *rp = np_row(c, "Peripherals", "3 modules / 4.6 mA", true);
    lv_obj_add_flag(rp, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(rp, open_periph, LV_EVENT_CLICKED, NULL);

    lv_obj_t *rs = np_row(c, "Storage", "2.1 / 4.0 MB / SD ready", true);
    lv_obj_add_flag(rs, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(rs, open_storage, LV_EVENT_CLICKED, NULL);

    np_sect(c, "SYSTEM");
    lv_obj_t *r2 = np_row(c, "About device", "V1 / ESP32-S3 / 3.5\"", true);
    lv_obj_add_flag(r2, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(r2, open_about, LV_EVENT_CLICKED, NULL);
}

void app_about(lv_obj_t *c)
{
    lv_obj_t *card = np_card(c);
    lv_obj_set_size(card, lv_pct(100), 136);
    lv_obj_set_style_pad_all(card, 14, 0);
    np_lbl_fill(card, "Novum Pivot OS", NP_F_T20, NP_C_T1);
    np_lbl_fill(card, "V1 / build 0.2.0 / 2026-12", NP_F_XS, NP_C_T3);
    np_divider(card);
    np_lbl_fill(card, "ESP32-S3-WROOM-1-N16R8", NP_F_S, NP_C_T2);
    np_lbl_fill(card, "16 MB flash / 8 MB octal PSRAM", NP_F_XS, NP_C_T3);
    np_lbl_fill(card, "3.5\" 320x480 IPS / ST7796U i80", NP_F_XS, NP_C_T3);

    np_sect(c, "RUNTIME");
    lv_obj_t *r = np_card(c);
    lv_obj_set_width(r, lv_pct(100));
    const char *k[] = {"LVGL", "Free RTOS heap", "PSRAM used", "Uptime"};
    const char *v[] = {"9.2.2", "168 KB", "1.4 MB", "00:12:40"};
    for (int i = 0; i < 4; i++) {
        lv_obj_t *row = np_box(r);
        lv_obj_set_size(row, lv_pct(100), 22);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        np_label(row, k[i], NP_F_XS, NP_C_T2);
        lv_obj_t *sp = np_box(row); lv_obj_set_flex_grow(sp, 1);
        np_label(row, v[i], NP_F_XS, NP_C_T1);
    }
}

/* ============================ Weather ============================ */
void app_weather(lv_obj_t *c)
{
    lv_obj_t *hero = np_card(c);
    lv_obj_set_width(hero, lv_pct(100));
    lv_obj_set_style_pad_all(hero, 16, 0);

    lv_obj_t *top = np_box(hero);
    lv_obj_set_size(top, lv_pct(100), 18);
    lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(top, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    np_label(top, "Chengdu / Qingyang", NP_F_XS, NP_C_T3);
    lv_obj_t *sp0 = np_box(top); lv_obj_set_flex_grow(sp0, 1);
    np_pill(top, "SAMPLE", NP_C_WARN);

    lv_obj_t *row = np_box(hero);
    lv_obj_set_size(row, lv_pct(100), 62);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    np_label(row, "12°", NP_F_H1, NP_C_T1);
    lv_obj_t *sp = np_box(row); lv_obj_set_flex_grow(sp, 1);
    np_icon(row, NP_ICON_WEATHER, 44);
    np_lbl_fill(hero, "Cloudy / feels 10° / 72% RH", NP_F_XS, NP_C_T2);

    np_sect(c, "NEXT 3 DAYS");
    const char *d[] = {"Thu 25", "Fri 26", "Sat 27"};
    const char *t[] = {"14° / 7°", "11° / 6°", "9° / 5°"};
    const char *s[] = {"Cloudy", "Light rain", "Overcast"};
    for (int i = 0; i < 3; i++) {
        lv_obj_t *r = np_box(c);
        lv_obj_set_size(r, lv_pct(100), 46);
        lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_border_side(r, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_width(r, 1, 0);
        lv_obj_set_style_border_color(r, lv_color_hex(NP_C_LINE), 0);
        lv_obj_set_style_pad_hor(r, 2, 0);

        lv_obj_t *col = np_box(r);
        lv_obj_set_flex_grow(col, 1);
        lv_obj_set_height(col, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
        np_label(col, d[i], NP_F_S, NP_C_T1);
        np_label(col, s[i], NP_F_XS, NP_C_T3);
        np_label(r, t[i], NP_F_S, NP_C_T2);
    }
    lv_obj_t *hint = np_lbl_fill(c, "Static sample until the HTTP fetch service ships.", NP_F_XS, NP_C_T3);
    lv_obj_set_width(hint, lv_pct(100));
}

/* ============================ Clock ============================ */
static lv_obj_t *g_clock_big, *g_clock_date;

/* Called by the shell before a screen is destroyed (see ui_shell.c). */
void apps_release_labels(void)
{
    g_clock_big = NULL;
    g_clock_date = NULL;
}

static void clock_app_tick(lv_timer_t *t)
{
    LV_UNUSED(t);
    char hhmm[8], date[32];
    np_time_hhmm(hhmm, sizeof(hhmm));
    np_time_date(date, sizeof(date));
    if (g_clock_big && lv_obj_is_valid(g_clock_big)) lv_label_set_text(g_clock_big, hhmm);
    if (g_clock_date && lv_obj_is_valid(g_clock_date)) lv_label_set_text(g_clock_date, date);
}

static void alarm_row(lv_obj_t *c, const char *t, const char *s, bool on)
{
    lv_obj_t *r = np_row(c, t, s, false);
    lv_obj_t *sw = np_switch(r, on);
    lv_obj_add_flag(sw, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(sw, LV_ALIGN_RIGHT_MID, 0, 0);
}

void app_clock(lv_obj_t *c)
{
    lv_obj_t *hero = np_card(c);
    lv_obj_set_size(hero, lv_pct(100), 150);
    lv_obj_set_flex_align(hero, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    char hhmm[8], date[32];
    np_time_hhmm(hhmm, sizeof(hhmm));
    np_time_date(date, sizeof(date));
    g_clock_date = np_label(hero, date, NP_F_XS, NP_C_T3);
    g_clock_big = np_label(hero, hhmm, NP_F_H1, NP_C_T1);
    np_label(hero, "Local / UTC+8", NP_F_XS, NP_C_T2);

    static lv_timer_t *ct;
    if (!ct) ct = lv_timer_create(clock_app_tick, 1000, NULL);

    np_sect(c, "ALARMS");
    alarm_row(c, "06:30  Weekdays", "Wake / gentle ramp", true);
    alarm_row(c, "22:30  Daily", "Night / dim to 5%", false);
    lv_obj_t *hint = np_lbl_fill(c, "Alarms write to NVS once the settings service lands.",
                                 NP_F_XS, NP_C_T3);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hint, lv_pct(100));
}

/* ============================ Timer ============================ */
static int  t_left = 300, t_total = 300;
static bool t_run;
static lv_obj_t *t_label, *t_arc;
static lv_timer_t *t_timer;

static void t_format(char *out, int sec)
{
    snprintf(out, 16, "%02d:%02d", sec / 60, sec % 60);
}

static void t_paint(void)
{
    if (t_label && lv_obj_is_valid(t_label)) {
        char b[16]; t_format(b, t_left);
        lv_label_set_text(t_label, b);
    }
    if (t_arc && lv_obj_is_valid(t_arc) && t_total > 0)
        lv_arc_set_value(t_arc, (t_left * 360) / t_total);
}

static void t_tick(lv_timer_t *tm)
{
    LV_UNUSED(tm);
    if (!t_run) return;
    if (t_left > 0) t_left--;
    if (t_left == 0) t_run = false;
    t_paint();
}

static void t_toggle(lv_event_t *e)
{
    LV_UNUSED(e);
    if (t_left == 0) { t_left = t_total; t_run = true; t_paint(); return; }
    t_run = !t_run;
}

static void t_reset(lv_event_t *e)
{
    LV_UNUSED(e);
    t_run = false;
    t_left = t_total;
    t_paint();
}

static void t_preset_cb(lv_event_t *e)
{
    int min = (int)(intptr_t)lv_event_get_user_data(e);
    t_total = min * 60;
    t_left = t_total;
    t_run = false;
    t_paint();
}

void app_timer(lv_obj_t *c)
{
    lv_obj_t *card = np_card(c);
    lv_obj_set_size(card, lv_pct(100), 178);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *arc = lv_arc_create(card);
    lv_obj_set_size(arc, 128, 128);
    lv_arc_set_rotation(arc, 270);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_range(arc, 0, 360);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(arc, 12, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, lv_color_hex(NP_C_PANEL2), LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 12, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, lv_color_hex(NP_C_ACC), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_pad_all(arc, 0, LV_PART_KNOB);
    lv_obj_center(arc);

    char b[16]; t_format(b, t_left);
    t_label = np_label(card, b, NP_F_H1, NP_C_T1);
    t_arc = arc;
    t_paint();

    /* presets */
    lv_obj_t *ps = np_box(c);
    lv_obj_set_size(ps, lv_pct(100), 34);
    lv_obj_set_flex_flow(ps, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(ps, 8, 0);
    const char *pn[] = {"1 min", "5 min", "10 min", "25 min"};
    const int   pv[] = {1, 5, 10, 25};
    for (int i = 0; i < 4; i++) {
        lv_obj_t *b = np_btn(ps, pn[i], false);
        lv_obj_set_height(b, 32);
        lv_obj_set_flex_grow(b, 1);
        lv_obj_set_style_text_font(b, NP_F_XS, 0);
        lv_obj_add_event_cb(b, t_preset_cb, LV_EVENT_CLICKED, (void *)(intptr_t)pv[i]);
    }

    lv_obj_t *btns = np_box(c);
    lv_obj_set_size(btns, lv_pct(100), NP_NAV_H);
    lv_obj_set_flex_flow(btns, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(btns, 8, 0);

    lv_obj_t *b1 = np_btn(btns, "Start / pause", true);
    lv_obj_set_flex_grow(b1, 1);
    lv_obj_add_event_cb(b1, t_toggle, LV_EVENT_CLICKED, NULL);

    lv_obj_t *b2 = np_btn(btns, "Reset", false);
    lv_obj_set_width(b2, 96);
    lv_obj_add_event_cb(b2, t_reset, LV_EVENT_CLICKED, NULL);

    if (!t_timer) t_timer = lv_timer_create(t_tick, 1000, NULL);
}

/* ============================ Files ============================ */
static void f_apps(lv_obj_t *c)
{
    np_sect(c, "/apps  /  installed packages");
    for (int i = 0; i < np_store_count(); i++) {
        const np_store_app_t *a = np_store_at(i);
        char meta[48];
        snprintf(meta, sizeof(meta), "v%s / %d KB", a->version, a->size_kb);
        lv_obj_t *r = np_row(c, a->name, meta, false);
        np_pill(r, a->installed ? "OK" : "GET", a->installed ? NP_C_OK : NP_C_WARN);
        lv_obj_t *p = lv_obj_get_child(r, -1);
        lv_obj_add_flag(p, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_align(p, LV_ALIGN_RIGHT_MID, 0, 0);
    }
}

static void f_notes(lv_event_t *e) { LV_UNUSED(e); np_nav_push("notes/", app_notes); }
static void f_apps_cb(lv_event_t *e) { LV_UNUSED(e); np_nav_push("apps/", f_apps); }
static void f_theme_cb(lv_event_t *e) { LV_UNUSED(e); np_nav_push("themes/", app_settings); }

void app_files(lv_obj_t *c)
{
    np_sect(c, "INTERNAL FLASH / 2.1 OF 4.0 MB");
    lv_obj_t *ra = np_row(c, "apps/", "5 packages / 1.2 MB", true);
    lv_obj_add_flag(ra, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ra, f_apps_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *rn = np_row(c, "notes/", "3 files / 2.4 KB", true);
    lv_obj_add_flag(rn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(rn, f_notes, LV_EVENT_CLICKED, NULL);

    lv_obj_t *rt = np_row(c, "themes/", "2 files / 18 KB", true);
    lv_obj_add_flag(rt, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(rt, f_theme_cb, LV_EVENT_CLICKED, NULL);

    np_sect(c, "SD CARD / NOT MOUNTED");
    lv_obj_t *e = np_card(c);
    lv_obj_set_width(e, lv_pct(100));
    lv_obj_set_style_pad_all(e, 18, 0);
    lv_obj_set_flex_align(e, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    np_icon(e, NP_ICON_FILES, 40);
    np_label(e, "Insert a microSD card", NP_F_S, NP_C_T2);
    np_label(e, "SDIO 1-bit / hot-plug ready", NP_F_XS, NP_C_T3);
}

/* ============================ Music ============================ */
static const char *TRACKS[] = {"Boot sequence", "Tea room", "Night shift"};

static int      g_track;
static bool     g_playing;
static int      g_pos;
static lv_obj_t *m_title, *m_play, *m_bar;

static void m_paint(void)
{
    if (m_title && lv_obj_is_valid(m_title)) lv_label_set_text(m_title, np_t(TRACKS[g_track]));
    if (m_play && lv_obj_is_valid(m_play)) lv_label_set_text(m_play, g_playing ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
    if (m_bar && lv_obj_is_valid(m_bar)) lv_bar_set_value(m_bar, g_pos, LV_ANIM_OFF);
}

static void m_tick(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (!g_playing) return;
    g_pos = (g_pos + 1) % 100;
    m_paint();
}

static void m_play_cb(lv_event_t *e) { LV_UNUSED(e); g_playing = !g_playing; m_paint(); }
static void m_prev_cb(lv_event_t *e) { LV_UNUSED(e); g_track = (g_track + 2) % 3; g_pos = 0; m_paint(); }
static void m_next_cb(lv_event_t *e) { LV_UNUSED(e); g_track = (g_track + 1) % 3; g_pos = 0; m_paint(); }

void app_music(lv_obj_t *c)
{
    lv_obj_t *cover = np_card(c);
    lv_obj_set_size(cover, lv_pct(100), 130);
    lv_obj_set_flex_align(cover, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    np_icon(cover, NP_ICON_MUSIC, 58);
    m_title = np_label(cover, TRACKS[g_track], NP_F_S, NP_C_T2);

    lv_obj_t *pb = lv_bar_create(c);
    lv_obj_set_size(pb, lv_pct(100), 6);
    lv_bar_set_range(pb, 0, 100);
    lv_obj_set_style_bg_color(pb, lv_color_hex(NP_C_PANEL2), LV_PART_MAIN);
    lv_obj_set_style_bg_color(pb, lv_color_hex(NP_C_ACC), LV_PART_INDICATOR);
    lv_obj_set_style_radius(pb, 3, LV_PART_MAIN);
    lv_obj_set_style_radius(pb, 3, LV_PART_INDICATOR);
    m_bar = pb;

    lv_obj_t *ctl = np_box(c);
    lv_obj_set_size(ctl, lv_pct(100), 62);
    lv_obj_set_flex_flow(ctl, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ctl, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *pv = lv_button_create(ctl);
    lv_obj_set_size(pv, 52, 52);
    lv_obj_set_style_bg_opa(pv, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_width(pv, 0, 0);
    lv_obj_add_event_cb(pv, m_prev_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *l1 = lv_label_create(pv);
    lv_label_set_text(l1, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_font(l1, NP_F_T20, 0);
    lv_obj_set_style_text_color(l1, lv_color_hex(NP_C_T2), 0);
    lv_obj_center(l1);

    lv_obj_t *pp = lv_button_create(ctl);
    lv_obj_set_size(pp, 62, 62);
    lv_obj_set_style_radius(pp, 31, 0);
    lv_obj_set_style_bg_color(pp, lv_color_hex(NP_C_ACC), 0);
    lv_obj_set_style_shadow_width(pp, 0, 0);
    lv_obj_add_event_cb(pp, m_play_cb, LV_EVENT_CLICKED, NULL);
    m_play = lv_label_create(pp);
    lv_label_set_text(m_play, g_playing ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
    lv_obj_set_style_text_font(m_play, NP_F_T20, 0);
    lv_obj_set_style_text_color(m_play, lv_color_hex(NP_C_ON_ACC), 0);
    lv_obj_center(m_play);

    lv_obj_t *nx = lv_button_create(ctl);
    lv_obj_set_size(nx, 52, 52);
    lv_obj_set_style_bg_opa(nx, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_width(nx, 0, 0);
    lv_obj_add_event_cb(nx, m_next_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *l2 = lv_label_create(nx);
    lv_label_set_text(l2, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_font(l2, NP_F_T20, 0);
    lv_obj_set_style_text_color(l2, lv_color_hex(NP_C_T2), 0);
    lv_obj_center(l2);

    np_sect(c, "PLAYLIST / 3 LOCAL TRACKS");
    for (int i = 0; i < 3; i++) {
        lv_obj_t *r = np_row(c, TRACKS[i], i == g_track ? "Now selected" : "0:42 / 48 kHz", false);
        if (i == g_track) np_pill(r, "PLAY", NP_C_ACC);
    }

    static lv_timer_t *mt;
    if (!mt) mt = lv_timer_create(m_tick, 1000, NULL);
    m_paint();
}

/* ============================ Store ============================ */
/* V2: categories, per-app detail page, install / uninstall / open, state that
 * survives a rebuild. Catalog + state live in core/np_store.c (pure C). */

static np_screen_fn builder_for(const char *id)
{
    if (!strcmp(id, "calc"))      return app_calc;
    if (!strcmp(id, "notes"))     return app_notes;
    if (!strcmp(id, "wx"))        return app_weather;
    if (!strcmp(id, "files"))     return app_files;
    if (!strcmp(id, "stopwatch")) return app_stopwatch;
    if (!strcmp(id, "conv"))      return app_conv;
    if (!strcmp(id, "pomo"))      return app_pomo;
    if (!strcmp(id, "snake"))     return app_snake;
    if (!strcmp(id, "reader"))    return app_reader;
    if (!strcmp(id, "sketch"))    return app_sketch;
    return app_about;
}

static int       g_store_cat = NP_CAT_ALL;   /* survives rebuild / re-entry */
static lv_obj_t *g_store_content;

static const char *cat_name(int c)
{
    switch (c) {
    case NP_CAT_FOCUS:  return "Focus";
    case NP_CAT_TOOL:   return "Tools";
    case NP_CAT_GAME:   return "Games";
    case NP_CAT_SYSTEM: return "System";
    default:            return "All";
    }
}

/* Script packages have no compiled builder: the VM screen is opened by id. */
static void open_app(const np_store_app_t *a)
{
    if (a->flags & NP_PKG_SCRIPT) { app_script_open(a->id); return; }
    np_nav_push(a->name, builder_for(a->id));
}

static void store_open_cb(lv_event_t *e)
{
    const np_store_app_t *a = (const np_store_app_t *)lv_event_get_user_data(e);
    open_app(a);
}

static void store_refresh(void)
{
    if (!g_store_content || !lv_obj_is_valid(g_store_content)) return;
    lv_obj_clean(g_store_content);
    app_store(g_store_content);
    lv_obj_update_layout(g_store_content);
}

static void store_get_cb(lv_event_t *e)
{
    const np_store_app_t *a = (const np_store_app_t *)lv_event_get_user_data(e);
    np_store_install(a->id);
    store_refresh();
}

static void store_cat_cb(lv_event_t *e)
{
    g_store_cat = (int)(intptr_t)lv_event_get_user_data(e);
    store_refresh();
}

/* ---- detail screen ---- */
static const np_store_app_t *g_detail_app;

/* screenshot / deep-link helper: pick the app the detail screen shows */
void app_store_detail_for(const char *id) { g_detail_app = np_store_find(id); }

static void detail_refresh(void)
{
    lv_obj_t *c = lv_obj_get_child(lv_screen_active(), 2);
    if (!c) return;
    lv_obj_clean(c);
    app_store_detail(c);
    lv_obj_update_layout(c);
}

static void detail_open_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (g_detail_app) open_app(g_detail_app);
}

static void detail_install_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (!g_detail_app) return;
    np_store_install(g_detail_app->id);
    detail_refresh();
}

static void detail_remove_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (!g_detail_app) return;
    np_store_uninstall(g_detail_app->id);
    detail_refresh();
}

void app_store_detail(lv_obj_t *c)
{
    const np_store_app_t *a = g_detail_app;
    if (!a) return;

    lv_obj_t *hero = np_card(c);
    lv_obj_set_width(hero, lv_pct(100));
    lv_obj_set_flex_flow(hero, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(hero, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(hero, 10, 0);
    np_icon(hero, a->icon, 46);
    lv_obj_t *col = np_box(hero);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_height(col, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    np_lbl_fill(col, a->name, NP_F_B, NP_C_T1);
    char meta[64];
    snprintf(meta, sizeof(meta), "v%s  /  %s  /  %d KB", a->version, np_t(cat_name(a->category)),
             a->size_kb);
    np_lbl_fill(col, meta, NP_F_XS, NP_C_T3);

    lv_obj_t *desc = np_card(c);
    lv_obj_set_width(desc, lv_pct(100));
    lv_obj_set_height(desc, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(desc, 10, 0);
    lv_obj_t *d = np_lbl_fill(desc, a->desc, NP_F_XS, NP_C_T2);
    lv_label_set_long_mode(d, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(d, lv_pct(100));

    /* action row */
    lv_obj_t *acts = np_box(c);
    lv_obj_set_size(acts, lv_pct(100), NP_NAV_H);
    lv_obj_set_flex_flow(acts, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(acts, 8, 0);

    if (a->installed) {
        lv_obj_t *b = np_btn(acts, "Open", true);
        lv_obj_set_flex_grow(b, 1);
        lv_obj_add_event_cb(b, detail_open_cb, LV_EVENT_CLICKED, NULL);
        if (!(a->flags & NP_PKG_BUILTIN)) {
            lv_obj_t *rm = np_btn(acts, "Remove", false);
            lv_obj_set_width(rm, 96);
            lv_obj_add_event_cb(rm, detail_remove_cb, LV_EVENT_CLICKED, NULL);
        }
    } else {
        lv_obj_t *b = np_btn(acts, "Install", true);
        lv_obj_set_flex_grow(b, 1);
        lv_obj_add_event_cb(b, detail_install_cb, LV_EVENT_CLICKED, NULL);
    }

    lv_obj_t *info = np_card(c);
    lv_obj_set_width(info, lv_pct(100));
    lv_obj_set_style_pad_all(info, 9, 0);
    lv_obj_set_style_pad_row(info, 4, 0);
    char line[96];
    np_lbl_fill(info, "PACKAGE", NP_F_XS, NP_C_T3);
    snprintf(line, sizeof(line), "%s / %s.app", np_t("Entry"), a->id);
    np_lbl_fill(info, line, NP_F_XS, NP_C_T3);
    snprintf(line, sizeof(line), "%s / data/apps/%s", np_t("Install path"), a->id);
    np_lbl_fill(info, line, NP_F_XS, NP_C_T3);
    np_lbl_fill(info, a->flags & NP_PKG_BUILTIN ? "System app / cannot be removed"
                                : (a->flags & NP_PKG_SCRIPT)
                                      ? "Lua package / sandboxed / removable"
                                      : "User package / removable",
                NP_F_XS, NP_C_T3);
}

static void store_detail_cb(lv_event_t *e)
{
    const np_store_app_t *a = (const np_store_app_t *)lv_event_get_user_data(e);
    g_detail_app = a;
    np_nav_push(a->name, app_store_detail);
}

void app_store(lv_obj_t *c)
{
    g_store_content = c;
    lv_obj_add_flag(c, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(c, LV_DIR_VER);
    lv_obj_set_style_pad_bottom(c, 10, 0);

    /* header: installed count + disk usage */
    lv_obj_t *head = np_card(c);
    lv_obj_set_width(head, lv_pct(100));
    lv_obj_set_height(head, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(head, 11, 0);
    char line[64];
    snprintf(line, sizeof(line), np_t("%d apps installed / %d KB used"),
             np_store_total_installed(), np_store_disk_kb());
    np_lbl_fill(head, line, NP_F_S, NP_C_T1);
    snprintf(line, sizeof(line), np_t("%d available to install"), np_store_user_count());
    np_lbl_fill(head, line, NP_F_XS, NP_C_T3);

    /* category chips */
    lv_obj_t *chips = np_box(c);
    lv_obj_set_size(chips, lv_pct(100), 34);
    lv_obj_set_flex_flow(chips, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(chips, 6, 0);
    for (int i = 0; i < NP_CAT_N; i++) {
        lv_obj_t *b = lv_button_create(chips);
        lv_obj_set_flex_grow(b, 1);
        lv_obj_set_height(b, 32);
        lv_obj_set_style_radius(b, 10, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        bool on = (i == g_store_cat);
        lv_obj_set_style_bg_color(b, lv_color_hex(on ? NP_C_ACC : NP_C_PANEL), 0);
        lv_obj_set_style_border_width(b, 1, 0);
        lv_obj_set_style_border_color(b, lv_color_hex(NP_C_LINE), 0);
        lv_obj_set_style_pad_all(b, 0, 0);
        lv_obj_t *l = lv_label_create(b);
        lv_label_set_text(l, np_t(cat_name(i)));
        lv_obj_set_style_text_font(l, NP_F_XS, 0);
        lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
        lv_obj_set_style_text_color(l,
            lv_color_hex(on ? NP_C_ON_ACC : NP_C_T2), 0);
        lv_obj_set_width(l, lv_pct(100));
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(l);
        lv_obj_add_event_cb(b, store_cat_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }

    /* list */
    int n = np_store_category_count(g_store_cat);
    np_sect(c, g_store_cat == NP_CAT_ALL ? "ALL APPS" : "CATEGORY");
    bool head3rd = false;
    for (int i = 0; i < n; i++) {
        const np_store_app_t *a = np_store_category_at(g_store_cat, i);
        if (!a) continue;
        if ((a->flags & NP_PKG_SCRIPT) && !head3rd) {
            head3rd = true;
            np_sect(c, "THIRD-PARTY / .PVA");
        }
        lv_obj_t *r = np_card(c);
        lv_obj_set_width(r, lv_pct(100));
        lv_obj_set_height(r, 60);
        lv_obj_set_style_pad_all(r, 8, 0);
        lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(r, store_detail_cb, LV_EVENT_CLICKED, (void *)a);
        np_icon(r, a->icon, 34);

        lv_obj_t *col = np_box(r);
        lv_obj_set_flex_grow(col, 1);
        lv_obj_set_height(col, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
        np_lbl_fill(col, a->name, NP_F_B, NP_C_T1);
        char sub[48];
        snprintf(sub, sizeof(sub), "v%s / %d KB", a->version, a->size_kb);
        np_lbl_fill(col, sub, NP_F_XS, NP_C_T3);

        const char *lbl = (a->flags & NP_PKG_BUILTIN) || a->installed ? "OPEN" : "GET";
        lv_obj_t *b = np_btn(r, lbl, a->installed);
        lv_obj_set_size(b, 62, 34);
        lv_obj_set_style_text_font(b, NP_F_XS, 0);
        lv_obj_add_event_cb(b, a->installed ? store_open_cb : store_get_cb,
                            LV_EVENT_CLICKED, (void *)a);
    }

    np_sect(c, "LOCAL PACKAGES / .pva");
    lv_obj_t *hint = np_lbl_fill(c, "Packages in /sdcard/pva show up here. Each one is a "
                                    "sandboxed Lua app with its own memory cap and step budget; "
                                    "no dynamic native code.",
                                 NP_F_XS, NP_C_T3);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hint, lv_pct(100));
}

/* ============================ AI ============================ */
static void ai_store_cb(lv_event_t *e) { LV_UNUSED(e); np_nav_push("Store", app_store); }

static void ai_reply_cb(lv_event_t *e)
{
    const char *q = (const char *)lv_event_get_user_data(e);
    lv_obj_t *c = lv_obj_get_parent(lv_event_get_target(e));
    lv_obj_t *card = np_card(c);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_style_pad_all(card, 14, 0);
    np_lbl_fill(card, q, NP_F_XS, NP_C_T3);
    lv_obj_t *a = np_lbl_fill(card,
        "Local intent: 3 notes open, 2 of them touched today. Remote answers need a gateway.",
        NP_F_S, NP_C_T1);
    lv_label_set_long_mode(a, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(a, lv_pct(100));
}

void app_ai(lv_obj_t *c)
{
    lv_obj_t *hero = np_card(c);
    lv_obj_set_width(hero, lv_pct(100));
    np_lbl_fill(hero, "Ask Novum", NP_F_T20, NP_C_T1);
    lv_obj_t *s = np_lbl_fill(hero, "Voice or text. Answers arrive from the configured gateway.",
                              NP_F_XS, NP_C_T3);
    lv_label_set_long_mode(s, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s, lv_pct(100));

    lv_obj_t *in = np_card(c);
    lv_obj_set_width(in, lv_pct(100));
    lv_obj_set_height(in, 54);
    lv_obj_set_flex_flow(in, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(in, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(in, 14, 0);
    np_label(in, "Message...", NP_F_S, NP_C_T3);
    lv_obj_t *sp = np_box(in); lv_obj_set_flex_grow(sp, 1);
    np_label(in, LV_SYMBOL_AUDIO, NP_F_T20, NP_C_ACC);
    lv_obj_add_flag(in, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(in, ai_reply_cb, LV_EVENT_CLICKED, (void *)"Where is the gateway?");

    np_sect(c, "SUGGESTED");
    lv_obj_t *r1 = np_row(c, "Summarise today's notes", "3 notes / quick", true);
    lv_obj_add_flag(r1, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(r1, ai_reply_cb, LV_EVENT_CLICKED, (void *)"Summarise today's notes");

    lv_obj_t *r2 = np_row(c, "What modules are online?", "PAL query", true);
    lv_obj_add_flag(r2, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(r2, ai_reply_cb, LV_EVENT_CLICKED, (void *)"What modules are online?");

    lv_obj_t *r3 = np_row(c, "Open the store", "Launch", true);
    lv_obj_add_flag(r3, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(r3, ai_store_cb, LV_EVENT_CLICKED, NULL);
}
