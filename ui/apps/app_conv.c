#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int  g_cat, g_from, g_to;
static char g_in[12] = "1";
static lv_obj_t *cv_out, *cv_from, *cv_to, *cv_tabs[NP_CAT_COUNT];

static double val_of(const char *s)
{
    return s && s[0] ? atof(s) : 0.0;
}

static void cv_paint(void)
{
    char b[24];
    double v = np_conv_apply(g_cat, g_from, g_to, val_of(g_in));
    snprintf(b, sizeof(b), "%.6g", v);
    if (cv_out && lv_obj_is_valid(cv_out)) lv_label_set_text(cv_out, b);

    if (cv_from && lv_obj_is_valid(cv_from))
        lv_label_set_text(cv_from, np_conv_unit_name(g_cat, g_from));
    if (cv_to && lv_obj_is_valid(cv_to))
        lv_label_set_text(cv_to, np_conv_unit_name(g_cat, g_to));

    for (int i = 0; i < NP_CAT_COUNT; i++) {
        if (!cv_tabs[i] || !lv_obj_is_valid(cv_tabs[i])) continue;
        bool on = (i == g_cat);
        lv_obj_set_style_bg_color(cv_tabs[i], lv_color_hex(on ? NP_C_ACC : NP_C_PANEL), 0);
        lv_obj_t *l = lv_obj_get_child(cv_tabs[i], 0);
        if (l) lv_obj_set_style_text_color(l, lv_color_hex(on ? NP_C_ON_ACC : NP_C_T2), 0);
    }
}

static void cat_cb(lv_event_t *e)
{
    g_cat = (int)(intptr_t)lv_event_get_user_data(e);
    g_from = 0;
    g_to = 1;
    cv_paint();
}

static void from_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    g_from = (g_from + 1) % np_conv_units(g_cat);
    if (g_from == g_to) g_to = (g_to + 1) % np_conv_units(g_cat);
    cv_paint();
}

static void to_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    g_to = (g_to + 1) % np_conv_units(g_cat);
    if (g_to == g_from) g_from = (g_from + 1) % np_conv_units(g_cat);
    cv_paint();
}

static void key_cb(lv_event_t *e)
{
    const char *k = (const char *)lv_event_get_user_data(e);
    size_t n = strlen(g_in);
    if (!strcmp(k, "C")) { strcpy(g_in, "0"); }
    else if (!strcmp(k, "DEL")) { if (n) g_in[n - 1] = 0; if (!g_in[0]) strcpy(g_in, "0"); }
    else if (!strcmp(k, ".")) { if (!strchr(g_in, '.') && n < 9) strcat(g_in, "."); }
    else if (n < 9) {
        if (!strcmp(g_in, "0")) { g_in[0] = k[0]; g_in[1] = 0; }
        else strcat(g_in, k);
    }
    cv_paint();
}

void app_conv(lv_obj_t *c)
{
    static bool inited;
    if (!inited) { g_from = 0; g_to = 1; inited = true; }

    lv_obj_set_style_pad_row(c, 6, 0);

    /* category tabs */
    lv_obj_t *tabs = np_box(c);
    lv_obj_set_size(tabs, lv_pct(100), 30);
    lv_obj_set_flex_flow(tabs, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(tabs, 6, 0);
    const char *cn[] = {"Length", "Mass", "Temp"};
    for (int i = 0; i < NP_CAT_COUNT; i++) {
        lv_obj_t *b = lv_button_create(tabs);
        lv_obj_set_height(b, 30);
        lv_obj_set_flex_grow(b, 1);
        lv_obj_set_style_radius(b, 10, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_t *l = lv_label_create(b);
        lv_label_set_text(l, np_t(cn[i]));
        lv_obj_set_style_text_font(l, NP_F_XS, 0);
        lv_obj_set_width(l, lv_pct(100));
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(b, 0, 0);
        lv_obj_center(l);
        lv_obj_add_event_cb(b, cat_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        cv_tabs[i] = b;
    }

    /* value + result */
    lv_obj_t *card = np_card(c);
    lv_obj_set_size(card, lv_pct(100), 118);
    lv_obj_set_style_pad_all(card, 10, 0);
    lv_obj_t *row = np_box(card);
    lv_obj_set_size(row, lv_pct(100), 34);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *v = np_label(row, g_in, NP_F_H2, NP_C_T1);
    lv_obj_set_flex_grow(v, 1);

    lv_obj_t *fb = np_btn(row, "unit", false);
    lv_obj_set_size(fb, 62, 32);
    lv_obj_set_style_text_font(fb, NP_F_XS, 0);
    lv_obj_add_event_cb(fb, from_cb, LV_EVENT_CLICKED, NULL);
    cv_from = lv_obj_get_child(fb, 0);

    lv_obj_t *arrow = np_box(card);
    lv_obj_set_size(arrow, lv_pct(100), 16);
    np_label(arrow, LV_SYMBOL_DOWN, NP_F_XS, NP_C_T3);

    lv_obj_t *row2 = np_box(card);
    lv_obj_set_size(row2, lv_pct(100), 34);
    lv_obj_set_flex_flow(row2, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    cv_out = np_label(row2, "0", NP_F_H2, NP_C_ACC);
    lv_obj_set_flex_grow(cv_out, 1);

    lv_obj_t *tb = np_btn(row2, "unit", false);
    lv_obj_set_size(tb, 62, 32);
    lv_obj_set_style_text_font(tb, NP_F_XS, 0);
    lv_obj_add_event_cb(tb, to_cb, LV_EVENT_CLICKED, NULL);
    cv_to = lv_obj_get_child(tb, 0);

    /* keypad */
    static const char *keys[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", ".", "0", "C"};
    lv_obj_t *kp = np_box(c);
    lv_obj_set_width(kp, lv_pct(100));
    lv_obj_set_height(kp, 3 * 36 + 2 * 5);
    lv_obj_set_flex_flow(kp, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_row(kp, 5, 0);
    lv_obj_set_style_pad_column(kp, 6, 0);
    for (int i = 0; i < 12; i++) {
        lv_obj_t *b = lv_button_create(kp);
        lv_obj_set_size(b, 70, 36);
        lv_obj_set_style_radius(b, 10, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_set_style_bg_color(b, lv_color_hex(NP_C_PANEL), 0);
        lv_obj_set_style_text_color(b, lv_color_hex(NP_C_T1), 0);
        lv_obj_set_style_text_font(b, NP_F_B, 0);
        lv_obj_add_event_cb(b, key_cb, LV_EVENT_CLICKED, (void *)keys[i]);
        lv_obj_t *l = lv_label_create(b);
        lv_label_set_text(l, keys[i]);
        lv_obj_center(l);
    }

    lv_obj_t *del = np_btn(c, "Backspace", false);
    lv_obj_set_width(del, lv_pct(100));
    lv_obj_set_height(del, 32);
    lv_obj_set_style_text_font(del, NP_F_XS, 0);
    lv_obj_add_event_cb(del, key_cb, LV_EVENT_CLICKED, (void *)"DEL");

    lv_obj_t *hint = np_lbl_fill(c, "Tap a unit chip to cycle units. Values convert live.", NP_F_XS, NP_C_T3);
    lv_obj_set_width(hint, lv_pct(100));

    if (g_from >= np_conv_units(g_cat)) g_from = 0;
    if (g_to >= np_conv_units(g_cat)) g_to = 1;
    cv_paint();
}
