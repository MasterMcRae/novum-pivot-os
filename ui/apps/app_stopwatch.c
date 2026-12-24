#include "ui.h"
#include "ui_theme.h"
#include <stdio.h>
#include <string.h>

#define SW_MAX_LAP 5

static bool     g_run;
static uint32_t g_acc;        /* accumulated ms while stopped */
static uint32_t g_start;
static uint32_t g_ticks[SW_MAX_LAP];
static int      g_laps;

static lv_obj_t *sw_big, *sw_state, *sw_col;

static uint32_t sw_elapsed(void)
{
    return g_acc + (g_run ? (lv_tick_get() - g_start) : 0);
}

void np_sw_format(char *out, size_t n, uint32_t ms)
{
    snprintf(out, n, "%02u:%02u.%02u",
             (unsigned)(ms / 60000u), (unsigned)((ms / 1000u) % 60u), (unsigned)((ms % 1000u) / 10u));
}

static void sw_paint(void)
{
    if (sw_big && lv_obj_is_valid(sw_big)) {
        char b[16];
        np_sw_format(b, sizeof(b), sw_elapsed());
        lv_label_set_text(sw_big, b);
    }
    if (sw_state && lv_obj_is_valid(sw_state))
        lv_label_set_text(sw_state, np_t(g_run ? "Running" : (g_acc ? "Paused" : "Ready")));

    if (sw_col && lv_obj_is_valid(sw_col)) {
        lv_obj_clean(sw_col);
        for (int i = 0; i < g_laps; i++) {
            char b[16];
            np_sw_format(b, sizeof(b), g_ticks[i]);
            lv_obj_t *r = np_box(sw_col);
            lv_obj_set_size(r, lv_pct(100), 24);
            lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
            lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
            char n[10];
            snprintf(n, sizeof(n), "Lap %d", g_laps - i);
            np_label(r, n, NP_F_XS, NP_C_T3);
            lv_obj_t *sp = np_box(r); lv_obj_set_flex_grow(sp, 1);
            np_label(r, b, NP_F_S, NP_C_T1);
        }
        if (g_laps == 0) {
            lv_obj_t *h = np_label(sw_col, "No laps yet", NP_F_XS, NP_C_T3);
            lv_obj_set_width(h, lv_pct(100));
        }
    }
}

static void sw_tick(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (g_run) sw_paint();
}

static void sw_toggle_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (g_run) { g_acc = sw_elapsed(); g_run = false; }
    else       { g_start = lv_tick_get(); g_run = true; }
    sw_paint();
}

static void sw_lap_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (!g_run) return;
    if (g_laps == SW_MAX_LAP) {
        memmove(&g_ticks[0], &g_ticks[1], sizeof(g_ticks[0]) * (SW_MAX_LAP - 1));
        g_laps--;
    }
    g_ticks[g_laps++] = sw_elapsed();
    sw_paint();
}

static void sw_reset_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    g_run = false;
    g_acc = 0;
    g_laps = 0;
    sw_paint();
}

void app_stopwatch(lv_obj_t *c)
{
    lv_obj_t *card = np_card(c);
    lv_obj_set_size(card, lv_pct(100), 122);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    char b[16];
    np_sw_format(b, sizeof(b), sw_elapsed());
    sw_big = np_label(card, b, NP_F_H1, NP_C_T1);
    sw_state = np_label(card, "Ready", NP_F_XS, NP_C_T3);

    lv_obj_t *btns = np_box(c);
    lv_obj_set_size(btns, lv_pct(100), NP_NAV_H);
    lv_obj_set_flex_flow(btns, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(btns, 8, 0);

    lv_obj_t *b1 = np_btn(btns, g_run ? "Stop" : "Start", true);
    lv_obj_set_flex_grow(b1, 1);
    lv_obj_add_event_cb(b1, sw_toggle_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *b2 = np_btn(btns, "Lap", false);
    lv_obj_set_width(b2, 74);
    lv_obj_add_event_cb(b2, sw_lap_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *b3 = np_btn(btns, "Reset", false);
    lv_obj_set_width(b3, 74);
    lv_obj_add_event_cb(b3, sw_reset_cb, LV_EVENT_CLICKED, NULL);

    np_sect(c, "LAPS");
    lv_obj_t *wrap = np_card(c);
    lv_obj_set_width(wrap, lv_pct(100));
    lv_obj_set_flex_flow(wrap, LV_FLEX_FLOW_COLUMN);

    sw_col = np_box(wrap);
    lv_obj_set_width(sw_col, lv_pct(100));
    lv_obj_set_height(sw_col, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(sw_col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(sw_col, 4, 0);

    static lv_timer_t *st;
    if (!st) st = lv_timer_create(sw_tick, 50, NULL);
    sw_paint();
}
